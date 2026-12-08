#include "style/controls/ButtonStyle.h"
#include "style/StyleHelpers.h"

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QDialogButtonBox>
#include <QFont>
#include <QFontMetrics>
#include <QMargins>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QProxyStyle>
#include <QPushButton>
#include <QStatusBar>
#include <QStyleOptionButton>
#include <QStyleOptionToolButton>
#include <QToolBar>
#include <QTabBar>
#include <QToolButton>
#include <QWidget>
#include <QtGlobal>

namespace davey::controls {

namespace {

enum class ButtonKind {
    Arrow,
    Toggle,
    Borderless,
    Bordered,
    BorderedDefault,
    BorderedDestructive,
    BorderedDefaultDestructive,
    BorderedTinted,
};

enum class SizeTier {
    Mini,       // 1 Mn (16px)
    Small,      // 2 Sm (20px)
    Regular,    // 3 Rg (24px default rounded rect)
    Large,      // 4 Lg (28px, optional via sizeTier="large")
    ExtraLarge, // 5 XL (36px, optional via sizeTier="xl")
};

struct ButtonColors {
    QColor fill;
    QColor text;
    bool hasFill = true;
};

QColor rgba(int r, int g, int b, qreal a)
{
    return QColor::fromRgbF(r / 255.0, g / 255.0, b / 255.0, qBound(0.0, a, 1.0));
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

QColor paletteAccentColor(const QPalette &palette)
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

QColor paletteButtonTextColor(const QPalette &palette)
{
    const QColor text = palette.color(QPalette::Active, QPalette::ButtonText);
    if (text.isValid()) {
        return text;
    }
    const QColor winText = palette.color(QPalette::Active, QPalette::WindowText);
    if (winText.isValid()) {
        return winText;
    }
    return style::isDarkPalette(palette) ? QColor(Qt::white) : QColor(Qt::black);
}

QColor paletteOnAccentTextColor(const QPalette &palette)
{
    const QColor text = palette.color(QPalette::Active, QPalette::HighlightedText);
    return text.isValid() ? text : QColor(Qt::white);
}

bool hasCustomButtonBrush(const QPalette &palette, const QWidget *widget)
{
    if (widget == nullptr || !widget->testAttribute(Qt::WA_SetPalette) || qApp == nullptr) {
        return false;
    }
    return palette.color(QPalette::Active, QPalette::Button)
        != qApp->palette().color(QPalette::Active, QPalette::Button);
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

bool isDestructiveWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }

    if (widget->property("destructive").toBool()) {
        return true;
    }

    const QString role = widget->property("role").toString().trimmed().toLower();
    if (role == QLatin1String("destructive")) {
        return true;
    }

    const QString btnStyle = widget->property("buttonStyle").toString().trimmed().toLower();
    if (btnStyle == QLatin1String("destructive")) {
        return true;
    }

    if (const auto *absBtn = qobject_cast<const QAbstractButton *>(widget)) {
        if (const auto *box = qobject_cast<const QDialogButtonBox *>(widget->parentWidget())) {
            if (box->buttonRole(const_cast<QAbstractButton *>(absBtn)) == QDialogButtonBox::DestructiveRole) {
                return true;
            }
        }
    }

    return false;
}

bool isTintedWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("tinted").toBool()) {
        return true;
    }
    const QString btnStyle = widget->property("buttonStyle").toString().trimmed().toLower();
    return btnStyle == QLatin1String("tinted");
}

bool isBorderlessWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("borderless").toBool()) {
        return true;
    }
    const QString btnStyle = widget->property("buttonStyle").toString().trimmed().toLower();
    return btnStyle == QLatin1String("borderless");
}

bool isArrowButtonWidget(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    if (widget->property("arrowButton").toBool()) {
        return true;
    }
    const QString btnStyle = widget->property("buttonStyle").toString().trimmed().toLower();
    return btnStyle == QLatin1String("arrow");
}

bool isCheckableButton(const QStyleOption *option, const QWidget *widget)
{
    if (const auto *absBtn = qobject_cast<const QAbstractButton *>(widget)) {
        if (absBtn->isCheckable()) {
            return true;
        }
    }
    return option != nullptr && (option->state & QStyle::State_On);
}

bool isSquareToolArrowShape(const QStyleOptionToolButton *tb, const QWidget *widget)
{
    if (tb == nullptr) {
        return isArrowButtonWidget(widget);
    }
    if (isArrowButtonWidget(widget)) {
        return true;
    }
    if (tb->features & QStyleOptionToolButton::Arrow) {
        return true;
    }
    if (tb->features & QStyleOptionToolButton::MenuButtonPopup) {
        return false;
    }
    if (tb->toolButtonStyle == Qt::ToolButtonIconOnly && tb->text.isEmpty()) {
        if (!tb->rect.isValid() || tb->rect.isEmpty()) {
            return true;
        }
        return qAbs(tb->rect.width() - tb->rect.height()) <= 6;
    }
    return false;
}

ButtonKind resolveButtonKind(const QStyleOption *option, const QWidget *widget)
{
    const bool destructive = isDestructiveWidget(widget);
    const bool tinted = isTintedWidget(widget);
    const bool checkable = isCheckableButton(option, widget);

    if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
        if (destructive) {
            return ButtonKind::BorderedDestructive;
        }
        if (tinted) {
            return ButtonKind::BorderedTinted;
        }
        if (checkable) {
            return ButtonKind::Toggle;
        }
        if (isSquareToolArrowShape(tb, widget)) {
            return ButtonKind::Arrow;
        }
        return ButtonKind::Bordered;
    }

    if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
        const bool isDefault = (btn->features & QStyleOptionButton::DefaultButton);
        const bool isFlat = (btn->features & QStyleOptionButton::Flat)
            && !(btn->features & QStyleOptionButton::CommandLinkButton);

        if (isDefault && destructive) {
            return ButtonKind::BorderedDefaultDestructive;
        }
        if (isDefault) {
            return ButtonKind::BorderedDefault;
        }
        if (destructive) {
            return ButtonKind::BorderedDestructive;
        }
        if (isArrowButtonWidget(widget)) {
            return ButtonKind::Arrow;
        }
        if (isBorderlessWidget(widget)
            || (isFlat && !checkable && !(option->state & QStyle::State_On))) {
            return ButtonKind::Borderless;
        }
        if (checkable) {
            return ButtonKind::Toggle;
        }
        if (tinted) {
            return ButtonKind::BorderedTinted;
        }
        return ButtonKind::Bordered;
    }

    if (destructive) {
        return ButtonKind::BorderedDestructive;
    }
    if (tinted) {
        return ButtonKind::BorderedTinted;
    }
    if (isArrowButtonWidget(widget)) {
        return ButtonKind::Arrow;
    }
    if (option != nullptr && (option->state & QStyle::State_On)) {
        return ButtonKind::Toggle;
    }
    return ButtonKind::Bordered;
}

SizeTier resolveSizeTier(const QWidget *widget)
{
    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return SizeTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return SizeTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return SizeTier::Regular;
        }

        const QString tierProp = widget->property("sizeTier").toString().trimmed().toLower();
        if (tierProp == QLatin1String("mini") || tierProp == QLatin1String("1 mn")) {
            return SizeTier::Mini;
        }
        if (tierProp == QLatin1String("small") || tierProp == QLatin1String("2 sm")) {
            return SizeTier::Small;
        }
        if (tierProp == QLatin1String("regular") || tierProp == QLatin1String("3 rg")) {
            return SizeTier::Regular;
        }
        if (tierProp == QLatin1String("large") || tierProp == QLatin1String("4 lg")) {
            return SizeTier::Large;
        }
        if (tierProp == QLatin1String("xl") || tierProp == QLatin1String("5 xl")) {
            return SizeTier::ExtraLarge;
        }
    }

    // Standard Qt controls always use the Regular (3 Rg) rounded-rect spec.
    return SizeTier::Regular;
}

