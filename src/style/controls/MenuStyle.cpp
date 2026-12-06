#include "style/controls/MenuStyle.h"
#include "style/StyleHelpers.h"

#include <KWindowEffects>
#include <KWindowShadow>
#include <QCursor>
#include <QEvent>
#include <QFontMetrics>
#include <QHash>
#include <QImage>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPixmapCache>
#include <QPointer>
#include <QStyleOptionMenuItem>
#include <QWindow>
#include <QtMath>

#include <array>
#include <vector>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::separableGaussianBlurAlpha;
using style::smoothRoundedRectPath;
using style::withAlpha;

enum class MenuSizeTier {
    Regular,
    Small,
    Mini,
};

struct MenuTierMetrics {
    int itemHeight;
    int separatorHeight;
    qreal separatorTopOffset;
    int headerHeight;
    int headerTopAdjust;
    int headerBottomAdjust;
    int horizontalPad; // pill edge -> content edge (5px panel margin + pad = 16/14/12px)
    int checkColumnWidth;
    int iconSize;
    int iconGap;
    int shortcutGap;
    int submenuArrowWidth;
    int scrollerHeight;
    int verticalTextMargin;
    qreal fontScale;
    qreal headerFontScale;
    qreal textTracking;
    qreal headerTracking;
    qreal checkWidth;
    qreal checkHeight;
    qreal checkStroke;
    qreal radioRadius;
    qreal chevronHalfWidth;
    qreal chevronHalfHeight;
    qreal chevronStroke;
};

constexpr int kMenuHMargin = 5;
constexpr int kMenuVMargin = 5;
constexpr int kMenuPanelWidth = 0;
constexpr int kMenuSubMenuOverlap = -2;
constexpr int kMenuTearoffHeight = 12;

constexpr qreal kMenuPanelRadius = 12.0;
constexpr qreal kMenuItemRadius = 8.0;

// Outer drop shadow spec: (0, 4) blur=24 spread=0 rgba(0, 0, 0, 0.3)
constexpr qreal kShadowBlurSigma = 12.0; // CSS/Figma blur 24px -> Gaussian sigma = 12px
constexpr int kShadowOffsetY = 4;
constexpr int kShadowPadLR = 36;
constexpr int kShadowPadTop = 32;    // 36 - 4
constexpr int kShadowPadBottom = 40; // 36 + 4
constexpr int kShadowOverlap = 14;   // fits even single-item Mini menus (>= 29px)
constexpr qreal kShadowAlpha = 0.30;

constexpr MenuTierMetrics kRegularMetrics {
    24,    // itemHeight
    11,    // separatorHeight
    5.0,   // separatorTopOffset
    24,    // headerHeight
    2,     // headerTopAdjust (pad T:5.5 B:3.5)
    0,     // headerBottomAdjust
    11,    // horizontalPad (5 + 11 = 16px)
    12,    // checkColumnWidth
    16,    // iconSize
    4,     // iconGap
    12,    // shortcutGap
    14,    // submenuArrowWidth
    18,    // scrollerHeight
    6,     // verticalTextMargin
    1.0,   // fontScale (13px)
    1.0,   // headerFontScale (13px)
    -0.20, // textTracking
    -0.20, // headerTracking
    8.5,   // checkWidth
    7.0,   // checkHeight
    1.75,  // checkStroke (SFPro-Bold 13px)
    2.5,   // radioRadius
    2.1,   // chevronHalfWidth
    3.8,   // chevronHalfHeight
    1.70,  // chevronStroke (SFPro-Bold 13px)
};

constexpr MenuTierMetrics kSmallMetrics {
    22,       // itemHeight
    12,       // separatorHeight (11.5 in spec)
    5.5,      // separatorTopOffset (pad T:5.5 B:5)
    22,       // headerHeight (21.5 in spec)
    1,        // headerTopAdjust (pad T:5 B:3.5)
    0,        // headerBottomAdjust
    9,        // horizontalPad (5 + 9 = 14px)
    12,       // checkColumnWidth
    13,       // iconSize
    4,        // iconGap
    12,       // shortcutGap
    13,       // submenuArrowWidth
    16,       // scrollerHeight
    5,        // verticalTextMargin
    11.0 / 13.0, // fontScale (11px)
    11.0 / 13.0, // headerFontScale (11px)
    -0.17,    // textTracking
    -0.17,    // headerTracking
    7.5,      // checkWidth
    6.2,      // checkHeight
    1.55,     // checkStroke (SFPro-Bold 11px)
    2.2,      // radioRadius
    1.8,      // chevronHalfWidth
    3.2,      // chevronHalfHeight
    1.45,     // chevronStroke (SFPro-Medium 11px)
};

constexpr MenuTierMetrics kMiniMetrics {
    19,       // itemHeight
    11,       // separatorHeight
    5.0,      // separatorTopOffset (pad T:5 B:5)
    19,       // headerHeight
    0,        // headerTopAdjust (pad T:3 B:4)
    1,        // headerBottomAdjust
    7,        // horizontalPad (5 + 7 = 12px)
    12,       // checkColumnWidth
    11,       // iconSize
    4,        // iconGap
    12,       // shortcutGap
    12,       // submenuArrowWidth
    14,       // scrollerHeight
    4,        // verticalTextMargin
    9.0 / 13.0,  // fontScale (9px)
    10.0 / 13.0, // headerFontScale (10px)
    -0.14,    // textTracking
    -0.15,    // headerTracking
    6.5,      // checkWidth
    5.4,      // checkHeight
    1.35,     // checkStroke (SFPro-Bold 9px)
    1.9,      // radioRadius
    1.5,      // chevronHalfWidth
    2.7,      // chevronHalfHeight
    1.25,     // chevronStroke (SFPro-Medium 9px)
};

