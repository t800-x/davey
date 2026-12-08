#include "style/controls/ProgressStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QMetaObject>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPointer>
#include <QProgressBar>
#include <QStyleOptionProgressBar>
#include <QTimer>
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
using style::overlayColor;
using style::smoothRoundedRectPath;
using style::systemColor;
using style::withAlpha;

enum class ProgressTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// progress-indicators.md
//   Linear: 6px thick for Mn/Sm, 10px for Rg/Lg/XL. The 10px track read as
//   too heavy in practice, so every tier now uses the 6px thickness.
//   Circular: 16x16 for Sm, 32x32 for Rg (5px ring thickness).
struct ProgressMetrics {
    int linearThickness;
    int circularSide;
    int labelPixelSize;
};

constexpr ProgressMetrics kMiniProgress {6, 16, 10};
constexpr ProgressMetrics kSmallProgress {6, 16, 11};
constexpr ProgressMetrics kRegularProgress {6, 32, 13};
constexpr ProgressMetrics kLargeProgress {6, 32, 13};
constexpr ProgressMetrics kExtraLargeProgress {6, 32, 13};

const ProgressMetrics &metricsFor(ProgressTier tier)
{
    switch (tier) {
    case ProgressTier::Mini:
        return kMiniProgress;
    case ProgressTier::Small:
        return kSmallProgress;
    case ProgressTier::Large:
        return kLargeProgress;
    case ProgressTier::ExtraLarge:
        return kExtraLargeProgress;
    case ProgressTier::Regular:
    default:
        return kRegularProgress;
    }
}

ProgressTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return ProgressTier::Mini;
    case 2:
        return ProgressTier::Small;
    case 3:
        return ProgressTier::Regular;
    case 4:
        return ProgressTier::Large;
    case 5:
        return ProgressTier::ExtraLarge;
    default:
        return ProgressTier::Regular;
    }
}

bool tierFromString(const QString &value, ProgressTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = ProgressTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = ProgressTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = ProgressTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = ProgressTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = ProgressTier::ExtraLarge;
        return true;
    }
    return false;
}

ProgressTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return ProgressTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return ProgressTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return ProgressTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return ProgressTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return ProgressTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            ProgressTier tier = ProgressTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return ProgressTier::Regular;
}

bool isCircular(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("circular").toBool() || widget->property("daveyCircular").toBool()) {
        return true;
    }
    const QString kind = widget->property("progressStyle").toString().trimmed().toLower();
    return kind == QLatin1String("circular") || kind == QLatin1String("spinner");
}

qreal busyPhase()
{
    // 1.5s loop, shared by the linear indeterminate segment and the
    // circular spinner.
    const qint64 ms = QDateTime::currentMSecsSinceEpoch();
    return static_cast<qreal>(ms % 1500) / 1500.0;
}

struct ProgressAnimation {
    QPointer<QTimer> timer;
    QList<QMetaObject::Connection> connections;
};

QHash<const QProgressBar *, ProgressAnimation> &animations()
{
    static QHash<const QProgressBar *, ProgressAnimation> s_animations;
    return s_animations;
}

QColor progressFillColor(const QStyleOption *option, bool overGlass, bool circular)
{
    const bool dark = isDarkPalette(option->palette);
    const bool active = (option->state & QStyle::State_Active) != 0;
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;

    const QColor overlay = overlayColor(option->palette);
    if (!active || !enabled) {
        return withAlpha(overlay, dark ? 0.25 : 0.10);
    }

    QColor accent = accentColor(option->palette);
    if (overGlass) {
        accent = compositeOver(accent, withAlpha(overlay, dark ? 0.06 : 0.08));
    }
    Q_UNUSED(circular);
    return accent;
}

QColor progressTrackColor(const QStyleOption *option)
{
    const bool dark = isDarkPalette(option->palette);
    const QColor overlay = overlayColor(option->palette);
    return withAlpha(overlay, dark ? 0.08 : 0.06);
}

void drawTrackOutline(const QStyleOption *option, QPainter *painter, const QPainterPath &path)
{
    const bool dark = isDarkPalette(option->palette);
    const QColor overlay = overlayColor(option->palette);
    painter->save();
    painter->setBrush(Qt::NoBrush);
    if (dark) {
        // border:0.5px@1 hairline
        painter->setPen(QPen(withAlpha(overlay, 0.04), 0.5));
    } else {
        // inner_shadow:(0,0) b=0.75 sp=0.25
        painter->setPen(QPen(withAlpha(overlay, 0.07), 0.75));
    }
    painter->drawPath(path);
    painter->restore();
}

