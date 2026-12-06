#include "style/StyleHelpers.h"

#include <QImage>
#include <QPalette>
#include <QtMath>

namespace davey::style {

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(qBound(0.0, alpha, 1.0));
    return color;
}

bool isDarkPalette(const QPalette &palette)
{
    return palette.color(QPalette::Window).lightnessF() < 0.5;
}

QPainterPath smoothRoundedRectPath(const QRectF &rect, qreal radius, qreal smoothing)
{
    QPainterPath path;
    if (rect.width() <= 0.0 || rect.height() <= 0.0) {
        return path;
    }

    const qreal budget = qMin(rect.width(), rect.height()) / 2.0;
    const qreal r = qBound(0.0, radius, budget);
    if (r <= 1e-4) {
        path.addRect(rect);
        return path;
    }

    const qreal requestedS = qBound(0.0, smoothing, 1.0);
    const qreal maxS = (budget / r) - 1.0;
    const qreal effS = qBound(0.0, qMin(maxS, requestedS), 1.0);
    if (effS <= 1e-4) {
        path.addRoundedRect(rect, r, r);
        return path;
    }

    const qreal p = qMin((1.0 + effS) * r, budget);
    const qreal arcMeasure = 90.0 * (1.0 - effS);
    const qreal arcSectionLength = qSin(qDegreesToRadians(arcMeasure / 2.0)) * r * qSqrt(2.0);
    const qreal angleAlpha = (90.0 - arcMeasure) / 2.0;
    const qreal p3ToP4 = r * qTan(qDegreesToRadians(angleAlpha / 2.0));
    const qreal angleBeta = 45.0 * effS;
    const qreal c = p3ToP4 * qCos(qDegreesToRadians(angleBeta));
    const qreal d = c * qTan(qDegreesToRadians(angleBeta));
    const qreal b = qMax<qreal>(0.0, (p - arcSectionLength - c - d) / 3.0);
    const qreal a = 2.0 * b;

    const qreal left = rect.left();
    const qreal top = rect.top();
    const qreal right = rect.right();
    const qreal bottom = rect.bottom();

    path.moveTo(left + p, top);
    path.lineTo(right - p, top);

    // Top-right corner
    path.cubicTo(right - (p - a), top,
                 right - (p - a - b), top,
                 right - (d + arcSectionLength), top + d);
    if (arcMeasure > 1e-3) {
        path.arcTo(QRectF(right - 2.0 * r, top, 2.0 * r, 2.0 * r),
                   90.0 - angleAlpha, -arcMeasure);
    }
    path.cubicTo(right, top + (p - a - b),
                 right, top + (p - a),
                 right, top + p);

    path.lineTo(right, bottom - p);

    // Bottom-right corner
    path.cubicTo(right, bottom - (p - a),
                 right, bottom - (p - a - b),
                 right - d, bottom - (d + arcSectionLength));
    if (arcMeasure > 1e-3) {
        path.arcTo(QRectF(right - 2.0 * r, bottom - 2.0 * r, 2.0 * r, 2.0 * r),
                   -angleAlpha, -arcMeasure);
    }
    path.cubicTo(right - (p - a - b), bottom,
                 right - (p - a), bottom,
                 right - p, bottom);

    path.lineTo(left + p, bottom);

    // Bottom-left corner
    path.cubicTo(left + (p - a), bottom,
                 left + (p - a - b), bottom,
                 left + (d + arcSectionLength), bottom - d);
    if (arcMeasure > 1e-3) {
        path.arcTo(QRectF(left, bottom - 2.0 * r, 2.0 * r, 2.0 * r),
                   270.0 - angleAlpha, -arcMeasure);
    }
    path.cubicTo(left, bottom - (p - a - b),
                 left, bottom - (p - a),
                 left, bottom - p);

    path.lineTo(left, top + p);

    // Top-left corner
    path.cubicTo(left, top + (p - a),
                 left, top + (p - a - b),
                 left + d, top + (d + arcSectionLength));
    if (arcMeasure > 1e-3) {
        path.arcTo(QRectF(left, top, 2.0 * r, 2.0 * r),
                   180.0 - angleAlpha, -arcMeasure);
    }
    path.cubicTo(left + (p - a - b), top,
                 left + (p - a), top,
                 left + p, top);

    path.closeSubpath();
    return path;
}

std::vector<float> separableGaussianBlurAlpha(const QImage &maskImage, qreal sigma)
{
    const int w = maskImage.width();
    const int h = maskImage.height();
    std::vector<float> buf(static_cast<size_t>(w) * static_cast<size_t>(h), 0.0f);
    if (w <= 0 || h <= 0) {
        return buf;
    }

    for (int y = 0; y < h; ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(maskImage.constScanLine(y));
        for (int x = 0; x < w; ++x) {
            buf[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] =
                static_cast<float>(qAlpha(row[x])) / 255.0f;
        }
    }

    if (sigma <= 0.1) {
        return buf;
    }

    const int radius = qMax(1, qCeil(sigma * 3.0));
    const int kLen = 2 * radius + 1;
    std::vector<float> kernel(static_cast<size_t>(kLen), 0.0f);
    const double twoSigmaSq = 2.0 * sigma * sigma;
    double sum = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        const double val = qExp(-static_cast<double>(i * i) / twoSigmaSq);
        kernel[static_cast<size_t>(i + radius)] = static_cast<float>(val);
        sum += val;
    }
    const float invSum = static_cast<float>(1.0 / sum);
    for (float &k : kernel) {
        k *= invSum;
    }

    std::vector<float> tmp(static_cast<size_t>(w) * static_cast<size_t>(h), 0.0f);

    // Horizontal pass
    for (int y = 0; y < h; ++y) {
        const size_t rowOffset = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            float acc = 0.0f;
            for (int i = -radius; i <= radius; ++i) {
                const int sx = qBound(0, x + i, w - 1);
                acc += buf[rowOffset + static_cast<size_t>(sx)] * kernel[static_cast<size_t>(i + radius)];
            }
            tmp[rowOffset + static_cast<size_t>(x)] = acc;
        }
    }

    // Vertical pass
    for (int y = 0; y < h; ++y) {
        const size_t rowOffset = static_cast<size_t>(y) * static_cast<size_t>(w);
        for (int x = 0; x < w; ++x) {
            float acc = 0.0f;
            for (int i = -radius; i <= radius; ++i) {
                const int sy = qBound(0, y + i, h - 1);
                acc += tmp[static_cast<size_t>(sy) * static_cast<size_t>(w) + static_cast<size_t>(x)]
                    * kernel[static_cast<size_t>(i + radius)];
            }
            buf[rowOffset + static_cast<size_t>(x)] = acc;
        }
    }

    return buf;
}

} // namespace davey::style
