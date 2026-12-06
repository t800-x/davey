#pragma once

#include <QColor>
#include <QPainterPath>
#include <QRectF>
#include <QtGlobal>

#include <vector>

class QImage;
class QPalette;

namespace davey::style {

inline constexpr qreal kSquircleSmoothing = 0.6;

QColor withAlpha(QColor color, qreal alpha);
bool isDarkPalette(const QPalette &palette);
QPainterPath smoothRoundedRectPath(const QRectF &rect,
                                   qreal radius,
                                   qreal smoothing = kSquircleSmoothing);
std::vector<float> separableGaussianBlurAlpha(const QImage &maskImage, qreal sigma);

} // namespace davey::style
