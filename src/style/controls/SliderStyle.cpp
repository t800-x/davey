#include "style/controls/SliderStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QSlider>
#include <QStyleOptionSlider>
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

enum class SliderTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// sliders.md, per size tier:
//   widget height / track thickness / idle knob / pressed knob
//   1 Mn: 16 / 4 / 16x12 / 20x15
//   2 Sm: 20 / 4 / 18x14 / 23x18
//   3 Rg: 24 / 6 / 20x16 / 25x20
//   4 Lg: 28 / 6 / 24x20 / 30x25
//   5 XL: 36 / 6 / 24x20 / 30x25
// Ticked sliders use a narrower/taller knob for the two smallest tiers:
//   1 Mn ticked: 8x16 idle / 10x20 pressed
//   2 Sm ticked: 10x18 idle / 13x23 pressed
struct SliderMetrics {
    int thickness;
    int trackThickness;
    qreal knobWidth;
    qreal knobHeight;
    qreal pressedKnobWidth;
    qreal pressedKnobHeight;
    qreal tickedKnobWidth;
    qreal tickedKnobHeight;
    qreal tickedPressedKnobWidth;
    qreal tickedPressedKnobHeight;
};

constexpr SliderMetrics kMiniSlider {16, 4, 16, 12, 20, 15, 8, 16, 10, 20};
constexpr SliderMetrics kSmallSlider {20, 4, 18, 14, 23, 18, 10, 18, 13, 23};
constexpr SliderMetrics kRegularSlider {24, 6, 20, 16, 25, 20, 20, 16, 25, 20};
constexpr SliderMetrics kLargeSlider {28, 6, 24, 20, 30, 25, 24, 20, 30, 25};
constexpr SliderMetrics kExtraLargeSlider {36, 6, 24, 20, 30, 25, 24, 20, 30, 25};

const SliderMetrics &metricsFor(SliderTier tier)
{
    switch (tier) {
    case SliderTier::Mini:
        return kMiniSlider;
    case SliderTier::Small:
        return kSmallSlider;
    case SliderTier::Large:
        return kLargeSlider;
    case SliderTier::ExtraLarge:
        return kExtraLargeSlider;
    case SliderTier::Regular:
    default:
        return kRegularSlider;
    }
}

SliderTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return SliderTier::Mini;
    case 2:
        return SliderTier::Small;
    case 3:
        return SliderTier::Regular;
    case 4:
        return SliderTier::Large;
    case 5:
        return SliderTier::ExtraLarge;
    default:
        return SliderTier::Regular;
    }
}

bool tierFromString(const QString &value, SliderTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = SliderTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = SliderTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = SliderTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = SliderTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = SliderTier::ExtraLarge;
        return true;
    }
    return false;
}

SliderTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return SliderTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return SliderTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return SliderTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return SliderTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return SliderTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            SliderTier tier = SliderTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return SliderTier::Regular;
}

bool isTicked(const QStyleOptionSlider *slider)
{
    return (slider->tickPosition & (QSlider::TicksAbove | QSlider::TicksBelow
                                    | QSlider::TicksLeft | QSlider::TicksRight)) != 0;
}

bool isCenterBiased(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("centerBiased").toBool()
        || widget->property("daveyCenterBiased").toBool()) {
        return true;
    }
    const QString sliderStyle = widget->property("sliderStyle").toString().trimmed().toLower();
    return sliderStyle == QLatin1String("center") || sliderStyle == QLatin1String("center-biased");
}

bool isCircularSlider(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("circular").toBool() || widget->property("daveyCircular").toBool()) {
        return true;
    }
    const QString sliderStyle = widget->property("sliderStyle").toString().trimmed().toLower();
    return sliderStyle == QLatin1String("circular") || sliderStyle == QLatin1String("dial");
}

// The dial sweeps 270 degrees clockwise, starting at the lower left and
// ending at the lower right, like a volume knob.
constexpr qreal kDialStartDegrees = 135.0;
constexpr qreal kDialSweepDegrees = 270.0;

qreal dialFraction(const QStyleOptionSlider *slider)
{
    const int span = slider->maximum - slider->minimum;
    if (span <= 0) {
        return 0.0;
    }
    return qBound(0.0, (slider->sliderPosition - slider->minimum) / static_cast<qreal>(span), 1.0);
}

