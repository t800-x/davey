#include "style/controls/ScrollbarStyle.h"
#include "style/StyleHelpers.h"

#include <QPainter>
#include <QScrollBar>
#include <QStyleOptionSlider>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;

struct ScrollBarTierMetrics {
    int extent;
    int endMargin;
    int idleCrossMargin;
    int hoverCrossMargin;
    int sliderMin;
};

// Cocoa NSScroller dimensions:
// Regular: 15pt track (9px idle thumb -> 11px hover/active thumb)
// Small/Mini: 11pt track (7px idle thumb -> 9px hover/active thumb)
constexpr ScrollBarTierMetrics kRegularScrollBar {
    15, // extent
    3,  // endMargin
    3,  // idleCrossMargin  (15 - 6 = 9px thumb)
    2,  // hoverCrossMargin (15 - 4 = 11px thumb)
    28, // sliderMin
};

constexpr ScrollBarTierMetrics kSmallScrollBar {
    11, // extent
    2,  // endMargin
    2,  // idleCrossMargin  (11 - 4 = 7px thumb)
    1,  // hoverCrossMargin (11 - 2 = 9px thumb)
    22, // sliderMin
};

constexpr qreal kDarkIdleOpacity = 0.55;
constexpr qreal kDarkHoverOpacity = 0.72;
constexpr qreal kDarkPressedOpacity = 0.85;

constexpr qreal kLightIdleOpacity = 0.50;
constexpr qreal kLightHoverOpacity = 0.68;
constexpr qreal kLightPressedOpacity = 0.82;

const ScrollBarTierMetrics &metricsForScrollBar(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr && ((option->state & (QStyle::State_Small | QStyle::State_Mini)) != 0)) {
        return kSmallScrollBar;
    }
    if (widget != nullptr
        && (widget->testAttribute(Qt::WA_MacSmallSize) || widget->testAttribute(Qt::WA_MacMiniSize))) {
        return kSmallScrollBar;
    }
    return kRegularScrollBar;
}

int effectiveMargin(int span, int preferredMargin)
{
    if (span > preferredMargin * 2 + 2) {
        return preferredMargin;
    }
    return qMax(0, (span - 2) / 2);
}

QRect computeGrooveRect(const QRect &rect, bool horizontal, const ScrollBarTierMetrics &tier)
{
    const int length = horizontal ? rect.width() : rect.height();
    const int endMargin = effectiveMargin(length, tier.endMargin);
    return horizontal
        ? rect.adjusted(endMargin, 0, -endMargin, 0)
        : rect.adjusted(0, endMargin, 0, -endMargin);
}

void paintScrollBarThumb(const QRect &sliderRect,
                         bool horizontal,
                         const QPalette &palette,
                         const ScrollBarTierMetrics &tier,
                         bool hovered,
                         bool pressed,
                         QPainter *painter)
{
    if (!sliderRect.isValid() || sliderRect.isEmpty() || painter == nullptr) {
        return;
    }

    const int crossSize = horizontal ? sliderRect.height() : sliderRect.width();
    const int preferredMargin = (hovered || pressed) ? tier.hoverCrossMargin : tier.idleCrossMargin;
    const int crossMargin = effectiveMargin(crossSize, preferredMargin);

    const QRectF thumbRect = horizontal
        ? QRectF(sliderRect).adjusted(0.0, crossMargin, 0.0, -crossMargin)
        : QRectF(sliderRect).adjusted(crossMargin, 0.0, -crossMargin, 0.0);
    if (thumbRect.width() <= 0.0 || thumbRect.height() <= 0.0) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool dark = isDarkPalette(palette);
    qreal alpha = dark ? kDarkIdleOpacity : kLightIdleOpacity;
    if (pressed) {
        alpha = dark ? kDarkPressedOpacity : kLightPressedOpacity;
    } else if (hovered) {
        alpha = dark ? kDarkHoverOpacity : kLightHoverOpacity;
    }

    const QColor thumbColor = dark
        ? QColor::fromRgbF(1.0, 1.0, 1.0, alpha)
        : QColor::fromRgbF(0.0, 0.0, 0.0, alpha);
    const qreal radius = qMin(thumbRect.width(), thumbRect.height()) / 2.0;

    painter->setPen(Qt::NoPen);
    painter->setBrush(thumbColor);
    painter->drawPath(smoothRoundedRectPath(thumbRect, radius, kSquircleSmoothing));

    painter->restore();
}

} // namespace

