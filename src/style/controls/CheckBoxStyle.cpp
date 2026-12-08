#include "style/controls/CheckBoxStyle.h"
#include "style/controls/ToggleAnimation.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionButton>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::compositeOver;
using style::isDarkPalette;
using style::isOverGlassSurface;
using style::kSquircleSmoothing;
using style::onAccentColor;
using style::overlayColor;
using style::smoothRoundedRectPath;
using style::systemColor;
using style::withAlpha;

enum class ToggleTier {
    Mini,       // 1 Mn
    Small,      // 2 Sm
    Regular,    // 3 Rg
    Large,      // 4 Lg
    ExtraLarge, // 5 XL
};

// toggles-checkboxes.md, per size tier:
//   indicator: 12 / 14 / 16 / 18 / 18
//   radius:    3.5 / 4.5 / 5.5 / 6.5 / 6.5 (smooth=0.6)
//   label:     10 / 11 / 13 / 13 / 13 px Medium
//   gap:       3 / 4 / 5 / 5 / 7
//   row pad:   1 / 2 / 4 / 5 / 9
//   check:     7.87x7.55 / 9.31x8.93 / 9.31x8.93 / 11.72x11.3 / 11.72x11.3
//   dash:      5.5x1.7 / 6.5x2 / 6.5x2 / 8x2 / 8x2
struct ToggleMetrics {
    int indicator;
    qreal radius;
    int fontPixelSize;
    int gap;
    int verticalPad;
    qreal checkWidth;
    qreal checkHeight;
    qreal dashWidth;
    qreal dashHeight;
};

constexpr ToggleMetrics kMiniToggle {12, 3.5, 10, 3, 1, 7.87, 7.55, 5.5, 1.7};
constexpr ToggleMetrics kSmallToggle {14, 4.5, 11, 4, 2, 9.31, 8.93, 6.5, 2.0};
constexpr ToggleMetrics kRegularToggle {16, 5.5, 13, 5, 4, 9.31, 8.93, 6.5, 2.0};
constexpr ToggleMetrics kLargeToggle {18, 6.5, 13, 5, 5, 11.72, 11.3, 8.0, 2.0};
constexpr ToggleMetrics kExtraLargeToggle {18, 6.5, 13, 7, 9, 11.72, 11.3, 8.0, 2.0};

// Tiny inset around the row, like the default Qt style's contents margin.
constexpr int kOuterMargin = 1;

const ToggleMetrics &metricsFor(ToggleTier tier)
{
    switch (tier) {
    case ToggleTier::Mini:
        return kMiniToggle;
    case ToggleTier::Small:
        return kSmallToggle;
    case ToggleTier::Large:
        return kLargeToggle;
    case ToggleTier::ExtraLarge:
        return kExtraLargeToggle;
    case ToggleTier::Regular:
    default:
        return kRegularToggle;
    }
}

ToggleTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return ToggleTier::Mini;
    case 2:
        return ToggleTier::Small;
    case 3:
        return ToggleTier::Regular;
    case 4:
        return ToggleTier::Large;
    case 5:
        return ToggleTier::ExtraLarge;
    default:
        return ToggleTier::Regular;
    }
}

bool tierFromString(const QString &value, ToggleTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = ToggleTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = ToggleTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = ToggleTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = ToggleTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = ToggleTier::ExtraLarge;
        return true;
    }
    return false;
}

ToggleTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return ToggleTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return ToggleTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return ToggleTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return ToggleTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return ToggleTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            ToggleTier tier = ToggleTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return ToggleTier::Regular;
}

QFont labelFont(const QWidget *widget, ToggleTier tier)
{
    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    font.setPixelSize(metricsFor(tier).fontPixelSize);
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }
    return font;
}

QColor labelColor(const QStyleOption *option, bool overGlass)
{
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;

    const QColor ink = systemColor(option->palette, QPalette::WindowText);
    if (!enabled) {
        return withAlpha(ink, 0.25);
    }
    return overGlass ? withAlpha(ink, 0.96) : ink;
}

