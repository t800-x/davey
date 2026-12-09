#include "style/controls/SidebarStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionViewItem>
#include <QVariant>
#include <QWidget>
#include <QtMath>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

enum class SidebarTier {
    Small,
    Medium,
    Large,
};

// sidebars.md
//   Small: label 11px, leading icon 16
//   Medium: label 13px, leading icon 20
//   Large: label 15px, leading icon 24
//   Item left padding 14; selection pill radius 6 at 11% overlay, inset 2x1.
// The row height is the base style's default item height.
struct SidebarMetrics {
    int rowHeight;
    int fontPixelSize;
    int iconExtent;
    int horizontalPadding;
    int rightPadding;
};

constexpr SidebarMetrics kSmallSidebar {24, 11, 16, 14, 2};
constexpr SidebarMetrics kMediumSidebar {32, 13, 20, 14, 2};
constexpr SidebarMetrics kLargeSidebar {40, 15, 24, 14, 2};

// Selection pill inset from the item rect.
constexpr int kPillInsetX = 2;
constexpr int kPillInsetY = 1;

const SidebarMetrics &metricsFor(SidebarTier tier)
{
    switch (tier) {
    case SidebarTier::Small:
        return kSmallSidebar;
    case SidebarTier::Large:
        return kLargeSidebar;
    case SidebarTier::Medium:
    default:
        return kMediumSidebar;
    }
}

SidebarTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
    case 2:
        return SidebarTier::Small;
    case 3:
        return SidebarTier::Medium;
    case 4:
    case 5:
        return SidebarTier::Large;
    default:
        return SidebarTier::Medium;
    }
}

bool tierFromString(const QString &value, SidebarTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("small")
        || name == QLatin1String("sm") || name == QLatin1String("1 mn")
        || name == QLatin1String("2 sm")) {
        tier = SidebarTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("medium")
        || name == QLatin1String("md") || name == QLatin1String("3 rg")) {
        tier = SidebarTier::Medium;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("xl") || name == QLatin1String("4 lg")
        || name == QLatin1String("5 xl")) {
        tier = SidebarTier::Large;
        return true;
    }
    return false;
}

SidebarTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return SidebarTier::Small;
        }
        if (option->state & QStyle::State_Small) {
            return SidebarTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize) || widget->testAttribute(Qt::WA_MacSmallSize)) {
            return SidebarTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return SidebarTier::Medium;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            SidebarTier tier = SidebarTier::Medium;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    if (const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        if (item->decorationSize.isValid()) {
            const int extent = qMax(item->decorationSize.width(), item->decorationSize.height());
            if (extent >= 22) {
                return SidebarTier::Large;
            }
            if (extent > 0 && extent <= 14) {
                return SidebarTier::Small;
            }
        }
    }

    return SidebarTier::Medium;
}

QFont itemFont(const QStyleOption *option, const SidebarMetrics &m)
{
    QFont font = QApplication::font();
    if (const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
        if (item->font.resolveMask() != 0 || !item->font.family().isEmpty()) {
            font = item->font;
        }
    }
    font.setPixelSize(m.fontPixelSize);
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }
    return font;
}

QColor itemInk(const QStyleOption *option)
{
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;

    QColor ink = style::systemColor(option->palette, QPalette::WindowText);
    if (!enabled) {
        ink = withAlpha(ink, 0.5);
    }
    return ink;
}

QRect itemContentRect(const QStyleOptionViewItem *item, const SidebarMetrics &m)
{
    QRect rect = item->rect;
    rect.setLeft(rect.left() + m.horizontalPadding);
    rect.setRight(rect.right() - m.rightPadding);
    return rect;
}

QRect decorationRect(const QStyleOptionViewItem *item, const SidebarMetrics &m)
{
    const QRect content = itemContentRect(item, m);
    const int extent = qMin(m.iconExtent, content.height());
    return QRect(content.left(),
                 content.top() + (content.height() - extent) / 2,
                 extent,
                 extent);
}

QRect textRect(const QStyleOptionViewItem *item, const SidebarMetrics &m)
{
    QRect content = itemContentRect(item, m);
    if (item->features & QStyleOptionViewItem::HasDecoration) {
        content.setLeft(content.left() + m.iconExtent + 6);
    }
    if (item->features & QStyleOptionViewItem::HasCheckIndicator) {
        content.setLeft(content.left() + 18);
    }
    return content;
}

