#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

int sliderPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled);

QRect sliderSubControlRect(const QStyle *style,
                           const QStyleOptionComplex *option,
                           QStyle::SubControl subControl,
                           const QWidget *widget,
                           bool &handled);

QStyle::SubControl sliderHitTestComplexControl(const QStyleOptionComplex *option,
                                               const QPoint &pos,
                                               bool &handled);

void drawSlider(const QStyle *style,
                const QStyleOptionComplex *option,
                QPainter *painter,
                const QWidget *widget);

} // namespace davey::controls
