#pragma once

#include <QRect>
#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

int titleBarPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled);

QRect titleBarSubControlRect(const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             bool &handled);

QStyle::SubControl titleBarHitTest(const QStyleOptionComplex *option,
                                   const QPoint &pos,
                                   bool &handled);

void drawTitleBar(const QStyleOptionComplex *option, QPainter *painter);

int dockWidgetPixelMetric(QStyle::PixelMetric metric, bool &handled);

void drawDockWidgetTitle(const QStyleOption *option, QPainter *painter);
void drawDockWidgetFrame(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