QMargins paddingForTier(SizeTier tier, bool iconOnly)
{
    if (iconOnly) {
        switch (tier) {
        case SizeTier::Mini:
            return QMargins(1, 1, 1, 1);
        case SizeTier::Small:
            return QMargins(2, 2, 2, 2);
        case SizeTier::Regular:
            return QMargins(4, 4, 4, 4);
        case SizeTier::Large:
            return QMargins(6, 6, 6, 6);
        case SizeTier::ExtraLarge:
            return QMargins(10, 10, 10, 10);
        }
    }

    switch (tier) {
    case SizeTier::Mini:
        return QMargins(7, 2, 7, 1);
    case SizeTier::Small:
        return QMargins(10, 4, 10, 3);
    case SizeTier::Regular:
        return QMargins(16, 4, 16, 4);
    case SizeTier::Large:
        return QMargins(16, 6, 16, 6);
    case SizeTier::ExtraLarge:
        return QMargins(16, 10, 16, 10);
    }

    return QMargins(16, 4, 16, 4);
}

int minHeightForTier(SizeTier tier)
{
    switch (tier) {
    case SizeTier::Mini:
        return 16;
    case SizeTier::Small:
        return 20;
    case SizeTier::Regular:
        return 24;
    case SizeTier::Large:
        return 28;
    case SizeTier::ExtraLarge:
        return 36;
    }
    return 24;
}

qreal cornerRadiusFor(const QRectF &rect,
                      ButtonKind kind,
                      SizeTier tier,
                      bool overGlass,
                      bool circularArrowShape)
{
    if (circularArrowShape
        || kind == ButtonKind::Arrow
        || tier == SizeTier::Large
        || tier == SizeTier::ExtraLarge) {
        return qMin(rect.width(), rect.height()) / 2.0;
    }

    qreal r = 6.0;
    switch (tier) {
    case SizeTier::Mini:
        r = 4.0;
        break;
    case SizeTier::Small:
        r = 5.0;
        break;
    case SizeTier::Regular:
        // Content Area Bordered Destructive 3 Rg specifies radius:5; all other 3 Rg specify 6.
        r = (kind == ButtonKind::BorderedDestructive && !overGlass) ? 5.0 : 6.0;
        break;
    case SizeTier::Large:
    case SizeTier::ExtraLarge:
        break;
    }

    const qreal maxRadius = qMin(rect.width(), rect.height()) / 2.0;
    return qBound(0.0, r, maxRadius);
}

QFont resolveButtonFont(const QStyleOption *option,
                        const QWidget *widget,
                        SizeTier tier,
                        bool arrowWeight,
                        const QFont *painterFont = nullptr)
{
    QFont baseFont;
    if (widget != nullptr) {
        baseFont = widget->font();
    } else if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option)) {
        baseFont = tb->font;
    } else if (painterFont != nullptr) {
        baseFont = *painterFont;
    } else {
        baseFont = QApplication::font();
    }

    const QFont::Weight targetWeight = arrowWeight ? QFont::DemiBold : QFont::Medium;
    if (baseFont.weight() < targetWeight) {
        baseFont.setWeight(targetWeight);
    }

    const bool customWidgetFont = (widget != nullptr && widget->testAttribute(Qt::WA_SetFont));
    if (!customWidgetFont && (tier == SizeTier::Mini || tier == SizeTier::Small)) {
        const qreal scale = (tier == SizeTier::Mini)
            ? (arrowWeight ? (11.0 / 13.0) : (10.0 / 13.0))
            : (arrowWeight ? 1.0 : (11.0 / 13.0));
        if (scale < 0.999) {
            if (baseFont.pixelSize() > 0) {
                baseFont.setPixelSize(qMax(8, qRound(baseFont.pixelSize() * scale)));
            } else if (baseFont.pointSizeF() > 0.0) {
                baseFont.setPointSizeF(qMax(6.5, baseFont.pointSizeF() * scale));
            }
        }
    }

    return baseFont;
}

ButtonColors resolveNeutralBorderedColors(bool dark,
                                          bool overGlass,
                                          bool enabled,
                                          bool pressed,
                                          bool arrowStyle,
                                          bool inactiveDestructive,
                                          const QPalette &palette,
                                          const QWidget *widget)
{
    const QColor btnText = paletteButtonTextColor(palette);

    if (hasCustomButtonBrush(palette, widget)) {
        const QColor base = palette.color(QPalette::Active, QPalette::Button);
        ButtonColors c;
        if (!enabled) {
            c.fill = style::withAlpha(base, 0.40);
            c.text = style::withAlpha(btnText, 0.25);
        } else if (pressed) {
            c.fill = dark
                ? compositeOver(base, rgba(255, 255, 255, 0.12))
                : compositeOver(base, rgba(0, 0, 0, 0.12));
            c.text = btnText;
        } else {
            c.fill = base;
            c.text = btnText;
        }
        return c;
    }

    ButtonColors c;
    const qreal lightIdleTextAlpha = (arrowStyle || inactiveDestructive) ? 0.85 : 0.80;

    if (!dark) {
        if (!overGlass) {
            if (!enabled) {
                c.fill = rgba(0, 0, 0, 0.04);
                c.text = style::withAlpha(btnText, 0.25);
            } else if (pressed) {
                c.fill = rgba(0, 0, 0, 0.16);
                c.text = style::withAlpha(btnText, lightIdleTextAlpha);
            } else {
                c.fill = rgba(0, 0, 0, 0.08);
                c.text = style::withAlpha(btnText, lightIdleTextAlpha);
            }
        } else {
            if (!enabled) {
                c.fill = compositeOver(rgba(0, 0, 0, 0.06), rgba(0, 0, 0, 0.03));
                c.text = style::withAlpha(btnText, (arrowStyle || inactiveDestructive) ? 0.25 : 0.30);
            } else if (pressed) {
                c.fill = compositeOver(rgba(0, 0, 0, 0.12), rgba(0, 0, 0, 0.13));
                c.text = style::withAlpha(btnText, lightIdleTextAlpha);
            } else {
                c.fill = compositeOver(rgba(0, 0, 0, 0.12), rgba(0, 0, 0, 0.07));
                c.text = style::withAlpha(btnText, lightIdleTextAlpha);
            }
        }
    } else {
        if (!overGlass) {
            if (!enabled) {
                c.fill = rgba(255, 255, 255, 0.04);
                c.text = style::withAlpha(btnText, 0.25);
            } else if (pressed) {
                c.fill = rgba(255, 255, 255, 0.16);
                c.text = arrowStyle ? btnText : style::withAlpha(btnText, 0.96);
            } else {
                c.fill = rgba(255, 255, 255, 0.07);
                c.text = btnText;
            }
        } else {
            if (!enabled) {
                c.fill = compositeOver(rgba(255, 255, 255, 0.06), rgba(255, 255, 255, 0.03));
                c.text = style::withAlpha(btnText, 0.30);
            } else if (pressed) {
                c.fill = compositeOver(rgba(255, 255, 255, 0.12), rgba(255, 255, 255, 0.13));
                c.text = style::withAlpha(btnText, 0.96);
            } else {
                c.fill = compositeOver(rgba(255, 255, 255, 0.12), rgba(255, 255, 255, 0.05));
                c.text = style::withAlpha(btnText, 0.96);
            }
        }
    }

    return c;
}

