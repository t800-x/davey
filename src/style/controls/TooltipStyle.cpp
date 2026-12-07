#include "style/controls/TooltipStyle.h"
#include "style/StyleHelpers.h"

#include <QFont>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QStyleOption>

namespace davey::controls {

namespace {

using style::isDarkPalette;

// tooltips.md
// Dark  (98x19, pad T:3 R:6 B:3 L:6): fill:rgba(38,38,38,0.8)  radius:0
//        inner_shadow:(0,0) b=0 sp=0.6 rgba(255,255,255,0.15)
//        label: SFPro-Medium 11px rgba(255,255,255,0.96) lh=13
// Light (98x19, pad T:3 R:6 B:3 L:6): fill:rgba(231,231,231,0.85) radius:0
//        label: SFPro-Medium 11px #4C4C4C lh=13
constexpr int kTooltipFontPixelSize = 11;
constexpr int kTooltipPadTop = 3;
constexpr int kTooltipPadRight = 6;
constexpr int kTooltipPadBottom = 3;
constexpr int kTooltipPadLeft = 6;

QColor tooltipFillColor(bool dark)
{
    return dark ? QColor(38, 38, 38, qRound(0.8 * 255.0))
                : QColor(231, 231, 231, qRound(0.85 * 255.0));
}

QColor tooltipInkColor(bool dark)
{
    return dark ? QColor(255, 255, 255, qRound(0.96 * 255.0)) : QColor(0x4C, 0x4C, 0x4C);
}

bool isTooltipLabel(const QWidget *widget)
{
    return widget != nullptr
        && widget->inherits("QTipLabel")
        && widget->windowType() == Qt::ToolTip;
}

} // namespace

bool polishTooltip(QWidget *widget)
{
    if (!isTooltipLabel(widget)) {
        return false;
    }

    widget->setAttribute(Qt::WA_TranslucentBackground, true);

    QFont font = widget->font();
    font.setWeight(QFont::Medium);
    font.setPixelSize(kTooltipFontPixelSize);
    widget->setFont(font);

    const QColor ink = tooltipInkColor(style::isDarkPalette(widget->palette()));
    const QColor fill = tooltipFillColor(style::isDarkPalette(widget->palette()));
    QPalette palette = widget->palette();
    for (const QPalette::ColorGroup group :
         {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::ToolTipText, ink);
        palette.setColor(group, QPalette::ToolTipBase, fill);
    }
    widget->setPalette(palette);

    // QTipLabel sets a uniform QLabel margin (1 + PM_ToolTipLabelFrameWidth)
    // and a 1px indent. QStyle cannot express the spec's asymmetric padding,
    // so the horizontal part is completed through contents margins:
    //   left  = 2 (contents) + 3 (margin) + 1 (indent) = 6
    //   right = 3 (contents) + 3 (margin)               = 6
    //   top/bottom                                     = 3
    widget->setContentsMargins(kTooltipPadLeft - 4, 0, kTooltipPadRight - 3, 0);
    Q_UNUSED(kTooltipPadTop);
    Q_UNUSED(kTooltipPadBottom);

    return true;
}

bool unpolishTooltip(QWidget *widget)
{
    if (!isTooltipLabel(widget)) {
        return false;
    }

    widget->setContentsMargins(0, 0, 0, 0);
    return true;
}

void tooltipPolishPalette(QPalette &palette)
{
    const bool dark = isDarkPalette(palette);
    const QColor ink = tooltipInkColor(dark);
    const QColor fill = tooltipFillColor(dark);

    for (const QPalette::ColorGroup group :
         {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        palette.setColor(group, QPalette::ToolTipText, ink);
        palette.setColor(group, QPalette::ToolTipBase, fill);
    }
}

int tooltipPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled)
{
    Q_UNUSED(option);
    if (metric == QStyle::PM_ToolTipLabelFrameWidth && isTooltipLabel(widget)) {
        // QTipLabel turns this into a 3px label margin on every side.
        handled = true;
        return 2;
    }

    handled = false;
    return 0;
}

int tooltipStyleHint(QStyle::StyleHint hint, bool &handled)
{
    switch (hint) {
    case QStyle::SH_ToolTipLabel_Opacity:
        handled = true;
        return 255;
    case QStyle::SH_ToolTip_Mask:
        // Square 0-radius panel, no window mask needed.
        handled = true;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

void drawTooltipPanel(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(tooltipFillColor(dark));
    painter->drawRect(QRectF(option->rect));

    if (dark) {
        // inner_shadow:(0,0) b=0 sp=0.6 rgba(255,255,255,0.15)
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(255, 255, 255, qRound(0.15 * 255.0)), 1.0));
        painter->drawRect(QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5));
    }

    painter->restore();
}

} // namespace davey::controls
