#include "style/controls/SwitchStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOption>
#include <QStyleOptionButton>
#include <QVariant>
#include <QWidget>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::compositeOver;
using style::isDarkPalette;
using style::isOverGlassSurface;
using style::kSquircleSmoothing;
using style::overlayColor;
using style::smoothRoundedRectPath;
using style::systemColor;
using style::withAlpha;

enum class SwitchTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// toggles-switches.md, per size tier (track / knob):
//   1 Mn: 36x16 / 21x13      2 Sm: 44x20 / 26x16
//   3 Rg: 54x24 / 32x20      4 Lg: 64x28 / 38x24
//   5 XL: 80x36 / 47x30
struct SwitchMetrics {
    int trackWidth;
    int trackHeight;
    qreal knobWidth;
    qreal knobHeight;
    int labelGap;
    int labelFontPixelSize;
};

constexpr SwitchMetrics kMiniSwitch {36, 16, 21, 13, 3, 10};
constexpr SwitchMetrics kSmallSwitch {44, 20, 26, 16, 4, 11};
constexpr SwitchMetrics kRegularSwitch {54, 24, 32, 20, 5, 13};
constexpr SwitchMetrics kLargeSwitch {64, 28, 38, 24, 5, 13};
constexpr SwitchMetrics kExtraLargeSwitch {80, 36, 47, 30, 7, 13};

const SwitchMetrics &metricsFor(SwitchTier tier)
{
    switch (tier) {
    case SwitchTier::Mini:
        return kMiniSwitch;
    case SwitchTier::Small:
        return kSmallSwitch;
    case SwitchTier::Large:
        return kLargeSwitch;
    case SwitchTier::ExtraLarge:
        return kExtraLargeSwitch;
    case SwitchTier::Regular:
    default:
        return kRegularSwitch;
    }
}

SwitchTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return SwitchTier::Mini;
    case 2:
        return SwitchTier::Small;
    case 3:
        return SwitchTier::Regular;
    case 4:
        return SwitchTier::Large;
    case 5:
        return SwitchTier::ExtraLarge;
    default:
        return SwitchTier::Regular;
    }
}

bool tierFromString(const QString &value, SwitchTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = SwitchTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = SwitchTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = SwitchTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = SwitchTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = SwitchTier::ExtraLarge;
        return true;
    }
    return false;
}

SwitchTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return SwitchTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return SwitchTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return SwitchTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return SwitchTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return SwitchTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            SwitchTier tier = SwitchTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return SwitchTier::Regular;
}

