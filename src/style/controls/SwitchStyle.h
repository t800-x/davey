#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

// Switches are exposed through widgets that QStyle renders with
// PE_IndicatorCheckBox (QCheckBox and friends) when the widget carries the
// `switch` / `daveySwitch` dynamic property.
bool isSwitchWidget(const QWidget *widget);

int switchPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled);

QSize switchSizeFromContents(const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled);

QRect switchSubElementRect(const QStyleOption *option,
                           QStyle::SubElement element,
                           const QWidget *widget,
                           bool &handled);

bool drawSwitchIndicator(const QStyleOption *option, QPainter *painter, const QWidget *widget);

bool drawSwitchCheckBox(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

} // namespace davey::controls
