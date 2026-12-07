#pragma once

#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int menuBarPixelMetric(QStyle::PixelMetric metric, bool &handled);

QSize menuBarSizeFromContents(QStyle::ContentsType type,
                              const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled);

void drawMenuBarItem(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget);

} // namespace davey::controls
