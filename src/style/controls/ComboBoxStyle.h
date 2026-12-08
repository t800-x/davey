#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>

class QComboBox;
class QEvent;
class QPainter;
class QStyleOption;
class QStyleOptionComplex;
class QWidget;

namespace davey::controls {

bool polishComboBox(QComboBox *combo, QStyle *style);
bool unpolishComboBox(QComboBox *combo, QStyle *style);
bool handleComboBoxEvent(QComboBox *combo, QEvent *event);

int comboBoxPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled);

QSize comboBoxSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled);

QRect comboBoxSubControlRect(const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             const QWidget *widget,
                             bool &handled);

QStyle::SubControl comboBoxHitTestComplexControl(const QStyleOptionComplex *option,
                                                 const QPoint &pos,
                                                 bool &handled);

void drawComboBox(const QStyle *style,
                  const QStyleOptionComplex *option,
                  QPainter *painter,
                  const QWidget *widget);

void drawComboBoxLabel(const QStyle *style,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget);

} // namespace davey::controls
