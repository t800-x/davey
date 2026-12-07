#include "style/controls/TitleBarStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionDockWidget>
#include <QStyleOptionTitleBar>
#include <QtMath>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// titlebars-and-toolbars.md, Titlebar panels:
//   280x24, pad T:7 R:7 B:4 L:7
//   border:1px@2 rgba(60,60,67,0.12) on left/right/top (pill sides)
//   title: SFPro-Medium 11px, active #363636 light / white 0.96 dark,
//          inactive #B2B2B2 light / #4C4C4C dark
//   window controls: 44x10 (three 10x10 circles, 7px apart)
// Standard controls are 14x14 traffic lights; the 10x10 "Panel" variant is
// used here because it fits the 24px titlebar.
constexpr int kTitleBarHeight = 24;
constexpr int kWindowControlSize = 10;
constexpr int kWindowControlGap = 7;
constexpr int kWindowControlMargin = 7;
constexpr qreal kTitleRadius = 10.0;

QColor titleInk(const QStyleOption *option)
{
    const bool dark = isDarkPalette(option->palette);
    const bool active = (option->state & QStyle::State_Active) != 0;
    if (!dark) {
        return active ? QColor(0x36, 0x36, 0x36) : QColor(0xB2, 0xB2, 0xB2);
    }
    return active ? withAlpha(QColor(Qt::white), 0.96) : QColor(0x4C, 0x4C, 0x4C);
}

QFont titleFont()
{
    QFont font = QApplication::font();
    font.setPixelSize(11);
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }
    return font;
}

QRect controlRect(const QRect &rect, int index)
{
    const int x = rect.left() + kWindowControlMargin
        + index * (kWindowControlSize + kWindowControlGap);
    return QRect(x,
                 rect.top() + (rect.height() - kWindowControlSize) / 2,
                 kWindowControlSize,
                 kWindowControlSize);
}

bool hasControl(const QStyleOptionTitleBar *titleBar, QStyle::SubControl control)
{
    switch (control) {
    case QStyle::SC_TitleBarMinButton:
        return (titleBar->titleBarFlags & Qt::WindowMinimizeButtonHint) != 0;
    case QStyle::SC_TitleBarMaxButton:
        return (titleBar->titleBarFlags & Qt::WindowMaximizeButtonHint) != 0;
    case QStyle::SC_TitleBarCloseButton:
        return (titleBar->titleBarFlags & Qt::WindowCloseButtonHint) != 0;
    default:
        return false;
    }
}

void drawTrafficLight(QPainter *painter,
                      const QRectF &rect,
                      const QColor &fill,
                      const QColor &rim)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QPainterPath path = smoothRoundedRectPath(rect, rect.width() / 2.0, kSquircleSmoothing);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, fill);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(rim, 0.75));
    painter->drawPath(path);

    painter->restore();
}

} // namespace

int titleBarPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);
    switch (metric) {
    case QStyle::PM_TitleBarHeight:
        handled = true;
        return kTitleBarHeight;
    case QStyle::PM_TitleBarButtonSize:
    case QStyle::PM_TitleBarButtonIconSize:
        handled = true;
        return kWindowControlSize;
    default:
        handled = false;
        return 0;
    }
}

QRect titleBarSubControlRect(const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             bool &handled)
{
    const auto *titleBar = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
    if (titleBar == nullptr) {
        handled = false;
        return {};
    }

    handled = true;
    const QRect rect = titleBar->rect;

    switch (subControl) {
    case QStyle::SC_TitleBarCloseButton:
        return hasControl(titleBar, subControl) ? controlRect(rect, 0) : QRect();
    case QStyle::SC_TitleBarMinButton:
        return hasControl(titleBar, subControl) ? controlRect(rect, 1) : QRect();
    case QStyle::SC_TitleBarMaxButton:
    case QStyle::SC_TitleBarNormalButton:
        return hasControl(titleBar, QStyle::SC_TitleBarMaxButton)
            ? controlRect(rect, 2)
            : QRect();
    case QStyle::SC_TitleBarLabel: {
        const int left = rect.left() + kWindowControlMargin
            + 3 * (kWindowControlSize + kWindowControlGap);
        return QRect(left, rect.top(), qMax(0, rect.right() - left + 1), rect.height());
    }
    case QStyle::SC_TitleBarSysMenu:
        return QRect();
    default:
        handled = false;
        return {};
    }
}

QStyle::SubControl titleBarHitTest(const QStyleOptionComplex *option,
                                   const QPoint &pos,
                                   bool &handled)
{
    const auto *titleBar = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
    if (titleBar == nullptr) {
        handled = false;
        return QStyle::SC_None;
    }

    handled = true;
    constexpr QStyle::SubControl order[] = {
        QStyle::SC_TitleBarCloseButton,
        QStyle::SC_TitleBarMinButton,
        QStyle::SC_TitleBarMaxButton,
        QStyle::SC_TitleBarNormalButton,
        QStyle::SC_TitleBarLabel,
    };

    for (const QStyle::SubControl control : order) {
        bool subHandled = false;
        const QRect r = titleBarSubControlRect(titleBar, control, subHandled);
        if (subHandled && r.isValid() && r.contains(pos)) {
            return control;
        }
    }
    return QStyle::SC_None;
}

