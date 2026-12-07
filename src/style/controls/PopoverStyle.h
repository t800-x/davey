#pragma once

#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

// Popovers are exposed through QMenu tagged with `popover` / `daveyPopover`
// (or an object name containing "popover"). QtWidgets has no popover widget;
// QMenu is the only standard popup that paints through PE_PanelMenu.
bool isPopoverWidget(const QWidget *widget);

int popoverPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled);

bool drawPopoverPanel(const QStyleOption *option, QPainter *painter, const QWidget *widget);

} // namespace davey::controls
