#pragma once

#include <QColor>
#include <QPainterPath>
#include <QPalette>
#include <QRectF>
#include <QtGlobal>

#include <vector>

class QImage;
class QWidget;

namespace davey::style {

inline constexpr qreal kSquircleSmoothing = 0.6;

QColor withAlpha(QColor color, qreal alpha);
QColor compositeOver(const QColor &dst, const QColor &src);

// System-provided colors. `systemColor` returns a role from the active color
// group, falling back to the current group; `overlayColor` is the neutral
// ink used to lighten/darken surfaces (window text: white on dark themes,
// black on light themes). Only alpha values are ever hardcoded.
QColor systemColor(const QPalette &palette, QPalette::ColorRole role);
QColor overlayColor(const QPalette &palette);
QColor accentColor(const QPalette &palette);
QColor onAccentColor(const QPalette &palette);
bool isDarkPalette(const QPalette &palette);
bool isOverGlassSurface(const QWidget *widget);
QPainterPath smoothRoundedRectPath(const QRectF &rect,
                                   qreal radius,
                                   qreal smoothing = kSquircleSmoothing);
std::vector<float> separableGaussianBlurAlpha(const QImage &maskImage, qreal sigma);

} // namespace davey::style