ButtonColors resolveButtonColors(const QStyleOption *option,
                                 const QWidget *widget,
                                 ButtonKind kind,
                                 bool overGlass)
{
    const QPalette &palette = option->palette;
    const bool dark = style::isDarkPalette(palette);
    const bool enabled = (option->state & QStyle::State_Enabled);
    const bool active = (option->state & QStyle::State_Active);
    const bool pressed = enabled && (option->state & QStyle::State_Sunken);
    const bool checked = (option->state & QStyle::State_On);

    const QColor accent = paletteAccentColor(palette);
    const QColor onAccent = paletteOnAccentTextColor(palette);
    const QColor btnText = paletteButtonTextColor(palette);

    switch (kind) {
    case ButtonKind::Arrow:
        return resolveNeutralBorderedColors(
            dark, overGlass, enabled, pressed, true, false, palette, widget);

    case ButtonKind::Borderless: {
        ButtonColors c;
        c.hasFill = false;
        c.fill = QColor(0, 0, 0, 0);
        if (!enabled) {
            c.text = style::withAlpha(accent, 0.50);
        } else if (pressed) {
            c.text = (dark && overGlass)
                ? compositeOver(accent, rgba(255, 255, 255, 0.18))
                : compositeOver(accent, rgba(0, 0, 0, 0.18));
        } else {
            c.text = accent;
        }
        return c;
    }

    case ButtonKind::Bordered:
        return resolveNeutralBorderedColors(
            dark, overGlass, enabled, pressed, false, false, palette, widget);

    case ButtonKind::BorderedDefault: {
        if (!active) {
            return resolveNeutralBorderedColors(
                dark, overGlass, enabled, pressed, false, false, palette, widget);
        }

        ButtonColors c;
        if (!enabled) {
            c.fill = style::withAlpha(accent, 0.40);
            c.text = style::withAlpha(onAccent, 0.50);
        } else if (pressed) {
            if (!dark) {
                c.fill = compositeOver(accent, rgba(0, 0, 0, overGlass ? 0.15 : 0.10));
            } else {
                c.fill = compositeOver(accent, rgba(255, 255, 255, overGlass ? 0.14 : 0.10));
            }
            c.text = onAccent;
        } else {
            c.fill = (!dark && !overGlass)
                ? compositeOver(accent, rgba(0, 0, 0, 0.03))
                : accent;
            c.text = onAccent;
        }
        return c;
    }

    case ButtonKind::BorderedDefaultDestructive: {
        if (!active) {
            return resolveNeutralBorderedColors(
                dark, overGlass, enabled, pressed, false, true, palette, widget);
        }

        ButtonColors c;
        const QColor white(Qt::white);
        if (!dark) {
            if (!overGlass) {
                const QColor redPressed(0xF5, 0x2F, 0x32);
                const QColor redIdle(0xFF, 0x38, 0x3C);
                if (!enabled) {
                    c.fill = style::withAlpha(redPressed, 0.40);
                    c.text = style::withAlpha(white, 0.50);
                } else if (pressed) {
                    c.fill = compositeOver(redPressed, rgba(0, 0, 0, 0.10));
                    c.text = white;
                } else {
                    c.fill = redIdle;
                    c.text = white;
                }
            } else {
                const QColor redDisabledPressed(0xF5, 0x2F, 0x32);
                const QColor redIdle(0xFF, 0x47, 0x47);
                if (!enabled) {
                    c.fill = style::withAlpha(redDisabledPressed, 0.50);
                    c.text = style::withAlpha(white, 0.25);
                } else if (pressed) {
                    c.fill = compositeOver(redDisabledPressed, rgba(0, 0, 0, 0.15));
                    c.text = white;
                } else {
                    c.fill = redIdle;
                    c.text = white;
                }
            }
        } else {
            if (!overGlass) {
                const QColor redAlt(0xFF, 0x47, 0x47);
                const QColor redIdle(0xFF, 0x42, 0x45);
                if (!enabled) {
                    c.fill = style::withAlpha(redAlt, 0.40);
                    c.text = style::withAlpha(white, 0.50);
                } else if (pressed) {
                    c.fill = compositeOver(redAlt, rgba(255, 255, 255, 0.10));
                    c.text = white;
                } else {
                    c.fill = redIdle;
                    c.text = white;
                }
            } else {
                const QColor redGlass(0xFF, 0x47, 0x47);
                if (!enabled) {
                    c.fill = style::withAlpha(redGlass, 0.50);
                    c.text = style::withAlpha(white, 0.25);
                } else if (pressed) {
                    c.fill = compositeOver(redGlass, rgba(255, 255, 255, 0.15));
                    c.text = white;
                } else {
                    c.fill = redGlass;
                    c.text = white;
                }
            }
        }
        return c;
    }

    case ButtonKind::BorderedDestructive: {
        if (!active) {
            return resolveNeutralBorderedColors(
                dark, overGlass, enabled, pressed, false, true, palette, widget);
        }

        ButtonColors c;
        if (!dark) {
            const QColor red(0xFF, 0x38, 0x3C);
            if (!overGlass) {
                const QColor base = compositeOver(red, rgba(0, 0, 0, 0.10));
                if (!enabled) {
                    c.fill = style::withAlpha(base, 0.10);
                    c.text = style::withAlpha(red, 0.40);
                } else if (pressed) {
                    c.fill = style::withAlpha(base, 0.28);
                    c.text = red;
                } else {
                    c.fill = style::withAlpha(base, 0.20);
                    c.text = red;
                }
            } else {
                if (!enabled) {
                    c.fill = style::withAlpha(red, 0.10);
                    c.text = style::withAlpha(red, 0.25);
                } else if (pressed) {
                    c.fill = style::withAlpha(compositeOver(red, rgba(0, 0, 0, 0.03)), 0.30);
                    c.text = red;
                } else {
                    c.fill = style::withAlpha(compositeOver(red, rgba(0, 0, 0, 0.02)), 0.20);
                    c.text = red;
                }
            }
        } else {
            const QColor red(0xFF, 0x42, 0x45);
            if (!overGlass) {
                const QColor base = compositeOver(red, rgba(255, 255, 255, 0.14));
                if (!enabled) {
                    c.fill = style::withAlpha(base, 0.12);
                    c.text = style::withAlpha(red, 0.40);
                } else if (pressed) {
                    c.fill = style::withAlpha(base, 0.28);
                    c.text = red;
                } else {
                    c.fill = style::withAlpha(base, 0.20);
                    c.text = red;
                }
            } else {
                if (!enabled) {
                    c.fill = style::withAlpha(red, 0.10);
                    c.text = style::withAlpha(red, 0.25);
                } else if (pressed) {
                    c.fill = style::withAlpha(compositeOver(red, rgba(255, 255, 255, 0.04)), 0.30);
                    c.text = red;
                } else {
                    c.fill = style::withAlpha(compositeOver(red, rgba(255, 255, 255, 0.03)), 0.20);
                    c.text = red;
                }
            }
        }
        return c;
    }

    case ButtonKind::BorderedTinted: {
        if (!active) {
            return resolveNeutralBorderedColors(
                dark, overGlass, enabled, pressed, false, false, palette, widget);
        }

        ButtonColors c;
        if (!dark) {
            if (!overGlass) {
                const QColor base = compositeOver(accent, rgba(0, 0, 0, 0.10));
                if (!enabled) {
                    c.fill = style::withAlpha(base, 0.10);
                    c.text = style::withAlpha(accent, 0.40);
                } else if (pressed) {
                    c.fill = style::withAlpha(base, 0.28);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(base, 0.22);
                    c.text = accent;
                }
            } else {
                if (!enabled) {
                    c.fill = style::withAlpha(accent, 0.10);
                    c.text = style::withAlpha(accent, 0.25);
                } else if (pressed) {
                    c.fill = style::withAlpha(compositeOver(accent, rgba(0, 0, 0, 0.03)), 0.30);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(compositeOver(accent, rgba(0, 0, 0, 0.02)), 0.20);
                    c.text = accent;
                }
            }
        } else {
            if (!overGlass) {
                const QColor base = compositeOver(accent, rgba(255, 255, 255, 0.14));
                if (!enabled) {
                    c.fill = style::withAlpha(base, 0.12);
                    c.text = style::withAlpha(accent, 0.40);
                } else if (pressed) {
                    c.fill = style::withAlpha(base, 0.28);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(base, 0.20);
                    c.text = accent;
                }
            } else {
                if (!enabled) {
                    c.fill = style::withAlpha(accent, 0.10);
                    c.text = style::withAlpha(accent, 0.25);
                } else if (pressed) {
                    c.fill = style::withAlpha(compositeOver(accent, rgba(255, 255, 255, 0.04)), 0.30);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(compositeOver(accent, rgba(255, 255, 255, 0.03)), 0.20);
                    c.text = accent;
                }
            }
        }
        return c;
    }

    case ButtonKind::Toggle: {
        ButtonColors c;
        if (!active) {
            if (!overGlass) {
                if (!dark) {
                    if (!enabled) {
                        c.fill = rgba(0, 0, 0, 0.04);
                        c.text = style::withAlpha(btnText, 0.25);
                    } else if (pressed) {
                        c.fill = rgba(0, 0, 0, 0.16);
                        c.text = style::withAlpha(btnText, 0.85);
                    } else {
                        c.fill = rgba(0, 0, 0, 0.08);
                        c.text = style::withAlpha(btnText, 0.85);
                    }
                } else {
                    if (!enabled) {
                        c.fill = rgba(255, 255, 255, 0.04);
                        c.text = style::withAlpha(btnText, 0.25);
                    } else if (pressed) {
                        c.fill = rgba(255, 255, 255, 0.16);
                        c.text = btnText;
                    } else {
                        c.fill = rgba(255, 255, 255, 0.08);
                        c.text = btnText;
                    }
                }
            } else {
                if (!dark) {
                    if (!enabled) {
                        c.fill = rgba(0, 0, 0, checked ? 0.05 : 0.03);
                        c.text = style::withAlpha(btnText, 0.30);
                    } else {
                        c.fill = rgba(0, 0, 0, checked ? 0.11 : 0.06);
                        c.text = style::withAlpha(btnText, 0.55);
                    }
                } else {
                    if (!enabled) {
                        c.fill = rgba(255, 255, 255, checked ? 0.05 : 0.04);
                        c.text = style::withAlpha(btnText, 0.30);
                    } else {
                        c.fill = rgba(255, 255, 255, checked ? 0.11 : 0.06);
                        c.text = style::withAlpha(btnText, 0.54);
                    }
                }
            }
            return c;
        }

        // Active window Toggle
        if (!overGlass) {
            if (checked) {
                if (!enabled) {
                    c.fill = style::withAlpha(accent, 0.02);
                    c.text = style::withAlpha(accent, 0.40);
                } else if (pressed) {
                    c.fill = style::withAlpha(accent, 0.16);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(accent, 0.06);
                    c.text = accent;
                }
            } else {
                const QColor neutralOverlay = dark ? QColor(Qt::white) : QColor(Qt::black);
                const QColor idleText = dark ? btnText : style::withAlpha(btnText, 0.85);
                if (!enabled) {
                    c.fill = style::withAlpha(neutralOverlay, 0.02);
                    c.text = style::withAlpha(btnText, 0.25);
                } else if (pressed) {
                    c.fill = style::withAlpha(neutralOverlay, 0.13);
                    c.text = idleText;
                } else {
                    c.fill = style::withAlpha(neutralOverlay, 0.05);
                    c.text = idleText;
                }
            }
            return c;
        }

        // Active window + Over-glass Toggle
        if (!dark) {
            if (checked) {
                if (!enabled) {
                    c.fill = style::withAlpha(accent, 0.015);
                    c.text = style::withAlpha(accent, 0.15);
                } else if (pressed) {
                    c.fill = style::withAlpha(accent, 0.30);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(accent, 0.16);
                    c.text = accent;
                }
            } else {
                if (!enabled) {
                    c.fill = style::withAlpha(accent, 0.03);
                    c.text = style::withAlpha(accent, 0.30);
                } else if (pressed) {
                    c.fill = style::withAlpha(accent, 0.15);
                    c.text = accent;
                } else {
                    c.fill = style::withAlpha(accent, 0.06);
                    c.text = accent;
                }
            }
        } else {
            if (checked) {
                if (!enabled) {
                    c.fill = compositeOver(rgba(0, 0, 0, 0.35), style::withAlpha(accent, 0.20));
                    c.text = style::withAlpha(accent, 0.30);
                } else if (pressed) {
                    c.fill = style::withAlpha(accent, 0.25);
                    c.text = accent;
                } else {
                    c.fill = compositeOver(rgba(0, 0, 0, 0.25), style::withAlpha(accent, 0.20));
                    c.text = accent;
                }
            } else {
                if (!enabled) {
                    c.fill = compositeOver(rgba(0, 0, 0, 0.05), style::withAlpha(accent, 0.03));
                    c.text = style::withAlpha(accent, 0.30);
                } else if (pressed) {
                    c.fill = style::withAlpha(accent, 0.16);
                    c.text = accent;
                } else {
                    c.fill = compositeOver(rgba(0, 0, 0, 0.20), style::withAlpha(accent, 0.09));
                    c.text = accent;
                }
            }
        }
        return c;
    }
    }

    return ButtonColors{};
}

