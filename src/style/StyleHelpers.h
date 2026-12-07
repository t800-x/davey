#pragma once

#include <QColor>
#include <QPainterPath>
#include <QRectF>
#include <QtGlobal>

#include <vector>

class QImage;
class QPalette;
class QWidget;

namespace davey::style {

inline constexpr qreal kSquircleSmoothing = 0.6;

QColor withAlpha(QColor color, qreal alpha);
QColor compositeOver(const QColor &dst, const QColor &src);
QColor accentColor(const QPalette &palette);
QColor onAccentColor(const QPalette &palette);
bool isDarkPalette(const QPalette &palette);
bool isOverGlassSurface(const QWidget *widget);
QPainterPath smoothRoundedRectPath(const QRectF &rect,
                                   qreal radius,
                                   qreal smoothing = kSquircleSmoothing);
std::vector<float> separableGaussianBlurAlpha(const QImage &maskImage, qreal sigma);

} // namespace davey::style
