#include "style/DaveyStyle.h"
#include "style/controls/MenuStyle.h"
#include "style/controls/ScrollbarStyle.h"

#include <QEvent>
#include <QMenu>
#include <QScrollBar>
#include <QStyleFactory>

namespace davey {

DaveyStyle::DaveyStyle(QStyle *baseStyle)
    : QProxyStyle(resolveBaseStyle(baseStyle))
{
    setObjectName(QStringLiteral("davey"));
}

DaveyStyle::~DaveyStyle()
{
    controls::destroyAllMenuShadows();
}

QStyle *DaveyStyle::resolveBaseStyle(QStyle *explicitBaseStyle)
{
    if (explicitBaseStyle != nullptr) {
        return explicitBaseStyle;
    }

    const QStringList available = QStyleFactory::keys();
    if (available.contains(QStringLiteral("breeze"), Qt::CaseInsensitive)) {
        if (QStyle *breeze = QStyleFactory::create(QStringLiteral("breeze"))) {
            return breeze;
        }
    }

    if (available.contains(QStringLiteral("Fusion"), Qt::CaseInsensitive)) {
        if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"))) {
            return fusion;
        }
    }

    return nullptr;
}

void DaveyStyle::polish(QPalette &palette)
{
    QProxyStyle::polish(palette);
}

void DaveyStyle::polish(QWidget *widget)
{
    if (auto *menu = qobject_cast<QMenu *>(widget)) {
        controls::polishMenu(menu, this);
        return;
    }

    if (auto *scrollBar = qobject_cast<QScrollBar *>(widget)) {
        controls::polishScrollBar(scrollBar);
        return;
    }

    QProxyStyle::polish(widget);
}

void DaveyStyle::unpolish(QWidget *widget)
{
    if (auto *menu = qobject_cast<QMenu *>(widget)) {
        controls::unpolishMenu(menu, this);
        return;
    }

    if (auto *scrollBar = qobject_cast<QScrollBar *>(widget)) {
        controls::unpolishScrollBar(scrollBar);
        return;
    }

    QProxyStyle::unpolish(widget);
}

bool DaveyStyle::eventFilter(QObject *watched, QEvent *event)
{
    if (auto *menu = qobject_cast<QMenu *>(watched)) {
        controls::handleMenuEvent(menu, event);
    }

    return QProxyStyle::eventFilter(watched, event);
}

int DaveyStyle::pixelMetric(PixelMetric metric,
                            const QStyleOption *option,
                            const QWidget *widget) const
{
    bool handled = false;
    int value = controls::menuPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::scrollBarPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}

int DaveyStyle::styleHint(StyleHint hint,
                          const QStyleOption *option,
                          const QWidget *widget,
                          QStyleHintReturn *returnData) const
{
    bool handled = false;
    int value = controls::menuStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    value = controls::scrollBarStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

QSize DaveyStyle::sizeFromContents(ContentsType type,
                                   const QStyleOption *option,
                                   const QSize &size,
                                   const QWidget *widget) const
{
    if (type == CT_Menu) {
        return size;
    }

    if (type == CT_MenuItem) {
        bool handled = false;
        const QSize result = controls::menuItemSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_ScrollBar) {
        bool handled = false;
        const QSize result = controls::scrollBarSizeFromContents(option, size, handled);
        if (handled) {
            return result;
        }
    }

    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

void DaveyStyle::drawPrimitive(PrimitiveElement element,
                               const QStyleOption *option,
                               QPainter *painter,
                               const QWidget *widget) const
{
    switch (element) {
    case PE_PanelMenu:
        controls::drawMenuPanel(option, painter);
        return;
    case PE_FrameMenu:
        return;
    case PE_PanelScrollAreaCorner:
        controls::drawScrollAreaCorner(option, painter);
        return;
    default:
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
}

void DaveyStyle::drawControl(ControlElement element,
                             const QStyleOption *option,
                             QPainter *painter,
                             const QWidget *widget) const
{
    switch (element) {
    case CE_MenuEmptyArea:
        return;
    case CE_MenuItem:
        controls::drawMenuItem(this, option, painter, widget);
        return;
    case CE_MenuScroller:
        controls::drawMenuScroller(option, painter);
        return;
    case CE_MenuTearoff:
        controls::drawMenuTearoff(option, painter);
        return;
    case CE_ScrollBarAddLine:
    case CE_ScrollBarSubLine:
    case CE_ScrollBarAddPage:
    case CE_ScrollBarSubPage:
    case CE_ScrollBarFirst:
    case CE_ScrollBarLast:
        return;
    case CE_ScrollBarSlider:
        controls::drawScrollBarSlider(option, painter);
        return;
    default:
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
}

void DaveyStyle::drawComplexControl(ComplexControl control,
                                    const QStyleOptionComplex *option,
                                    QPainter *painter,
                                    const QWidget *widget) const
{
    switch (control) {
    case CC_ScrollBar:
        controls::drawScrollBar(this, option, painter, widget);
        return;
    default:
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }
}

QRect DaveyStyle::subControlRect(ComplexControl control,
                                 const QStyleOptionComplex *option,
                                 SubControl subControl,
                                 const QWidget *widget) const
{
    if (control == CC_ScrollBar) {
        bool handled = false;
        const QRect rect = controls::scrollBarSubControlRect(this, option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    return QProxyStyle::subControlRect(control, option, subControl, widget);
}

QStyle::SubControl DaveyStyle::hitTestComplexControl(ComplexControl control,
                                                    const QStyleOptionComplex *option,
                                                    const QPoint &pos,
                                                    const QWidget *widget) const
{
    if (control == CC_ScrollBar) {
        bool handled = false;
        const SubControl sc = controls::scrollBarHitTestComplexControl(this, option, pos, widget, handled);
        if (handled) {
            return sc;
        }
    }

    return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
}

} // namespace davey
