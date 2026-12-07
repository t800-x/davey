#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

int spinBoxPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled);

int spinBoxStyleHint(QStyle::StyleHint hint, bool &handled);

QSize spinBoxSizeFromContents(const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled);

QRect spinBoxSubControlRect(const QStyleOptionComplex *option,
                            QStyle::SubControl subControl,
                            const QWidget *widget,
                            bool &handled);

void drawSpinBox(const QStyle *style,
                 const QStyleOptionComplex *option,
                 QPainter *painter,
                 const QWidget *widget);

void drawSpinIndicator(QStyle::PrimitiveElement element,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget);

} // namespace davey::controls