void polishScrollBar(QScrollBar *scrollBar)
{
    if (scrollBar == nullptr) {
        return;
    }

    scrollBar->setAttribute(Qt::WA_OpaquePaintEvent, false);
    scrollBar->setAttribute(Qt::WA_Hover, true);
}

void unpolishScrollBar(QScrollBar *scrollBar)
{
    if (scrollBar == nullptr) {
        return;
    }

    scrollBar->setAttribute(Qt::WA_Hover, false);
}

int scrollBarPixelMetric(QStyle::PixelMetric metric,
                         const QStyleOption *option,
                         const QWidget *widget,
                         bool &handled)
{
    const ScrollBarTierMetrics &tier = metricsForScrollBar(option, widget);

    handled = true;
    switch (metric) {
    case QStyle::PM_ScrollBarExtent:
        return tier.extent;
    case QStyle::PM_ScrollBarSliderMin:
        return tier.sliderMin;
    case QStyle::PM_MaximumDragDistance:
        if (qobject_cast<const QScrollBar *>(widget) != nullptr
            || qstyleoption_cast<const QStyleOptionSlider *>(option) != nullptr) {
            return -1;
        }
        handled = false;
        return 0;
    case QStyle::PM_ScrollView_ScrollBarSpacing:
    case QStyle::PM_ScrollView_ScrollBarOverlap:
        return 0;
    default:
        handled = false;
        return 0;
    }
}

int scrollBarStyleHint(QStyle::StyleHint hint, bool &handled)
{
    handled = true;
    switch (hint) {
    case QStyle::SH_ScrollBar_Transient:
    case QStyle::SH_ScrollBar_LeftClickAbsolutePosition:
        return 0;
    case QStyle::SH_ScrollBar_MiddleClickAbsolutePosition:
    case QStyle::SH_ScrollBar_ContextMenu:
        return 1;
    default:
        handled = false;
        return 0;
    }
}

QSize scrollBarSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                bool &handled)
{
    const auto *sbOpt = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (sbOpt == nullptr) {
        handled = false;
        return size;
    }

    handled = true;
    const ScrollBarTierMetrics &tier = metricsForScrollBar(option, nullptr);
    const int minLength = tier.endMargin * 2 + tier.sliderMin;
    if (sbOpt->orientation == Qt::Horizontal) {
        return QSize(qMax(size.width(), minLength), tier.extent);
    }
    return QSize(tier.extent, qMax(size.height(), minLength));
}