int dialValueFromPosition(const QSlider *slider, const QPoint &pos, const QRect &rect)
{
    const QPointF center = QRectF(rect).center();
    const QPointF delta = QPointF(pos) - center;
    qreal angle = qRadiansToDegrees(qAtan2(delta.y(), delta.x()));
    if (angle < 0.0) {
        angle += 360.0;
    }

    const qreal deadZoneEnd = kDialStartDegrees + kDialSweepDegrees - 360.0;
    qreal fraction = 0.0;
    if (angle >= kDialStartDegrees || angle <= deadZoneEnd) {
        const qreal swept = angle >= kDialStartDegrees
            ? angle - kDialStartDegrees
            : angle + 360.0 - kDialStartDegrees;
        fraction = swept / kDialSweepDegrees;
    } else {
        // In the gap at the bottom, snap to the nearest end.
        fraction = angle < (kDialStartDegrees + deadZoneEnd) / 2.0 ? 1.0 : 0.0;
    }
    fraction = qBound(0.0, fraction, 1.0);
    return slider->minimum()
        + qRound(fraction * (slider->maximum() - slider->minimum()));
}

QColor dialFill(const QStyleOptionSlider *slider, bool overGlass, bool pressed)
{
    const bool dark = isDarkPalette(slider->palette);
    const bool enabled = (slider->state & QStyle::State_Enabled) != 0;
    const QColor overlay = overlayColor(slider->palette);

    if (!enabled) {
        if (overGlass) {
            return compositeOver(withAlpha(overlay, 0.06), withAlpha(overlay, 0.03));
        }
        return withAlpha(overlay, 0.04);
    }
    if (pressed) {
        if (overGlass) {
            return compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.13));
        }
        return withAlpha(overlay, 0.16);
    }
    if (overGlass) {
        return dark ? compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.05))
                    : compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.07));
    }
    return withAlpha(overlay, dark ? 0.07 : 0.08);
}

void drawCircularSlider(const QStyleOptionSlider *slider, QPainter *painter, const QWidget *widget)
{
    const QRectF bounds(slider->rect);
    const qreal side = qMin(bounds.width(), bounds.height());
    if (side <= 2.0) {
        return;
    }

    const QRectF dial(bounds.center().x() - side / 2.0,
                      bounds.center().y() - side / 2.0,
                      side,
                      side);
    const qreal radius = side / 2.0;
    const bool enabled = (slider->state & QStyle::State_Enabled) != 0;
    const auto *qslider = qobject_cast<const QSlider *>(widget);
    const bool pressed = enabled
        && ((slider->state & QStyle::State_Sunken) != 0
            || (qslider != nullptr && qslider->isSliderDown()));
    const bool overGlass = isOverGlassSurface(widget);
    const QColor overlay = overlayColor(slider->palette);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(dialFill(slider, overGlass, pressed));
    painter->drawEllipse(dial);

    if ((slider->state & QStyle::State_HasFocus)
        && (slider->state & QStyle::State_KeyboardFocusChange)) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(slider->palette), 0.75), 1.5));
        painter->drawEllipse(dial.adjusted(-1.5, -1.5, 1.5, 1.5));
        painter->setPen(Qt::NoPen);
    }

    const qreal grabberLength = qBound<qreal>(4.0, side * 0.20, 7.0);
    const qreal grabberWidth = qMin<qreal>(2.0, qMax<qreal>(1.0, side * 0.08));
    const qreal angle = kDialStartDegrees + kDialSweepDegrees * dialFraction(slider);
    const qreal radians = qDegreesToRadians(angle);
    const QPointF direction(qCos(radians), qSin(radians));
    const QPointF grabberCenter = dial.center() + direction * (radius - grabberLength / 2.0 - 1.0);

    painter->translate(grabberCenter);
    painter->rotate(angle);
    painter->setBrush(withAlpha(overlay, enabled ? 0.7 : 0.22));
    painter->drawPath(smoothRoundedRectPath(
        QRectF(-grabberLength / 2.0, -grabberWidth / 2.0, grabberLength, grabberWidth),
        grabberWidth / 2.0,
        kSquircleSmoothing));

    painter->restore();
}