QHash<const QWidget *, QPointer<KWindowShadow>> &menuShadowMap()
{
    static QHash<const QWidget *, QPointer<KWindowShadow>> s_shadows;
    return s_shadows;
}

MenuSizeTier detectMenuSizeTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if ((option->state & QStyle::State_Mini) != 0) {
            return MenuSizeTier::Mini;
        }
        if ((option->state & QStyle::State_Small) != 0) {
            return MenuSizeTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return MenuSizeTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return MenuSizeTier::Small;
        }

        const QVariant variant = widget->property("sizeVariant").isValid()
            ? widget->property("sizeVariant")
            : widget->property("controlSize");
        if (variant.isValid()) {
            const QString name = variant.toString().trimmed().toLower();
            if (name == QLatin1String("mini")) {
                return MenuSizeTier::Mini;
            }
            if (name == QLatin1String("small")) {
                return MenuSizeTier::Small;
            }
        }
    }

    return MenuSizeTier::Regular;
}

const MenuTierMetrics &metricsForTier(MenuSizeTier tier)
{
    switch (tier) {
    case MenuSizeTier::Mini:
        return kMiniMetrics;
    case MenuSizeTier::Small:
        return kSmallMetrics;
    case MenuSizeTier::Regular:
    default:
        return kRegularMetrics;
    }
}

QFont makeMenuFont(QFont base, qreal scale, QFont::Weight targetWeight, qreal tracking)
{
    if (!qFuzzyCompare(scale, 1.0)) {
        if (base.pixelSize() > 0) {
            base.setPixelSize(qMax(1, qRound(base.pixelSize() * scale)));
        } else if (base.pointSizeF() > 0.0) {
            base.setPointSizeF(qMax(1.0, base.pointSizeF() * scale));
        }
    }

    if (targetWeight == QFont::Bold) {
        base.setWeight(QFont::Bold);
    } else if (base.weight() < targetWeight) {
        base.setWeight(targetWeight);
    }

    base.setLetterSpacing(QFont::AbsoluteSpacing, tracking);
    return base;
}