void drawCircularProgress(const QStyleOption *option,
                          QPainter *painter,
                          const QWidget *widget,
                          const ProgressMetrics &metrics)
{
    const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
    if (bar == nullptr) {
        return;
    }
    Q_UNUSED(metrics);

    const bool dark = isDarkPalette(option->palette);
    const bool active = (option->state & QStyle::State_Active) != 0;
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool overGlass = isOverGlassSurface(widget);
    const bool busy = bar->minimum == bar->maximum;

    const QRectF bounds(option->rect);
    const qreal side = qMin(bounds.width(), bounds.height());
    if (side <= 2.0) {
        return;
    }
    const QRectF square(bounds.center().x() - side / 2.0,
                        bounds.center().y() - side / 2.0,
                        side,
                        side);
    const qreal thickness = qMin<qreal>(5.0, side / 2.0 - 1.0);
    const QRectF ringRect = square.adjusted(thickness / 2.0,
                                           thickness / 2.0,
                                           -thickness / 2.0,
                                           -thickness / 2.0);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (!active || !enabled) {
        painter->setOpacity(0.5);
    }

    const QColor track = withAlpha(overlayColor(option->palette), dark ? 0.08 : 0.06);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(track, thickness, Qt::SolidLine, Qt::FlatCap));
    painter->drawEllipse(ringRect);

    if (busy) {
        // 8 spokes, 4x10 at Rg (2x5 at Sm), alphas from the reference:
        // leading 0.55, then 0.48 0.41 0.34 0.27 0.20 0.13 0.06.
        static constexpr qreal kSpokeAlpha[8] = {0.55, 0.48, 0.41, 0.34, 0.27, 0.20, 0.13, 0.06};
        const QColor ink = (active && enabled)
            ? progressFillColor(option, overGlass, true)
            : withAlpha(overlayColor(option->palette), dark ? 0.25 : 0.1);

        const qreal scale = side / 32.0;
        const qreal spokeW = qMax<qreal>(1.0, 4.0 * scale);
        const qreal spokeH = qMax<qreal>(2.0, 10.0 * scale);
        const qreal orbit = side / 2.0 - spokeH / 2.0;
        const qreal rotation = busyPhase() * 360.0;

        painter->translate(square.center());
        painter->rotate(rotation);
        painter->setPen(Qt::NoPen);
        for (int i = 0; i < 8; ++i) {
            QColor color = ink;
            color.setAlphaF(color.alphaF() * kSpokeAlpha[i]);
            painter->setBrush(color);
            const QRectF spoke(-spokeW / 2.0, -orbit, spokeW, spokeH);
            painter->drawPath(smoothRoundedRectPath(spoke, spokeW / 2.0, kSquircleSmoothing));
            painter->rotate(45.0);
        }
    } else {
        const qint64 range = static_cast<qint64>(bar->maximum) - static_cast<qint64>(bar->minimum);
        const qreal fraction = range > 0
            ? qBound<qreal>(0.0,
                            static_cast<qreal>(static_cast<qint64>(bar->progress)
                                               - static_cast<qint64>(bar->minimum))
                                / static_cast<qreal>(range),
                            1.0)
            : 0.0;

        const QColor fill = progressFillColor(option, overGlass, true);
        if (fraction >= 0.999) {
            painter->setPen(QPen(fill, thickness, Qt::SolidLine, Qt::FlatCap));
            painter->drawEllipse(ringRect);
        } else if (fraction > 0.0) {
            const qreal sweep = -360.0 * fraction;
            QPainterPath arc;
            arc.arcMoveTo(ringRect, 90.0);
            arc.arcTo(ringRect, 90.0, sweep);
            painter->setPen(QPen(fill, thickness, Qt::SolidLine, Qt::FlatCap));
            painter->drawPath(arc);

            // 5x5 end caps (scaled with the indicator).
            const qreal cap = thickness;
            const QPointF start(square.center().x(), square.top() + thickness / 2.0);
            const qreal endAngle = qDegreesToRadians(90.0 + sweep);
            const QPointF end(square.center().x() + qCos(endAngle) * ringRect.width() / 2.0,
                              square.center().y() - qSin(endAngle) * ringRect.height() / 2.0);
            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawEllipse(start, cap / 2.0, cap / 2.0);
            painter->drawEllipse(end, cap / 2.0, cap / 2.0);
        }
    }

    painter->restore();
}

} // namespace