void drawChevron(QPainter *painter,
                 const QRect &rect,
                 Qt::ArrowType arrowType,
                 const QColor &color,
                 SizeTier tier)
{
    if (arrowType == Qt::NoArrow || !rect.isValid() || rect.isEmpty()) {
        return;
    }

    const QRectF r(rect);
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = qBound(2.2, qMin(r.width(), r.height()) * 0.22, 4.4);
    const qreal strokeWidth = (tier == SizeTier::Mini) ? 1.35 : 1.65;

    QPainterPath path;
    switch (arrowType) {
    case Qt::DownArrow:
        path.moveTo(cx - s, cy - s * 0.45);
        path.lineTo(cx, cy + s * 0.55);
        path.lineTo(cx + s, cy - s * 0.45);
        break;
    case Qt::UpArrow:
        path.moveTo(cx - s, cy + s * 0.45);
        path.lineTo(cx, cy - s * 0.55);
        path.lineTo(cx + s, cy + s * 0.45);
        break;
    case Qt::RightArrow:
        path.moveTo(cx - s * 0.45, cy - s);
        path.lineTo(cx + s * 0.55, cy);
        path.lineTo(cx - s * 0.45, cy + s);
        break;
    case Qt::LeftArrow:
        path.moveTo(cx + s * 0.45, cy - s);
        path.lineTo(cx - s * 0.55, cy);
        path.lineTo(cx + s * 0.45, cy + s);
        break;
    case Qt::NoArrow:
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(color, strokeWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
    painter->restore();
}

void drawFocusOutline(QPainter *painter,
                      const QStyleOption *option,
                      ButtonKind kind,
                      SizeTier tier,
                      bool overGlass,
                      bool circularArrowShape)
{
    if (!(option->state & QStyle::State_HasFocus)
        || !(option->state & QStyle::State_KeyboardFocusChange)) {
        return;
    }

    const bool solidAccentFill = (option->state & QStyle::State_Active)
        && (kind == ButtonKind::BorderedDefault || kind == ButtonKind::BorderedDefaultDestructive);

    const qreal inset = solidAccentFill ? 2.0 : 0.75;
    const QRectF focusRect = QRectF(option->rect).adjusted(inset, inset, -inset, -inset);
    if (focusRect.width() <= 2.0 || focusRect.height() <= 2.0) {
        return;
    }

    const qreal baseRadius = cornerRadiusFor(
        QRectF(option->rect), kind, tier, overGlass, circularArrowShape);
    const qreal focusRadius = qMax(1.0, baseRadius - inset);
    const QPainterPath path = style::smoothRoundedRectPath(
        focusRect, focusRadius, style::kSquircleSmoothing);

    const QColor ringColor = solidAccentFill
        ? style::withAlpha(paletteOnAccentTextColor(option->palette), 0.85)
        : style::withAlpha(paletteAccentColor(option->palette), 0.75);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(ringColor, 1.5));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
    painter->restore();
}

void paintPanelRect(const QRect &rect,
                    const QStyleOption *option,
                    QPainter *painter,
                    const QWidget *widget,
                    ButtonKind kind,
                    SizeTier tier,
                    bool overGlass,
                    bool circularArrowShape)
{
    if (!rect.isValid() || rect.isEmpty()) {
        return;
    }

    const ButtonColors colors = resolveButtonColors(option, widget, kind, overGlass);
    if (!colors.hasFill || colors.fill.alpha() <= 0) {
        return;
    }

    const QRectF r(rect);
    const qreal radius = cornerRadiusFor(r, kind, tier, overGlass, circularArrowShape);
    const QPainterPath path = style::smoothRoundedRectPath(r, radius, style::kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, colors.fill);
    painter->restore();
}

bool isCommandLinkPushButton(const QStyleOption *option)
{
    if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
        return (btn->features & QStyleOptionButton::CommandLinkButton) != 0;
    }
    return false;
}

