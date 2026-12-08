#include "style/controls/TabBarStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionTab>
#include <QTabBar>
#include <QVariant>
#include <QWidget>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::compositeOver;
using style::isDarkPalette;
using style::isOverGlassSurface;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

enum class TabTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// segmented-controls.md
// tier: height / radius / min segment width / horizontal text padding
//  1 Mn: 16 / 4 / 23 / 4     2 Sm: 20 / 5 / 26 / 5
//  3 Rg: 24 / 6 / 30 / 6     4 Lg: 28 / pill / 34 / 8
//  5 XL: 36 / pill / 38 / 10
struct TabMetrics {
    int height;
    qreal radius; // <= 0 means pill
    int minWidth;
    int horizontalPad;
    int fontPixelSize;
    int separatorHeight;
};

constexpr TabMetrics kMiniTab {16, 4.0, 23, 4, 10, 10};
constexpr TabMetrics kSmallTab {20, 5.0, 26, 5, 11, 12};
constexpr TabMetrics kRegularTab {24, 6.0, 30, 6, 13, 14};
constexpr TabMetrics kLargeTab {28, -1.0, 34, 8, 13, 18};
constexpr TabMetrics kExtraLargeTab {36, -1.0, 38, 10, 13, 20};

const TabMetrics &metricsFor(TabTier tier)
{
    switch (tier) {
    case TabTier::Mini:
        return kMiniTab;
    case TabTier::Small:
        return kSmallTab;
    case TabTier::Large:
        return kLargeTab;
    case TabTier::ExtraLarge:
        return kExtraLargeTab;
    case TabTier::Regular:
    default:
        return kRegularTab;
    }
}

qreal cornerRadius(const TabMetrics &m)
{
    return m.radius > 0.0 ? m.radius : m.height / 2.0;
}

TabTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return TabTier::Mini;
    case 2:
        return TabTier::Small;
    case 3:
        return TabTier::Regular;
    case 4:
        return TabTier::Large;
    case 5:
        return TabTier::ExtraLarge;
    default:
        return TabTier::Regular;
    }
}

bool tierFromString(const QString &value, TabTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = TabTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = TabTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = TabTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = TabTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = TabTier::ExtraLarge;
        return true;
    }
    return false;
}

TabTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return TabTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return TabTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return TabTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return TabTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return TabTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            TabTier tier = TabTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return TabTier::Regular;
}

QFont tabFont(const QWidget *widget, const TabMetrics &m)
{
    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    font.setPixelSize(m.fontPixelSize);
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }
    return font;
}

QColor labelInk(const QStyleOption *option, bool onAccent, bool overGlass)
{
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const QColor ink = style::systemColor(option->palette, QPalette::WindowText);

    if (!enabled) {
        return withAlpha(ink, 0.25);
    }
    if (onAccent) {
        return style::onAccentColor(option->palette);
    }
    return overGlass ? withAlpha(ink, 0.96) : ink;
}

QColor containerFill(const QStyleOption *option, bool overGlass)
{
    const bool dark = isDarkPalette(option->palette);
    const QColor overlay = style::overlayColor(option->palette);
    if (overGlass) {
        return dark ? compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.05))
                    : compositeOver(withAlpha(overlay, 0.12), withAlpha(overlay, 0.07));
    }
    return withAlpha(overlay, 0.08);
}

QColor segmentFill(const QStyleOption *option, bool overGlass)
{
    const bool dark = isDarkPalette(option->palette);
    const bool active = (option->state & QStyle::State_Active) != 0;
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool selected = (option->state & QStyle::State_Selected) != 0;
    const bool pressed = (option->state & QStyle::State_Sunken) != 0;
    const QColor overlay = style::overlayColor(option->palette);

    QColor accent = accentColor(option->palette);
    if (overGlass) {
        accent = compositeOver(accent, withAlpha(overlay, dark ? 0.06 : 0.08));
    }

    if (selected) {
        if (!enabled) {
            return active ? compositeOver(accent, withAlpha(overlay, 0.04))
                          : withAlpha(overlay, 0.06);
        }
        if (pressed) {
            return compositeOver(accent, withAlpha(overlay, 0.14));
        }
        if (active) {
            return compositeOver(accent, withAlpha(overlay, dark ? 0.04 : 0.03));
        }
        return withAlpha(overlay, 0.13);
    }

    if (!enabled) {
        return QColor(0, 0, 0, 0);
    }
    if (pressed) {
        return withAlpha(overlay, 0.16);
    }
    return QColor(0, 0, 0, 0);
}

