#pragma once

#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

int toolBarPixelMetric(QStyle::PixelMetric metric, bool &handled);

void drawToolBarPanel(const QStyleOption *option, QPainter *painter);
void drawToolBarHandle(const QStyleOption *option, QPainter *painter);
void drawToolBarSeparator(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
