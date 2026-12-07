#include "style/StyleHelpers.h"

#include <QImage>
#include <QMenuBar>
#include <QPalette>
#include <QStatusBar>
#include <QToolBar>
#include <QVariant>
#include <QWidget>
#include <QtMath>

namespace davey::style {

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(qBound(0.0, alpha, 1.0));
    return color;
}

QColor compositeOver(const QColor &dst, const QColor &src)
{
    const qreal sa = src.alphaF();
    const qreal da = dst.alphaF();
    const qreal outA = sa + da * (1.0 - sa);
    if (outA <= 1e-6) {
        return QColor(0, 0, 0, 0);
    }

    const qreal r = (src.redF() * sa + dst.redF() * da * (1.0 - sa)) / outA;
    const qreal g = (src.greenF() * sa + dst.greenF() * da * (1.0 - sa)) / outA;
    const qreal b = (src.blueF() * sa + dst.blueF() * da * (1.0 - sa)) / outA;

    QColor out;
    out.setRgbF(qBound(0.0, r, 1.0),
                qBound(0.0, g, 1.0),
                qBound(0.0, b, 1.0),
                qBound(0.0, outA, 1.0));
    return out;
}

QColor systemColor(const QPalette &palette, QPalette::ColorRole role)
{
    QColor color = palette.color(QPalette::Active, role);
    if (!color.isValid()) {
        color = palette.color(role);
    }
    if (!color.isValid()) {
        color = QColor(Qt::black);
    }
    return color;
}

QColor overlayColor(const QPalette &palette)
{
    return systemColor(palette, QPalette::WindowText);
}

QColor accentColor(const QPalette &palette)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    const QColor accent = palette.color(QPalette::Active, QPalette::Accent);
    if (accent.isValid()) {
        return accent;
    }
#endif
    const QColor highlight = palette.color(QPalette::Active, QPalette::Highlight);
    return highlight.isValid() ? highlight : QColor(0x00, 0x88, 0xFF);
}

QColor onAccentColor(const QPalette &palette)
{
    const QColor text = palette.color(QPalette::Active, QPalette::HighlightedText);
    return text.isValid() ? text : QColor(Qt::white);
}

bool isDarkPalette(const QPalette &palette)
{
    return palette.color(QPalette::Window).lightnessF() < 0.5;
}

bool isOverGlassSurface(const QWidget *widget)
{
    const QWidget *cur = widget;
    while (cur != nullptr) {
        const QVariant explicitProp = cur->property("overGlass");
        if (explicitProp.isValid()) {
            return explicitProp.toBool();
        }
        const QVariant daveyProp = cur->property("daveyOverGlass");
        if (daveyProp.isValid()) {
            return daveyProp.toBool();
        }

        if (qobject_cast<const QToolBar *>(cur) != nullptr
            || qobject_cast<const QMenuBar *>(cur) != nullptr
            || qobject_cast<const QStatusBar *>(cur) != nullptr
            || cur->inherits("QDockWidgetTitleButton")) {
            return true;
        }

        if (cur->isWindow()) {
            break;
        }
        cur = cur->parentWidget();
    }
    return false;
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