bool isHorizontal(const QStyleOptionTab *tab)
{
    return tab->shape == QTabBar::RoundedNorth
        || tab->shape == QTabBar::RoundedSouth
        || tab->shape == QTabBar::TriangularNorth
        || tab->shape == QTabBar::TriangularSouth;
}

bool hasLeftButton(const QStyleOptionTab *tab)
{
    return !tab->leftButtonSize.isEmpty();
}

bool hasRightButton(const QStyleOptionTab *tab)
{
    return !tab->rightButtonSize.isEmpty();
}

int buttonSpace(const QStyleOptionTab *tab)
{
    int space = 0;
    if (hasLeftButton(tab)) {
        space += tab->leftButtonSize.width() + 4;
    }
    if (hasRightButton(tab)) {
        space += tab->rightButtonSize.width() + 4;
    }
    return space;
}

} // namespace

int tabBarPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    switch (metric) {
    case QStyle::PM_TabBarTabHSpace:
    case QStyle::PM_TabBarTabVSpace:
    case QStyle::PM_TabBarTabOverlap:
    case QStyle::PM_TabBarTabShiftHorizontal:
    case QStyle::PM_TabBarTabShiftVertical:
    case QStyle::PM_TabBarBaseHeight:
    case QStyle::PM_TabBarBaseOverlap:
        handled = true;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize tabBarSizeFromContents(QStyle::ContentsType type,
                             const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled)
{
    if (type != QStyle::CT_TabBarTab) {
        handled = false;
        return size;
    }

    const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tab == nullptr) {
        handled = false;
        return size;
    }

    const TabMetrics &m = metricsFor(resolveTier(tab, widget));
    const QFontMetrics fm(tabFont(widget, m));

    int contentW = tab->text.isEmpty() ? 0 : fm.horizontalAdvance(tab->text);
    int contentH = tab->text.isEmpty() ? 0 : fm.height();
    if (!tab->icon.isNull()) {
        const QSize iconSize = tab->iconSize.isValid() ? tab->iconSize : QSize(16, 16);
        contentW += iconSize.width() + (tab->text.isEmpty() ? 0 : 4);
        contentH = qMax(contentH, iconSize.height());
    }
    contentW += buttonSpace(tab);

    handled = true;
    // A few pixels of slack keep borderline labels from eliding when the tab
    // rect ends up exactly at the size hint (rounding, different metrics).
    return QSize(qMax(m.minWidth, contentW + 2 * m.horizontalPad + 4),
                 qMax(m.height, contentH + 4));
}