QRect scrollBarSubControlRect(const QStyle *style,
                              const QStyleOptionComplex *option,
                              QStyle::SubControl subControl,
                              const QWidget *widget,
                              bool &handled)
{
    const auto *sbOpt = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (sbOpt == nullptr) {
        handled = false;
        return {};
    }

    const ScrollBarTierMetrics &tier = metricsForScrollBar(option, widget);
    const bool horizontal = (sbOpt->orientation == Qt::Horizontal);
    const QRect grooveRect = computeGrooveRect(sbOpt->rect, horizontal, tier);

    handled = true;
    switch (subControl) {
    case QStyle::SC_ScrollBarAddLine:
    case QStyle::SC_ScrollBarSubLine:
    case QStyle::SC_ScrollBarFirst:
    case QStyle::SC_ScrollBarLast:
        return {};
    case QStyle::SC_ScrollBarGroove:
        return grooveRect;
    case QStyle::SC_ScrollBarSlider:
    case QStyle::SC_ScrollBarAddPage:
    case QStyle::SC_ScrollBarSubPage:
        break;
    default:
        handled = false;
        return {};
    }

    const qint64 range = static_cast<qint64>(sbOpt->maximum) - static_cast<qint64>(sbOpt->minimum);
    if (range <= 0) {
        return {};
    }

    const int grooveLength = horizontal ? grooveRect.width() : grooveRect.height();
    if (grooveLength <= 0) {
        return {};
    }

    const int sliderMin = (style != nullptr)
        ? style->pixelMetric(QStyle::PM_ScrollBarSliderMin, sbOpt, widget)
        : tier.sliderMin;
    const qint64 pageStep = qMax<qint64>(0, sbOpt->pageStep);
    const qint64 total = range + pageStep;

    int sliderLen = (pageStep > 0 && total > 0)
        ? static_cast<int>((pageStep * grooveLength) / total)
        : sliderMin;
    const int maxSliderLen = qMax(1, grooveLength - 1);
    sliderLen = qBound(qMin(sliderMin, maxSliderLen), sliderLen, maxSliderLen);

    const int available = grooveLength - sliderLen;
    const int sliderStart = QStyle::sliderPositionFromValue(
        sbOpt->minimum, sbOpt->maximum, sbOpt->sliderPosition, available, sbOpt->upsideDown);

    if (horizontal) {
        const QRect sliderRect(grooveRect.x() + sliderStart, sbOpt->rect.y(), sliderLen, sbOpt->rect.height());
        if (subControl == QStyle::SC_ScrollBarSlider) {
            return sliderRect;
        }
        const QRect nearRect(sbOpt->rect.x(),
                             sbOpt->rect.y(),
                             qMax(0, sliderRect.x() - sbOpt->rect.x()),
                             sbOpt->rect.height());
        const QRect farRect(sliderRect.right() + 1,
                            sbOpt->rect.y(),
                            qMax(0, sbOpt->rect.right() - sliderRect.right()),
                            sbOpt->rect.height());
        if (subControl == QStyle::SC_ScrollBarSubPage) {
            return sbOpt->upsideDown ? farRect : nearRect;
        }
        return sbOpt->upsideDown ? nearRect : farRect;
    }

    const QRect sliderRect(sbOpt->rect.x(), grooveRect.y() + sliderStart, sbOpt->rect.width(), sliderLen);
    if (subControl == QStyle::SC_ScrollBarSlider) {
        return sliderRect;
    }
    const QRect nearRect(sbOpt->rect.x(),
                         sbOpt->rect.y(),
                         sbOpt->rect.width(),
                         qMax(0, sliderRect.y() - sbOpt->rect.y()));
    const QRect farRect(sbOpt->rect.x(),
                        sliderRect.bottom() + 1,
                        sbOpt->rect.width(),
                        qMax(0, sbOpt->rect.bottom() - sliderRect.bottom()));
    if (subControl == QStyle::SC_ScrollBarSubPage) {
        return sbOpt->upsideDown ? farRect : nearRect;
    }
    return sbOpt->upsideDown ? nearRect : farRect;
}

QStyle::SubControl scrollBarHitTestComplexControl(const QStyle *style,
                                                  const QStyleOptionComplex *option,
                                                  const QPoint &pos,
                                                  const QWidget *widget,
                                                  bool &handled)
{
    const auto *sbOpt = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (sbOpt == nullptr) {
        handled = false;
        return QStyle::SC_None;
    }

    handled = true;

    // QScrollBar::mousePressEvent() and hover tracking pass subControls == SC_None.
    const QStyle::SubControls activeMask =
        (sbOpt->subControls == QStyle::SC_None) ? QStyle::SC_All : sbOpt->subControls;

    constexpr QStyle::SubControl order[] = {
        QStyle::SC_ScrollBarSlider,
        QStyle::SC_ScrollBarSubPage,
        QStyle::SC_ScrollBarAddPage,
        QStyle::SC_ScrollBarGroove,
    };

    for (const QStyle::SubControl sc : order) {
        if ((activeMask & sc) == 0) {
            continue;
        }
        bool subHandled = false;
        const QRect r = scrollBarSubControlRect(style, sbOpt, sc, widget, subHandled);
        if (subHandled && r.isValid() && r.contains(pos)) {
            return sc;
        }
    }

    return QStyle::SC_None;
}

