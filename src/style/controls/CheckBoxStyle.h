#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int checkBoxPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled);

QSize checkBoxSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled);

QRect checkBoxSubElementRect(const QStyleOption *option,
                             QStyle::SubElement element,
                             const QWidget *widget,
                             bool &handled);

void drawCheckBoxIndicator(const QStyleOption *option,
                           QPainter *painter,
                           const QWidget *widget);

void drawCheckBox(const QStyle *style,
                  const QStyleOption *option,
                  QPainter *painter,
                  const QWidget *widget);

} // namespace davey::controls