const std::array<KWindowShadowTile::Ptr, 8> &menuShadowTiles()
{
    static const std::array<KWindowShadowTile::Ptr, 8> tiles = []() {
        constexpr int panelW = 120;
        constexpr int panelH = 120;
        constexpr int imgW = kShadowPadLR + panelW + kShadowPadLR;
        constexpr int imgH = kShadowPadTop + panelH + kShadowPadBottom;

        const QRectF winRect(kShadowPadLR, kShadowPadTop, panelW, panelH);
        const QRectF shadowSourceRect = winRect.translated(0.0, kShadowOffsetY);

        QImage alphaSource(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
        alphaSource.fill(Qt::transparent);
        {
            QPainter p(&alphaSource);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawPath(smoothRoundedRectPath(shadowSourceRect, kMenuPanelRadius, kSquircleSmoothing));
        }

        const std::vector<float> blurredAlpha = separableGaussianBlurAlpha(alphaSource, kShadowBlurSigma);

        QImage shadowSheet(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
        shadowSheet.fill(Qt::transparent);
        for (int y = 0; y < imgH; ++y) {
            auto *row = reinterpret_cast<QRgb *>(shadowSheet.scanLine(y));
            const size_t rowOffset = static_cast<size_t>(y) * static_cast<size_t>(imgW);
            for (int x = 0; x < imgW; ++x) {
                const int a = qBound(
                    0,
                    qRound(blurredAlpha[rowOffset + static_cast<size_t>(x)] * kShadowAlpha * 255.0),
                    255);
                row[x] = qRgba(0, 0, 0, a);
            }
        }

        // Punch out interior so shadow never tints the translucent glass panel
        {
            QPainter p(&shadowSheet);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setCompositionMode(QPainter::CompositionMode_Clear);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::transparent);
            p.drawPath(smoothRoundedRectPath(
                winRect.adjusted(0.5, 0.5, -0.5, -0.5),
                kMenuPanelRadius - 0.5,
                kSquircleSmoothing));
        }

        auto makeTile = [&shadowSheet](const QRect &rect) {
            KWindowShadowTile::Ptr tile = KWindowShadowTile::Ptr::create();
            tile->setImage(shadowSheet.copy(rect));
            return tile;
        };

        const int leftTileW = kShadowPadLR + kShadowOverlap;
        const int rightTileW = kShadowOverlap + kShadowPadLR;
        const int topTileH = kShadowPadTop + kShadowOverlap;
        const int bottomTileH = kShadowOverlap + kShadowPadBottom;
        const int midW = panelW - 2 * kShadowOverlap;
        const int midH = panelH - 2 * kShadowOverlap;
        const int rightX = kShadowPadLR + panelW - kShadowOverlap;
        const int bottomY = kShadowPadTop + panelH - kShadowOverlap;

        // Order: Top, TopRight, Right, BottomRight, Bottom, BottomLeft, Left, TopLeft
        return std::array<KWindowShadowTile::Ptr, 8> {
            makeTile(QRect(leftTileW, 0, midW, topTileH)),
            makeTile(QRect(rightX, 0, rightTileW, topTileH)),
            makeTile(QRect(rightX, topTileH, rightTileW, midH)),
            makeTile(QRect(rightX, bottomY, rightTileW, bottomTileH)),
            makeTile(QRect(leftTileW, bottomY, midW, bottomTileH)),
            makeTile(QRect(0, bottomY, leftTileW, bottomTileH)),
            makeTile(QRect(0, topTileH, leftTileW, midH)),
            makeTile(QRect(0, 0, leftTileW, topTileH)),
        };
    }();
    return tiles;
}

void drawTopBottomSpecularCrescents(QPainter &target,
                                    const QSize &logicalSize,
                                    qreal dpr,
                                    const QPainterPath &fillPath)
{
    const int pxW = qMax(1, qCeil(logicalSize.width() * dpr));
    const int pxH = qMax(1, qCeil(logicalSize.height() * dpr));

    // Specular approximation for #262626 in PlusLighter (38/255 ≈ 0.149)
    const QColor edgeHighlight(255, 255, 255, 38);

    auto drawCrescent = [&](qreal shiftY) {
        QImage crescent(pxW, pxH, QImage::Format_ARGB32_Premultiplied);
        crescent.setDevicePixelRatio(dpr);
        crescent.fill(Qt::transparent);
        {
            QPainter cp(&crescent);
            cp.setRenderHint(QPainter::Antialiasing, true);
            cp.setPen(Qt::NoPen);
            cp.setBrush(edgeHighlight);
            cp.drawPath(fillPath);

            cp.setCompositionMode(QPainter::CompositionMode_DestinationOut);
            cp.setBrush(Qt::black);
            cp.drawPath(fillPath.translated(0.0, shiftY));
        }
        target.drawImage(QPointF(0.0, 0.0), crescent);
    };

    // (0, 0.5) b=0 sp=0 #262626 -> top inner catchlight
    drawCrescent(0.5);
    // (0, -0.5) b=0 sp=0 #262626 -> bottom inner catchlight
    drawCrescent(-0.5);
}

QPixmap renderMenuPanelPixmap(const QSize &logicalSize, const QColor &windowColor, bool dark, qreal dpr)
{
    const int pxW = qMax(1, qCeil(logicalSize.width() * dpr));
    const int pxH = qMax(1, qCeil(logicalSize.height() * dpr));

    QImage panel(pxW, pxH, QImage::Format_ARGB32_Premultiplied);
    panel.setDevicePixelRatio(dpr);
    panel.fill(Qt::transparent);

    const QRectF bounds(0.0, 0.0, logicalSize.width(), logicalSize.height());
    const QRectF fillRect = bounds.adjusted(0.5, 0.5, -0.5, -0.5);
    const QPainterPath fillPath = smoothRoundedRectPath(
        fillRect, kMenuPanelRadius - 0.5, kSquircleSmoothing);

    QPainter p(&panel);
    p.setRenderHint(QPainter::Antialiasing, true);

    // 1. Base translucent glass fill using system Window color
    const QColor fillColor = withAlpha(windowColor, dark ? 0.75 : 0.80);
    p.setPen(Qt::NoPen);
    p.setBrush(fillColor);
    p.drawPath(fillPath);

    // 2. All 5 inner shadows clipped strictly to the interior glass squircle
    p.save();
    p.setClipPath(fillPath);

    // 2a. (0, 4) b=8 sp=-4 #0D0D0D & (0, -4) b=8 sp=-4 #0D0D0D
    QImage topHoleMask(pxW, pxH, QImage::Format_ARGB32_Premultiplied);
    topHoleMask.setDevicePixelRatio(dpr);
    topHoleMask.fill(Qt::black);
    {
        QPainter mp(&topHoleMask);
        mp.setRenderHint(QPainter::Antialiasing, true);
        mp.setCompositionMode(QPainter::CompositionMode_Clear);
        mp.setPen(Qt::NoPen);
        mp.setBrush(Qt::transparent);
        const QRectF holeRect = fillRect.adjusted(-4.0, 0.0, 4.0, 8.0);
        mp.drawPath(smoothRoundedRectPath(holeRect, (kMenuPanelRadius - 0.5) + 4.0, kSquircleSmoothing));
    }

    const std::vector<float> topBlur = separableGaussianBlurAlpha(topHoleMask, 4.0 * dpr);
    QImage sheenLayer(pxW, pxH, QImage::Format_ARGB32_Premultiplied);
    sheenLayer.setDevicePixelRatio(dpr);
    sheenLayer.fill(Qt::transparent);
    for (int y = 0; y < pxH; ++y) {
        auto *row = reinterpret_cast<QRgb *>(sheenLayer.scanLine(y));
        const size_t topRowOffset = static_cast<size_t>(y) * static_cast<size_t>(pxW);
        const size_t botRowOffset = static_cast<size_t>(pxH - 1 - y) * static_cast<size_t>(pxW);
        for (int x = 0; x < pxW; ++x) {
            const float combined = qMin(
                1.0f,
                topBlur[topRowOffset + static_cast<size_t>(x)]
                    + topBlur[botRowOffset + static_cast<size_t>(x)]);
            // #0D0D0D = 13/255 white specular sheen
            const int a = qBound(0, qRound(combined * 13.0f), 255);
            row[x] = qRgba(a, a, a, a);
        }
    }
    p.drawImage(QPointF(0.0, 0.0), sheenLayer);

    // 2b. (0, 0.5) b=0 sp=0 #262626 and (0, -0.5) b=0 sp=0 #262626
    drawTopBottomSpecularCrescents(p, logicalSize, dpr, fillPath);

    // 2c. (0, 0) b=0 sp=1 rgba(102,102,102,0.4) [Dark] / 0.15 [Light]
    const QColor innerRimColor = dark
        ? QColor(255, 255, 255, 41)
        : QColor(255, 255, 255, 16);
    p.strokePath(fillPath, QPen(innerRimColor, 2.0));

    p.restore();

    // 3. Outer 0.5px hairline: (0, 0) b=0 sp=0.5 rgba(0,0,0,0.8) [Dark] / 0.2 [Light]
    const QRectF hairlineRect = bounds.adjusted(0.25, 0.25, -0.25, -0.25);
    const QPainterPath hairlinePath = smoothRoundedRectPath(
        hairlineRect, kMenuPanelRadius - 0.25, kSquircleSmoothing);
    const QColor hairlineColor = withAlpha(QColor(0, 0, 0), dark ? 0.8 : 0.2);
    p.strokePath(hairlinePath, QPen(hairlineColor, 0.5));

    return QPixmap::fromImage(panel);
}

void drawMenuIcon(QPainter *painter,
                  const QIcon &icon,
                  const QRect &iconRect,
                  bool enabled,
                  bool selected,
                  bool checked,
                  const QColor &tintColor)
{
    if (icon.isNull() || iconRect.isEmpty() || painter == nullptr) {
        return;
    }

    const QIcon::Mode mode = !enabled
        ? QIcon::Disabled
        : (selected ? QIcon::Selected : QIcon::Normal);
    const QIcon::State state = checked ? QIcon::On : QIcon::Off;

    if (icon.isMask()) {
        const qreal dpr = (painter->device() != nullptr) ? painter->device()->devicePixelRatioF() : 1.0;
        const QPixmap rawPm = icon.pixmap(iconRect.size(), dpr, mode, state);
        if (!rawPm.isNull()) {
            QImage tinted(rawPm.size(), QImage::Format_ARGB32_Premultiplied);
            tinted.setDevicePixelRatio(rawPm.devicePixelRatio());
            tinted.fill(Qt::transparent);
            {
                QPainter ip(&tinted);
                ip.drawPixmap(QPointF(0.0, 0.0), rawPm);
                ip.setCompositionMode(QPainter::CompositionMode_SourceIn);
                ip.fillRect(QRectF(QPointF(0.0, 0.0), QSizeF(rawPm.size()) / rawPm.devicePixelRatio()),
                            tintColor);
            }
            painter->drawImage(iconRect, tinted);
            return;
        }
    }

    icon.paint(painter, iconRect, Qt::AlignCenter, mode, state);
}

bool isOpenSubmenuItem(const QStyleOptionMenuItem *menuOpt, const QWidget *widget)
{
    if (menuOpt == nullptr || menuOpt->menuItemType != QStyleOptionMenuItem::SubMenu) {
        return false;
    }

    const bool enabled = (menuOpt->state & QStyle::State_Enabled) != 0;
    if (!enabled) {
        return false;
    }

    const bool selected = (menuOpt->state & QStyle::State_Selected) != 0;
    const bool sunken = (menuOpt->state & QStyle::State_Sunken) != 0;
    if (!selected && sunken) {
        return true;
    }

    if (const auto *menu = qobject_cast<const QMenu *>(widget)) {
        if (QAction *activeAction = menu->activeAction()) {
            if (QMenu *subMenu = activeAction->menu()) {
                if (subMenu->isVisible() && menu->actionGeometry(activeAction) == menuOpt->rect) {
                    const QPoint localCursor = menu->mapFromGlobal(QCursor::pos());
                    return !menuOpt->rect.contains(localCursor);
                }
            }
        }
    }

    return false;
}

int iconColumnWidth(const QStyleOptionMenuItem *menuOpt, const MenuTierMetrics &tier)
{
    if (menuOpt == nullptr) {
        return 0;
    }
    if (menuOpt->maxIconWidth > 0 || !menuOpt->icon.isNull()) {
        return qMax(menuOpt->maxIconWidth, tier.iconSize + tier.iconGap);
    }
    return 0;
}

void updateMenuBlurRegion(QMenu *menu)
{
    if (menu == nullptr) {
        return;
    }

    QWindow *window = menu->windowHandle();
    if (window == nullptr || menu->rect().isEmpty()) {
        return;
    }

    const QRectF insetRect = QRectF(menu->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const QPainterPath path = smoothRoundedRectPath(
        insetRect, kMenuPanelRadius - 0.5, kSquircleSmoothing);
    const QRegion blurRegion(path.toFillPolygon().toPolygon());

    const bool dark = isDarkPalette(menu->palette());
    KWindowEffects::enableBlurBehind(window, true, blurRegion);
    KWindowEffects::enableBackgroundContrast(window, true, 1.0, 1.0, dark ? 1.2 : 0.8, blurRegion);
}

void removeMenuShadow(const QWidget *menu)
{
    if (menu == nullptr) {
        return;
    }

    auto &shadows = menuShadowMap();
    const auto it = shadows.find(menu);
    if (it != shadows.end()) {
        if (KWindowShadow *shadow = it.value().data()) {
            shadow->destroy();
            delete shadow;
        }
        shadows.erase(it);
    }
}

void updateMenuShadow(QMenu *menu)
{
    if (menu == nullptr) {
        return;
    }

    QWindow *window = menu->windowHandle();
    if (window == nullptr || menu->width() < kShadowOverlap * 2 || menu->height() < kShadowOverlap * 2) {
        removeMenuShadow(menu);
        return;
    }

    auto &shadows = menuShadowMap();
    KWindowShadow *existing = shadows.value(menu).data();
    if (existing != nullptr && existing->window() == window && existing->isCreated()) {
        return;
    }

    removeMenuShadow(menu);

    const std::array<KWindowShadowTile::Ptr, 8> &tiles = menuShadowTiles();
    auto *shadow = new KWindowShadow(window);
    shadow->setTopTile(tiles[0]);
    shadow->setTopRightTile(tiles[1]);
    shadow->setRightTile(tiles[2]);
    shadow->setBottomRightTile(tiles[3]);
    shadow->setBottomTile(tiles[4]);
    shadow->setBottomLeftTile(tiles[5]);
    shadow->setLeftTile(tiles[6]);
    shadow->setTopLeftTile(tiles[7]);
    shadow->setPadding(QMargins(kShadowPadLR, kShadowPadTop, kShadowPadLR, kShadowPadBottom));
    shadow->setWindow(window);

    if (!shadow->create()) {
        delete shadow;
        return;
    }

    shadows.insert(menu, shadow);
}

} // namespace

void polishMenu(QMenu *menu, QObject *eventFilterTarget)
{
    if (menu == nullptr) {
        return;
    }

    // Skip base style (Breeze) polish on QMenu so its BlurHelper/ShadowHelper
    // does not override our 12px squircle blur region or drop shadow.
    menu->setAttribute(Qt::WA_TranslucentBackground, true);
    menu->setAttribute(Qt::WA_Hover, true);
    menu->setAutoFillBackground(false);
    menu->removeEventFilter(eventFilterTarget);
    menu->installEventFilter(eventFilterTarget);

    if (!menu->property("_davey_shadow_cleanup").toBool()) {
        menu->setProperty("_davey_shadow_cleanup", true);
        QObject::connect(menu, &QObject::destroyed, menu, [menu]() {
            menuShadowMap().remove(menu);
        });
    }

    updateMenuBlurRegion(menu);
    updateMenuShadow(menu);
}

void unpolishMenu(QMenu *menu, QObject *eventFilterTarget)
{
    if (menu == nullptr) {
        return;
    }

    menu->removeEventFilter(eventFilterTarget);
    removeMenuShadow(menu);
    if (QWindow *window = menu->windowHandle()) {
        KWindowEffects::enableBlurBehind(window, false);
        KWindowEffects::enableBackgroundContrast(window, false);
    }
    menu->setAttribute(Qt::WA_TranslucentBackground, false);
}

void handleMenuEvent(QMenu *menu, QEvent *event)
{
    if (menu == nullptr || event == nullptr) {
        return;
    }

    switch (event->type()) {
    case QEvent::Show:
    case QEvent::Resize:
    case QEvent::WinIdChange:
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::ThemeChange:
    case QEvent::DynamicPropertyChange:
        updateMenuBlurRegion(menu);
        updateMenuShadow(menu);
        if (event->type() == QEvent::Show) {
            if (auto *parentMenu = qobject_cast<QMenu *>(menu->parentWidget())) {
                parentMenu->update();
            }
        }
        break;
    case QEvent::Hide:
    case QEvent::Enter:
    case QEvent::Leave:
        if (auto *parentMenu = qobject_cast<QMenu *>(menu->parentWidget())) {
            parentMenu->update();
        }
        break;
    default:
        break;
    }
}

void destroyAllMenuShadows()
{
    auto &shadows = menuShadowMap();
    for (auto it = shadows.begin(); it != shadows.end(); ++it) {
        if (KWindowShadow *shadow = it.value().data()) {
            shadow->destroy();
            delete shadow;
        }
    }
    shadows.clear();
}

int menuPixelMetric(QStyle::PixelMetric metric,
                    const QStyleOption *option,
                    const QWidget *widget,
                    bool &handled)
{
    handled = true;
    switch (metric) {
    case QStyle::PM_MenuPanelWidth:
        return kMenuPanelWidth;
    case QStyle::PM_MenuHMargin:
        return kMenuHMargin;
    case QStyle::PM_MenuVMargin:
        return kMenuVMargin;
    case QStyle::PM_MenuDesktopFrameWidth:
        return 0;
    case QStyle::PM_SubMenuOverlap:
        return kMenuSubMenuOverlap;
    case QStyle::PM_MenuScrollerHeight:
        return metricsForTier(detectMenuSizeTier(option, widget)).scrollerHeight;
    case QStyle::PM_MenuTearoffHeight:
        return kMenuTearoffHeight;
    case QStyle::PM_SmallIconSize:
        if (qobject_cast<const QMenu *>(widget) != nullptr
            || qstyleoption_cast<const QStyleOptionMenuItem *>(option) != nullptr) {
            return metricsForTier(detectMenuSizeTier(option, widget)).iconSize;
        }
        handled = false;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

int menuStyleHint(QStyle::StyleHint hint, bool &handled)
{
    handled = true;
    switch (hint) {
    case QStyle::SH_Menu_SloppySubMenus:
    case QStyle::SH_Menu_SupportsSections:
    case QStyle::SH_Menu_Scrollable:
        return 1;
    case QStyle::SH_Menu_Mask:
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize menuItemSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled)
{
    const auto *menuOpt = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (menuOpt == nullptr) {
        handled = false;
        return size;
    }

    handled = true;
    const MenuTierMetrics &tier = metricsForTier(detectMenuSizeTier(menuOpt, widget));

    if (menuOpt->menuItemType == QStyleOptionMenuItem::Separator) {
        if (!menuOpt->text.isEmpty() || !menuOpt->icon.isNull()) {
            const QFont headerFont = makeMenuFont(
                menuOpt->font, tier.headerFontScale, QFont::Bold, tier.headerTracking);
            const QFontMetrics headerFm(headerFont);
            int w = tier.horizontalPad * 2;
            if (!menuOpt->icon.isNull()) {
                w += tier.iconSize + tier.iconGap;
            }
            if (!menuOpt->text.isEmpty()) {
                w += headerFm.horizontalAdvance(menuOpt->text) + 2;
            }
            const int h = qMax(tier.headerHeight, headerFm.height() + tier.verticalTextMargin);
            return QSize(qMax(size.width(), w), h);
        }
        return QSize(qMax(size.width(), tier.horizontalPad * 2 + 2), tier.separatorHeight);
    }

    if (menuOpt->menuItemType == QStyleOptionMenuItem::Scroller) {
        return QSize(size.width(), tier.scrollerHeight);
    }

    if (menuOpt->menuItemType == QStyleOptionMenuItem::TearOff) {
        return QSize(size.width(), kMenuTearoffHeight);
    }

    const QString fullText = menuOpt->text;
    const int tabIndex = fullText.indexOf(QLatin1Char('\t'));
    const QString labelText = (tabIndex >= 0) ? fullText.left(tabIndex) : fullText;
    const QString shortcutText = (tabIndex >= 0) ? fullText.mid(tabIndex + 1) : QString();

    const bool isDefault = (menuOpt->menuItemType == QStyleOptionMenuItem::DefaultItem);
    const QFont itemFont = makeMenuFont(
        menuOpt->font,
        tier.fontScale,
        isDefault ? QFont::Bold : QFont::Medium,
        tier.textTracking);
    const QFont shortcutFont = makeMenuFont(
        menuOpt->font,
        tier.fontScale,
        QFont::Medium,
        tier.textTracking);

    const QFontMetrics itemFm(itemFont);
    const QFontMetrics shortcutFm(shortcutFont);

    const int labelW = labelText.isEmpty()
        ? size.width()
        : itemFm.boundingRect(QRect(), Qt::TextSingleLine | Qt::TextShowMnemonic, labelText).width();

    int w = tier.horizontalPad * 2;
    if (menuOpt->menuHasCheckableItems) {
        w += tier.checkColumnWidth;
    }
    w += iconColumnWidth(menuOpt, tier);
    w += labelW;

    int shortcutW = menuOpt->reservedShortcutWidth;
    if (shortcutW > 0) {
        shortcutW += 2;
    }
    if (!shortcutText.isEmpty()) {
        shortcutW = qMax(shortcutW, shortcutFm.horizontalAdvance(shortcutText));
    }

    if (menuOpt->menuItemType == QStyleOptionMenuItem::SubMenu) {
        w += tier.submenuArrowWidth;
        if (shortcutW > 0) {
            w += tier.shortcutGap + shortcutW;
        }
    } else if (shortcutW > 0) {
        w += tier.shortcutGap + shortcutW;
    }

    w += 2;

    const int contentH = qMax(itemFm.height(), shortcutText.isEmpty() ? 0 : shortcutFm.height());
    const int h = qMax(tier.itemHeight, contentH + tier.verticalTextMargin);
    return QSize(w, h);
}

void drawMenuPanel(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    const bool dark = isDarkPalette(option->palette);
    const QColor windowColor = option->palette.color(QPalette::Window);
    const QSize logicalSize = option->rect.size();
    const qreal dpr = (painter->device() != nullptr) ? painter->device()->devicePixelRatioF() : 1.0;

    const QString cacheKey = QStringLiteral("davey_menu_panel_%1_%2_%3x%4_%5")
        .arg(dark ? 1 : 0)
        .arg(windowColor.rgba(), 0, 16)
        .arg(logicalSize.width())
        .arg(logicalSize.height())
        .arg(qRound(dpr * 1000.0));

    QPixmap cached;
    if (!QPixmapCache::find(cacheKey, &cached)) {
        cached = renderMenuPanelPixmap(logicalSize, windowColor, dark, dpr);
        QPixmapCache::insert(cacheKey, cached);
    }

    painter->drawPixmap(option->rect.topLeft(), cached);
}

void drawMenuItem(const QStyle *style,
                  const QStyleOption *option,
                  QPainter *painter,
                  const QWidget *widget)
{
    const auto *menuOpt = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (menuOpt == nullptr || painter == nullptr) {
        return;
    }

    if (menuOpt->menuItemType == QStyleOptionMenuItem::Scroller) {
        drawMenuScroller(option, painter);
        return;
    }
    if (menuOpt->menuItemType == QStyleOptionMenuItem::TearOff) {
        drawMenuTearoff(option, painter);
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const MenuTierMetrics &tier = metricsForTier(detectMenuSizeTier(menuOpt, widget));
    const QPalette &pal = menuOpt->palette;
    const bool dark = isDarkPalette(pal);
    const bool rtl = (menuOpt->direction == Qt::RightToLeft);

    const bool enabled = (menuOpt->state & QStyle::State_Enabled) != 0;
    const bool openSubmenu = isOpenSubmenuItem(menuOpt, widget);
    const bool selected = enabled && ((menuOpt->state & QStyle::State_Selected) != 0) && !openSubmenu;

    const QColor primaryColor = dark ? QColor(255, 255, 255, 245) : QColor(0x36, 0x36, 0x36);
    const QColor disabledColor = dark ? QColor(255, 255, 255, 76) : QColor(0xB2, 0xB2, 0xB2);
    const QColor shortcutIdleColor = dark ? QColor(255, 255, 255, 76) : QColor(0xB2, 0xB2, 0xB2);
    const QColor chevronIdleColor = dark ? QColor(255, 255, 255, 76) : QColor(0x4C, 0x4C, 0x4C);
    const QColor headerColor = dark ? QColor(255, 255, 255, 138) : QColor(0x73, 0x73, 0x73);
    const QColor separatorColor = dark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 18);
    const QColor openBgColor = dark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 18);
    const QColor hoverBgColor = pal.color(QPalette::Highlight);
    const QColor hoverFgColor = pal.color(QPalette::HighlightedText);

    // 1. Separators & section headers
    if (menuOpt->menuItemType == QStyleOptionMenuItem::Separator) {
        if (!menuOpt->text.isEmpty() || !menuOpt->icon.isNull()) {
            const QFont headerFont = makeMenuFont(
                menuOpt->font, tier.headerFontScale, QFont::Bold, tier.headerTracking);
            painter->setFont(headerFont);
            painter->setPen(headerColor);

            int hx = menuOpt->rect.left() + tier.horizontalPad;
            const int hRight = menuOpt->rect.right() - tier.horizontalPad;
            const int hTop = menuOpt->rect.top() + tier.headerTopAdjust;
            const int hHeight = qMax(1, menuOpt->rect.height() - tier.headerTopAdjust - tier.headerBottomAdjust);

            if (!menuOpt->icon.isNull()) {
                const QRect rawIconRect(hx, hTop + (hHeight - tier.iconSize) / 2, tier.iconSize, tier.iconSize);
                const QRect iconRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawIconRect);
                drawMenuIcon(painter, menuOpt->icon, iconRect, true, false, false, headerColor);
                hx += tier.iconSize + tier.iconGap;
            }
            if (!menuOpt->text.isEmpty() && hRight > hx) {
                const QRect rawTextRect(hx, hTop, hRight - hx, hHeight);
                const QRect textRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawTextRect);
                const int align = rtl ? Qt::AlignRight : Qt::AlignLeft;
                painter->drawText(textRect, align | Qt::AlignVCenter | Qt::TextSingleLine, menuOpt->text);
            }
        } else {
            const qreal left = menuOpt->rect.left() + tier.horizontalPad;
            const qreal right = menuOpt->rect.right() - tier.horizontalPad;
            const qreal top = menuOpt->rect.top() + tier.separatorTopOffset;
            const qreal width = qMax<qreal>(0.0, right - left);
            if (width > 0.0) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(separatorColor);
                painter->drawPath(smoothRoundedRectPath(QRectF(left, top, width, 1.0), 0.5, kSquircleSmoothing));
            }
        }
        painter->restore();
        return;
    }

    // 2. Pill background for hover/selection or open submenu
    const QRectF itemRect(menuOpt->rect);
    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(hoverBgColor);
        painter->drawPath(smoothRoundedRectPath(itemRect, kMenuItemRadius, kSquircleSmoothing));
    } else if (openSubmenu) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(openBgColor);
        painter->drawPath(smoothRoundedRectPath(itemRect, kMenuItemRadius, kSquircleSmoothing));
    }

    // 3. Per-element foreground ink
    const QColor fgColor = selected ? hoverFgColor : (!enabled ? disabledColor : primaryColor);
    const QColor shortcutColor = selected ? hoverFgColor : (!enabled ? disabledColor : shortcutIdleColor);
    const QColor chevronColor = selected ? hoverFgColor : (!enabled ? disabledColor : chevronIdleColor);

    // 4. Layout horizontal content regions
    int x = menuOpt->rect.left() + tier.horizontalPad;
    const int rightEdge = menuOpt->rect.right() - tier.horizontalPad;
    const int top = menuOpt->rect.top();
    const int height = menuOpt->rect.height();

    if (menuOpt->menuHasCheckableItems) {
        if (menuOpt->checked) {
            const QRect rawCheckRect(x, top, tier.checkColumnWidth, height);
            const QRect checkRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawCheckRect);
            const qreal cy = checkRect.top() + checkRect.height() / 2.0;

            if (menuOpt->checkType == QStyleOptionMenuItem::Exclusive) {
                const qreal centerX = rtl
                    ? (checkRect.right() - tier.radioRadius - 1.0)
                    : (checkRect.left() + tier.radioRadius + 1.0);
                painter->setPen(Qt::NoPen);
                painter->setBrush(fgColor);
                painter->drawEllipse(QPointF(centerX, cy), tier.radioRadius, tier.radioRadius);
            } else {
                const qreal bx = rtl ? (checkRect.right() - tier.checkWidth) : checkRect.left();
                const qreal w = tier.checkWidth;
                const qreal h = tier.checkHeight;

                QPainterPath checkPath;
                checkPath.moveTo(bx + 0.08 * w, cy + 0.05 * h);
                checkPath.lineTo(bx + 0.38 * w, cy + 0.42 * h);
                checkPath.lineTo(bx + 0.92 * w, cy - 0.42 * h);

                painter->setBrush(Qt::NoBrush);
                painter->setPen(QPen(fgColor, tier.checkStroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter->drawPath(checkPath);
            }
        }
        x += tier.checkColumnWidth;
    }

    const int iconColW = iconColumnWidth(menuOpt, tier);
    if (iconColW > 0) {
        if (!menuOpt->icon.isNull()) {
            const QRect rawIconRect(x, top + (height - tier.iconSize) / 2, tier.iconSize, tier.iconSize);
            const QRect iconRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawIconRect);
            drawMenuIcon(painter, menuOpt->icon, iconRect, enabled, selected, menuOpt->checked, fgColor);
        }
        x += iconColW;
    }

    int textRight = rightEdge;
    if (menuOpt->menuItemType == QStyleOptionMenuItem::SubMenu) {
        const QRect rawArrowRect(rightEdge - tier.submenuArrowWidth, top, tier.submenuArrowWidth, height);
        const QRect arrowRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawArrowRect);
        const qreal edgeOffset = tier.chevronHalfWidth + tier.chevronStroke * 0.5;
        const qreal cx = rtl ? (arrowRect.left() + edgeOffset) : (arrowRect.right() - edgeOffset);
        const qreal cy = arrowRect.top() + arrowRect.height() / 2.0;
        const qreal dir = rtl ? -1.0 : 1.0;

        QPainterPath chevron;
        chevron.moveTo(cx - dir * tier.chevronHalfWidth, cy - tier.chevronHalfHeight);
        chevron.lineTo(cx + dir * tier.chevronHalfWidth, cy);
        chevron.lineTo(cx - dir * tier.chevronHalfWidth, cy + tier.chevronHalfHeight);

        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(chevronColor, tier.chevronStroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(chevron);
        textRight -= tier.submenuArrowWidth;
    }

    const QString fullText = menuOpt->text;
    const int tabIndex = fullText.indexOf(QLatin1Char('\t'));
    const QString labelText = (tabIndex >= 0) ? fullText.left(tabIndex) : fullText;
    const QString shortcutText = (tabIndex >= 0) ? fullText.mid(tabIndex + 1) : QString();

    const bool isDefault = (menuOpt->menuItemType == QStyleOptionMenuItem::DefaultItem);
    const QFont itemFont = makeMenuFont(
        menuOpt->font,
        tier.fontScale,
        isDefault ? QFont::Bold : QFont::Medium,
        tier.textTracking);
    const QFont shortcutFont = makeMenuFont(
        menuOpt->font,
        tier.fontScale,
        QFont::Medium,
        tier.textTracking);

    const int shortcutFlags = (style != nullptr && style->styleHint(QStyle::SH_UnderlineShortcut, menuOpt, widget) != 0)
        ? Qt::TextShowMnemonic
        : Qt::TextHideMnemonic;

    if (!shortcutText.isEmpty() && textRight > x) {
        const QFontMetrics shortcutFm(shortcutFont);
        const int shortcutW = shortcutFm.horizontalAdvance(shortcutText);
        const int drawW = qMin(shortcutW, textRight - x);
        if (drawW > 0) {
            const QRect rawShortcutRect(textRight - drawW, top, drawW, height);
            const QRect shortcutRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawShortcutRect);
            painter->setFont(shortcutFont);
            painter->setPen(shortcutColor);
            painter->drawText(shortcutRect,
                              (rtl ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignVCenter | Qt::TextSingleLine,
                              shortcutText);
        }
        textRight -= drawW + tier.shortcutGap;
    }

    if (!labelText.isEmpty() && textRight > x) {
        const QRect rawLabelRect(x, top, textRight - x, height);
        const QRect labelRect = QStyle::visualRect(menuOpt->direction, menuOpt->rect, rawLabelRect);
        const QFontMetrics itemFm(itemFont);
        QString displayLabel = labelText;
        if (itemFm.boundingRect(QRect(), Qt::TextSingleLine | shortcutFlags, labelText).width() > labelRect.width()) {
            displayLabel = itemFm.elidedText(labelText, Qt::ElideRight, labelRect.width(), shortcutFlags);
        }

        painter->setFont(itemFont);
        painter->setPen(fgColor);
        painter->drawText(labelRect,
                          (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter | Qt::TextSingleLine | shortcutFlags,
                          displayLabel);
    }

    painter->restore();
}

