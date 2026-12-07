#include "style/controls/ToolBarStyle.h"
#include "style/StyleHelpers.h"

#include <QPainter>
#include <QPalette>
#include <QStyleOption>
#include <QtMath>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// titlebars-and-toolbars.md, toolbar containers:
//   Light: fill:rgba(0,0,0,0.02) with a 0.5px #EBEBEB hairline
//   Dark:  fill:#000000, rgba(153,153,153,0.17) with a 0.5px #A6A6A6 hairline
// Both are pill shaped. Buttons inside are 20x20 (Medium) / 28x28 (XL).
QColor panelFill(const QStyleOption *option)
{
    const bool dark = isDarkPalette(option->palette);
    return dark ? withAlpha(QColor(Qt::white), 0.06)
                : withAlpha(QColor(Qt::black), 0.02);
}

QColor panelHairline(const QStyleOption *option)
{
    const bool dark = isDarkPalette(option->palette);
    return dark ? withAlpha(QColor(Qt::white), 0.18) : QColor(0xEB, 0xEB, 0xEB);
}

} // namespace

int toolBarPixelMetric(QStyle::PixelMetric metric, bool &handled)
{
    switch (metric) {
    case QStyle::PM_ToolBarFrameWidth:
        handled = true;
        return 0;
    case QStyle::PM_ToolBarHandleExtent:
        handled = true;
        return 8;
    case QStyle::PM_ToolBarItemSpacing:
        handled = true;
        return 0;
    case QStyle::PM_ToolBarItemMargin:
        handled = true;
        return 2;
    case QStyle::PM_ToolBarSeparatorExtent:
        handled = true;
        return 11;
    case QStyle::PM_ToolBarExtensionExtent:
        handled = true;
        return 16;
    case QStyle::PM_ToolBarIconSize:
        handled = true;
        return 16;
    default:
        handled = false;
        return 0;
    }
}

void drawToolBarPanel(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const QRectF rect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
    if (rect.width() <= 0.0 || rect.height() <= 0.0) {
        return;
    }
    const qreal radius = qMin(rect.width(), rect.height()) / 2.0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QPainterPath path = smoothRoundedRectPath(rect, radius, kSquircleSmoothing);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, panelFill(option));

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(panelHairline(option), 0.5));
    painter->drawPath(path);

    painter->restore();
}

void drawToolBarHandle(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);
    const bool horizontal = option->rect.width() <= option->rect.height();
    const QColor dot = withAlpha(dark ? QColor(Qt::white) : QColor(Qt::black), 0.28);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(dot);

    const QPointF center = QRectF(option->rect).center();
    constexpr qreal spacing = 3.0;
    for (int column = -1; column <= 1; ++column) {
        for (int row = -1; row <= 1; ++row) {
            const QPointF p = horizontal
                ? QPointF(center.x() + column * spacing, center.y() + row * spacing)
                : QPointF(center.x() + row * spacing, center.y() + column * spacing);
            painter->drawEllipse(p, 1.0, 1.0);
        }
    }

    painter->restore();
}

void drawToolBarSeparator(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);
    const QColor line = withAlpha(dark ? QColor(Qt::white) : QColor(Qt::black), 0.10);
    const bool horizontal = option->rect.width() >= option->rect.height();
    const QRectF rect(option->rect);

    painter->save();
    painter->setPen(Qt::NoPen);
    painter->setBrush(line);
    if (horizontal) {
        painter->drawRect(QRectF(rect.center().x(), rect.top() + 2.0, 1.0,
                                qMax(0.0, rect.height() - 4.0)));
    } else {
        painter->drawRect(QRectF(rect.left() + 2.0, rect.center().y(),
                                qMax(0.0, rect.width() - 4.0), 1.0));
    }
    painter->restore();
}

} // namespace davey::controls
