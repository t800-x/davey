#include "style/controls/DisclosureStyle.h"
#include "style/StyleHelpers.h"

#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOption>
#include <QtMath>

namespace davey::controls {

namespace {

using style::systemColor;
using style::withAlpha;

// disclosure-controls.md
//   button sizes: 16 / 20 / 24 / 28 / 36
//   radius:       4 / 5 / 6 / pill / pill
//   idle fill:    0.07 white dark, 0.08 black light
//   pressed:      0.16
//   disabled:     0.04
//   over-glass:   0.12 + 0.05 dark / 0.12 + 0.07 light idle,
//                 0.12 + 0.13 pressed, 0.06 + 0.03 / 0.03 disabled
//   glyph:        13px Semibold (10px Bold at Sm/Mn, 8.5px for Down at Mn)
// The glyph is a chevron; the ink follows the label colors.
QColor disclosureInk(const QStyleOption *option)
{
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const QColor ink = systemColor(option->palette, QPalette::WindowText);
    return enabled ? ink : withAlpha(ink, 0.25);
}

void drawChevron(QPainter *painter,
                 const QRectF &rect,
                 Qt::ArrowType arrow,
                 const QColor &color,
                 qreal stroke)
{
    const qreal cx = rect.center().x();
    const qreal cy = rect.center().y();
    const qreal s = qBound<qreal>(1.6, qMin(rect.width(), rect.height()) * 0.24, 5.0);

    QPainterPath path;
    switch (arrow) {
    case Qt::UpArrow:
        path.moveTo(cx - s, cy + s * 0.45);
        path.lineTo(cx, cy - s * 0.55);
        path.lineTo(cx + s, cy + s * 0.45);
        break;
    case Qt::DownArrow:
        path.moveTo(cx - s, cy - s * 0.45);
        path.lineTo(cx, cy + s * 0.55);
        path.lineTo(cx + s, cy - s * 0.45);
        break;
    case Qt::LeftArrow:
        path.moveTo(cx + s * 0.45, cy - s);
        path.lineTo(cx - s * 0.55, cy);
        path.lineTo(cx + s * 0.45, cy + s);
        break;
    case Qt::RightArrow:
        path.moveTo(cx - s * 0.45, cy - s);
        path.lineTo(cx + s * 0.55, cy);
        path.lineTo(cx - s * 0.45, cy + s);
        break;
    case Qt::NoArrow:
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

} // namespace

bool drawArrowIndicator(QStyle::PrimitiveElement element,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    Q_UNUSED(widget);
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return false;
    }

    Qt::ArrowType arrow = Qt::NoArrow;
    switch (element) {
    case QStyle::PE_IndicatorArrowUp:
        arrow = Qt::UpArrow;
        break;
    case QStyle::PE_IndicatorArrowDown:
        arrow = Qt::DownArrow;
        break;
    case QStyle::PE_IndicatorArrowLeft:
        arrow = Qt::LeftArrow;
        break;
    case QStyle::PE_IndicatorArrowRight:
        arrow = Qt::RightArrow;
        break;
    default:
        return false;
    }

    drawChevron(painter, QRectF(option->rect), arrow, disclosureInk(option), 1.6);
    return true;
}

bool drawBranchIndicator(const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget)
{
    Q_UNUSED(widget);
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return false;
    }
    if ((option->state & QStyle::State_Children) == 0) {
        return false;
    }

    const bool open = (option->state & QStyle::State_Open) != 0;
    const bool ltr = option->direction == Qt::LeftToRight;
    const QRect &branch = option->rect;

    // The branch rect is the whole indentation cell; put the chevron in a
    // square against the item text (trailing edge in LTR, leading in RTL).
    const int side = qMin(qMin(branch.width(), branch.height()), 16);
    const int x = ltr ? (branch.right() - side + 1) : branch.left();
    const QRect glyphRect(x, branch.top() + (branch.height() - side) / 2, side, side);

    const qreal stroke = glyphRect.height() <= 12 ? 1.2 : 1.5;
    const Qt::ArrowType arrow = open ? Qt::DownArrow : (ltr ? Qt::RightArrow : Qt::LeftArrow);
    drawChevron(painter, QRectF(glyphRect), arrow, disclosureInk(option), stroke);
    return true;
}

} // namespace davey::controls