QFont labelFont(const QWidget *widget, SwitchTier tier)
{
    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    font.setPixelSize(metricsFor(tier).labelFontPixelSize);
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

QRect trackRect(const QStyleOption *option, const QWidget *widget)
{
    const SwitchMetrics &m = metricsFor(resolveTier(option, widget));
    const QRect logical(option->rect.left(),
                        option->rect.top() + qMax(0, (option->rect.height() - m.trackHeight) / 2),
                        m.trackWidth,
                        m.trackHeight);
    return QStyle::visualRect(option->direction, option->rect, logical);
}

QRect labelRect(const QStyleOption *option, const QWidget *widget)
{
    const SwitchMetrics &m = metricsFor(resolveTier(option, widget));
    const int left = option->rect.left() + m.trackWidth + m.labelGap;
    const QRect logical(left,
                        option->rect.top(),
                        qMax(0, option->rect.right() - left + 1),
                        option->rect.height());
    return QStyle::visualRect(option->direction, option->rect, logical);
}

struct SwitchInk {
    QColor track;
    QColor knob;
};

SwitchInk resolveInk(const QStyleOption *option, bool overGlass)
{
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool active = (option->state & QStyle::State_Active) != 0;
    const bool pressed = enabled && (option->state & QStyle::State_Sunken) != 0;
    const bool on = (option->state & QStyle::State_On) != 0;

    const QColor overlay = overlayColor(option->palette);
    QColor accent = accentColor(option->palette);
    if (overGlass) {
        accent = compositeOver(accent, withAlpha(overlay, dark ? 0.06 : 0.08));
    }

    SwitchInk ink;
    const QColor knob = systemColor(option->palette, QPalette::BrightText);
    ink.knob = overGlass ? knob : withAlpha(knob, 0.85);

    if (!active) {
        // Inactive window: track falls back to a neutral overlay.
        ink.track = withAlpha(overlay, on ? (enabled ? 0.10 : 0.05) : (enabled ? 0.10 : 0.10));
        return ink;
    }

    if (on) {
        ink.track = pressed ? compositeOver(accent, withAlpha(overlay, 0.08)) : accent;
        return ink;
    }

    if (overGlass) {
        if (!enabled) {
            ink.track = withAlpha(overlay, 0.14);
        } else if (pressed) {
            ink.track = dark ? withAlpha(overlay, 0.19)
                             : compositeOver(withAlpha(overlay, 0.20), withAlpha(overlay, 0.07));
        } else {
            ink.track = dark ? compositeOver(withAlpha(overlay, 0.04), withAlpha(overlay, 0.03))
                             : compositeOver(withAlpha(overlay, 0.20), withAlpha(overlay, 0.07));
        }
        return ink;
    }

    ink.track = withAlpha(overlay, pressed ? 0.19 : 0.10);
    return ink;
}

void drawKnobShadow(QPainter *painter, const QRectF &knobRect, qreal radius,
                    const QColor &shadowColor)
{
    // Spec shadow: (0,3) b=36 sp=0 rgba(0,0,0,0.05). QStyle cannot blur
    // outside the widget, so it is approximated with layered capsules.
    painter->save();
    painter->setPen(Qt::NoPen);
    for (int i = 3; i >= 1; --i) {
        const QRectF shadow = knobRect.translated(0.0, static_cast<qreal>(i));
        painter->setBrush(withAlpha(shadowColor, qMax(3, 14 - i * 3) / 255.0));
        painter->drawPath(smoothRoundedRectPath(shadow, radius, kSquircleSmoothing));
    }
    painter->restore();
}

} // namespace

bool isSwitchWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("switch").toBool() || widget->property("daveySwitch").toBool()) {
        return true;
    }
    const QString control = widget->property("controlStyle").toString().trimmed().toLower();
    return control == QLatin1String("switch");
}

int switchPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled)
{
    if (!isSwitchWidget(widget)) {
        handled = false;
        return 0;
    }

    const SwitchMetrics &m = metricsFor(resolveTier(option, widget));
    switch (metric) {
    case QStyle::PM_IndicatorWidth:
        handled = true;
        return m.trackWidth;
    case QStyle::PM_IndicatorHeight:
        handled = true;
        return m.trackHeight;
    case QStyle::PM_CheckBoxLabelSpacing:
        handled = true;
        return m.labelGap;
    default:
        handled = false;
        return 0;
    }
}

QSize switchSizeFromContents(const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled)
{
    if (!isSwitchWidget(widget)) {
        handled = false;
        return size;
    }

    const SwitchMetrics &m = metricsFor(resolveTier(option, widget));
    handled = true;
    return QSize(m.trackWidth + m.labelGap + size.width(), qMax(m.trackHeight, size.height()));
}

QRect switchSubElementRect(const QStyleOption *option,
                           QStyle::SubElement element,
                           const QWidget *widget,
                           bool &handled)
{
    if (option == nullptr || !isSwitchWidget(widget)) {
        handled = false;
        return {};
    }

    switch (element) {
    case QStyle::SE_CheckBoxIndicator:
        handled = true;
        return trackRect(option, widget);
    case QStyle::SE_CheckBoxContents:
        handled = true;
        return labelRect(option, widget);
    case QStyle::SE_CheckBoxFocusRect:
        handled = true;
        return trackRect(option, widget).united(labelRect(option, widget));
    case QStyle::SE_CheckBoxClickRect:
        handled = true;
        return option->rect;
    default:
        handled = false;
        return {};
    }
}

