#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

// A color well is a QPushButton/QToolButton tagged with `colorWell` and a
// `color` (or `swatchColor`) property holding the QColor to display.
bool isColorWellWidget(const QWidget *widget);

QSize colorWellSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                const QWidget *widget,
                                bool &handled);

bool drawColorWell(const QStyleOption *option, QPainter *painter, const QWidget *widget);
bool drawColorWellLabel(const QStyleOption *option, QPainter *painter, const QWidget *widget);

} // namespace davey::controls