bool delegateCommandLinkToBase(const QStyle *style,
                               QStyle::ControlElement element,
                               const QStyleOption *option,
                               QPainter *painter,
                               const QWidget *widget)
{
    if (!isCommandLinkPushButton(option)) {
        return false;
    }
    if (const auto *proxy = qobject_cast<const QProxyStyle *>(style)) {
        if (proxy->baseStyle() != nullptr) {
            proxy->baseStyle()->drawControl(element, option, painter, widget);
            return true;
        }
    }
    return false;
}

int menuIndicatorExtent(const QStyle *style, const QStyleOption *option, const QWidget *widget)
{
    return style != nullptr
        ? style->pixelMetric(QStyle::PM_MenuButtonIndicator, option, widget)
        : 12;
}

QMargins computeAdjustedPadding(const QRect &rect,
                                const QSize &contentNeeded,
                                const QMargins &desiredPad,
                                int extraTrailing)
{
    int leftPad = desiredPad.left();
    int rightPad = desiredPad.right();
    int topPad = desiredPad.top();
    int bottomPad = desiredPad.bottom();

    const int availW = qMax(0, rect.width() - extraTrailing);
    if (availW < contentNeeded.width() + leftPad + rightPad) {
        const int padBudgetH = qMax(0, availW - contentNeeded.width());
        const int totalDesiredH = leftPad + rightPad;
        if (totalDesiredH > 0) {
            leftPad = qMin(leftPad, (padBudgetH * leftPad) / totalDesiredH);
            rightPad = qMin(rightPad, padBudgetH - leftPad);
        } else {
            leftPad = 0;
            rightPad = 0;
        }
    }

    const int availH = qMax(0, rect.height());
    if (availH < contentNeeded.height() + topPad + bottomPad) {
        const int padBudgetV = qMax(0, availH - contentNeeded.height());
        const int totalDesiredV = topPad + bottomPad;
        if (totalDesiredV > 0) {
            topPad = qMin(topPad, (padBudgetV * topPad) / totalDesiredV);
            bottomPad = qMin(bottomPad, padBudgetV - topPad);
        } else {
            topPad = 0;
            bottomPad = 0;
        }
    }

    return QMargins(leftPad, topPad, rightPad, bottomPad);
}

QSize pushButtonLabelNeededSize(const QStyleOptionButton *btn,
                                const QWidget *widget,
                                SizeTier tier)
{
    const QFont labelFont = resolveButtonFont(btn, widget, tier, false);
    const QFontMetrics fm(labelFont);

    int w = 0;
    int h = 0;
    if (!btn->icon.isNull()) {
        const QSize iconSz = btn->iconSize.isValid() ? btn->iconSize : QSize(16, 16);
        w += iconSz.width();
        h = qMax(h, iconSz.height());
    }
    if (!btn->text.isEmpty()) {
        const QSize textSz = fm.size(Qt::TextShowMnemonic, btn->text);
        if (!btn->icon.isNull()) {
            w += 4;
        }
        w += textSz.width();
        h = qMax(h, textSz.height());
    }
    return QSize(w, h);
}

QSize toolButtonLabelNeededSize(const QStyleOptionToolButton *tb,
                                const QWidget *widget,
                                SizeTier tier)
{
    const bool arrowStyle = isSquareToolArrowShape(tb, widget);
    const QFont labelFont = resolveButtonFont(tb, widget, tier, arrowStyle);
    const QFontMetrics fm(labelFont);

    const QSize iconSz = tb->iconSize.isValid() ? tb->iconSize : QSize(16, 16);
    const QSize textSz = tb->text.isEmpty()
        ? QSize(0, 0)
        : fm.size(Qt::TextShowMnemonic, tb->text);

    if (tb->toolButtonStyle == Qt::ToolButtonIconOnly
        || (tb->text.isEmpty() && !(tb->features & QStyleOptionToolButton::Arrow))) {
        return iconSz;
    }
    if (tb->toolButtonStyle == Qt::ToolButtonTextOnly || tb->icon.isNull()) {
        return textSz;
    }
    if (tb->toolButtonStyle == Qt::ToolButtonTextUnderIcon) {
        return QSize(qMax(iconSz.width(), textSz.width()),
                     iconSz.height() + 4 + textSz.height());
    }
    return QSize(iconSz.width() + 4 + textSz.width(),
                 qMax(iconSz.height(), textSz.height()));
}

QRect pushButtonContentsRect(const QStyle *style,
                             const QStyleOptionButton *btn,
                             const QWidget *widget)
{
    const SizeTier tier = resolveSizeTier(widget);
    const bool iconOnly = btn->text.isEmpty() && !btn->icon.isNull();
    const QMargins desiredPad = paddingForTier(tier, iconOnly);
    const bool hasMenu = (btn->features & QStyleOptionButton::HasMenu) != 0;
    const int mbi = hasMenu ? menuIndicatorExtent(style, btn, widget) : 0;
    const int menuReserve = hasMenu ? (mbi + 4) : 0;

    const QSize needed = pushButtonLabelNeededSize(btn, widget, tier);
    const QMargins pad = computeAdjustedPadding(btn->rect, needed, desiredPad, menuReserve);

    QRect logical(btn->rect.left() + pad.left(),
                  btn->rect.top() + pad.top(),
                  qMax(0, btn->rect.width() - pad.left() - pad.right() - menuReserve),
                  qMax(0, btn->rect.height() - pad.top() - pad.bottom()));

    return QStyle::visualRect(btn->direction, btn->rect, logical);
}

QColor resolveToolButtonForegroundColor(const QStyleOptionToolButton *tb,
                                        const QWidget *widget,
                                        ButtonKind kind,
                                        bool overGlass,
                                        bool hasPanel)
{
    if (hasPanel) {
        return resolveButtonColors(tb, widget, kind, overGlass).text;
    }

    const bool dark = style::isDarkPalette(tb->palette);
    const bool enabled = (tb->state & QStyle::State_Enabled);
    const bool active = (tb->state & QStyle::State_Active);
    const QColor btnText = paletteButtonTextColor(tb->palette);

    if (!enabled) {
        return style::withAlpha(btnText, (dark || overGlass) ? 0.30 : 0.25);
    }
    if (overGlass && !active) {
        return style::withAlpha(btnText, dark ? 0.54 : 0.55);
    }
    return dark
        ? style::withAlpha(btnText, overGlass ? 0.96 : 1.0)
        : style::withAlpha(btnText, 0.85);
}