bool drawSwitchIndicator(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isSwitchWidget(widget)) {
        return false;
    }

    const SwitchTier tier = resolveTier(option, widget);
    const SwitchMetrics &m = metricsFor(tier);
    const bool overGlass = isOverGlassSurface(widget);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool pressed = enabled && (option->state & QStyle::State_Sunken) != 0;
    const bool on = (option->state & QStyle::State_On) != 0;

    const QRect track = trackRect(option, widget);
    if (track.isEmpty()) {
        return true;
    }

    const QRectF trackF(track);
    const SwitchInk ink = resolveInk(option, overGlass);
    const qreal trackRadius = qMin(trackF.width(), trackF.height()) / 2.0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    painter->setPen(Qt::NoPen);
    painter->fillPath(smoothRoundedRectPath(trackF, trackRadius, kSquircleSmoothing), ink.track);

    QRectF knob;
    if (pressed) {
        // Clicked knob: ~92% of the track width and 129% of its height,
        // centered and overflowing the track (exact reference sizes are
        // 50x31 / 40x26 / 33x20 / 59x37 / 73x46).
        const qreal w = trackF.width() * 0.92;
        const qreal h = trackF.height() * 1.29;
        knob = QRectF(trackF.center().x() - w / 2.0, trackF.center().y() - h / 2.0, w, h);
    } else {
        const qreal inset = (trackF.height() - m.knobHeight) / 2.0;
        const qreal x = on ? (trackF.right() - inset - m.knobWidth) : (trackF.left() + inset);
        knob = QRectF(x, trackF.top() + inset, m.knobWidth, m.knobHeight);
    }

    const qreal knobRadius = qMin(knob.width(), knob.height()) / 2.0;
    if (!pressed) {
        drawKnobShadow(painter, knob, knobRadius,
                       withAlpha(overlayColor(option->palette), 1.0));
    }

    const QPainterPath knobPath = smoothRoundedRectPath(knob, knobRadius, kSquircleSmoothing);
    painter->setPen(Qt::NoPen);
    painter->fillPath(knobPath, ink.knob);

    // Knob glow/border approximation: 1px dark rim, 1px top highlight.
    painter->setBrush(Qt::NoBrush);
    const QColor overlay = overlayColor(option->palette);
    painter->setPen(QPen(withAlpha(overlay, 0.20), 1.0));
    painter->drawPath(knobPath);
    painter->setPen(QPen(withAlpha(overlay, 0.47), 1.0));
    painter->drawPath(smoothRoundedRectPath(
        knob.adjusted(1.0, 1.0, -1.0, -1.0), qMax<qreal>(0.0, knobRadius - 1.0), kSquircleSmoothing));

    painter->restore();
    return true;
}

bool drawSwitchCheckBox(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isSwitchWidget(widget)) {
        return false;
    }

    drawSwitchIndicator(option, painter, widget);

    const QRect contentRect = labelRect(option, widget);
    if (!contentRect.isEmpty()) {
        const SwitchTier tier = resolveTier(option, widget);
        const QFont font = labelFont(widget, tier);
        const QFontMetrics fm(font);

        int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic;
        if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, option, widget)) {
            flags |= Qt::TextHideMnemonic;
        }
        flags = QStyle::visualAlignment(option->direction, QFlag(flags));

        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        const QString rawText = (button != nullptr) ? button->text : QString();

        painter->save();
        painter->setFont(font);
        painter->setPen(labelColor(option, isOverGlassSurface(widget)));
        const QString text = fm.elidedText(rawText, Qt::ElideRight, contentRect.width(), flags);
        if (!text.isEmpty()) {
            painter->drawText(contentRect, flags, text);
        }
        painter->restore();
    }

    if ((option->state & QStyle::State_HasFocus)
        && (option->state & QStyle::State_KeyboardFocusChange)) {
        const QRect track = trackRect(option, widget);
        const QRectF ringRect = QRectF(track).adjusted(-2.5, -2.5, 2.5, 2.5);
        const qreal radius = qMin(ringRect.width(), ringRect.height()) / 2.0;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(option->palette), 0.75), 1.5));
        painter->drawPath(smoothRoundedRectPath(ringRect, radius, kSquircleSmoothing));
        painter->restore();
    }

    return true;
}

} // namespace davey::controls
