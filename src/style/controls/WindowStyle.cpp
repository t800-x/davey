#include "style/controls/WindowStyle.h"
#include "style/StyleHelpers.h"

#include <QPainter>
#include <QPalette>
#include <QStyleOption>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::overlayColor;
using style::smoothRoundedRectPath;
using style::withAlpha;

// windows.md: top-level windows are 15-16px squircles with a hairline and a
// large drop shadow. Top-level window frames/shadows are owned by the
// compositor, so the QStyle-expressible part is the QMdiSubWindow frame that
// Qt draws itself (PE_FrameWindow):
//   Dark active:  border:1px rgba(255,255,255,0.2)
//   Dark inactive / Light: no border
constexpr qreal kMdiFrameRadius = 10.0;

} // namespace

int windowPixelMetric(QStyle::PixelMetric metric, bool &handled)
{
    switch (metric) {
    case QStyle::PM_MdiSubWindowFrameWidth:
        handled = true;
        return 1;
    case QStyle::PM_MdiSubWindowMinimizedWidth:
        handled = true;
        return 196;
    default:
        handled = false;
        return 0;
    }
}

void drawWindowFrame(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);
    const bool active = (option->state & QStyle::State_Active) != 0;
    const qreal radius = qMin<qreal>(
        kMdiFrameRadius, qMin(option->rect.width(), option->rect.height()) / 2.0);
    const QRectF rect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (dark && active) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(overlayColor(option->palette), 0.2), 1.0));
        painter->drawPath(smoothRoundedRectPath(rect, radius, kSquircleSmoothing));
    }

    painter->restore();
}

} // namespace davey::controls
