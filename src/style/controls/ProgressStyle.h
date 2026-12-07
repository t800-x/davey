#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QProgressBar;
class QStyleOption;
class QWidget;

namespace davey::controls {

void polishProgressBar(QProgressBar *progressBar);
void unpolishProgressBar(QProgressBar *progressBar);

int progressBarPixelMetric(QStyle::PixelMetric metric,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled);

QSize progressBarSizeFromContents(const QStyleOption *option,
                                  const QSize &size,
                                  const QWidget *widget,
                                  bool &handled);

QRect progressBarSubElementRect(const QStyleOption *option,
                                QStyle::SubElement element,
                                const QWidget *widget,
                                bool &handled);

void drawProgressBar(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget);

void drawProgressBarGroove(const QStyleOption *option, QPainter *painter);
void drawProgressBarContents(const QStyleOption *option,
                             QPainter *painter,
                             const QWidget *widget = nullptr);
void drawProgressBarLabel(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
