#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int radioButtonPixelMetric(QStyle::PixelMetric metric,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled);

QSize radioButtonSizeFromContents(const QStyleOption *option,
                                  const QSize &size,
                                  const QWidget *widget,
                                  bool &handled);

QRect radioButtonSubElementRect(const QStyleOption *option,
                                QStyle::SubElement element,
                                const QWidget *widget,
                                bool &handled);

void drawRadioButtonIndicator(const QStyleOption *option,
                              QPainter *painter,
                              const QWidget *widget);

void drawRadioButton(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget);

} // namespace davey::controls
