#include "style/controls/SpinBoxStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionSpinBox>
#include <QVariant>
#include <QWidget>
#include <QtMath>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::isOverGlassSurface;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

enum class StepperTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// steppers.md
// tier: total height / corner radius / stepper width / separator inset
//  1 Mn: 16 / 4 / 13 / 2     2 Sm: 20 / 5 / 17 / 3
//  3 Rg: 24 / 6 / 20 / 3     4 Lg: 28 / 7 / 23 / 4
//  5 XL: 36 / 9 / 30 / 5
struct StepperMetrics {
    int height;
    qreal radius;
    int buttonWidth;
    int separatorInset;
    int textLeftPad;
};

constexpr StepperMetrics kMiniStepper {16, 4.0, 13, 2, 6};
constexpr StepperMetrics kSmallStepper {20, 5.0, 17, 3, 6};
constexpr StepperMetrics kRegularStepper {24, 6.0, 20, 3, 6};
constexpr StepperMetrics kLargeStepper {28, 7.0, 23, 4, 8};
constexpr StepperMetrics kExtraLargeStepper {36, 9.0, 30, 5, 10};

const StepperMetrics &metricsFor(StepperTier tier)
{
    switch (tier) {
    case StepperTier::Mini:
        return kMiniStepper;
    case StepperTier::Small:
        return kSmallStepper;
    case StepperTier::Large:
        return kLargeStepper;
    case StepperTier::ExtraLarge:
        return kExtraLargeStepper;
    case StepperTier::Regular:
    default:
        return kRegularStepper;
    }
}

StepperTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return StepperTier::Mini;
    case 2:
        return StepperTier::Small;
    case 3:
        return StepperTier::Regular;
    case 4:
        return StepperTier::Large;
    case 5:
        return StepperTier::ExtraLarge;
    default:
        return StepperTier::Regular;
    }
}

bool tierFromString(const QString &value, StepperTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = StepperTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = StepperTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = StepperTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = StepperTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = StepperTier::ExtraLarge;
        return true;
    }
    return false;
}

StepperTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return StepperTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return StepperTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return StepperTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return StepperTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return StepperTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            StepperTier tier = StepperTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return StepperTier::Regular;
}

QRect buttonAreaRect(const QStyleOptionSpinBox *spin, const StepperMetrics &m)
{
    const QRect logical(spin->rect.right() - m.buttonWidth + 1,
                        spin->rect.top(),
                        m.buttonWidth,
                        spin->rect.height());
    return QStyle::visualRect(spin->direction, spin->rect, logical);
}

QRect editFieldRect(const QStyleOptionSpinBox *spin, const StepperMetrics &m)
{
    const QRect logical(spin->rect.left(),
                        spin->rect.top(),
                        qMax(0, spin->rect.width() - m.buttonWidth),
                        spin->rect.height());
    return QStyle::visualRect(spin->direction, spin->rect, logical);
}

QRect upButtonRect(const QStyleOptionSpinBox *spin, const StepperMetrics &m)
{
    const QRect area = buttonAreaRect(spin, m);
    return QRect(area.left(), area.top(), area.width(), area.height() / 2);
}

QRect downButtonRect(const QStyleOptionSpinBox *spin, const StepperMetrics &m)
{
    const QRect area = buttonAreaRect(spin, m);
    const int upHeight = area.height() / 2;
    return QRect(area.left(), area.top() + upHeight, area.width(), area.height() - upHeight);
}

QColor glyphInk(const QStyleOption *option)
{
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    if (!enabled) {
        return dark ? withAlpha(QColor(Qt::white), 0.25)
                    : withAlpha(QColor(Qt::black), 0.25);
    }
    return dark ? QColor(Qt::white) : withAlpha(QColor(Qt::black), 0.85);
}

QColor buttonFill(const QStyleOption *option, bool overGlass, bool pressed)
{
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const QColor overlay = dark ? QColor(Qt::white) : QColor(Qt::black);

    if (!enabled) {
        if (overGlass) {
            return dark ? style::compositeOver(withAlpha(overlay, 0.06), withAlpha(overlay, 0.03))
                        : style::compositeOver(withAlpha(overlay, 0.06), withAlpha(overlay, 0.03));
        }
        return withAlpha(overlay, 0.04);
    }
    if (pressed) {
        if (overGlass) {
            return style::compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.13));
        }
        return withAlpha(overlay, 0.16);
    }
    if (overGlass) {
        return dark ? style::compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.05))
                    : style::compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.07));
    }
    return withAlpha(overlay, dark ? 0.07 : 0.08);
}

void drawChevron(QPainter *painter, const QRect &rect, bool up, const QColor &color, qreal stroke)
{
    if (rect.isEmpty()) {
        return;
    }
    const QRectF r(rect);
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = qBound(1.6, qMin(r.width(), r.height()) * 0.20, 4.0);

    QPainterPath path;
    if (up) {
        path.moveTo(cx - s, cy + s * 0.45);
        path.lineTo(cx, cy - s * 0.55);
        path.lineTo(cx + s, cy + s * 0.45);
    } else {
        path.moveTo(cx - s, cy - s * 0.45);
        path.lineTo(cx, cy + s * 0.55);
        path.lineTo(cx + s, cy - s * 0.45);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

void drawPlusMinus(QPainter *painter, const QRect &rect, bool plus, const QColor &color, qreal stroke)
{
    if (rect.isEmpty()) {
        return;
    }
    const QRectF r(rect);
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = qBound(1.6, qMin(r.width(), r.height()) * 0.20, 4.0);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(color, stroke, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(QPointF(cx - s, cy), QPointF(cx + s, cy));
    if (plus) {
        painter->drawLine(QPointF(cx, cy - s), QPointF(cx, cy + s));
    }
    painter->restore();
}

} // namespace

int spinBoxPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled)
{
    const StepperMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_SpinBoxFrameWidth:
        handled = true;
        return 1;
    case QStyle::PM_SpinBoxSliderHeight:
        handled = true;
        return m.height / 2;
    default:
        handled = false;
        return 0;
    }
}

