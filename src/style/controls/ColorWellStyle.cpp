#include "style/controls/ColorWellStyle.h"
#include "style/StyleHelpers.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleOption>
#include <QVariant>
#include <QWidget>

namespace davey::controls {

namespace {

using style::accentColor;
using style::compositeOver;
using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;
using style::withAlpha;

// color-wells.md, per tier (outer / swatch, swatch inset 3px):
//   1 Mn: 32x16 / 26x10      2 Sm: 40x20 / 34x14
//   3 Rg: 48x24 / 42x18      4 Lg: 56x28 / 50x22
//   5 XL: 72x36 / 66x30
// Outer fill: idle rgba(0,0,0,0.08) light / rgba(255,255,255,0.07) dark,
// selected accent + 0.06 overlay, disabled 0.04.
// Swatch: 1px rgba(0,0,0,0.1) border, pill shaped.
struct ColorWellMetrics {
    int width;
    int height;
};

constexpr ColorWellMetrics kMiniWell {32, 16};
constexpr ColorWellMetrics kSmallWell {40, 20};
constexpr ColorWellMetrics kRegularWell {48, 24};
constexpr ColorWellMetrics kLargeWell {56, 28};
constexpr ColorWellMetrics kExtraLargeWell {72, 36};
constexpr int kWellInset = 3;

const ColorWellMetrics &metricsForHeight(int height)
{
    if (height >= 32) {
        return kExtraLargeWell;
    }
    if (height >= 26) {
        return kLargeWell;
    }
    if (height >= 22) {
        return kRegularWell;
    }
    if (height >= 18) {
        return kSmallWell;
    }
    return kMiniWell;
}

const ColorWellMetrics &metricsFor(const QStyleOption *option, const QWidget *widget)
{
    Q_UNUSED(option);
    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return kMiniWell;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return kSmallWell;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return metricsForHeight(value.toInt() == 1 ? 16
                                       : value.toInt() == 2 ? 20
                                       : value.toInt() == 4 ? 28
                                       : value.toInt() == 5 ? 36
                                                           : 24);
            }
            const QString tier = value.toString().trimmed().toLower();
            if (tier == QLatin1String("mini") || tier == QLatin1String("mn")) {
                return kMiniWell;
            }
            if (tier == QLatin1String("small") || tier == QLatin1String("sm")) {
                return kSmallWell;
            }
            if (tier == QLatin1String("large") || tier == QLatin1String("lg")) {
                return kLargeWell;
            }
            if (tier == QLatin1String("xl")) {
                return kExtraLargeWell;
            }
        }
    }
    return kRegularWell;
}

QColor swatchColor(const QWidget *widget, const QPalette &palette)
{
    if (widget != nullptr) {
        for (const char *name : {"color", "swatchColor", "daveyColor"}) {
            const QVariant value = widget->property(name);
            if (value.canConvert<QColor>()) {
                const QColor color = value.value<QColor>();
                if (color.isValid()) {
                    return color;
                }
            }
        }
    }
    return accentColor(palette);
}

QColor wellFill(const QStyleOption *option, bool selected)
{
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool pressed = enabled && (option->state & QStyle::State_Sunken) != 0;
    const QColor overlay = style::overlayColor(option->palette);

    if (!enabled) {
        return withAlpha(overlay, 0.04);
    }
    if (selected) {
        QColor accent = accentColor(option->palette);
        if (pressed) {
            accent = compositeOver(accent, withAlpha(overlay, 0.16));
            return accent;
        }
        return compositeOver(accent, withAlpha(overlay, 0.06));
    }
    if (pressed) {
        return withAlpha(overlay, 0.16);
    }
    return withAlpha(overlay, dark ? 0.07 : 0.08);
}

void paintWell(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    const ColorWellMetrics &m = metricsFor(option, widget);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool selected = (option->state & QStyle::State_On) != 0
        || (option->state & QStyle::State_Selected) != 0;

    const QSize wellSize(qMin(m.width, option->rect.width()),
                         qMin(m.height, option->rect.height()));
    const QRect outerRect(option->rect.x() + (option->rect.width() - wellSize.width()) / 2,
                          option->rect.y() + (option->rect.height() - wellSize.height()) / 2,
                          wellSize.width(),
                          wellSize.height());
    if (outerRect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF outerF(outerRect);
    const qreal outerRadius = qMin(outerF.width(), outerF.height()) / 2.0;
    painter->setPen(Qt::NoPen);
    painter->fillPath(smoothRoundedRectPath(outerF, outerRadius, kSquircleSmoothing),
                      wellFill(option, selected));

    const QRectF swatchRect = outerF.adjusted(kWellInset, kWellInset,
                                             -kWellInset, -kWellInset);
    if (swatchRect.width() > 0.0 && swatchRect.height() > 0.0) {
        painter->setOpacity(enabled ? 1.0 : 0.5);
        const qreal swatchRadius = qMin(swatchRect.width(), swatchRect.height()) / 2.0;
        const QPainterPath swatchPath =
            smoothRoundedRectPath(swatchRect, swatchRadius, kSquircleSmoothing);
        painter->fillPath(swatchPath, swatchColor(widget, option->palette));
        painter->setOpacity(1.0);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(style::overlayColor(option->palette), 0.1), 1.0));
        painter->drawPath(swatchPath);
    }

    if ((option->state & QStyle::State_HasFocus)
        && (option->state & QStyle::State_KeyboardFocusChange)) {
        const QRectF ring = outerF.adjusted(-2.0, -2.0, 2.0, 2.0);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(option->palette), 0.75), 1.5));
        painter->drawPath(smoothRoundedRectPath(
            ring, qMin(ring.width(), ring.height()) / 2.0, kSquircleSmoothing));
    }

    painter->restore();
}

} // namespace

bool isColorWellWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("colorWell").toBool() || widget->property("daveyColorWell").toBool()) {
        return true;
    }
    const QString kind = widget->property("controlStyle").toString().trimmed().toLower();
    return kind == QLatin1String("colorwell") || kind == QLatin1String("color-well");
}

QSize colorWellSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                const QWidget *widget,
                                bool &handled)
{
    if (!isColorWellWidget(widget)) {
        handled = false;
        return size;
    }

    const ColorWellMetrics &m = metricsFor(option, widget);
    handled = true;
    return QSize(m.width, m.height);
}

bool drawColorWell(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isColorWellWidget(widget)) {
        return false;
    }
    paintWell(option, painter, widget);
    return true;
}

bool drawColorWellLabel(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    if (option == nullptr || painter == nullptr || !isColorWellWidget(widget)) {
        return false;
    }
    // The swatch is the label; there is no text.
    paintWell(option, painter, widget);
    return true;
}

} // namespace davey::controls