void polishProgressBar(QProgressBar *progressBar)
{
    if (progressBar == nullptr) {
        return;
    }

    ProgressAnimation &entry = animations()[progressBar];
    if (!entry.timer) {
        entry.timer = new QTimer(progressBar);
        entry.timer->setInterval(16);
        QObject::connect(entry.timer, &QTimer::timeout, progressBar, [progressBar]() {
            if (progressBar->minimum() == progressBar->maximum()) {
                progressBar->update();
            }
        });
        entry.timer->start();
    }
    if (entry.connections.isEmpty()) {
        entry.connections.append(QObject::connect(progressBar, &QObject::destroyed, [progressBar]() {
            animations().remove(progressBar);
        }));
    }
}

void unpolishProgressBar(QProgressBar *progressBar)
{
    if (progressBar == nullptr) {
        return;
    }

    auto it = animations().find(progressBar);
    if (it == animations().end()) {
        return;
    }

    for (const QMetaObject::Connection &connection : std::as_const(it->connections)) {
        QObject::disconnect(connection);
    }
    if (it->timer) {
        it->timer->stop();
        delete it->timer;
        it->timer = nullptr;
    }
    animations().erase(it);
}

int progressBarPixelMetric(QStyle::PixelMetric metric,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled)
{
    const ProgressMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_ProgressBarChunkWidth:
        handled = true;
        return m.linearThickness;
    default:
        handled = false;
        return 0;
    }
}

QSize progressBarSizeFromContents(const QStyleOption *option,
                                  const QSize &size,
                                  const QWidget *widget,
                                  bool &handled)
{
    if (qstyleoption_cast<const QStyleOptionProgressBar *>(option) == nullptr) {
        handled = false;
        return size;
    }

    const ProgressMetrics &m = metricsFor(resolveTier(option, widget));
    handled = true;

    if (isCircular(widget)) {
        return QSize(m.circularSide, m.circularSide);
    }

    if ((option->state & QStyle::State_Horizontal) != 0) {
        return QSize(qMax(size.width(), 140), m.linearThickness);
    }
    return QSize(m.linearThickness, qMax(size.height(), 140));
}

QRect progressBarSubElementRect(const QStyleOption *option,
                                QStyle::SubElement element,
                                const QWidget *widget,
                                bool &handled)
{
    Q_UNUSED(widget);
    if (option == nullptr) {
        handled = false;
        return {};
    }

    switch (element) {
    case QStyle::SE_ProgressBarGroove:
    case QStyle::SE_ProgressBarContents:
    case QStyle::SE_ProgressBarLabel:
        handled = true;
        return option->rect;
    default:
        handled = false;
        return {};
    }
}

void drawProgressBarGroove(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const QRectF rect(option->rect);
    const qreal radius = qMin(rect.width(), rect.height()) / 2.0;
    const QPainterPath path = smoothRoundedRectPath(rect, radius, kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, progressTrackColor(option));
    drawTrackOutline(option, painter, path);
    painter->restore();
}