const QWidget *effectiveWidget(const QStyleOption *option, const QWidget *widget)
{
    if (widget != nullptr) {
        return widget;
    }
    if (option != nullptr) {
        return qobject_cast<const QWidget *>(option->styleObject);
    }
    return nullptr;
}

// The sidebar treatment is for the file places panel; every other item view
// (file lists, trees, tables) keeps the base style's selection appearance.
bool isSidebarWidget(const QWidget *widget)
{
    return widget != nullptr && widget->inherits("KFilePlacesView");
}

} // namespace

int sidebarPixelMetric(QStyle::PixelMetric metric,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled)
{
    if (!isSidebarWidget(effectiveWidget(option, widget))) {
        handled = false;
        return 0;
    }

    switch (metric) {
    case QStyle::PM_TreeViewIndentation:
        handled = true;
        return 12;
    default:
        handled = false;
        return 0;
    }
}

int sidebarStyleHint(QStyle::StyleHint hint,
                     const QStyleOption *option,
                     const QWidget *widget,
                     bool &handled)
{
    if (!isSidebarWidget(effectiveWidget(option, widget))) {
        handled = false;
        return 0;
    }

    switch (hint) {
    case QStyle::SH_ItemView_ShowDecorationSelected:
        handled = true;
        return 1;
    case QStyle::SH_ItemView_ChangeHighlightOnFocus:
        handled = true;
        return 1;
    case QStyle::SH_ItemView_EllipsisLocation:
        handled = true;
        return Qt::ElideRight;
    default:
        handled = false;
        return 0;
    }
}

QSize sidebarSizeFromContents(const QStyle *baseStyle,
                              QStyle::ContentsType type,
                              const QStyleOption *option,
                              const QSize &size,
                              const QWidget *widget,
                              bool &handled)
{
    if (type != QStyle::CT_ItemViewItem) {
        handled = false;
        return size;
    }

    const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    if (item == nullptr || !isSidebarWidget(effectiveWidget(option, widget))) {
        handled = false;
        return size;
    }

    const SidebarMetrics &m = metricsFor(resolveTier(item, widget));
    const QFontMetrics fm(itemFont(item, m));

    // The user asked for the default row height: query the base style and
    // keep its value as-is.
    int rowHeight = m.rowHeight;
    if (baseStyle != nullptr) {
        const int baseHeight =
            baseStyle->sizeFromContents(QStyle::CT_ItemViewItem, item, size, widget).height();
        if (baseHeight > 0) {
            rowHeight = baseHeight;
        }
    }
    rowHeight = qMax(rowHeight, m.iconExtent + 4);

    int width = m.horizontalPadding + m.rightPadding;
    if (item->features & QStyleOptionViewItem::HasDecoration) {
        width += m.iconExtent + 6;
    }
    if (item->features & QStyleOptionViewItem::HasCheckIndicator) {
        width += 18;
    }
    if (item->features & QStyleOptionViewItem::HasDisplay) {
        width += fm.horizontalAdvance(item->text) + 2;
    }

    handled = true;
    return QSize(qMax(width, size.width()), qMax(rowHeight, size.height()));
}

QRect sidebarSubElementRect(QStyle::SubElement element,
                            const QStyleOption *option,
                            const QWidget *widget,
                            bool &handled)
{
    const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    if (item == nullptr || !isSidebarWidget(effectiveWidget(option, widget))) {
        handled = false;
        return {};
    }

    const SidebarMetrics &m = metricsFor(resolveTier(item, widget));

    switch (element) {
    case QStyle::SE_ItemViewItemText:
        handled = true;
        return textRect(item, m);
    case QStyle::SE_ItemViewItemDecoration:
        handled = true;
        return decorationRect(item, m);
    case QStyle::SE_ItemViewItemCheckIndicator: {
        handled = true;
        const QRect content = itemContentRect(item, m);
        return QRect(content.left(),
                     content.top() + (content.height() - 16) / 2,
                     16, 16);
    }
    case QStyle::SE_ItemViewItemFocusRect:
        handled = true;
        return item->rect;
    default:
        handled = false;
        return {};
    }
}