QRectF indicatorRectF(const QStyleOption *option)
{
    const QRectF raw(option->rect);
    const qreal side = qMin(raw.width(), raw.height());
    if (side <= 0.0) {
        return {};
    }
    return QRectF(raw.left() + (raw.width() - side) / 2.0,
                  raw.top() + (raw.height() - side) / 2.0,
                  side,
                  side);
}

QRect indicatorRect(const QStyleOption *option, const QWidget *widget)
{
    const ToggleMetrics &m = metricsFor(resolveTier(option, widget));
    const QRect inner = option->rect.adjusted(kOuterMargin, kOuterMargin,
                                              -kOuterMargin, -kOuterMargin);
    const QRect logical(inner.left(),
                        inner.top() + qMax(0, (inner.height() - m.indicator) / 2),
                        m.indicator,
                        m.indicator);
    return QStyle::visualRect(option->direction, option->rect, logical);
}

QRect labelRect(const QStyleOption *option, const QWidget *widget)
{
    const ToggleMetrics &m = metricsFor(resolveTier(option, widget));
    const QRect inner = option->rect.adjusted(kOuterMargin, 0, -kOuterMargin, 0);
    const int left = inner.left() + m.indicator + m.gap;
    const QRect logical(left,
                        inner.top(),
                        qMax(0, inner.right() - left + 1),
                        inner.height());
    return QStyle::visualRect(option->direction, option->rect, logical);
}

struct IndicatorInk {
    QColor fill;
    QColor mark;
    qreal opacity = 1.0;
    qreal markOpacity = 1.0;
    bool innerShadow = false;
};

