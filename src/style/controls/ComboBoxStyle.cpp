#include "style/controls/ComboBoxStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPalette>
#include <QStyleOptionComboBox>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

enum class ComboTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// combo-boxes.md
// tier: total height / field radius / menu button width / button bg inset /
//       button bg radius / label
//  1 Mn: 16 / 4 / 20 / 2 / 2.5 / 9px Bold
//  2 Sm: 20 / 5 / 24 / 2 / 3.5 / 10px Bold
//  3 Rg: 24 / 6 / 28 / 2 / 4.5 / 10px Bold
//  4 Lg: 28 / 7 / 28 / 2 / 5.5 / 12.5px Bold
//  5 XL: 36 / 9 / 36 / 3 / 6.5 / 13px Bold
struct ComboMetrics {
    int height;
    qreal radius;
    int arrowWidth;
    int arrowInset;
    qreal arrowRadius;
    int fontPixelSize;
    int textLeftPad;
};

constexpr ComboMetrics kMiniCombo {16, 4.0, 20, 2, 2.5, 9, 6};
constexpr ComboMetrics kSmallCombo {20, 5.0, 24, 2, 3.5, 10, 6};
constexpr ComboMetrics kRegularCombo {24, 6.0, 28, 2, 4.5, 10, 6};
constexpr ComboMetrics kLargeCombo {28, 7.0, 28, 2, 5.5, 13, 8};
constexpr ComboMetrics kExtraLargeCombo {36, 9.0, 36, 3, 6.5, 13, 10};

const ComboMetrics &metricsFor(ComboTier tier)
{
    switch (tier) {
    case ComboTier::Mini:
        return kMiniCombo;
    case ComboTier::Small:
        return kSmallCombo;
    case ComboTier::Large:
        return kLargeCombo;
    case ComboTier::ExtraLarge:
        return kExtraLargeCombo;
    case ComboTier::Regular:
    default:
        return kRegularCombo;
    }
}

ComboTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return ComboTier::Mini;
    case 2:
        return ComboTier::Small;
    case 3:
        return ComboTier::Regular;
    case 4:
        return ComboTier::Large;
    case 5:
        return ComboTier::ExtraLarge;
    default:
        return ComboTier::Regular;
    }
}

bool tierFromString(const QString &value, ComboTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = ComboTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = ComboTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = ComboTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = ComboTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = ComboTier::ExtraLarge;
        return true;
    }
    return false;
}

ComboTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return ComboTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return ComboTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return ComboTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return ComboTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return ComboTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            ComboTier tier = ComboTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return ComboTier::Regular;
}

QRect arrowRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect logical(combo->rect.right() - m.arrowWidth + 1,
                        combo->rect.top(),
                        m.arrowWidth,
                        combo->rect.height());
    return QStyle::visualRect(combo->direction, combo->rect, logical);
}

QRect arrowBackgroundRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect arrow = arrowRect(combo, m);
    return arrow.adjusted(m.arrowInset, m.arrowInset, -m.arrowInset, -m.arrowInset);
}

QRect editFieldRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect logical(combo->rect.left(),
                        combo->rect.top(),
                        qMax(0, combo->rect.width() - m.arrowWidth),
                        combo->rect.height());
    return QStyle::visualRect(combo->direction, combo->rect, logical);
}

QColor labelInk(const QStyleOptionComboBox *combo)
{
    const bool dark = isDarkPalette(combo->palette);
    const bool enabled = (combo->state & QStyle::State_Enabled) != 0;
    if (!enabled) {
        return dark ? withAlpha(QColor(Qt::white), 0.25)
                    : withAlpha(QColor(Qt::black), 0.25);
    }
    return dark ? QColor(Qt::white) : withAlpha(QColor(Qt::black), 0.85);
}

void drawChevron(QPainter *painter, const QRect &rect, const QColor &color)
{
    if (rect.isEmpty()) {
        return;
    }
    const QRectF r(rect);
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = qBound(2.2, qMin(r.width(), r.height()) * 0.22, 4.4);

    QPainterPath path;
    path.moveTo(cx - s, cy - s * 0.45);
    path.lineTo(cx, cy + s * 0.55);
    path.lineTo(cx + s, cy - s * 0.45);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

} // namespace

int comboBoxPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled)
{
    const ComboMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_ComboBoxFrameWidth:
        handled = true;
        return 1;
    case QStyle::PM_MenuButtonIndicator:
        if (qstyleoption_cast<const QStyleOptionComboBox *>(option) != nullptr
            || (widget != nullptr && widget->inherits("QComboBox"))) {
            handled = true;
            return qRound(m.arrowRadius * 2.0);
        }
        handled = false;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize comboBoxSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return size;
    }

    const ComboMetrics &m = metricsFor(resolveTier(combo, widget));
    handled = true;

    const int textHeight = combo->fontMetrics.height();
    const int height = qMax(m.height, textHeight + 6);
    return QSize(size.width() + m.arrowWidth + 2 * m.textLeftPad + 4, height);
}

QRect comboBoxSubControlRect(const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             const QWidget *widget,
                             bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return {};
    }

    const ComboMetrics &m = metricsFor(resolveTier(combo, widget));
    handled = true;

    switch (subControl) {
    case QStyle::SC_ComboBoxFrame:
        return combo->rect;
    case QStyle::SC_ComboBoxArrow:
        return arrowRect(combo, m);
    case QStyle::SC_ComboBoxEditField:
        return editFieldRect(combo, m);
    case QStyle::SC_ComboBoxListBoxPopup:
        return combo->rect;
    default:
        handled = false;
        return {};
    }
}