// QTabBar's scroll buttons are plain QToolButtons; draw them flat so they do
// not cover the tabs with an opaque pill.
bool isTabScrollButton(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    const QString name = widget->objectName();
    return (name == QLatin1String("ScrollLeftButton")
            || name == QLatin1String("ScrollRightButton"))
        && qobject_cast<const QTabBar *>(widget->parentWidget()) != nullptr;
}

} // namespace

void polishButton(QAbstractButton *button)
{
    if (button == nullptr) {
        return;
    }
    if (qobject_cast<QPushButton *>(button) == nullptr
        && qobject_cast<QToolButton *>(button) == nullptr) {
        return;
    }
    button->setAttribute(Qt::WA_Hover, true);
}

void unpolishButton(QAbstractButton *button)
{
    if (button == nullptr) {
        return;
    }
    if (qobject_cast<QPushButton *>(button) == nullptr
        && qobject_cast<QToolButton *>(button) == nullptr) {
        return;
    }
    button->setAttribute(Qt::WA_Hover, false);
}

int buttonPixelMetric(QStyle::PixelMetric metric,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled)
{
    switch (metric) {
    case QStyle::PM_ButtonMargin:
        handled = true;
        return 4;
    case QStyle::PM_ButtonDefaultIndicator:
    case QStyle::PM_ButtonShiftHorizontal:
    case QStyle::PM_ButtonShiftVertical:
        handled = true;
        return 0;
    case QStyle::PM_MenuButtonIndicator:
        handled = true;
        if (option != nullptr && option->rect.isValid() && option->rect.height() > 0) {
            return qBound(10, option->rect.height() / 2, 12);
        }
        return 12;
    case QStyle::PM_ButtonIconSize:
        handled = true;
        return (resolveSizeTier(widget) == SizeTier::Mini) ? 12 : 16;
    default:
        handled = false;
        return 0;
    }
}

int buttonStyleHint(QStyle::StyleHint hint, bool &handled)
{
    switch (hint) {
    case QStyle::SH_EtchDisabledText:
    case QStyle::SH_DitherDisabledText:
        handled = true;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize buttonSizeFromContents(QStyle::ContentsType type,
                             const QStyleOption *option,
                             const QSize &size,
                             const QWidget *widget,
                             bool &handled)
{
    if (type == QStyle::CT_PushButton) {
        if (isCommandLinkPushButton(option)) {
            handled = false;
            return size;
        }

        const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (btn == nullptr) {
            handled = false;
            return size;
        }

        const SizeTier tier = resolveSizeTier(widget);
        const bool iconOnly = btn->text.isEmpty() && !btn->icon.isNull();
        const QMargins pad = paddingForTier(tier, iconOnly);
        const bool hasMenu = (btn->features & QStyleOptionButton::HasMenu) != 0;
        constexpr int kMenuIndicatorW = 12;

        int contentW = 0;
        int contentH = 0;
        if (iconOnly) {
            const QSize iconSz = btn->iconSize.isValid() ? btn->iconSize : QSize(16, 16);
            contentW = iconSz.width();
            contentH = iconSz.height();
        } else {
            const QSize needed = pushButtonLabelNeededSize(btn, widget, tier);
            // QPushButton::sizeHint() includes PM_MenuButtonIndicator in size.width() already.
            const int baseW = hasMenu ? qMax(0, size.width() - kMenuIndicatorW) : size.width();
            contentW = qMax(baseW, needed.width());
            contentH = qMax(size.height(), needed.height());
        }

        int w = contentW + pad.left() + pad.right();
        int h = qMax(minHeightForTier(tier), contentH + pad.top() + pad.bottom());

        if (hasMenu) {
            w += kMenuIndicatorW + 4;
        }

        if (iconOnly && !hasMenu) {
            w = qMax(w, h);
        }

        handled = true;
        return QSize(w, h);
    }

    if (type == QStyle::CT_ToolButton) {
        const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        if (tb == nullptr) {
            handled = false;
            return size;
        }

        const SizeTier tier = resolveSizeTier(widget);
        const bool arrowStyle = isSquareToolArrowShape(tb, widget);
        const bool iconOrArrowOnly = arrowStyle
            || (tb->toolButtonStyle == Qt::ToolButtonIconOnly && tb->text.isEmpty());
        const bool splitMenu = (tb->features & QStyleOptionToolButton::MenuButtonPopup) != 0;
        constexpr int kMenuIndicatorW = 12;

        const QSize needed = toolButtonLabelNeededSize(tb, widget, tier);
        // QToolButton::sizeHint() includes PM_MenuButtonIndicator in size.width() when splitMenu.
        const int baseW = splitMenu ? qMax(0, size.width() - kMenuIndicatorW) : size.width();
        const int contentW = qMax(baseW, needed.width());
        const int contentH = qMax(size.height(), needed.height());

        const QMargins pad = paddingForTier(tier, iconOrArrowOnly);
        int w = contentW + pad.left() + pad.right() + (splitMenu ? kMenuIndicatorW : 0);
        int h = qMax(minHeightForTier(tier), contentH + pad.top() + pad.bottom());

        if (iconOrArrowOnly && !splitMenu) {
            const int side = qMax(w, h);
            w = side;
            h = side;
        }

        handled = true;
        return QSize(w, h);
    }

    handled = false;
    return size;
}

QRect buttonSubElementRect(const QStyle *style,
                           QStyle::SubElement element,
                           const QStyleOption *option,
                           const QWidget *widget,
                           bool &handled)
{
    if (isCommandLinkPushButton(option)) {
        handled = false;
        return QRect();
    }

    switch (element) {
    case QStyle::SE_PushButtonContents:
        if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            handled = true;
            return pushButtonContentsRect(style, btn, widget);
        }
        break;
    case QStyle::SE_PushButtonBevel:
    case QStyle::SE_PushButtonFocusRect:
        if (option != nullptr) {
            handled = true;
            return option->rect;
        }
        break;
    default:
        break;
    }

    handled = false;
    return QRect();
}

void drawButtonPanel(const QStyleOption *option,
                     QPainter *painter,
                     const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const ButtonKind kind = resolveButtonKind(option, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);

    paintPanelRect(option->rect, option, painter, widget, kind, tier, overGlass, false);
}

void drawToolButtonPanel(const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const ButtonKind kind = resolveButtonKind(option, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);
    const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    const bool circular = isSquareToolArrowShape(tb, widget);

    paintPanelRect(option->rect, option, painter, widget, kind, tier, overGlass, circular);
}

void drawPushButton(const QStyle *style,
                    const QStyleOption *option,
                    QPainter *painter,
                    const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }
    if (delegateCommandLinkToBase(style, QStyle::CE_PushButton, option, painter, widget)) {
        return;
    }

    const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (btn == nullptr) {
        return;
    }

    drawPushButtonBevel(style, btn, painter, widget);

    QStyleOptionButton subopt(*btn);
    subopt.rect = (style != nullptr)
        ? style->subElementRect(QStyle::SE_PushButtonContents, btn, widget)
        : pushButtonContentsRect(nullptr, btn, widget);
    drawPushButtonLabel(style, &subopt, painter, widget);

    const ButtonKind kind = resolveButtonKind(btn, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);
    drawFocusOutline(painter, btn, kind, tier, overGlass, false);
}