void drawProgressBarContents(const QStyleOption *option, QPainter *painter, const QWidget *widget)
{
    const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
    if (bar == nullptr || painter == nullptr || bar->rect.isEmpty()) {
        return;
    }

    const bool horizontal = (bar->state & QStyle::State_Horizontal) != 0;
    const bool active = (bar->state & QStyle::State_Active) != 0;
    const bool enabled = (bar->state & QStyle::State_Enabled) != 0;
    const bool overGlass = isOverGlassSurface(widget);

    const QRectF rect(bar->rect);
    const qreal radius = qMin(rect.width(), rect.height()) / 2.0;
    const QColor fill = progressFillColor(bar, overGlass || !active || !enabled, false);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    if (bar->minimum == bar->maximum) {
        // Indeterminate: 60% wide segment, gradient-masked (solid on the
        // trailing edge), moving along the track.
        const qreal span = horizontal ? rect.width() : rect.height();
        const qreal segment = span * 0.6;
        const qreal phase = busyPhase();
        const qreal start = phase * (span + segment) - segment;
        const QRectF segmentRect = horizontal
            ? QRectF(rect.left() + start, rect.top(), segment, rect.height())
            : QRectF(rect.left(), rect.top() + start, rect.width(), segment);

        QLinearGradient gradient(segmentRect.topLeft(), segmentRect.topRight());
        if (!horizontal) {
            gradient = QLinearGradient(segmentRect.bottomLeft(), segmentRect.topLeft());
        }
        gradient.setColorAt(0.0, withAlpha(fill, 0.0));
        gradient.setColorAt(1.0, fill);

        // Clip to the track so the moving segment keeps the track's rounded
        // ends instead of being cut square at the widget edges.
        painter->save();
        painter->setClipPath(smoothRoundedRectPath(rect, radius, kSquircleSmoothing));
        painter->setBrush(gradient);
        painter->drawPath(smoothRoundedRectPath(segmentRect, radius, kSquircleSmoothing));
        painter->restore();
        painter->restore();
        return;
    }

    const qint64 range = static_cast<qint64>(bar->maximum) - static_cast<qint64>(bar->minimum);
    const qint64 value = static_cast<qint64>(bar->progress) - static_cast<qint64>(bar->minimum);
    const qreal fraction = range > 0
        ? qBound<qreal>(0.0, static_cast<qreal>(value) / static_cast<qreal>(range), 1.0)
        : 0.0;

    const qreal minimumChunk = horizontal ? rect.height() : rect.width();
    QRectF fillRect;
    if (horizontal) {
        const qreal width = qMax(minimumChunk, rect.width() * fraction);
        if (bar->invertedAppearance) {
            fillRect = QRectF(rect.right() - width + 1.0, rect.top(), width, rect.height());
        } else {
            fillRect = QRectF(rect.left(), rect.top(), width, rect.height());
        }
    } else {
        const qreal height = qMax(minimumChunk, rect.height() * fraction);
        if (bar->bottomToTop) {
            fillRect = QRectF(rect.left(), rect.top(), rect.width(), height);
        } else {
            fillRect = QRectF(rect.left(), rect.bottom() - height + 1.0, rect.width(), height);
        }
    }

    const qreal fillRadius = qMin(fillRect.width(), fillRect.height()) / 2.0;
    painter->setBrush(fill);
    painter->drawPath(smoothRoundedRectPath(fillRect, fillRadius, kSquircleSmoothing));

    painter->restore();
}

void drawProgressBarLabel(const QStyleOption *option, QPainter *painter)
{
    const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
    if (bar == nullptr || painter == nullptr || bar->text.isEmpty()) {
        return;
    }

    const bool horizontal = (bar->state & QStyle::State_Horizontal) != 0;
    if (!horizontal) {
        return;
    }

    const bool enabled = (bar->state & QStyle::State_Enabled) != 0;
    const ProgressTier tier = resolveTier(bar, nullptr);

    QFont font = QApplication::font();
    font.setPixelSize(metricsFor(tier).labelPixelSize);
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }

    QColor ink = systemColor(bar->palette, QPalette::WindowText);
    if (!enabled) {
        ink = withAlpha(ink, 0.25);
    }

    painter->save();
    painter->setFont(font);
    painter->setPen(ink);
    painter->drawText(bar->rect,
                      Qt::AlignCenter | Qt::TextSingleLine,
                      bar->text);
    painter->restore();
}

void drawProgressBar(const QStyle *style,
                     const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget)
{
    const auto *bar = qstyleoption_cast<const QStyleOptionProgressBar *>(option);
    if (bar == nullptr || painter == nullptr) {
        return;
    }

    const ProgressMetrics &m = metricsFor(resolveTier(bar, widget));
    if (isCircular(widget)) {
        drawCircularProgress(bar, painter, widget, m);
        return;
    }

    QStyleOptionProgressBar subopt(*bar);

    bool rectHandled = false;
    subopt.rect = progressBarSubElementRect(
        bar, QStyle::SE_ProgressBarGroove, widget, rectHandled);
    drawProgressBarGroove(&subopt, painter);

    subopt.rect = progressBarSubElementRect(
        bar, QStyle::SE_ProgressBarContents, widget, rectHandled);
    drawProgressBarContents(&subopt, painter, widget);

    if (bar->textVisible) {
        subopt.rect = progressBarSubElementRect(
            bar, QStyle::SE_ProgressBarLabel, widget, rectHandled);
        drawProgressBarLabel(&subopt, painter);
    }

    Q_UNUSED(style);
}

} // namespace davey::controls