QStyle::SubControl comboBoxHitTestComplexControl(const QStyleOptionComplex *option,
                                                 const QPoint &pos,
                                                 bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return QStyle::SC_None;
    }

    handled = true;
    const ComboMetrics &m = metricsFor(resolveTier(combo, nullptr));
    if (arrowRect(combo, m).contains(pos)) {
        return QStyle::SC_ComboBoxArrow;
    }
    if (combo->rect.contains(pos)) {
        return QStyle::SC_ComboBoxEditField;
    }
    return QStyle::SC_None;
}

void drawComboBox(const QStyle *style,
                  const QStyleOptionComplex *option,
                  QPainter *painter,
                  const QWidget *widget)
{
    Q_UNUSED(style);
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr || painter == nullptr) {
        return;
    }

    const ComboTier tier = resolveTier(combo, widget);
    const ComboMetrics &m = metricsFor(tier);
    const bool dark = isDarkPalette(combo->palette);
    const bool enabled = (combo->state & QStyle::State_Enabled) != 0;
    const bool pressed = (combo->state & QStyle::State_Sunken) != 0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Text field panel (same material as TextFieldStyle's standalone field).
    const QRectF bounds(combo->rect);
    const QRectF fillRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal innerRadius = qMax<qreal>(0.0, m.radius - 1.0);

    const QColor base = combo->palette.color(QPalette::Active, QPalette::Base);
    const QColor fillColor = enabled
        ? base
        : withAlpha(base, base.alphaF() * (dark ? 0.25 : 0.5));
    const QColor borderColor = dark
        ? QColor(255, 255, 255, qRound(0.04 * (enabled ? 1.0 : 0.5) * 255.0))
        : QColor(0, 0, 0, qRound((enabled ? 0.05 : 0.04) * 255.0));

    const QPainterPath outerPath = smoothRoundedRectPath(bounds, m.radius, kSquircleSmoothing);
    const QPainterPath fillPath = smoothRoundedRectPath(fillRect, innerRadius, kSquircleSmoothing);

    painter->fillPath(fillPath, fillColor);
    QPainterPath borderBand;
    borderBand.setFillRule(Qt::OddEvenFill);
    borderBand.addPath(outerPath);
    borderBand.addPath(fillPath);
    painter->fillPath(borderBand, borderColor);

    // Menu button background.
    const QRect arrowBg = arrowBackgroundRect(combo, m);
    QColor arrowFill;
    if (!enabled) {
        arrowFill = dark ? withAlpha(QColor(Qt::white), 0.04)
                         : withAlpha(QColor(Qt::black), 0.04);
    } else if (pressed) {
        arrowFill = dark ? withAlpha(QColor(Qt::white), 0.16)
                         : withAlpha(QColor(Qt::black), 0.16);
    } else {
        arrowFill = dark ? withAlpha(QColor(Qt::white), 0.07)
                         : withAlpha(QColor(Qt::black), 0.08);
    }

    painter->setPen(Qt::NoPen);
    painter->fillPath(smoothRoundedRectPath(QRectF(arrowBg), m.arrowRadius, kSquircleSmoothing),
                      arrowFill);

    // Chevron glyph (the reference's "untitled" text placeholder).
    const QColor chevronColor = !enabled
        ? (dark ? withAlpha(QColor(Qt::white), 0.25) : withAlpha(QColor(Qt::black), 0.25))
        : labelInk(combo);
    drawChevron(painter, arrowBg, chevronColor);

    if ((combo->state & QStyle::State_HasFocus)
        && (combo->state & QStyle::State_KeyboardFocusChange)) {
        const QRectF ringRect = bounds.adjusted(0.75, 0.75, -0.75, -0.75);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(combo->palette), 0.75), 1.5));
        painter->drawPath(smoothRoundedRectPath(
            ringRect, qMax<qreal>(0.0, m.radius - 0.75), kSquircleSmoothing));
    }

    painter->restore();
}

void drawComboBoxLabel(const QStyle *style,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr || painter == nullptr || combo->editable) {
        return;
    }

    const ComboTier tier = resolveTier(combo, widget);
    const ComboMetrics &m = metricsFor(tier);
    QRect editRect = editFieldRect(combo, m);
    if (editRect.isEmpty()) {
        return;
    }

    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    font.setPixelSize(m.fontPixelSize);
    font.setWeight(QFont::Bold);

    const QFontMetrics fm(font);
    const QColor ink = labelInk(combo);

    painter->save();
    painter->setFont(font);
    painter->setPen(ink);
    painter->setClipRect(editRect);

    editRect.adjust(m.textLeftPad, 0, -4, 0);

    if (!combo->currentIcon.isNull()) {
        const QSize iconSize = combo->iconSize.isValid() ? combo->iconSize : QSize(16, 16);
        const QRect iconRect(editRect.left(),
                             editRect.top() + (editRect.height() - iconSize.height()) / 2,
                             iconSize.width(),
                             iconSize.height());
        const QIcon::Mode mode = (combo->state & QStyle::State_Enabled)
            ? QIcon::Normal
            : QIcon::Disabled;
        combo->currentIcon.paint(painter, iconRect, Qt::AlignCenter, mode);
        editRect.setLeft(iconRect.right() + 4);
    }

    if (!combo->currentText.isEmpty() && editRect.width() > 0) {
        int flags = QStyle::visualAlignment(combo->direction, QFlag(Qt::AlignLeft | Qt::AlignVCenter));
        if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, combo, widget)) {
            flags |= Qt::TextHideMnemonic;
        }
        const QString text = fm.elidedText(combo->currentText, Qt::ElideRight, editRect.width());
        painter->drawText(editRect, flags, text);
    }

    painter->restore();
}

} // namespace davey::controls