qreal knobWidthFor(const QStyleOptionSlider *slider, const SliderMetrics &m)
{
    return isTicked(slider) ? m.tickedKnobWidth : m.knobWidth;
}

qreal knobHeightFor(const QStyleOptionSlider *slider, const SliderMetrics &m)
{
    return isTicked(slider) ? m.tickedKnobHeight : m.knobHeight;
}

QRect logicalGrooveRect(const QStyleOptionSlider *slider, const SliderMetrics &m)
{
    const QRect &r = slider->rect;
    const int knobW = qRound(knobWidthFor(slider, m));
    if (slider->orientation == Qt::Horizontal) {
        return QRect(r.x() + knobW / 2,
                     r.y() + (r.height() - m.trackThickness) / 2,
                     qMax(0, r.width() - knobW),
                     m.trackThickness);
    }
    return QRect(r.x() + (r.width() - m.trackThickness) / 2,
                 r.y() + knobW / 2,
                 m.trackThickness,
                 qMax(0, r.height() - knobW));
}

QRect logicalHandleRect(const QStyleOptionSlider *slider, const SliderMetrics &m)
{
    const QRect &r = slider->rect;
    const int knobW = qRound(knobWidthFor(slider, m));
    const int knobH = qRound(knobHeightFor(slider, m));

    if (slider->orientation == Qt::Horizontal) {
        const int available = qMax(0, r.width() - knobW);
        const int pos = QStyle::sliderPositionFromValue(
            slider->minimum, slider->maximum, slider->sliderPosition, available, slider->upsideDown);
        return QRect(r.x() + pos, r.y() + (r.height() - knobH) / 2, knobW, knobH);
    }

    const int available = qMax(0, r.height() - knobW);
    const int pos = QStyle::sliderPositionFromValue(
        slider->minimum, slider->maximum, slider->sliderPosition, available, slider->upsideDown);
    return QRect(r.x() + (r.width() - knobH) / 2, r.y() + pos, knobH, knobW);
}

struct SliderInk {
    QColor unfilled;
    QColor filled;
    QColor knob;
    QColor midpoint;
    QColor tick;
    QColor tickCenter;
};

SliderInk resolveInk(const QStyleOption *option, bool overGlass)
{
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const QColor overlay = overlayColor(option->palette);

    QColor accent = accentColor(option->palette);
    if (!dark && overGlass) {
        accent = compositeOver(accent, withAlpha(overlay, 0.08));
    }

    SliderInk ink;
    if (overGlass) {
        ink.unfilled = dark ? withAlpha(overlay, 0.14) : withAlpha(overlay, 0.15);
    } else {
        ink.unfilled = withAlpha(overlay, 0.10);
    }
    ink.filled = accent;
    ink.knob = systemColor(option->palette, QPalette::BrightText);
    ink.midpoint = withAlpha(overlay, 0.35);
    ink.tick = withAlpha(overlay, enabled ? 0.25 : 0.10);
    ink.tickCenter = withAlpha(overlay, enabled ? 0.85 : 0.10);
    return ink;
}

void drawSoftKnobShadow(QPainter *painter, const QRectF &knob, qreal radius,
                        const QColor &shadowColor)
{
    painter->save();
    painter->setPen(Qt::NoPen);
    for (int i = 2; i >= 0; --i) {
        painter->setBrush(withAlpha(shadowColor, (10 - i * 3) / 255.0));
        painter->drawPath(smoothRoundedRectPath(
            knob.translated(0.0, 0.5 + i), radius, kSquircleSmoothing));
    }
    painter->restore();
}

} // namespace

int sliderPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled)
{
    const SliderMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_SliderThickness:
        handled = true;
        return m.thickness;
    case QStyle::PM_SliderControlThickness:
        handled = true;
        return qRound(m.knobHeight);
    case QStyle::PM_SliderLength:
        handled = true;
        return qRound(m.knobWidth);
    case QStyle::PM_SliderTickmarkOffset:
        handled = true;
        return 0;
    case QStyle::PM_SliderSpaceAvailable: {
        handled = true;
        if (option != nullptr) {
            const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
            if (slider != nullptr && slider->orientation == Qt::Vertical) {
                return qMax(0, option->rect.height() - qRound(m.knobWidth));
            }
            return qMax(0, option->rect.width() - qRound(m.knobWidth));
        }
        return 84;
    }
    default:
        handled = false;
        return 0;
    }
}

