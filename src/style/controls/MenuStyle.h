#pragma once

#include <QSize>
#include <QStyle>

class QEvent;
class QMenu;
class QObject;
class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

void polishMenu(QMenu *menu, QObject *eventFilterTarget);
void unpolishMenu(QMenu *menu, QObject *eventFilterTarget);
void handleMenuEvent(QMenu *menu, QEvent *event);
void destroyAllMenuShadows();

int menuPixelMetric(QStyle::PixelMetric metric,
                    const QStyleOption *option,
                    const QWidget *widget,
                    bool &handled);

int menuStyleHint(QStyle::StyleHint hint, bool &handled);

QSize menuItemSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled);

void drawMenuPanel(const QStyleOption *option, QPainter *painter);
void drawMenuItem(const QStyle *style,
                  const QStyleOption *option,
                  QPainter *painter,
                  const QWidget *widget);
void drawMenuScroller(const QStyleOption *option, QPainter *painter);
void drawMenuTearoff(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