void drawPushButtonBevel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }
    if (delegateCommandLinkToBase(style, QStyle::CE_PushButtonBevel, option, painter, widget)) {
        return;
    }

    const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (btn == nullptr) {
        drawButtonPanel(option, painter, widget);
        return;
    }

    const ButtonKind kind = resolveButtonKind(btn, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);

    const bool isFlat = (btn->features & QStyleOptionButton::Flat) != 0;
    const bool skipPanelForFlatToggle = isFlat
        && kind == ButtonKind::Toggle
        && !(btn->state & (QStyle::State_On | QStyle::State_Sunken | QStyle::State_MouseOver));

    if (!skipPanelForFlatToggle) {
        paintPanelRect(btn->rect, btn, painter, widget, kind, tier, overGlass, false);
    }

    if (btn->features & QStyleOptionButton::HasMenu) {
        const bool iconOnly = btn->text.isEmpty() && !btn->icon.isNull();
        const QMargins desiredPad = paddingForTier(tier, iconOnly);
        const int mbi = menuIndicatorExtent(style, btn, widget);
        const QSize needed = pushButtonLabelNeededSize(btn, widget, tier);
        const QMargins pad = computeAdjustedPadding(btn->rect, needed, desiredPad, mbi + 4);
        const QRect logicalArrow(
            btn->rect.right() - pad.right() - mbi + 1,
            btn->rect.top(),
            mbi,
            btn->rect.height());
        const QRect arrowRect = QStyle::visualRect(btn->direction, btn->rect, logicalArrow);
        const QColor arrowColor = resolveButtonColors(btn, widget, kind, overGlass).text;
        drawChevron(painter, arrowRect, Qt::DownArrow, arrowColor, tier);
    }
}

void drawPushButtonLabel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }
    if (delegateCommandLinkToBase(style, QStyle::CE_PushButtonLabel, option, painter, widget)) {
        return;
    }

    const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (btn == nullptr) {
        return;
    }

    const ButtonKind kind = resolveButtonKind(btn, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);
    const ButtonColors colors = resolveButtonColors(btn, widget, kind, overGlass);

    const QRect bounds = btn->rect;
    if (!bounds.isValid() || bounds.isEmpty()) {
        return;
    }

    const bool enabled = (btn->state & QStyle::State_Enabled);
    const QIcon::Mode iconMode = !enabled
        ? QIcon::Disabled
        : ((btn->state & QStyle::State_MouseOver) ? QIcon::Active : QIcon::Normal);
    const QIcon::State iconState = (btn->state & QStyle::State_On) ? QIcon::On : QIcon::Off;

    const QFont pFont = painter->font();
    const QFont labelFont = resolveButtonFont(btn, widget, tier, false, &pFont);
    const QFontMetrics fm(labelFont);

    int textFlags = Qt::AlignCenter | Qt::TextShowMnemonic;
    if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, btn, widget)) {
        textFlags |= Qt::TextHideMnemonic;
    }

    painter->save();
    painter->setFont(labelFont);
    painter->setPen(colors.text);

    if (btn->icon.isNull()) {
        if (!btn->text.isEmpty()) {
            painter->drawText(bounds, textFlags, btn->text);
        }
        painter->restore();
        return;
    }

    const QSize requestedIconSize = btn->iconSize.isValid() ? btn->iconSize : QSize(16, 16);
    QSize iconSize = btn->icon.actualSize(requestedIconSize, iconMode, iconState);
    if (iconSize.isEmpty()) {
        iconSize = requestedIconSize;
    }
    iconSize.setWidth(qMin(iconSize.width(), requestedIconSize.width()));
    iconSize.setHeight(qMin(iconSize.height(), requestedIconSize.height()));

    if (btn->text.isEmpty()) {
        const QRect iconRect(
            bounds.left() + (bounds.width() - iconSize.width()) / 2,
            bounds.top() + (bounds.height() - iconSize.height()) / 2,
            iconSize.width(),
            iconSize.height());
        btn->icon.paint(painter, iconRect, Qt::AlignCenter, iconMode, iconState);
        painter->restore();
        return;
    }

    constexpr int kIconTextGap = 4;
    const QSize textSize = fm.size(textFlags, btn->text);
    const int totalW = iconSize.width() + kIconTextGap + textSize.width();
    const int startX = bounds.left() + qMax(0, (bounds.width() - totalW) / 2);

    const QRect logicalIconRect(
        startX,
        bounds.top() + (bounds.height() - iconSize.height()) / 2,
        iconSize.width(),
        iconSize.height());
    const int textAvailW = qMax(0, bounds.right() - (startX + iconSize.width() + kIconTextGap) + 1);
    const QRect logicalTextRect(
        startX + iconSize.width() + kIconTextGap,
        bounds.top(),
        textAvailW,
        bounds.height());

    const QRect visualIconRect = QStyle::visualRect(btn->direction, bounds, logicalIconRect);
    const QRect visualTextRect = QStyle::visualRect(btn->direction, bounds, logicalTextRect);

    btn->icon.paint(painter, visualIconRect, Qt::AlignCenter, iconMode, iconState);

    int alignedFlags = QStyle::visualAlignment(btn->direction, Qt::AlignLeft)
        | Qt::AlignVCenter
        | Qt::TextShowMnemonic;
    if (textFlags & Qt::TextHideMnemonic) {
        alignedFlags |= Qt::TextHideMnemonic;
    }
    painter->drawText(visualTextRect, alignedFlags, btn->text);
    painter->restore();
}

void drawToolButtonLabel(const QStyle *style,
                         const QStyleOption *option,
                         QPainter *painter,
                         const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (tb == nullptr) {
        return;
    }

    const QRect bounds = tb->rect;
    if (!bounds.isValid() || bounds.isEmpty()) {
        return;
    }

    const ButtonKind kind = resolveButtonKind(tb, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);

    QStyle::State bflags = tb->state;
    if (((bflags & QStyle::State_AutoRaise) || isTabScrollButton(widget))
        && (!(bflags & QStyle::State_MouseOver) || !(bflags & QStyle::State_Enabled))) {
        bflags &= ~QStyle::State_Raised;
    }
    const bool hasPanel = !(bflags & QStyle::State_AutoRaise)
        || (bflags & (QStyle::State_Sunken | QStyle::State_On | QStyle::State_Raised));

    const QColor fgColor = resolveToolButtonForegroundColor(tb, widget, kind, overGlass, hasPanel);
    const bool arrowFeature = (tb->features & QStyleOptionToolButton::Arrow) != 0;
    const QFont pFont = painter->font();
    const QFont labelFont = resolveButtonFont(
        tb, widget, tier, kind == ButtonKind::Arrow || arrowFeature, &pFont);

    if (arrowFeature) {
        drawChevron(painter, bounds, tb->arrowType, fgColor, tier);
        return;
    }

    const bool enabled = (tb->state & QStyle::State_Enabled);
    const QIcon::Mode iconMode = !enabled
        ? QIcon::Disabled
        : ((tb->state & QStyle::State_MouseOver) ? QIcon::Active : QIcon::Normal);
    const QIcon::State iconState = (tb->state & QStyle::State_On) ? QIcon::On : QIcon::Off;

    int textFlags = Qt::AlignCenter | Qt::TextShowMnemonic;
    if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, tb, widget)) {
        textFlags |= Qt::TextHideMnemonic;
    }

    painter->save();
    painter->setFont(labelFont);
    painter->setPen(fgColor);

    if (tb->toolButtonStyle == Qt::ToolButtonTextOnly
        || (tb->icon.isNull() && !tb->text.isEmpty())) {
        painter->drawText(bounds, textFlags, tb->text);
        painter->restore();
        return;
    }

    const QSize requestedIconSize = tb->iconSize.isValid() ? tb->iconSize : QSize(16, 16);
    QSize iconSize = tb->icon.actualSize(requestedIconSize, iconMode, iconState);
    if (iconSize.isEmpty()) {
        iconSize = requestedIconSize;
    }
    iconSize.setWidth(qMin(iconSize.width(), requestedIconSize.width()));
    iconSize.setHeight(qMin(iconSize.height(), requestedIconSize.height()));

    if (tb->toolButtonStyle == Qt::ToolButtonIconOnly || tb->text.isEmpty()) {
        const QRect iconRect(
            bounds.left() + (bounds.width() - iconSize.width()) / 2,
            bounds.top() + (bounds.height() - iconSize.height()) / 2,
            iconSize.width(),
            iconSize.height());
        tb->icon.paint(painter, iconRect, Qt::AlignCenter, iconMode, iconState);
        painter->restore();
        return;
    }

    const QFontMetrics fm(labelFont);
    const QSize textSize = fm.size(textFlags, tb->text);
    constexpr int kGap = 4;

    if (tb->toolButtonStyle == Qt::ToolButtonTextUnderIcon) {
        const int totalH = iconSize.height() + kGap + textSize.height();
        const int startY = bounds.top() + qMax(0, (bounds.height() - totalH) / 2);
        const QRect iconRect(
            bounds.left() + (bounds.width() - iconSize.width()) / 2,
            startY,
            iconSize.width(),
            iconSize.height());
        const QRect textRect(
            bounds.left(),
            startY + iconSize.height() + kGap,
            bounds.width(),
            qMax(0, bounds.bottom() - (startY + iconSize.height() + kGap) + 1));

        tb->icon.paint(painter, iconRect, Qt::AlignCenter, iconMode, iconState);
        painter->drawText(textRect, textFlags, tb->text);
        painter->restore();
        return;
    }

    // Qt::ToolButtonTextBesideIcon
    const int totalW = iconSize.width() + kGap + textSize.width();
    const int startX = bounds.left() + qMax(0, (bounds.width() - totalW) / 2);
    const QRect logicalIconRect(
        startX,
        bounds.top() + (bounds.height() - iconSize.height()) / 2,
        iconSize.width(),
        iconSize.height());
    const int textAvailW = qMax(0, bounds.right() - (startX + iconSize.width() + kGap) + 1);
    const QRect logicalTextRect(
        startX + iconSize.width() + kGap,
        bounds.top(),
        textAvailW,
        bounds.height());

    const QRect visualIconRect = QStyle::visualRect(tb->direction, bounds, logicalIconRect);
    const QRect visualTextRect = QStyle::visualRect(tb->direction, bounds, logicalTextRect);

    tb->icon.paint(painter, visualIconRect, Qt::AlignCenter, iconMode, iconState);

    int alignedFlags = QStyle::visualAlignment(tb->direction, Qt::AlignLeft)
        | Qt::AlignVCenter
        | Qt::TextShowMnemonic;
    if (textFlags & Qt::TextHideMnemonic) {
        alignedFlags |= Qt::TextHideMnemonic;
    }
    painter->drawText(visualTextRect, alignedFlags, tb->text);
    painter->restore();
}