QRect sliderSubControlRect(const QStyle *style,
                           const QStyleOptionComplex *option,
                           QStyle::SubControl subControl,
                           const QWidget *widget,
                           bool &handled)
{
    Q_UNUSED(style);
    const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (slider == nullptr) {
        handled = false;
        return {};
    }

    const SliderMetrics &m = metricsFor(resolveTier(slider, widget));

    switch (subControl) {
    case QStyle::SC_SliderGroove:
        handled = true;
        return QStyle::visualRect(slider->direction, slider->rect, logicalGrooveRect(slider, m));
    case QStyle::SC_SliderHandle:
        handled = true;
        return QStyle::visualRect(slider->direction, slider->rect, logicalHandleRect(slider, m));
    case QStyle::SC_SliderTickmarks:
        handled = true;
        return slider->rect;
    default:
        handled = false;
        return {};
    }
}

QStyle::SubControl sliderHitTestComplexControl(const QStyleOptionComplex *option,
                                               const QPoint &pos,
                                               bool &handled)
{
    const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (slider == nullptr) {
        handled = false;
        return QStyle::SC_None;
    }

    handled = true;
    const SliderMetrics &m = metricsFor(resolveTier(slider, nullptr));
    const QRect handle = QStyle::visualRect(
        slider->direction, slider->rect, logicalHandleRect(slider, m));
    if (handle.isValid() && handle.contains(pos)) {
        return QStyle::SC_SliderHandle;
    }
    const QRect groove = QStyle::visualRect(
        slider->direction, slider->rect, logicalGrooveRect(slider, m));
    if (groove.isValid() && groove.contains(pos)) {
        return QStyle::SC_SliderGroove;
    }
    return QStyle::SC_None;
}