IndicatorInk resolveInk(const QStyleOption *option, bool overGlass)
{
    const QPalette &palette = option->palette;
    const bool dark = isDarkPalette(palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool active = (option->state & QStyle::State_Active) != 0;
    const bool pressed = enabled && (option->state & QStyle::State_Sunken) != 0;
    const bool on = (option->state & QStyle::State_On) != 0;
    const bool mixed = (option->state & QStyle::State_NoChange) != 0;
    const QColor accent = accentColor(palette);
    const QColor overlay = overlayColor(palette);
    const QColor markOnAccent = onAccentColor(palette);

    IndicatorInk ink;

    if (on || mixed) {
        if (!active) {
            // Inactive window: the indicator falls back to a neutral grey.
            if (!enabled) {
                ink.fill = withAlpha(overlay, overGlass ? 0.05 : (dark ? 0.03 : 0.05));
                ink.mark = withAlpha(overlay, 0.22);
            } else {
                ink.fill = withAlpha(overlay,
                                     overGlass ? (dark ? 0.14 : 0.15) : (dark ? 0.10 : 0.14));
                ink.mark = withAlpha(overlay, 0.7);
            }
        } else {
            QColor base = accent;
            if (!dark && overGlass) {
                base = compositeOver(accent, withAlpha(overlay, 0.08));
            }
            if (!enabled) {
                ink.fill = compositeOver(base, withAlpha(overlay, 0.05));
                ink.opacity = 0.45;
                ink.mark = markOnAccent;
                ink.markOpacity = 0.5;
            } else if (pressed) {
                ink.fill = compositeOver(base, withAlpha(overlay, dark ? 0.08 : 0.07));
                ink.mark = markOnAccent;
            } else {
                ink.fill = compositeOver(base, withAlpha(overlay, 0.05));
                ink.mark = markOnAccent;
            }
        }
    } else {
        // Unchecked.
        if (!enabled) {
            ink.fill = withAlpha(overlay, overGlass ? 0.05 : (active ? 0.05 : 0.03));
            ink.innerShadow = (!dark && overGlass && active);
        } else if (pressed) {
            ink.fill = withAlpha(overlay, 0.19);
        } else {
            ink.fill = withAlpha(overlay, overGlass ? (dark ? 0.14 : 0.15) : 0.10);
        }
    }

    return ink;
}

void drawCheckMark(QPainter *painter, const QRectF &box, const QColor &color, qreal stroke)
{
    QPainterPath check;
    check.moveTo(box.left() + stroke / 2.0, box.top() + box.height() * 0.52);
    check.lineTo(box.left() + box.width() * 0.38, box.bottom() - stroke / 2.0);
    check.lineTo(box.right() - stroke / 2.0, box.top() + stroke / 2.0);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(check);
}

QColor blendColor(const QColor &from, const QColor &to, qreal t)
{
    const qreal clamped = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(from.redF() + (to.redF() - from.redF()) * clamped,
                            from.greenF() + (to.greenF() - from.greenF()) * clamped,
                            from.blueF() + (to.blueF() - from.blueF()) * clamped,
                            from.alphaF() + (to.alphaF() - from.alphaF()) * clamped);
}

void drawIndicator(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const ToggleTier tier = resolveTier(option, widget);
    const ToggleMetrics &m = metricsFor(tier);
    const bool overGlass = isOverGlassSurface(widget);

    const QRectF rect = indicatorRectF(option);
    const qreal side = rect.width();
    if (side <= 0.0) {
        return;
    }

    const qreal scale = side / static_cast<qreal>(m.indicator);
    const qreal radius = qBound(0.0, m.radius * scale, side / 2.0);

    // Animate between the unchecked and checked appearance.
    QStyleOption offOption(*option);
    offOption.state &= ~(QStyle::State_On | QStyle::State_NoChange);
    QStyleOption onOption(*option);
    onOption.state |= QStyle::State_On;
    onOption.state &= ~QStyle::State_NoChange;

    const IndicatorInk offInk = resolveInk(&offOption, overGlass);
    const IndicatorInk onInk = resolveInk(&onOption, overGlass);
    const qreal progress = toggleAnimationProgress(widget);

    IndicatorInk ink;
    ink.fill = blendColor(offInk.fill, onInk.fill, progress);
    ink.opacity = offInk.opacity + (onInk.opacity - offInk.opacity) * progress;
    ink.mark = onInk.mark;
    ink.markOpacity = onInk.markOpacity * progress;
    ink.innerShadow = progress < 0.5 ? offInk.innerShadow : onInk.innerShadow;

    QColor fill = ink.fill;
    fill.setAlphaF(fill.alphaF() * ink.opacity);
    QColor mark = ink.mark;
    mark.setAlphaF(mark.alphaF() * ink.opacity * ink.markOpacity);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QPainterPath path = smoothRoundedRectPath(rect, radius, kSquircleSmoothing);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, fill);

    if (ink.innerShadow) {
        painter->save();
        painter->setClipPath(path);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(style::overlayColor(option->palette), 0.02), 1.0));
        painter->drawPath(path);
        painter->restore();
    }

    const QPointF center = rect.center();
    const bool mixed = (option->state & QStyle::State_NoChange) != 0;
    const qreal markScale = 0.6 + 0.4 * progress;

    if (progress > 0.001) {
        if (mixed) {
            const QRectF dashRect(center.x() - m.dashWidth * scale * markScale / 2.0,
                                  center.y() - m.dashHeight * scale / 2.0,
                                  m.dashWidth * scale * markScale,
                                  m.dashHeight * scale);
            const qreal dashRadius = qMin<qreal>(5.0, dashRect.height() / 2.0);
            painter->setPen(Qt::NoPen);
            painter->fillPath(smoothRoundedRectPath(dashRect, dashRadius, kSquircleSmoothing), mark);
        } else {
            const qreal w = m.checkWidth * scale * markScale;
            const qreal h = m.checkHeight * scale * markScale;
            const qreal stroke = qMax<qreal>(1.2, side * 0.125);
            const QRectF box(center.x() - w / 2.0, center.y() - h / 2.0, w, h);
            drawCheckMark(painter, box, mark, stroke);
        }
    }

    painter->restore();
}

void drawFocusRing(QPainter *painter, const QRect &indicator, qreal radius, const QPalette &palette)
{
    const QRectF ringRect = QRectF(indicator).adjusted(-2.5, -2.5, 2.5, 2.5);
    const QPainterPath ring =
        smoothRoundedRectPath(ringRect, radius + 2.5, kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(withAlpha(accentColor(palette), 0.75), 1.5));
    painter->drawPath(ring);
    painter->restore();
}

} // namespace

int checkBoxPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled)
{
    const ToggleMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_IndicatorWidth:
    case QStyle::PM_IndicatorHeight:
        handled = true;
        return m.indicator;
    case QStyle::PM_CheckBoxLabelSpacing:
        handled = true;
        return m.gap;
    default:
        handled = false;
        return 0;
    }
}

QSize checkBoxSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled)
{
    const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (button == nullptr) {
        handled = false;
        return size;
    }

    const ToggleTier tier = resolveTier(option, widget);
    const ToggleMetrics &m = metricsFor(tier);

    // The label is drawn with labelFont(), which can be larger/bolder than the
    // widget font QCheckBox measured `size` with. Account for the difference so
    // the text is not elided early.
    const QFontMetrics drawnMetrics(labelFont(widget, tier));
    const QFontMetrics widgetMetrics(widget != nullptr ? widget->font() : QApplication::font());
    const int textDelta = drawnMetrics.horizontalAdvance(button->text)
        - widgetMetrics.horizontalAdvance(button->text);

    handled = true;
    return QSize(m.indicator + m.gap + 2 * kOuterMargin + size.width() + qMax(0, textDelta),
                 qMax(m.indicator, size.height()) + 2 * m.verticalPad);
}

QRect checkBoxSubElementRect(const QStyleOption *option,
                             QStyle::SubElement element,
                             const QWidget *widget,
                             bool &handled)
{
    if (option == nullptr) {
        handled = false;
        return {};
    }

    switch (element) {
    case QStyle::SE_CheckBoxIndicator:
        handled = true;
        return indicatorRect(option, widget);
    case QStyle::SE_CheckBoxContents:
        handled = true;
        return labelRect(option, widget);
    case QStyle::SE_CheckBoxFocusRect:
        handled = true;
        return indicatorRect(option, widget).united(labelRect(option, widget));
    case QStyle::SE_CheckBoxClickRect:
        handled = true;
        return option->rect;
    default:
        handled = false;
        return {};
    }
}

void drawCheckBoxIndicator(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    drawIndicator(option, painter, widget);
}

void drawCheckBox(const QStyle *style,
                  const QStyleOption *option,
                  QPainter *painter,
                  const QWidget *widget)
{
    const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (button == nullptr || painter == nullptr) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QStyleOptionButton indicatorOption(*button);
    indicatorOption.rect = indicatorRect(button, widget);
    drawIndicator(&indicatorOption, painter, widget);

    const QRect contentRect = labelRect(button, widget);
    if (!contentRect.isEmpty()) {
        const bool enabled = (button->state & QStyle::State_Enabled) != 0;
        const bool overGlass = isOverGlassSurface(widget);
        const ToggleTier tier = resolveTier(button, widget);
        const QFont font = labelFont(widget, tier);
        const QFontMetrics fm(font);
        const QColor ink = labelColor(button, overGlass);

        int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic;
        if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, button, widget)) {
            flags |= Qt::TextHideMnemonic;
        }
        flags = QStyle::visualAlignment(button->direction, QFlag(flags));

        painter->setFont(font);
        painter->setPen(ink);

        QRect textRect = contentRect;
        if (!button->icon.isNull()) {
            const QSize iconSize = button->iconSize.isValid()
                ? button->iconSize
                : QSize(16, 16);
            const QRect iconRect(contentRect.left(),
                                 contentRect.top() + (contentRect.height() - iconSize.height()) / 2,
                                 iconSize.width(),
                                 iconSize.height());
            const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
            button->icon.paint(painter, iconRect, Qt::AlignCenter, mode);
            textRect.setLeft(iconRect.right() + 5);
        }

        if (!button->text.isEmpty() && textRect.width() > 0) {
            const QString text = fm.elidedText(button->text, Qt::ElideRight, textRect.width(), flags);
            painter->drawText(textRect, flags, text);
        }

        if ((button->state & QStyle::State_HasFocus)
            && (button->state & QStyle::State_KeyboardFocusChange)) {
            const ToggleMetrics &m = metricsFor(tier);
            drawFocusRing(painter, indicatorRect(button, widget), m.radius, button->palette);
        }
    }

    painter->restore();
}

} // namespace davey::controls
