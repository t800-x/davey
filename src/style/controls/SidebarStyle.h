#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int sidebarPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled);

int sidebarStyleHint(QStyle::StyleHint hint,
                     const QStyleOption *option,
                     const QWidget *widget,
                     bool &handled);

QSize sidebarSizeFromContents(const QStyle *baseStyle,
                              QStyle::ContentsType type,
                              const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled);

QRect sidebarSubElementRect(QStyle::SubElement element,
                            const QStyleOption *option,
                            const QWidget *widget,
                            bool &handled);

bool drawSidebarItemPanel(const QStyleOption *option, QPainter *painter);

bool drawSidebarItem(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget);

} // namespace davey::controls