void drawToolButton(const QStyle *style,
                    const QStyleOptionComplex *option,
                    QPainter *painter,
                    const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return;
    }

    const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (tb == nullptr) {
        return;
    }

    const QRect buttonRect = (style != nullptr)
        ? style->subControlRect(QStyle::CC_ToolButton, tb, QStyle::SC_ToolButton, widget)
        : tb->rect;
    const QRect menuRect = (style != nullptr)
        ? style->subControlRect(QStyle::CC_ToolButton, tb, QStyle::SC_ToolButtonMenu, widget)
        : QRect();

    const bool flatScrollButton = isTabScrollButton(widget);
    QStyle::State bflags = tb->state & ~QStyle::State_Sunken;
    if ((bflags & QStyle::State_AutoRaise) || flatScrollButton) {
        if (!(bflags & QStyle::State_MouseOver) || !(bflags & QStyle::State_Enabled)) {
            bflags &= ~QStyle::State_Raised;
        }
    }

    QStyle::State mflags = bflags;
    if (tb->state & QStyle::State_Sunken) {
        if (tb->activeSubControls & QStyle::SC_ToolButton) {
            bflags |= QStyle::State_Sunken;
        }
        mflags |= QStyle::State_Sunken;
    }

    const ButtonKind kind = resolveButtonKind(tb, widget);
    const SizeTier tier = resolveSizeTier(widget);
    const bool overGlass = isOverGlassSurface(widget);
    const bool circular = isSquareToolArrowShape(tb, widget);
    const bool splitMenu = (tb->subControls & QStyle::SC_ToolButtonMenu) && menuRect.isValid();

    const bool drawMainPanel = (tb->subControls & QStyle::SC_ToolButton)
        && (bflags & (QStyle::State_Sunken | QStyle::State_On | QStyle::State_Raised));
    const bool drawMenuPanel = splitMenu
        && (mflags & (QStyle::State_Sunken | QStyle::State_On | QStyle::State_Raised));

    if (drawMainPanel || drawMenuPanel) {
        QStyleOptionToolButton panelOpt(*tb);
        panelOpt.state = bflags;
        if (splitMenu) {
            const QRect united = buttonRect.united(menuRect);
            paintPanelRect(united, &panelOpt, painter, widget, kind, tier, overGlass, false);

            if ((tb->state & QStyle::State_Enabled)
                && (mflags & QStyle::State_Sunken)
                && !(bflags & QStyle::State_Sunken)) {
                const qreal radius = cornerRadiusFor(QRectF(united), kind, tier, overGlass, false);
                const QPainterPath clipPath = style::smoothRoundedRectPath(
                    QRectF(united), radius, style::kSquircleSmoothing);
                painter->save();
                painter->setClipPath(clipPath);
                painter->setPen(Qt::NoPen);
                painter->fillRect(
                    menuRect,
                    style::isDarkPalette(tb->palette) ? rgba(255, 255, 255, 0.08) : rgba(0, 0, 0, 0.08));
                painter->restore();
            }

            const QColor sepColor = style::withAlpha(
                resolveToolButtonForegroundColor(tb, widget, kind, overGlass, true), 0.16);
            const int sepX = (tb->direction == Qt::RightToLeft)
                ? menuRect.right()
                : menuRect.left();
            painter->save();
            painter->setPen(sepColor);
            painter->drawLine(sepX, united.top() + 4, sepX, united.bottom() - 4);
            painter->restore();
        } else {
            panelOpt.rect = buttonRect;
            paintPanelRect(buttonRect, &panelOpt, painter, widget, kind, tier, overGlass, circular);
        }
    }

    QStyleOptionToolButton labelOpt(*tb);
    labelOpt.state = bflags;
    const bool iconOrArrowOnly = circular
        || (tb->toolButtonStyle == Qt::ToolButtonIconOnly && tb->text.isEmpty());
    const QMargins desiredPad = paddingForTier(tier, iconOrArrowOnly);
    const QSize needed = toolButtonLabelNeededSize(tb, widget, tier);
    const QMargins pad = computeAdjustedPadding(buttonRect, needed, desiredPad, 0);
    labelOpt.rect = buttonRect.adjusted(pad.left(), pad.top(), -pad.right(), -pad.bottom());
    drawToolButtonLabel(style, &labelOpt, painter, widget);

    if (splitMenu) {
        const QColor arrowColor = resolveToolButtonForegroundColor(
            tb, widget, kind, overGlass, drawMainPanel || drawMenuPanel);
        drawChevron(painter, menuRect, Qt::DownArrow, arrowColor, tier);
    } else if (tb->features & QStyleOptionToolButton::HasMenu) {
        const int mbi = qMin(8, menuIndicatorExtent(style, tb, widget));
        const QRect logicalCorner(
            tb->rect.right() - mbi - 3,
            tb->rect.bottom() - mbi - 2,
            mbi,
            mbi);
        const QRect cornerRect = QStyle::visualRect(tb->direction, tb->rect, logicalCorner);
        const QColor arrowColor = resolveToolButtonForegroundColor(
            tb, widget, kind, overGlass, drawMainPanel);
        drawChevron(painter, cornerRect, Qt::DownArrow, arrowColor, SizeTier::Mini);
    }

    drawFocusOutline(painter, tb, kind, tier, overGlass, circular && !splitMenu);
}

} // namespace davey::controls