void drawMenuScroller(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const MenuTierMetrics &tier = metricsForTier(detectMenuSizeTier(option, nullptr));
    const bool dark = isDarkPalette(option->palette);
    const bool enabled = (option->state & QStyle::State_Enabled) != 0;
    const bool selected = enabled && ((option->state & (QStyle::State_Selected | QStyle::State_MouseOver)) != 0);
    const bool downArrow = (option->state & QStyle::State_DownArrow) != 0;

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(option->palette.color(QPalette::Highlight));
        painter->drawPath(smoothRoundedRectPath(QRectF(option->rect), kMenuItemRadius, kSquircleSmoothing));
    }

    const QColor fgColor = selected
        ? option->palette.color(QPalette::HighlightedText)
        : (enabled
            ? (dark ? QColor(255, 255, 255, 245) : QColor(0x36, 0x36, 0x36))
            : (dark ? QColor(255, 255, 255, 76) : QColor(0xB2, 0xB2, 0xB2)));

    const QPointF center = QRectF(option->rect).center();
    const qreal dir = downArrow ? 1.0 : -1.0;

    QPainterPath chevron;
    chevron.moveTo(center.x() - tier.chevronHalfHeight, center.y() - dir * tier.chevronHalfWidth);
    chevron.lineTo(center.x(), center.y() + dir * tier.chevronHalfWidth);
    chevron.lineTo(center.x() + tier.chevronHalfHeight, center.y() - dir * tier.chevronHalfWidth);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(fgColor, tier.chevronStroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(chevron);

    painter->restore();
}

void drawMenuTearoff(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const MenuTierMetrics &tier = metricsForTier(detectMenuSizeTier(option, nullptr));
    const bool dark = isDarkPalette(option->palette);
    const bool selected = ((option->state & QStyle::State_Enabled) != 0)
        && ((option->state & (QStyle::State_Selected | QStyle::State_MouseOver)) != 0);

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(option->palette.color(QPalette::Highlight));
        painter->drawPath(smoothRoundedRectPath(QRectF(option->rect), kMenuItemRadius, kSquircleSmoothing));
    }

    const QColor gripColor = selected
        ? withAlpha(option->palette.color(QPalette::HighlightedText), 0.82)
        : (dark ? QColor(255, 255, 255, 64) : QColor(0, 0, 0, 56));

    const qreal left = option->rect.left() + tier.horizontalPad;
    const qreal right = option->rect.right() - tier.horizontalPad;
    const qreal cy = QRectF(option->rect).center().y();

    QPen gripPen(gripColor, 1.0, Qt::CustomDashLine, Qt::RoundCap);
    gripPen.setDashPattern({3.0, 3.0});
    painter->setPen(gripPen);
    painter->drawLine(QPointF(left, cy), QPointF(right, cy));

    painter->restore();
}

} // namespace davey::controls