QRect tabBarSubElementRect(QStyle::SubElement element,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled)
{
    const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tab == nullptr) {
        handled = false;
        return {};
    }

    const TabMetrics &m = metricsFor(resolveTier(tab, widget));

    switch (element) {
    case QStyle::SE_TabBarTabText: {
        handled = true;
        QRect textRect = tab->rect.adjusted(m.horizontalPad, 0, -m.horizontalPad, 0);
        if (!tab->icon.isNull()) {
            const QSize iconSize = tab->iconSize.isValid() ? tab->iconSize : QSize(16, 16);
            if (tab->direction == Qt::RightToLeft) {
                textRect.setRight(textRect.right() - iconSize.width() - 4);
            } else {
                textRect.setLeft(textRect.left() + iconSize.width() + 4);
            }
        }
        const bool ltr = tab->direction == Qt::LeftToRight;
        if (hasLeftButton(tab)) {
            if (ltr) {
                textRect.setLeft(textRect.left() + tab->leftButtonSize.width() + 4);
            } else {
                textRect.setRight(textRect.right() - tab->leftButtonSize.width() - 4);
            }
        }
        if (hasRightButton(tab)) {
            if (ltr) {
                textRect.setRight(textRect.right() - tab->rightButtonSize.width() - 4);
            } else {
                textRect.setLeft(textRect.left() + tab->rightButtonSize.width() + 4);
            }
        }
        return textRect;
    }
    case QStyle::SE_TabBarTabLeftButton:
    case QStyle::SE_TabBarTabRightButton: {
        handled = true;
        const bool left = element == QStyle::SE_TabBarTabLeftButton;
        const QSize buttonSize = left ? tab->leftButtonSize : tab->rightButtonSize;
        if (buttonSize.isEmpty()) {
            return {};
        }
        const bool ltr = tab->direction == Qt::LeftToRight;
        const bool onLeft = left == ltr;
        const int x = onLeft ? (tab->rect.left() + 4)
                             : (tab->rect.right() - buttonSize.width() - 4);
        return QRect(x,
                     tab->rect.top() + (tab->rect.height() - buttonSize.height()) / 2,
                     buttonSize.width(),
                     buttonSize.height());
    }
    default:
        handled = false;
        return {};
    }
}

void drawTabBarTabShape(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    Q_UNUSED(style);
    const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tab == nullptr || painter == nullptr || tab->rect.isEmpty()) {
        return;
    }

    const TabMetrics &m = metricsFor(resolveTier(tab, widget));
    const bool overGlass = isOverGlassSurface(widget);
    const bool horizontal = isHorizontal(tab);
    const bool selected = (tab->state & QStyle::State_Selected) != 0;
    const bool enabled = (tab->state & QStyle::State_Enabled) != 0;
    const qreal radius = cornerRadius(m);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    // Container: paint the full rounded bar shape clipped to this segment so
    // the union of all tabs forms one segmented-control container.
    const QRect barRect = (widget != nullptr && widget->rect().isValid())
        ? widget->rect()
        : tab->rect;
    const QRectF containerRect(barRect);
    const qreal containerRadius = qMin(radius, qMin(containerRect.width(),
                                                   containerRect.height()) / 2.0);
    painter->save();
    painter->setClipRect(tab->rect);
    painter->setBrush(containerFill(tab, overGlass));
    painter->drawPath(smoothRoundedRectPath(containerRect, containerRadius, kSquircleSmoothing));
    painter->restore();

    // Segment selection / press fill.
    const QColor segment = segmentFill(tab, overGlass);
    if (segment.alpha() > 0) {
        QColor fill = segment;
        if (selected && !enabled) {
            fill.setAlphaF(fill.alphaF() * 0.45);
        }
        const QRectF segmentRect(tab->rect);
        const qreal segmentRadius = qMin(radius, qMin(segmentRect.width(),
                                                      segmentRect.height()) / 2.0);
        painter->setBrush(fill);
        painter->drawPath(smoothRoundedRectPath(segmentRect, segmentRadius, kSquircleSmoothing));
    }

    // Separator between adjacent unselected segments.
    const bool previousSelected = tab->selectedPosition == QStyleOptionTab::PreviousIsSelected;
    if (!selected && !previousSelected && tab->position != QStyleOptionTab::Beginning
        && tab->position != QStyleOptionTab::OnlyOneTab) {
        const QColor separator = withAlpha(style::overlayColor(tab->palette), 0.10);
        painter->setBrush(separator);
        if (horizontal) {
            const qreal x = (tab->direction == Qt::LeftToRight)
                ? tab->rect.left()
                : tab->rect.right();
            painter->drawRect(QRectF(x, tab->rect.center().y() - m.separatorHeight / 2.0,
                                    1.0, m.separatorHeight));
        } else {
            const qreal y = tab->rect.top();
            painter->drawRect(QRectF(tab->rect.center().x() - m.separatorHeight / 2.0,
                                    y, m.separatorHeight, 1.0));
        }
    }

    painter->restore();
}