void drawScrollAreaCorner(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    painter->fillRect(option->rect, option->palette.brush(QPalette::Window));
}

void drawScrollBarSlider(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const auto *sbOpt = qstyleoption_cast<const QStyleOptionSlider *>(option);
    const ScrollBarTierMetrics &tier = metricsForScrollBar(option, nullptr);
    const bool horizontal = (sbOpt != nullptr)
        ? (sbOpt->orientation == Qt::Horizontal)
        : ((option->state & QStyle::State_Horizontal) != 0);
    const bool hovered = (option->state & QStyle::State_MouseOver) != 0;
    const bool pressed = (option->state & QStyle::State_Sunken) != 0;

    paintScrollBarThumb(option->rect, horizontal, option->palette, tier, hovered, pressed, painter);
}

void drawScrollBar(const QStyle *style,
                   const QStyleOptionComplex *option,
                   QPainter *painter,
                   const QWidget *widget)
{
    const auto *sbOpt = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (sbOpt == nullptr || painter == nullptr) {
        return;
    }

    if ((sbOpt->subControls & QStyle::SC_ScrollBarSlider) == 0 || sbOpt->maximum <= sbOpt->minimum) {
        return;
    }

    bool handled = false;
    const QRect sliderRect = scrollBarSubControlRect(
        style, sbOpt, QStyle::SC_ScrollBarSlider, widget, handled);
    if (!handled || !sliderRect.isValid() || sliderRect.isEmpty()) {
        return;
    }

    const ScrollBarTierMetrics &tier = metricsForScrollBar(sbOpt, widget);
    const bool horizontal = (sbOpt->orientation == Qt::Horizontal);
    const bool trackHovered = (sbOpt->state & QStyle::State_MouseOver) != 0;
    const bool sliderActive = (sbOpt->activeSubControls & QStyle::SC_ScrollBarSlider) != 0;
    const bool pressed = sliderActive && ((sbOpt->state & QStyle::State_Sunken) != 0);
    const bool hovered = (sliderActive && trackHovered) || pressed;

    // Subtle track capsule on hover/drag (transparent at rest)
    if (trackHovered || pressed) {
        const QRectF trackRect = horizontal
            ? QRectF(sbOpt->rect).adjusted(tier.endMargin, tier.hoverCrossMargin, -tier.endMargin, -tier.hoverCrossMargin)
            : QRectF(sbOpt->rect).adjusted(tier.hoverCrossMargin, tier.endMargin, -tier.hoverCrossMargin, -tier.endMargin);
        if (trackRect.width() > 0.0 && trackRect.height() > 0.0) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const bool dark = isDarkPalette(sbOpt->palette);
            const QColor trackFill = dark
                ? QColor::fromRgbF(1.0, 1.0, 1.0, 0.07)
                : QColor::fromRgbF(0.0, 0.0, 0.0, 0.06);
            const qreal trackRadius = qMin(trackRect.width(), trackRect.height()) / 2.0;
            painter->setPen(Qt::NoPen);
            painter->setBrush(trackFill);
            painter->drawPath(smoothRoundedRectPath(trackRect, trackRadius, kSquircleSmoothing));
            painter->restore();
        }
    }

    paintScrollBarThumb(
        sliderRect,
        horizontal,
        sbOpt->palette,
        tier,
        hovered,
        pressed,
        painter);
}

} // namespace davey::controls