int spinBoxStyleHint(QStyle::StyleHint hint, bool &handled)
{
    switch (hint) {
    case QStyle::SH_SpinBox_ButtonsInsideFrame:
        handled = true;
        return 1;
    default:
        handled = false;
        return 0;
    }
}

QSize spinBoxSizeFromContents(const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled)
{
    const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
    if (spin == nullptr) {
        handled = false;
        return size;
    }

    const StepperMetrics &m = metricsFor(resolveTier(spin, widget));
    handled = true;
    return QSize(size.width() + m.buttonWidth + m.textLeftPad + 4,
                 qMax(m.height, size.height()));
}

QRect spinBoxSubControlRect(const QStyleOptionComplex *option,
                            QStyle::SubControl subControl,
                            const QWidget *widget,
                            bool &handled)
{
    const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
    if (spin == nullptr) {
        handled = false;
        return {};
    }

    const StepperMetrics &m = metricsFor(resolveTier(spin, widget));
    handled = true;

    switch (subControl) {
    case QStyle::SC_SpinBoxFrame:
        return spin->rect;
    case QStyle::SC_SpinBoxEditField:
        return editFieldRect(spin, m);
    case QStyle::SC_SpinBoxUp:
        return upButtonRect(spin, m);
    case QStyle::SC_SpinBoxDown:
        return downButtonRect(spin, m);
    default:
        handled = false;
        return {};
    }
}

void drawSpinBox(const QStyle *style,
                 const QStyleOptionComplex *option,
                 QPainter *painter,
                 const QWidget *widget)
{
    Q_UNUSED(style);
    const auto *spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option);
    if (spin == nullptr || painter == nullptr) {
        return;
    }

    const StepperTier tier = resolveTier(spin, widget);
    const StepperMetrics &m = metricsFor(tier);
    const bool dark = isDarkPalette(spin->palette);
    const bool enabled = (spin->state & QStyle::State_Enabled) != 0;
    const bool overGlass = isOverGlassSurface(widget);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Field.
    const QRectF bounds(spin->rect);
    const QRectF fillRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal innerRadius = qMax<qreal>(0.0, m.radius - 1.0);
    const QColor base = spin->palette.color(QPalette::Active, QPalette::Base);
    const QColor fillColor = enabled ? base : withAlpha(base, base.alphaF() * (dark ? 0.25 : 0.5));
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

    // Button backgrounds are clipped to the field's rounded corners.
    painter->save();
    painter->setClipPath(outerPath);

    const QRect up = upButtonRect(spin, m);
    const QRect down = downButtonRect(spin, m);
    const bool upPressed = enabled && (spin->state & QStyle::State_Sunken)
        && (spin->activeSubControls & QStyle::SC_SpinBoxUp);
    const bool downPressed = enabled && (spin->state & QStyle::State_Sunken)
        && (spin->activeSubControls & QStyle::SC_SpinBoxDown);

    painter->fillRect(up, buttonFill(spin, overGlass, upPressed));
    painter->fillRect(down, buttonFill(spin, overGlass, downPressed));

    // Separator: 1px line centered between the two buttons.
    const QRect area = buttonAreaRect(spin, m);
    const int separatorWidth = qMax(0, area.width() - 2 * m.separatorInset);
    const QRect separator(area.left() + (area.width() - separatorWidth) / 2,
                          area.top() + area.height() / 2,
                          separatorWidth,
                          1);
    painter->fillRect(separator,
                      dark ? QColor(0x26, 0x26, 0x26) : QColor(0xD9, 0xD9, 0xD9));
    painter->restore();

    // Glyphs.
    const QColor ink = glyphInk(spin);
    const qreal stroke = (tier == StepperTier::Mini) ? 1.2 : 1.5;

    if (spin->buttonSymbols == QAbstractSpinBox::PlusMinus) {
        drawPlusMinus(painter, up, true, ink, stroke);
        drawPlusMinus(painter, down, false, ink, stroke);
    } else if (spin->buttonSymbols != QAbstractSpinBox::NoButtons) {
        const bool upValid = (spin->stepEnabled & QAbstractSpinBox::StepUpEnabled) != 0;
        const bool downValid = (spin->stepEnabled & QAbstractSpinBox::StepDownEnabled) != 0;
        drawChevron(painter, up, true,
                    upValid ? ink : withAlpha(ink, 0.25), stroke);
        drawChevron(painter, down, false,
                    downValid ? ink : withAlpha(ink, 0.25), stroke);
    }

    painter->restore();
}

void drawSpinIndicator(QStyle::PrimitiveElement element,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const StepperMetrics &m = metricsFor(resolveTier(option, widget));
    const QRect rect = option->rect;
    const QColor ink = glyphInk(option);
    const qreal stroke = (m.buttonWidth <= 14) ? 1.2 : 1.5;

    switch (element) {
    case QStyle::PE_IndicatorSpinUp:
        drawChevron(painter, rect, true, ink, stroke);
        break;
    case QStyle::PE_IndicatorSpinDown:
        drawChevron(painter, rect, false, ink, stroke);
        break;
    case QStyle::PE_IndicatorSpinPlus:
        drawPlusMinus(painter, rect, true, ink, stroke);
        break;
    case QStyle::PE_IndicatorSpinMinus:
        drawPlusMinus(painter, rect, false, ink, stroke);
        break;
    default:
        break;
    }
}

} // namespace davey::controls
