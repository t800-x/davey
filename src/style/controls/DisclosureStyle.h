#pragma once

#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

bool drawArrowIndicator(QStyle::PrimitiveElement element,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

bool drawBranchIndicator(const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget);

} // namespace davey::controls
