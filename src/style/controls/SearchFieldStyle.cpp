#include "style/controls/SearchFieldStyle.h"
#include "style/StyleHelpers.h"

#include <QAction>
#include <QFocusFrame>
#include <QFontMetrics>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOptionFrame>
#include <QWidget>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// search-fields.md
// tier: height / left pad / right pad / label
//  1 Mn: 16 / 6 / 2 / 10px     2 Sm: 20 / 6 / 2.5 / 11px
//  3 Rg: 24 / 8 / 4 / 13px     4 Lg: 28 / 8 / 6 / 13px
//  5 XL: 36 / 10 / 8 / 13px
// All tiers are pill shaped. Fill: #FFFFFF light / #1E1E1E dark
// (disabled: 50% of that, overall half opacity); border 1px
// rgba(0,0,0,0.05) light / rgba(255,255,255,0.04) dark.
// Placeholder: #737373 light / #8A8A8A dark.
// Focus ring: 3.5px + 1px accent at 50% opacity.
struct SearchMetrics {
    int height;
    int leftPad;
    int rightPad;
    int iconExtent;
};

constexpr SearchMetrics kMiniSearch {16, 6, 2, 13};
constexpr SearchMetrics kSmallSearch {20, 6, 3, 14};
constexpr SearchMetrics kRegularSearch {24, 8, 4, 16};
constexpr SearchMetrics kLargeSearch {28, 8, 6, 16};
constexpr SearchMetrics kExtraLargeSearch {36, 10, 8, 18};

const SearchMetrics &metricsForHeight(int height)
{
    if (height >= 32) {
        return kExtraLargeSearch;
    }
    if (height >= 26) {
        return kLargeSearch;
    }
    if (height >= 22) {
        return kRegularSearch;
    }
    if (height >= 18) {
        return kSmallSearch;
    }
    return kMiniSearch;
}

const SearchMetrics &metricsFor(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr && option->rect.height() > 0) {
        return metricsForHeight(option->rect.height());
    }
    if (widget != nullptr && widget->height() > 0) {
        return metricsForHeight(widget->height());
    }
    return kRegularSearch;
}

bool hasAppProvidedActions(const QWidget *widget)
{
    const auto *lineEdit = qobject_cast<const QLineEdit *>(widget);
    return lineEdit != nullptr && !lineEdit->actions().isEmpty();
}

bool drawsOwnMagnifier(const QWidget *widget)
{
    return isSearchField(widget) && !hasAppProvidedActions(widget);
}

void drawMagnifier(QPainter *painter, const QRectF &rect, const QColor &color)
{
    if (rect.width() < 6.0 || rect.height() < 6.0) {
        return;
    }
    const qreal side = qMin(rect.width(), rect.height()) * 0.55;
    const QRectF glass(rect.center().x() - side / 2.0 - 1.0,
                       rect.center().y() - side / 2.0 - 1.0,
                       side,
                       side);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawEllipse(glass);
    painter->drawLine(QPointF(glass.right() - 1.0, glass.bottom() - 1.0),
                      QPointF(glass.right() + 3.0, glass.bottom() + 3.0));
    painter->restore();
}

} // namespace

bool isSearchField(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("searchField").toBool()
        || widget->property("daveySearchField").toBool()
        || widget->property("isSearchField").toBool()) {
        return true;
    }
    const QString kind = widget->property("textFieldStyle").toString().trimmed().toLower();
    if (kind == QLatin1String("search")) {
        return true;
    }
    return widget->objectName().contains(QLatin1String("search"), Qt::CaseInsensitive);
}

int searchFieldPixelMetric(QStyle::PixelMetric metric,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled)
{
    if (!isSearchField(widget)) {
        handled = false;
        return 0;
    }

    const SearchMetrics &m = metricsFor(option, widget);
    switch (metric) {
    case QStyle::PM_DefaultFrameWidth:
        handled = true;
        return 1;
    case QStyle::PM_FocusFrameHMargin:
    case QStyle::PM_FocusFrameVMargin:
        handled = true;
        return 8;
    case QStyle::PM_LineEditIconSize:
        handled = true;
        return m.iconExtent;
    case QStyle::PM_LineEditIconMargin:
        handled = true;
        return 2;
    default:
        handled = false;
        return 0;
    }
}

QRect searchFieldSubElementRect(QStyle::SubElement element,
                                const QStyleOption *option,
                                const QWidget *widget,
                                bool &handled)
{
    if (element != QStyle::SE_LineEditContents || !isSearchField(widget) || option == nullptr) {
        handled = false;
        return {};
    }

    const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (frame == nullptr || frame->lineWidth <= 0) {
        handled = false;
        return {};
    }

    const SearchMetrics &m = metricsFor(option, widget);
    const int leading = drawsOwnMagnifier(widget) ? (m.iconExtent + 2) : 0;
    const QRect contents = frame->rect.adjusted(m.leftPad + leading, 1,
                                               -m.rightPad, -1);

    handled = true;
    return QStyle::visualRect(frame->direction, frame->rect, contents);
}