void drawSlider(const QStyle *style,
                const QStyleOptionComplex *option,
                QPainter *painter,
                const QWidget *widget)
{
    Q_UNUSED(style);
    const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (slider == nullptr || painter == nullptr) {
        return;
    }

    const SliderTier tier = resolveTier(slider, widget);
    const SliderMetrics &m = metricsFor(tier);

    if (isCircularSlider(widget)) {
        drawCircularSlider(slider, painter, widget);
        return;
    }

    const bool overGlass = isOverGlassSurface(widget);
    const bool centerBiased = isCenterBiased(widget);
    const bool horizontal = slider->orientation == Qt::Horizontal;
    const bool enabled = (slider->state & QStyle::State_Enabled) != 0;
    const bool handlePressed = enabled
        && (slider->state & QStyle::State_Sunken)
        && (slider->activeSubControls & QStyle::SC_SliderHandle);
    const SliderInk ink = resolveInk(slider, overGlass);

    const QRect groove =
        QStyle::visualRect(slider->direction, slider->rect, logicalGrooveRect(slider, m));
    const QRect handle =
        QStyle::visualRect(slider->direction, slider->rect, logicalHandleRect(slider, m));
    if (groove.isEmpty() || handle.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Tick marks.
    if ((slider->subControls & QStyle::SC_SliderTickmarks) && isTicked(slider)) {
        const int interval = slider->tickInterval > 0
            ? slider->tickInterval
            : qMax(1, slider->singleStep);
        const bool above = (slider->tickPosition & QSlider::TicksAbove) != 0
            || (slider->tickPosition & QSlider::TicksLeft) != 0;
        const bool below = (slider->tickPosition & QSlider::TicksBelow) != 0
            || (slider->tickPosition & QSlider::TicksRight) != 0;
        const int midValue = slider->minimum + (slider->maximum - slider->minimum) / 2;

        painter->setPen(Qt::NoPen);
        for (int value = slider->minimum; value <= slider->maximum; value += interval) {
            const bool isCenterTick = centerBiased && qAbs(value - midValue) < interval
                && value >= midValue;
            const qreal markLength = isCenterTick ? 4.0 : 2.0;
            const QColor markColor = isCenterTick ? ink.tickCenter : ink.tick;

            const int pos = QStyle::sliderPositionFromValue(
                slider->minimum,
                slider->maximum,
                value,
                horizontal ? groove.width() : groove.height(),
                slider->upsideDown);

            auto paintMark = [&](const QPointF &center) {
                const QRectF markRect(horizontal
                                          ? QRectF(center.x() - 1.0, center.y() - markLength / 2.0, 2.0, markLength)
                                          : QRectF(center.x() - markLength / 2.0, center.y() - 1.0, markLength, 2.0));
                painter->setBrush(markColor);
                painter->drawPath(smoothRoundedRectPath(markRect, 1.0, kSquircleSmoothing));
            };

            if (horizontal) {
                const qreal x = groove.left() + pos;
                if (above) {
                    paintMark(QPointF(x, groove.top() - 2.0));
                }
                if (below) {
                    paintMark(QPointF(x, groove.bottom() + 2.0));
                }
                if (!above && !below) {
                    paintMark(QPointF(x, groove.center().y()));
                }
            } else {
                const qreal y = groove.top() + pos;
                if (above) {
                    paintMark(QPointF(groove.left() - 2.0, y));
                }
                if (below) {
                    paintMark(QPointF(groove.right() + 2.0, y));
                }
                if (!above && !below) {
                    paintMark(QPointF(groove.center().x(), y));
                }
            }
        }
    }

    // Unfilled track.
    const qreal trackRadius = groove.height() / 2.0;
    painter->setPen(Qt::NoPen);
    painter->setBrush(ink.unfilled);
    painter->drawPath(smoothRoundedRectPath(
        horizontal ? QRectF(groove) : QRectF(groove),
        horizontal ? trackRadius : groove.width() / 2.0,
        kSquircleSmoothing));

    // Filled portion.
    const QPointF handleCenter = QRectF(handle).center();
    const QPointF anchor = centerBiased
        ? QPointF(QRectF(groove).center())
        : (slider->upsideDown && horizontal ? QPointF(groove.right(), groove.center().y())
                                           : (slider->upsideDown && !horizontal
                                                  ? QPointF(groove.center().x(), groove.bottom())
                                                  : QPointF(groove.left(), groove.center().y())));
    QRectF fillRect;
    if (horizontal) {
        const qreal left = qMin(anchor.x(), handleCenter.x());
        const qreal right = qMax(anchor.x(), handleCenter.x());
        fillRect = QRectF(left, groove.top(), qMax<qreal>(1.0, right - left), groove.height());
    } else {
        const qreal top = qMin(anchor.y(), handleCenter.y());
        const qreal bottom = qMax(anchor.y(), handleCenter.y());
        fillRect = QRectF(groove.left(), top, groove.width(), qMax<qreal>(1.0, bottom - top));
    }
    painter->setBrush(ink.filled);
    painter->drawPath(smoothRoundedRectPath(fillRect,
                                            qMin(fillRect.width(), fillRect.height()) / 2.0,
                                            kSquircleSmoothing));

    // Center marker for center-biased sliders.
    if (centerBiased) {
        const QRectF midRect = horizontal
            ? QRectF(QRectF(groove).center().x() - 1.0, groove.top(), 2.0, groove.height())
            : QRectF(groove.left(), QRectF(groove).center().y() - 1.0, groove.width(), 2.0);
        painter->setBrush(ink.midpoint);
        painter->drawPath(smoothRoundedRectPath(midRect, 1.0, kSquircleSmoothing));
    }

    // Knob. It never exceeds the widget rect, so a slider squeezed into a
    // short toolbar row still renders a pill instead of a clipped square.
    const QRectF widgetBounds(slider->rect);
    qreal knobW = handle.width();
    qreal knobH = handle.height();
    if (handlePressed) {
        const qreal pressedW = isTicked(slider) ? m.tickedPressedKnobWidth : m.pressedKnobWidth;
        const qreal pressedH = isTicked(slider) ? m.tickedPressedKnobHeight : m.pressedKnobHeight;
        knobW = horizontal ? pressedW : pressedH;
        knobH = horizontal ? pressedH : pressedW;
    }
    knobW = qMin(knobW, widgetBounds.width());
    knobH = qMin(knobH, widgetBounds.height());

    QRectF knobRect(0.0, 0.0, knobW, knobH);
    knobRect.moveCenter(handle.center());
    if (knobRect.left() < widgetBounds.left()) {
        knobRect.moveLeft(widgetBounds.left());
    }
    if (knobRect.top() < widgetBounds.top()) {
        knobRect.moveTop(widgetBounds.top());
    }
    if (knobRect.right() > widgetBounds.right()) {
        knobRect.moveRight(widgetBounds.right());
    }
    if (knobRect.bottom() > widgetBounds.bottom()) {
        knobRect.moveBottom(widgetBounds.bottom());
    }
    const qreal knobRadius = qMin(knobRect.width(), knobRect.height()) / 2.0;

    const QColor overlay = overlayColor(slider->palette);
    drawSoftKnobShadow(painter, knobRect, knobRadius,
                       systemColor(slider->palette, QPalette::Shadow));
    painter->setBrush(ink.knob);
    painter->setPen(Qt::NoPen);
    painter->drawPath(smoothRoundedRectPath(knobRect, knobRadius, kSquircleSmoothing));

    // Knob rim: the reference uses a 2px rim on the pressed knob.
    if (handlePressed) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(overlay, 0.2), 2.0));
        painter->drawPath(smoothRoundedRectPath(knobRect, knobRadius, kSquircleSmoothing));
    }

    if ((slider->state & QStyle::State_HasFocus)
        && (slider->state & QStyle::State_KeyboardFocusChange)) {
        const QRectF ringRect = knobRect.adjusted(-2.5, -2.5, 2.5, 2.5);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(slider->palette), 0.75), 1.5));
        painter->drawPath(smoothRoundedRectPath(
            ringRect, qMin(ringRect.width(), ringRect.height()) / 2.0, kSquircleSmoothing));
    }

    painter->restore();
}