bool drawSidebarItemPanel(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return false;
    }
    if (!isSidebarWidget(qobject_cast<const QWidget *>(option->styleObject))) {
        return false;
    }

    const bool selected = (option->state & QStyle::State_Selected) != 0;
    const bool hovered = (option->state & QStyle::State_MouseOver) != 0;
    if (!selected && !hovered) {
        return true;
    }

    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const QColor overlay = style::overlayColor(option->palette);

    // Selected: rgba(255,255,255,0.11) dark / rgba(0,0,0,0.11) light,
    // radius 8. Hover is a lighter version (not specified in the reference).
    qreal alpha = selected ? 0.11 : 0.06;
    if (selected && !enabled) {
        alpha *= 0.5;
    }

    const QRectF pillRect = QRectF(option->rect).adjusted(
        kPillInsetX, kPillInsetY, -kPillInsetX, -kPillInsetY);
    if (pillRect.width() <= 0.0 || pillRect.height() <= 0.0) {
        return true;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->fillPath(smoothRoundedRectPath(pillRect, 6.0, kSquircleSmoothing),
                      withAlpha(overlay, alpha));
    painter->restore();
    return true;
}

bool drawSidebarItem(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget)
{
    const auto *item = qstyleoption_cast<const QStyleOptionViewItem *>(option);
    if (item == nullptr || painter == nullptr
        || !isSidebarWidget(effectiveWidget(option, widget))) {
        return false;
    }

    const SidebarMetrics &m = metricsFor(resolveTier(item, widget));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setClipRect(item->rect);

    drawSidebarItemPanel(item, painter);

    const QColor ink = itemInk(item);
    const bool enabled = (item->state & QStyle::State_Enabled) != 0;

    if (item->features & QStyleOptionViewItem::HasCheckIndicator) {
        bool checkHandled = false;
        const QRect checkRect = sidebarSubElementRect(
            QStyle::SE_ItemViewItemCheckIndicator, item, widget, checkHandled);
        if (checkHandled) {
            QStyleOptionViewItem checkOption(*item);
            checkOption.rect = checkRect;
            style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck,
                                 &checkOption, painter, widget);
        }
    }

    if ((item->features & QStyleOptionViewItem::HasDecoration) && !item->icon.isNull()) {
        bool decorationHandled = false;
        QRect target = sidebarSubElementRect(
            QStyle::SE_ItemViewItemDecoration, item, widget, decorationHandled);
        if (decorationHandled && !target.isEmpty()) {
            const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
            const QIcon::State iconState = (item->state & QStyle::State_Open)
                ? QIcon::On
                : QIcon::Off;
            const QSize actual = item->icon.actualSize(target.size(), mode, iconState);
            target = QRect(target.left() + (target.width() - actual.width()) / 2,
                           target.top() + (target.height() - actual.height()) / 2,
                           actual.width(),
                           actual.height());
            item->icon.paint(painter, target, Qt::AlignCenter, mode, iconState);
        }
    }

    if ((item->features & QStyleOptionViewItem::HasDisplay) && !item->text.isEmpty()) {
        bool textHandled = false;
        const QRect target = sidebarSubElementRect(
            QStyle::SE_ItemViewItemText, item, widget, textHandled);
        if (textHandled && target.width() > 0) {
            const QFont font = itemFont(item, m);
            const QFontMetrics fm(font);

            int flags = QStyle::visualAlignment(item->direction,
                                                QFlag(item->displayAlignment));
            flags |= Qt::TextSingleLine;
            if (!(item->features & QStyleOptionViewItem::WrapText)) {
                flags |= Qt::TextSingleLine;
            }
            flags |= Qt::TextShowMnemonic;
            if (style != nullptr
                && !style->styleHint(QStyle::SH_UnderlineShortcut, item, widget)) {
                flags |= Qt::TextHideMnemonic;
            }

            const QString text = fm.elidedText(item->text,
                                               item->textElideMode,
                                               target.width());
            painter->setFont(font);
            painter->setPen(ink);
            painter->drawText(target, flags, text);
        }
    }

    if ((item->state & QStyle::State_HasFocus)
        && (item->state & QStyle::State_KeyboardFocusChange)) {
        const QRectF ringRect = QRectF(item->rect).adjusted(2.5, 2.5, -2.5, -2.5);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(style::accentColor(item->palette), 0.6), 1.5));
        painter->drawPath(smoothRoundedRectPath(ringRect, 7.0, kSquircleSmoothing));
    }

    painter->restore();
    return true;
}

} // namespace davey::controls
