#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int tabBarPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled);

QSize tabBarSizeFromContents(QStyle::ContentsType type,
                             const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled);

QRect tabBarSubElementRect(QStyle::SubElement element,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled);

void drawTabBarTab(const QStyle *style,
                   const QStyleOption *option,
                   QPainter *painter,
                   const QWidget *widget);

void drawTabBarTabShape(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

void drawTabBarTabLabel(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

void drawTabBarCloseButton(const QStyleOption *option,
                           QPainter *painter,
                           const QWidget *widget);

} // namespace davey::controls
