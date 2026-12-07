#include "style/controls/MenuBarStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QStyleOptionMenuItem>
#include <QWidget>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// menu-bar-and-dock.md, Menu Bar items:
//   item height 24, pad T:4 R:9 B:5 L:9  (app name L:11)
//   label SFPro-Semibold 13px (app name SFPro-Heavy), primary ink
//   selection pill: radius 13, fill rgba(0,0,0,0.08) light /
//                   rgba(255,255,255,0.2) dark
// The system menu bar is 45px tall (10px top + 24px item + 11px bottom).
constexpr int kMenuItemHeight = 24;
constexpr int kMenuItemTextPad = 9;
constexpr int kMenuBarHMargin = 10;
// The reference bar is 45px (10 top + 24 item + 11 bottom); QMenuBar only
// takes a single vertical margin, so 10 on both sides gives 44px.
constexpr int kMenuBarVMargin = 10;
constexpr qreal kSelectionRadius = 13.0;

QFont itemFont(const QStyleOption *option)
{
    QFont font = QApplication::font();
    if (const auto *menuItem = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
        if (menuItem->font.resolveMask() != 0 || !menuItem->font.family().isEmpty()) {
            font = menuItem->font;
        }
    }
    font.setPixelSize(13);
    if (font.weight() < QFont::DemiBold) {
        font.setWeight(QFont::DemiBold);
    }
    return font;
}

} // namespace

int menuBarPixelMetric(QStyle::PixelMetric metric, bool &handled)
{
    switch (metric) {
    case QStyle::PM_MenuBarPanelWidth:
        handled = true;
        return 0;
    case QStyle::PM_MenuBarHMargin:
        handled = true;
        return kMenuBarHMargin;
    case QStyle::PM_MenuBarVMargin:
        handled = true;
        return kMenuBarVMargin;
    case QStyle::PM_MenuBarItemSpacing:
        handled = true;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize menuBarSizeFromContents(QStyle::ContentsType type,
                              const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled)
{
    Q_UNUSED(widget);
    if (type != QStyle::CT_MenuBarItem) {
        handled = false;
        return size;
    }

    handled = true;
    const QFontMetrics fm(itemFont(option));
    const int textWidth = size.width() > 0 ? size.width() : 0;
    return QSize(textWidth + 2 * kMenuItemTextPad,
                 qMax(kMenuItemHeight, fm.height() + 4));
}

void drawMenuBarItem(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget)
{
    const auto *menuItem = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (menuItem == nullptr || painter == nullptr) {
        return;
    }

    const bool dark = isDarkPalette(menuItem->palette);
    const bool enabled = (menuItem->state & QStyle::State_Enabled) != 0;
    const bool selected = (menuItem->state & QStyle::State_Selected) != 0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (selected) {
        const QRectF pillRect(QRectF(menuItem->rect).adjusted(0.0, 0.0, 0.0, 0.0));
        const qreal radius = qMin<qreal>(kSelectionRadius, pillRect.height() / 2.0);
        const QColor pill = dark ? withAlpha(QColor(Qt::white), 0.20)
                                 : withAlpha(QColor(Qt::black), 0.08);
        painter->setPen(Qt::NoPen);
        painter->fillPath(smoothRoundedRectPath(pillRect, radius, kSquircleSmoothing), pill);
    }

    QColor ink = dark ? QColor(Qt::white) : withAlpha(QColor(Qt::black), 0.85);
    if (!enabled) {
        ink = withAlpha(ink, 0.25);
    }

    const QFont font = itemFont(menuItem);
    const QFontMetrics fm(font);
    painter->setFont(font);
    painter->setPen(ink);

    int flags = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
    if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, menuItem, widget)) {
        flags |= Qt::TextHideMnemonic;
    }

    const QRect textRect = menuItem->rect.adjusted(kMenuItemTextPad, 0,
                                                   -kMenuItemTextPad, 0);
    const QString text = fm.elidedText(menuItem->text, Qt::ElideRight, textRect.width());
    painter->drawText(textRect, flags, text);

    painter->restore();
}

} // namespace davey::controls
