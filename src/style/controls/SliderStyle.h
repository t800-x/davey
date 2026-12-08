#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QEvent;
class QPainter;
class QSlider;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

bool polishSlider(QSlider *slider, QStyle *style);
bool unpolishSlider(QSlider *slider, QStyle *style);
bool handleSliderEvent(QSlider *slider, QEvent *event);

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
