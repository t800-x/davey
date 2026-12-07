#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

int groupBoxStyleHint(QStyle::StyleHint hint,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled);

QSize groupBoxSizeFromContents(const QStyleOption *option, const QSize &size, bool &handled);

QRect groupBoxSubControlRect(const QStyle *style,
                             const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             const QWidget *widget,
                             bool &handled);

void drawGroupBoxPanel(const QStyleOption *option, QPainter *painter);

void drawGroupBox(const QStyle *style,
                  const QStyleOptionComplex *option,
                  QPainter *painter,
                  const QWidget *widget);

} // namespace davey::controls
