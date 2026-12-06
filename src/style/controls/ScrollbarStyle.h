#pragma once

#include <QPoint>
#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QScrollBar;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

void polishScrollBar(QScrollBar *scrollBar);
void unpolishScrollBar(QScrollBar *scrollBar);

int scrollBarPixelMetric(QStyle::PixelMetric metric,
                         const QStyleOption *option,
                         const QWidget *widget,
                         bool &handled);

int scrollBarStyleHint(QStyle::StyleHint hint, bool &handled);

QSize scrollBarSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                bool &handled);

QRect scrollBarSubControlRect(const QStyle *style,
                              const QStyleOptionComplex *option,
                              QStyle::SubControl subControl,
                              const QWidget *widget,
                              bool &handled);

QStyle::SubControl scrollBarHitTestComplexControl(const QStyle *style,
                                                  const QStyleOptionComplex *option,
                                                  const QPoint &pos,
                                                  const QWidget *widget,
                                                  bool &handled);

void drawScrollAreaCorner(const QStyleOption *option, QPainter *painter);
void drawScrollBarSlider(const QStyleOption *option, QPainter *painter);
void drawScrollBar(const QStyle *style,
                   const QStyleOptionComplex *option,
                   QPainter *painter,
                   const QWidget *widget);

} // namespace davey::controls
