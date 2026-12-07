#include "style/controls/PopoverStyle.h"
#include "style/StyleHelpers.h"

#include <QPainter>
#include <QPalette>
#include <QStyleOption>
#include <QWidget>

namespace davey::controls {

namespace {

using style::compositeOver;
using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// popovers.md:
//   body radius 20
//   Light: rgba(255,255,255,0.7) + rgba(191,191,191,0.1)
//          inner rim (0,0) b=0 sp=1 rgba(102,102,102,0.15)
//   Dark:  rgba(26,26,26,0.5) + rgba(26,26,26,0.9)
//          inner rim (0,0) b=0 sp=1 rgba(102,102,102,0.4)
constexpr qreal kPopoverRadius = 20.0;
constexpr int kPopoverMargin = 16;

} // namespace

bool isPopoverWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("popover").toBool() || widget->property("daveyPopover").toBool()) {
        return true;
    }
    return widget->objectName().contains(QLatin1String("popover"), Qt::CaseInsensitive);
}

int popoverPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled)
{
    Q_UNUSED(option);
    if (!isPopoverWidget(widget)) {
        handled = false;
        return 0;
    }

    switch (metric) {
    case QStyle::PM_MenuHMargin:
    case QStyle::PM_MenuVMargin:
        handled = true;
        return kPopoverMargin;
    default:
        handled = false;
        return 0;
    }
}

bool drawPopoverPanel(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isPopoverWidget(widget)
        || option->rect.isEmpty()) {
        return false;
    }

    const bool dark = isDarkPalette(option->palette);
    const QRectF rect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
    if (rect.width() <= 0.0 || rect.height() <= 0.0) {
        return true;
    }

    const QColor fill = dark
        ? compositeOver(QColor(26, 26, 26, qRound(0.5 * 255.0)),
                        QColor(26, 26, 26, qRound(0.9 * 255.0)))
        : compositeOver(QColor(255, 255, 255, qRound(0.7 * 255.0)),
                        QColor(191, 191, 191, qRound(0.1 * 255.0)));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const qreal radius = qMin<qreal>(kPopoverRadius, qMin(rect.width(), rect.height()) / 2.0);
    const QPainterPath path = smoothRoundedRectPath(rect, radius, kSquircleSmoothing);

    painter->setPen(Qt::NoPen);
    painter->fillPath(path, fill);

    // Inner rim: 1px inset stroke.
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(withAlpha(QColor(102, 102, 102), dark ? 0.4 : 0.15), 1.0));
    painter->drawPath(smoothRoundedRectPath(
        rect.adjusted(0.5, 0.5, -0.5, -0.5), radius - 0.5, kSquircleSmoothing));

    painter->restore();
    return true;
}

} // namespace davey::controls