void drawTitleBar(const QStyleOptionComplex *option, QPainter *painter)
{
    const auto *titleBar = qstyleoption_cast<const QStyleOptionTitleBar *>(option);
    if (titleBar == nullptr || painter == nullptr) {
        return;
    }

    const bool dark = isDarkPalette(titleBar->palette);
    const bool active = (titleBar->state & QStyle::State_Active) != 0;
    const QRectF rect = QRectF(titleBar->rect).adjusted(0.5, 0.5, -0.5, 0.0);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Panel: rounded top, square bottom, hairline border on top/left/right.
    QPainterPath panel;
    const qreal radius = qMin<qreal>(kTitleRadius, rect.height() / 2.0);
    panel.moveTo(rect.left(), rect.bottom());
    panel.lineTo(rect.left(), rect.top() + radius);
    panel.arcTo(QRectF(rect.left(), rect.top(), 2 * radius, 2 * radius), 180.0, -90.0);
    panel.lineTo(rect.right() - radius, rect.top());
    panel.arcTo(QRectF(rect.right() - 2 * radius, rect.top(), 2 * radius, 2 * radius), 90.0, -90.0);
    panel.lineTo(rect.right(), rect.bottom());

    painter->setPen(QPen(dark ? withAlpha(QColor(Qt::white), 0.12)
                              : QColor(60, 60, 67, qRound(0.12 * 255.0)),
                         1.0));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(panel);

    // Traffic lights: close, minimize, zoom (macOS order and colors).
    const QColor inactiveFill = dark ? QColor(0x3A, 0x3A, 0x3A)
                                     : QColor(108, 118, 128, 13);
    const QColor inactiveRim = dark ? QColor(0x99, 0x99, 0x99, 90)
                                    : QColor(0, 0, 0, qRound(0.2 * 255.0));

    const QColor close = active
        ? (dark ? QColor(0xF0, 0x6E, 0x6A) : QColor(0xFA, 0x98, 0x91))
        : inactiveFill;
    const QColor minimize = active
        ? (dark ? QColor(0xFF, 0xCD, 0x30) : QColor(0xFF, 0xDA, 0x66))
        : inactiveFill;
    const QColor zoom = active
        ? (dark ? QColor(0x58, 0xC7, 0x3B) : QColor(0xAD, 0xE3, 0x92))
        : inactiveFill;

    const QRect closeRect = controlRect(titleBar->rect, 0);
    const QRect minRect = controlRect(titleBar->rect, 1);
    const QRect maxRect = controlRect(titleBar->rect, 2);

    if (hasControl(titleBar, QStyle::SC_TitleBarCloseButton)) {
        drawTrafficLight(painter, closeRect, close,
                         active ? inactiveRim : inactiveRim);
    }
    if (hasControl(titleBar, QStyle::SC_TitleBarMinButton)) {
        drawTrafficLight(painter, minRect, minimize, inactiveRim);
    }
    if (hasControl(titleBar, QStyle::SC_TitleBarMaxButton)) {
        drawTrafficLight(painter, maxRect, zoom, inactiveRim);
    }

    // Title.
    if (!titleBar->text.isEmpty()) {
        bool labelHandled = false;
        const QRect labelRect = titleBarSubControlRect(titleBar, QStyle::SC_TitleBarLabel, labelHandled);
        if (labelHandled && !labelRect.isEmpty()) {
            const QFont font = titleFont();
            const QFontMetrics fm(font);
            const QString text = fm.elidedText(titleBar->text, Qt::ElideRight,
                                              qMax(0, labelRect.width() - 8));
            painter->setFont(font);
            painter->setPen(titleInk(titleBar));
            painter->drawText(labelRect.adjusted(4, 0, -4, 0),
                              Qt::AlignCenter | Qt::TextSingleLine,
                              text);
        }
    }

    painter->restore();
}

int dockWidgetPixelMetric(QStyle::PixelMetric metric, bool &handled)
{
    switch (metric) {
    case QStyle::PM_DockWidgetTitleMargin:
        handled = true;
        return 8;
    case QStyle::PM_DockWidgetTitleBarButtonMargin:
        handled = true;
        return 2;
    default:
        // PM_DockWidgetFrameWidth / SeparatorExtent / HandleExtent are left to
        // the base style: the reference does not specify QDockWidget chrome,
        // and overriding them changes application layouts (e.g. Dolphin's
        // sidebar separator, which Breeze draws at 1px).
        handled = false;
        return 0;
    }
}

void drawDockWidgetTitle(const QStyleOption *option, QPainter *painter)
{
    const auto *dock = qstyleoption_cast<const QStyleOptionDockWidget *>(option);
    if (dock == nullptr || painter == nullptr) {
        return;
    }

    painter->save();
    painter->setFont(titleFont());
    painter->setPen(titleInk(dock));

    const QRect rect = dock->rect;
    if (dock->verticalTitleBar) {
        painter->translate(rect.left(), rect.top());
        painter->rotate(-90.0);
        painter->drawText(QRect(0, 0, rect.height(), rect.width()),
                          Qt::AlignCenter | Qt::TextSingleLine,
                          dock->title);
    } else {
        painter->drawText(rect, Qt::AlignCenter | Qt::TextSingleLine, dock->title);
    }

    painter->restore();
}

void drawDockWidgetFrame(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);
    const QRectF rect = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = qMin<qreal>(15.0, qMin(rect.width(), rect.height()) / 2.0);
    const QPainterPath path = smoothRoundedRectPath(rect, radius, kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(dark ? withAlpha(QColor(Qt::white), 0.12)
                              : QColor(60, 60, 67, qRound(0.12 * 255.0)),
                         1.0));
    painter->drawPath(path);
    painter->restore();
}

} // namespace davey::controls
