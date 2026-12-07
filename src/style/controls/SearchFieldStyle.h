#pragma once

#include <QRect>
#include <QStyle>

class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

// A search field is a QLineEdit tagged with `searchField` / `daveySearchField`
// (or an object name containing "search", or `textFieldStyle="search"`).
bool isSearchField(const QWidget *widget);

int searchFieldPixelMetric(QStyle::PixelMetric metric,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled);

QRect searchFieldSubElementRect(QStyle::SubElement element,
                                const QStyleOption *option,
                                const QWidget *widget,
                                bool &handled);

bool drawSearchFieldPanel(const QStyleOption *option,
                          QPainter *painter,
                          const QWidget *widget);

bool drawSearchFieldFocusFrame(const QStyle *style,
                               const QStyleOption *option,
                               QPainter *painter,
                               const QWidget *widget);

} // namespace davey::controls