void drawTabBarTabLabel(const QStyle *style,
                        const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option);
    if (tab == nullptr || painter == nullptr) {
        return;
    }

    const TabMetrics &m = metricsFor(resolveTier(tab, widget));
    const bool overGlass = isOverGlassSurface(widget);
    const bool selected = (tab->state & QStyle::State_Selected) != 0;
    const bool active = (tab->state & QStyle::State_Active) != 0;
    const bool enabled = (tab->state & QStyle::State_Enabled) != 0;

    const QFont font = tabFont(widget, m);
    const QFontMetrics fm(font);
    const bool onAccent = selected && enabled && (active || overGlass);
    const QColor ink = labelInk(tab, onAccent, overGlass);

    QRect textRect = tab->rect.adjusted(m.horizontalPad, 0, -m.horizontalPad, 0);
    const bool ltr = tab->direction == Qt::LeftToRight;
    if (hasLeftButton(tab)) {
        if (ltr) {
            textRect.setLeft(textRect.left() + tab->leftButtonSize.width() + 4);
        } else {
            textRect.setRight(textRect.right() - tab->leftButtonSize.width() - 4);
        }
    }
    if (hasRightButton(tab)) {
        if (ltr) {
            textRect.setRight(textRect.right() - tab->rightButtonSize.width() - 4);
        } else {
            textRect.setLeft(textRect.left() + tab->rightButtonSize.width() + 4);
        }
    }

    int flags = Qt::AlignCenter | Qt::TextShowMnemonic;
    if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, tab, widget)) {
        flags |= Qt::TextHideMnemonic;
    }

    painter->save();
    painter->setFont(font);
    painter->setPen(ink);
    painter->setClipRect(tab->rect);

    if (!tab->icon.isNull()) {
        const QSize iconSize = tab->iconSize.isValid() ? tab->iconSize : QSize(16, 16);
        QRect iconRect;
        if (ltr) {
            iconRect = QRect(textRect.left(),
                             textRect.top() + (textRect.height() - iconSize.height()) / 2,
                             iconSize.width(),
                             iconSize.height());
            textRect.setLeft(iconRect.right() + 4);
        } else {
            iconRect = QRect(textRect.right() - iconSize.width() + 1,
                             textRect.top() + (textRect.height() - iconSize.height()) / 2,
                             iconSize.width(),
                             iconSize.height());
            textRect.setRight(iconRect.left() - 4);
        }
        const QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
        tab->icon.paint(painter, iconRect, Qt::AlignCenter, mode);
    }

    if (!tab->text.isEmpty() && textRect.width() > 0) {
        const QString text = fm.elidedText(tab->text, Qt::ElideRight, textRect.width());
        painter->drawText(textRect, flags, text);
    }

    painter->restore();
}

void drawTabBarCloseButton(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    Q_UNUSED(widget);
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool hovered = (option->state & QStyle::State_MouseOver) != 0;
    const QColor ink = withAlpha(style::systemColor(option->palette, QPalette::WindowText),
                                enabled ? (hovered ? 0.9 : 0.65) : 0.25);

    const QRectF rect(option->rect);
    const QPointF center = rect.center();
    const qreal side = qMax<qreal>(3.0, qMin(rect.width(), rect.height()) * 0.36);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (hovered && enabled) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(withAlpha(style::overlayColor(option->palette), 0.12));
        painter->drawEllipse(center, rect.width() / 2.0, rect.height() / 2.0);
    }

    painter->setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(center + QPointF(-side / 2.0, -side / 2.0),
                      center + QPointF(side / 2.0, side / 2.0));
    painter->drawLine(center + QPointF(-side / 2.0, side / 2.0),
                      center + QPointF(side / 2.0, -side / 2.0));
    painter->restore();
}

void drawTabBarTab(const QStyle *style,
                   const QStyleOption *option,
                   QPainter *painter,
                   const QWidget *widget)
{
    drawTabBarTabShape(style, option, painter, widget);
    drawTabBarTabLabel(style, option, painter, widget);
}

} // namespace davey::controls