bool polishSlider(QSlider *slider, QStyle *style)
{
    if (slider == nullptr || style == nullptr) {
        return false;
    }
    slider->removeEventFilter(style);
    slider->installEventFilter(style);

    // The knob, its shadow and the pressed state can extend past the handle
    // rect that Qt invalidates, which left stale pixels behind while
    // dragging/releasing. Repaint the whole slider whenever its state moves.
    if (!slider->property("daveySliderRepaintHooked").toBool()) {
        slider->setProperty("daveySliderRepaintHooked", true);
        const auto repaint = [slider]() { slider->update(); };
        QObject::connect(slider, &QSlider::valueChanged, slider, repaint);
        QObject::connect(slider, &QSlider::sliderPressed, slider, repaint);
        QObject::connect(slider, &QSlider::sliderReleased, slider, repaint);
    }
    return true;
}

bool unpolishSlider(QSlider *slider, QStyle *style)
{
    if (slider == nullptr) {
        return false;
    }
    if (style != nullptr) {
        slider->removeEventFilter(style);
    }
    return true;
}

bool handleSliderEvent(QSlider *slider, QEvent *event)
{
    if (slider == nullptr || event == nullptr) {
        return false;
    }

    if (!isCircularSlider(slider)) {
        switch (event->type()) {
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::Enter:
        case QEvent::Leave:
            slider->update();
            break;
        default:
            break;
        }
        return false;
    }

    if (!slider->isEnabled()) {
        return false;
    }

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        if (slider->focusPolicy() != Qt::NoFocus) {
            slider->setFocus(Qt::MouseFocusReason);
        }
        slider->setSliderDown(true);
        slider->setValue(dialValueFromPosition(slider, mouse->position().toPoint(), slider->rect()));
        return true;
    }

    case QEvent::MouseMove: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (!(mouse->buttons() & Qt::LeftButton) || !slider->isSliderDown()) {
            return false;
        }
        slider->setValue(dialValueFromPosition(slider, mouse->position().toPoint(), slider->rect()));
        return true;
    }

    case QEvent::MouseButtonRelease: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        slider->setSliderDown(false);
        return true;
    }

    default:
        break;
    }

    return false;
}

} // namespace davey::controls
