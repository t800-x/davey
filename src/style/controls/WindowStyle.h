#pragma once

#include <QStyle>

class QPainter;
class QStyleOption;

namespace davey::controls {

int windowPixelMetric(QStyle::PixelMetric metric, bool &handled);

void drawWindowFrame(const QStyleOption *option, QPainter *painter);

} // namespace davey::controls
