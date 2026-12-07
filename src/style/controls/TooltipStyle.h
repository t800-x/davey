#pragma once

#include <QStyle>

class QPainter;
class QPalette;
class QStyleOption;
class QWidget;

namespace davey::controls {

bool polishTooltip(QWidget *widget);
bool unpolishTooltip(QWidget *widget);

void tooltipPolishPalette(QPalette &palette);

int tooltipPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled);

int tooltipStyleHint(QStyle::StyleHint hint, bool &handled);

void drawTooltipPanel(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