bool drawSearchFieldPanel(const QStyleOption *option,
                          QPainter *painter,
                          const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isSearchField(widget)) {
        return false;
    }

    const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (frame == nullptr) {
        return false;
    }

    const QRectF bounds(frame->rect);
    if (bounds.width() <= 2.0 || bounds.height() <= 2.0) {
        return true;
    }

    const bool enabled = (frame->state & QStyle::State_Enabled) != 0;
    const bool dark = isDarkPalette(frame->palette);
    const SearchMetrics &m = metricsFor(option, widget);

    QColor fill = dark ? QColor(0x1E, 0x1E, 0x1E) : QColor(Qt::white);
    if (!enabled) {
        fill = dark ? QColor(30, 30, 30, qRound(0.5 * 255.0))
                    : QColor(255, 255, 255, qRound(0.5 * 255.0));
        fill.setAlphaF(fill.alphaF() * 0.5);
    }

    const QColor border = dark
        ? QColor(255, 255, 255, qRound(0.04 * (enabled ? 1.0 : 0.5) * 255.0))
        : QColor(0, 0, 0, qRound((enabled ? 0.05 : 0.04) * 255.0));

    const qreal radius = bounds.height() / 2.0;
    const QRectF fillRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal innerRadius = qMax<qreal>(0.0, radius - 1.0);

    const QPainterPath outerPath = smoothRoundedRectPath(bounds, radius, kSquircleSmoothing);
    const QPainterPath fillPath = smoothRoundedRectPath(fillRect, innerRadius, kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->fillPath(fillPath, fill);

    QPainterPath borderBand;
    borderBand.setFillRule(Qt::OddEvenFill);
    borderBand.addPath(outerPath);
    borderBand.addPath(fillPath);
    painter->fillPath(borderBand, border);

    if (drawsOwnMagnifier(widget)) {
        const QRectF symbolRect(bounds.left() + m.leftPad - 1.0,
                                bounds.top(),
                                m.iconExtent,
                                bounds.height());
        const QColor ink = !enabled
            ? withAlpha(dark ? QColor(Qt::white) : QColor(Qt::black), 0.25)
            : (dark ? withAlpha(QColor(Qt::white), 0.96) : QColor(0x36, 0x36, 0x36));
        drawMagnifier(painter, symbolRect, ink);
    }

    painter->restore();
    return true;
}

bool drawSearchFieldFocusFrame(const QStyle *style,
                               const QStyleOption *option,
                               QPainter *painter,
                               const QWidget *widget)
{
    Q_UNUSED(style);
    Q_UNUSED(widget);
    if (option == nullptr || painter == nullptr) {
        return false;
    }

    const auto *focusFrame = qobject_cast<const QFocusFrame *>(option->styleObject);
    if (focusFrame == nullptr) {
        return false;
    }
    const auto *lineEdit = qobject_cast<const QLineEdit *>(focusFrame->widget());
    if (!isSearchField(lineEdit)) {
        return false;
    }

    if (!lineEdit->isVisible() || !lineEdit->isEnabled() || lineEdit->isReadOnly()) {
        return true;
    }

    const QRectF targetRect = QRectF(option->rect).adjusted(8.0, 8.0, -8.0, -8.0);
    if (targetRect.width() <= 4.0 || targetRect.height() <= 4.0) {
        return true;
    }

    const QColor accent = accentColor(lineEdit->palette());
    const qreal radius = targetRect.height() / 2.0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);

    // border:3.5px@2 accent, 1px@1 accent, opacity 0.5
    painter->setPen(QPen(withAlpha(accent, 0.5), 3.5));
    painter->drawPath(smoothRoundedRectPath(
        targetRect.adjusted(-1.75, -1.75, 1.75, 1.75), radius + 1.75, kSquircleSmoothing));
    painter->setPen(QPen(withAlpha(accent, 0.5), 1.0));
    painter->drawPath(smoothRoundedRectPath(targetRect, radius, kSquircleSmoothing));

    // Static I-beam: the blinking caret state lives in TextFieldStyle, which
    // also suppresses the native caret for this line edit.
    if (lineEdit->hasFocus()
        && lineEdit->isActiveWindow()
        && !lineEdit->hasSelectedText()
        && lineEdit->inputMask().isEmpty()) {
        const QRect cursorRect = lineEdit->inputMethodQuery(Qt::ImCursorRectangle).toRect();
        const QFontMetrics fm(lineEdit->font());
        qreal beamHeight = qMin<qreal>(fm.height(), targetRect.height() - 2.0);
        qreal beamX = targetRect.left() + 6.0;
        if (cursorRect.isValid()) {
            beamHeight = qMin<qreal>(qMax(cursorRect.height(), 4), targetRect.height() - 2.0);
            beamX = targetRect.left() + cursorRect.x();
        }
        beamX = qBound(targetRect.left() + 2.0,
                       beamX,
                       qMax(targetRect.left() + 2.0, targetRect.right() - 4.0));
        const QRectF beam(beamX,
                          targetRect.center().y() - beamHeight / 2.0,
                          2.0,
                          beamHeight);
        painter->setPen(Qt::NoPen);
        painter->fillPath(smoothRoundedRectPath(beam, 2.5, kSquircleSmoothing), accent);
    }

    painter->restore();
    return true;
}

} // namespace davey::controls
