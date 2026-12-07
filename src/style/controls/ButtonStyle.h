#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QAbstractButton;
class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

void polishButton(QAbstractButton *button);
void unpolishButton(QAbstractButton *button);

int buttonPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled);

int buttonStyleHint(QStyle::StyleHint hint, bool &handled);

QSize buttonSizeFromContents(QStyle::ContentsType type,
                             const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled);

QRect buttonSubElementRect(const QStyle *style,
                           QStyle::SubElement element,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled);

void drawButtonPanel(const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget = nullptr);

void drawToolButtonPanel(const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget = nullptr);

void drawPushButton(const QStyle *style,
                    const QStyleOption *option,
                    QPainter *painter,
                    const QWidget *widget = nullptr);

void drawPushButtonBevel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget = nullptr);

void drawPushButtonLabel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget = nullptr);

void drawToolButtonLabel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget = nullptr);

void drawToolButton(const QStyle *style,
                    const QStyleOptionComplex *option,
                    QPainter *painter,
                    const QWidget *widget = nullptr);

} // namespace davey::controls
