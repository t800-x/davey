#include "style/controls/TextFieldStyle.h"
#include "style/StyleHelpers.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QEasingCurve>
#include <QEvent>
#include <QFocusFrame>
#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QAbstractScrollArea>
#include <QLineEdit>
#include <QList>
#include <QMetaObject>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPointer>
#include <QStyleOption>
#include <QStyleOptionFrame>
#include <QTextEdit>
#include <QTimer>
#include <QVariant>
#include <QVariantAnimation>
#include <QWidget>
#include <QtGlobal>

#include <utility>

namespace davey::controls {

namespace {

constexpr int kFocusRingMargin = 12;
constexpr qreal kFocusRingRestingOuter = 3.5;
constexpr qreal kFocusRingRestingInner = 1.0;
constexpr qreal kFocusRingStartExtraOuter = 7.5; // 3.5 + 7.5 = 11.0px (< 12px margin)
constexpr qreal kFocusRingStartExtraInner = 5.5; // 1.0 - 5.5 = -4.5px (4.5px outside)
constexpr qreal kFocusRingMaxOpacity = 0.5;
constexpr int kFocusInDurationMs = 200;
constexpr int kFocusOutDurationMs = 120;

constexpr qreal kIBeamWidth = 2.0;
constexpr qreal kIBeamRadius = 2.5;

enum class TextFieldSize {
    Mini,       // 1 Mn (16px)
    Small,      // 2 Sm (20px)
    Regular,    // 3 Rg (24px)
    Large,      // 4 Lg (28px)
    ExtraLarge, // 5 XL (36px)
};

struct TextFieldMetrics {
    int height;
    qreal radius;
    int leftPad;
    int rightPad;
    int fontPixelSize;
    int beamHeight;
    int iconSize;
    int iconMargin;
};

constexpr TextFieldMetrics metricsTable(TextFieldSize tier)
{
    switch (tier) {
    case TextFieldSize::Mini:
        return {16, 4.0, 6, 6, 10, 14, 12, 1};
    case TextFieldSize::Small:
        return {20, 5.0, 6, 6, 11, 16, 14, 2};
    case TextFieldSize::Regular:
        return {24, 6.0, 6, 6, 13, 18, 16, 2};
    case TextFieldSize::Large:
        return {28, 7.0, 8, 8, 13, 18, 16, 2};
    case TextFieldSize::ExtraLarge:
        return {36, 9.0, 10, 10, 13, 18, 16, 4};
    }
    return {24, 6.0, 6, 6, 13, 18, 16, 2};
}

TextFieldSize tierFromHeight(int height)
{
    if (height >= 32) {
        return TextFieldSize::ExtraLarge;
    }
    if (height >= 26) {
        return TextFieldSize::Large;
    }
    if (height >= 22) {
        return TextFieldSize::Regular;
    }
    if (height >= 18) {
        return TextFieldSize::Small;
    }
    return TextFieldSize::Mini;
}

bool parseSizeProperty(const QVariant &prop, TextFieldSize &outTier)
{
    if (!prop.isValid()) {
        return false;
    }

    if (prop.typeId() == QMetaType::Int || prop.typeId() == QMetaType::UInt) {
        switch (prop.toInt()) {
        case 1:
            outTier = TextFieldSize::Mini;
            return true;
        case 2:
            outTier = TextFieldSize::Small;
            return true;
        case 3:
            outTier = TextFieldSize::Regular;
            return true;
        case 4:
            outTier = TextFieldSize::Large;
            return true;
        case 5:
            outTier = TextFieldSize::ExtraLarge;
            return true;
        default:
            return false;
        }
    }

    if (prop.typeId() == QMetaType::QString) {
        const QString s = prop.toString().trimmed().toLower();
        if (s == QLatin1String("mn") || s == QLatin1String("1mn") || s == QLatin1String("1 mn")
            || s == QLatin1String("mini") || s == QLatin1String("xs")) {
            outTier = TextFieldSize::Mini;
            return true;
        }
        if (s == QLatin1String("sm") || s == QLatin1String("2sm") || s == QLatin1String("2 sm")
            || s == QLatin1String("small")) {
            outTier = TextFieldSize::Small;
            return true;
        }
        if (s == QLatin1String("rg") || s == QLatin1String("3rg") || s == QLatin1String("3 rg")
            || s == QLatin1String("regular") || s == QLatin1String("normal")
            || s == QLatin1String("md") || s == QLatin1String("medium")) {
            outTier = TextFieldSize::Regular;
            return true;
        }
        if (s == QLatin1String("lg") || s == QLatin1String("4lg") || s == QLatin1String("4 lg")
            || s == QLatin1String("large")) {
            outTier = TextFieldSize::Large;
            return true;
        }
        if (s == QLatin1String("xl") || s == QLatin1String("5xl") || s == QLatin1String("5 xl")
            || s == QLatin1String("extralarge") || s == QLatin1String("extra-large")
            || s == QLatin1String("extra_large")) {
            outTier = TextFieldSize::ExtraLarge;
            return true;
        }
    }

    return false;
}

const QWidget *effectiveTextFieldWidget(const QStyleOption *option, const QWidget *widget)
{
    if (widget != nullptr) {
        return widget;
    }
    if (option != nullptr) {
        return qobject_cast<const QWidget *>(option->styleObject);
    }
    return nullptr;
}

bool isEmbeddedLineEdit(const QWidget *widget)
{
    if (widget == nullptr) {
        return false;
    }
    const QWidget *parent = widget->parentWidget();
    return qobject_cast<const QComboBox *>(parent) != nullptr
        || qobject_cast<const QAbstractSpinBox *>(parent) != nullptr;
}

bool isStandaloneFramedLineEdit(const QWidget *widget)
{
    const auto *lineEdit = qobject_cast<const QLineEdit *>(widget);
    return lineEdit != nullptr && lineEdit->hasFrame() && !isEmbeddedLineEdit(lineEdit);
}

TextFieldSize resolveTextFieldSize(const QStyleOption *option,
                                   const QWidget *widget,
                                   bool preferOptionRect)
{
    if (preferOptionRect && option != nullptr && option->rect.height() > 0) {
        return tierFromHeight(option->rect.height());
    }

    if (widget != nullptr) {
        TextFieldSize propTier{};
        if (parseSizeProperty(widget->property("controlSize"), propTier)
            || parseSizeProperty(widget->property("daveySize"), propTier)
            || parseSizeProperty(widget->property("sizeClass"), propTier)) {
            return propTier;
        }

        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return TextFieldSize::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return TextFieldSize::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return TextFieldSize::Regular;
        }

        if (widget->minimumHeight() > 0 && widget->minimumHeight() == widget->maximumHeight()) {
            return tierFromHeight(widget->minimumHeight());
        }
        if (widget->maximumHeight() < QWIDGETSIZE_MAX) {
            return tierFromHeight(widget->maximumHeight());
        }
        if (widget->isVisible() && widget->height() > 0) {
            return tierFromHeight(widget->height());
        }
        if (widget->testAttribute(Qt::WA_Resized) && widget->height() > 0) {
            return tierFromHeight(widget->height());
        }
    }

    return TextFieldSize::Regular;
}

TextFieldMetrics metricsFor(const QStyleOption *option,
                            const QWidget *widget,
                            bool preferOptionRect = true)
{
    return metricsTable(resolveTextFieldSize(option, widget, preferOptionRect));
}

QColor resolveAccentColor(const QPalette &palette)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    QColor accent = palette.color(QPalette::Active, QPalette::Accent);
    if (accent.isValid() && accent.alpha() > 0) {
        return accent;
    }
#endif
    QColor highlight = palette.color(QPalette::Active, QPalette::Highlight);
    if (highlight.isValid() && highlight.alpha() > 0) {
        return highlight;
    }
    return style::isDarkPalette(palette) ? QColor(0x00, 0x91, 0xFF) : QColor(0x00, 0x88, 0xFF);
}

QColor resolveSurfaceColor(const QPalette &palette)
{
    QColor base = palette.color(QPalette::Active, QPalette::Base);
    if (!base.isValid()) {
        base = palette.color(QPalette::Base);
    }

    if (style::isDarkPalette(palette) && base.lightnessF() < 0.05) {
        // A pure-black Base reads as a hole next to the window chrome. Lift it
        // with a small neutral overlay so the result stays system-derived.
        base = style::compositeOver(
            base, style::withAlpha(style::overlayColor(palette), 0.10));
    }

    return base;
}

QColor resolveBackgroundColor(const QPalette &palette, bool enabled, bool dark)
{
    const QColor surface = resolveSurfaceColor(palette);
    if (!enabled) {
        // Spec:
        //   Light Disabled: fill:rgba(255,255,255,0.5)
        //   Dark Disabled:  fill:rgba(30,30,30,0.5) + opacity:0.5 => effective 0.25 alpha
        return style::withAlpha(surface, surface.alphaF() * (dark ? 0.25 : 0.5));
    }
    return surface;
}

QColor resolveBorderColor(bool enabled, bool dark)
{
    if (dark) {
        if (!enabled) {
            // Spec: border:1px@2 rgba(0,0,0,0.04) with opacity:0.5 => effective 0.02 alpha
            return QColor(0, 0, 0, qRound(0.04 * 0.5 * 255.0));
        }
        return QColor(255, 255, 255, qRound(0.04 * 255.0));
    }

    if (!enabled) {
        return QColor(0, 0, 0, qRound(0.04 * 255.0));
    }
    return QColor(0, 0, 0, qRound(0.05 * 255.0));
}

struct TextFieldState {
    QPointer<QLineEdit> lineEdit;
    QPointer<QFocusFrame> focusFrame;
    QPointer<QVariantAnimation> focusAnim;
    QPointer<QTimer> blinkTimer;
    QStyle *style = nullptr;
    QList<QMetaObject::Connection> connections;

    qreal expandProgress = 1.0; // 0.0 -> 1.0 during FocusIn contraction
    qreal opacityFactor = 0.0;  // 0.0 -> 1.0 (multiplies kFocusRingMaxOpacity)
    bool focusingIn = false;
    bool cursorVisible = false;
    QRect lastCursorRect;

    bool managedFont = false;
    QFont appliedFont;
    bool applyingFont = false;

    bool managedPalette = false;
    QPalette appliedPalette;
    bool applyingPalette = false;
};

QHash<const QLineEdit *, TextFieldState> &states()
{
    static QHash<const QLineEdit *, TextFieldState> s_states;
    return s_states;
}

struct MultilineEditorState {
    QPointer<QWidget> editor;
    QPointer<QWidget> viewport;
    QStyle *style = nullptr;
    QList<QMetaObject::Connection> connections;

    bool managedFont = false;
    QFont appliedFont;
    bool applyingFont = false;
    QFont originalDocumentFont;

    bool managedPalette = false;
    QPalette appliedPalette;
    bool applyingPalette = false;

    bool changedViewportBackground = false;
    bool viewportAutoFill = true;
};

QHash<const QWidget *, MultilineEditorState> &multilineStates()
{
    static QHash<const QWidget *, MultilineEditorState> s_states;
    return s_states;
}

bool isMultilineTextEditor(const QWidget *widget)
{
    return qobject_cast<const QTextEdit *>(widget) != nullptr
        || qobject_cast<const QPlainTextEdit *>(widget) != nullptr;
}

bool canShowTypingState(const QLineEdit *lineEdit)
{
    return lineEdit != nullptr
        && lineEdit->isEnabled()
        && !lineEdit->isReadOnly()
        && lineEdit->hasFrame()
        && !isEmbeddedLineEdit(lineEdit);
}

void syncManagedFont(TextFieldState &state)
{
    QLineEdit *lineEdit = state.lineEdit;
    if (lineEdit == nullptr || isEmbeddedLineEdit(lineEdit) || !lineEdit->hasFrame()) {
        return;
    }

    if (!state.managedFont && lineEdit->testAttribute(Qt::WA_SetFont)) {
        return;
    }

    const TextFieldMetrics metrics = metricsFor(nullptr, lineEdit, false);
    QFont target = lineEdit->font();
    target.setWeight(QFont::Medium);
    target.setPixelSize(metrics.fontPixelSize);

    if (lineEdit->font().pixelSize() != target.pixelSize()
        || lineEdit->font().weight() != target.weight()
        || !state.managedFont) {
        state.managedFont = true;
        state.appliedFont = target;
        state.applyingFont = true;
        lineEdit->setFont(target);
        state.applyingFont = false;
    }
}

QPalette styledTextPalette(const QPalette &source)
{
    QPalette pal = source;
    const bool dark = style::isDarkPalette(pal);

    QColor activeInk = pal.color(QPalette::Active, QPalette::Text);
    const bool neutralInk = !activeInk.isValid() || activeInk.saturation() < 30;
    if (neutralInk) {
        activeInk = dark ? QColor(255, 255, 255) : style::withAlpha(QColor(0, 0, 0), 0.85);
    } else if (!dark) {
        activeInk = style::withAlpha(activeInk, activeInk.alphaF() * 0.85);
    }

    const QColor disabledInk = neutralInk
        ? (dark ? style::withAlpha(QColor(255, 255, 255), 0.25)
                : style::withAlpha(QColor(0, 0, 0), 0.25))
        : style::withAlpha(activeInk, 0.25);

    const QColor placeholderInk = disabledInk;

    pal.setColor(QPalette::Active, QPalette::Text, activeInk);
    pal.setColor(QPalette::Inactive, QPalette::Text, activeInk);
    pal.setColor(QPalette::Disabled, QPalette::Text, disabledInk);
    pal.setColor(QPalette::Active, QPalette::PlaceholderText, placeholderInk);
    pal.setColor(QPalette::Inactive, QPalette::PlaceholderText, placeholderInk);
    pal.setColor(QPalette::Disabled, QPalette::PlaceholderText, placeholderInk);
    return pal;
}

void syncManagedPalette(TextFieldState &state, bool resetToApplicationPalette = false)
{
    QLineEdit *lineEdit = state.lineEdit;
    if (lineEdit == nullptr || isEmbeddedLineEdit(lineEdit) || !lineEdit->hasFrame()) {
        return;
    }

    if (!state.managedPalette && lineEdit->testAttribute(Qt::WA_SetPalette)) {
        return;
    }

    if (resetToApplicationPalette && state.managedPalette) {
        state.applyingPalette = true;
        lineEdit->setPalette(QPalette());
        state.applyingPalette = false;
    }

    const QPalette pal = styledTextPalette(lineEdit->palette());
    if (!state.managedPalette || pal != lineEdit->palette()) {
        state.managedPalette = true;
        state.appliedPalette = pal;
        state.applyingPalette = true;
        lineEdit->setPalette(pal);
        state.applyingPalette = false;
    }
}

void ensureBlinkTimer(TextFieldState &state)
{
    if (state.blinkTimer || !state.lineEdit) {
        return;
    }

    const QLineEdit *key = state.lineEdit.data();
    state.blinkTimer = new QTimer(state.lineEdit);
    state.blinkTimer->setSingleShot(false);
    state.connections.append(QObject::connect(state.blinkTimer, &QTimer::timeout, state.lineEdit, [key]() {
        auto it = states().find(key);
        if (it == states().end()) {
            return;
        }
        TextFieldState &st = it.value();
        if (!st.lineEdit || !st.lineEdit->hasFocus() || !canShowTypingState(st.lineEdit)) {
            st.cursorVisible = false;
            if (st.blinkTimer) {
                st.blinkTimer->stop();
            }
            if (st.focusFrame) {
                st.focusFrame->update();
            }
            return;
        }
        st.cursorVisible = !st.cursorVisible;
        if (st.focusFrame && st.focusFrame->isVisible()) {
            st.focusFrame->update();
        }
    }));
}

void resetCursorBlink(TextFieldState &state)
{
    if (!state.lineEdit || !state.lineEdit->hasFocus() || !canShowTypingState(state.lineEdit)) {
        state.cursorVisible = false;
        if (state.blinkTimer) {
            state.blinkTimer->stop();
        }
        return;
    }

    state.cursorVisible = true;
    const int flashMs = QApplication::cursorFlashTime();
    if (flashMs > 0) {
        ensureBlinkTimer(state);
        if (state.blinkTimer) {
            state.blinkTimer->start(qMax(100, flashMs / 2));
        }
    } else if (state.blinkTimer) {
        state.blinkTimer->stop();
    }

    if (state.focusFrame) {
        state.focusFrame->update();
    }
}

void stopCursorBlink(TextFieldState &state)
{
    state.cursorVisible = false;
    if (state.blinkTimer) {
        state.blinkTimer->stop();
    }
}

void ensureFocusAnimation(TextFieldState &state)
{
    if (state.focusAnim || !state.lineEdit) {
        return;
    }

    const QLineEdit *key = state.lineEdit.data();
    state.focusAnim = new QVariantAnimation(state.lineEdit);

    state.connections.append(QObject::connect(
        state.focusAnim, &QVariantAnimation::valueChanged, state.lineEdit, [key](const QVariant &value) {
            auto it = states().find(key);
            if (it == states().end()) {
                return;
            }
            TextFieldState &st = it.value();
            const qreal t = qBound(0.0, value.toReal(), 1.0);
            if (st.focusingIn) {
                st.expandProgress = t;
                st.opacityFactor = t;
            } else {
                st.expandProgress = 1.0;
                st.opacityFactor = t;
            }
            if (st.focusFrame) {
                st.focusFrame->update();
            }
        }));

    state.connections.append(QObject::connect(
        state.focusAnim, &QVariantAnimation::finished, state.lineEdit, [key]() {
            auto it = states().find(key);
            if (it == states().end()) {
                return;
            }
            TextFieldState &st = it.value();
            if (st.focusingIn) {
                st.expandProgress = 1.0;
                st.opacityFactor = 1.0;
                if (st.focusFrame) {
                    st.focusFrame->update();
                }
            } else {
                st.expandProgress = 1.0;
                st.opacityFactor = 0.0;
                if (st.focusFrame && !st.cursorVisible) {
                    st.focusFrame->setWidget(nullptr);
                } else if (st.focusFrame) {
                    st.focusFrame->update();
                }
            }
        }));
}

void ensureFocusFrameAttached(TextFieldState &state)
{
    QLineEdit *lineEdit = state.lineEdit;
    if (lineEdit == nullptr) {
        return;
    }

    if (!state.focusFrame) {
        state.focusFrame = new QFocusFrame(nullptr);
        state.focusFrame->setObjectName(QStringLiteral("daveyTextFieldFocusFrame"));
    }
    if (state.style != nullptr && state.focusFrame->style() != state.style) {
        state.focusFrame->setStyle(state.style);
    }
    if (state.focusFrame->widget() != lineEdit) {
        state.focusFrame->setWidget(lineEdit);
    }
}

void startFocusIn(TextFieldState &state, bool animate)
{
    QLineEdit *lineEdit = state.lineEdit;
    if (!canShowTypingState(lineEdit)) {
        return;
    }

    if (state.focusAnim) {
        state.focusAnim->stop();
    }

    const qreal startT = (animate && lineEdit->isVisible()) ? qBound(0.0, state.opacityFactor, 0.99) : 1.0;
    state.focusingIn = true;
    state.expandProgress = startT;
    state.opacityFactor = startT;

    ensureFocusFrameAttached(state);
    resetCursorBlink(state);

    if (animate && lineEdit->isVisible()) {
        ensureFocusAnimation(state);
        if (state.focusAnim) {
            const int duration = qMax(40, qRound(kFocusInDurationMs * (1.0 - startT)));
            state.focusAnim->setStartValue(startT);
            state.focusAnim->setEndValue(1.0);
            state.focusAnim->setDuration(duration);
            state.focusAnim->setEasingCurve(QEasingCurve::OutCubic);
            state.focusAnim->start();
            return;
        }
    }

    state.expandProgress = 1.0;
    state.opacityFactor = 1.0;
    if (state.focusFrame) {
        state.focusFrame->update();
    }
}

void startFocusOut(TextFieldState &state, bool animate)
{
    stopCursorBlink(state);

    if (!state.focusFrame || state.focusFrame->widget() != state.lineEdit) {
        if (state.focusAnim) {
            state.focusAnim->stop();
        }
        state.expandProgress = 1.0;
        state.opacityFactor = 0.0;
        return;
    }

    if (state.focusAnim) {
        state.focusAnim->stop();
    }

    if (animate && state.lineEdit && state.lineEdit->isVisible() && state.opacityFactor > 0.01) {
        const qreal startT = qBound(0.0, state.opacityFactor, 1.0);
        state.focusingIn = false;
        state.expandProgress = 1.0;
        ensureFocusAnimation(state);
        if (state.focusAnim) {
            const int duration = qMax(30, qRound(kFocusOutDurationMs * startT));
            state.focusAnim->setStartValue(startT);
            state.focusAnim->setEndValue(0.0);
            state.focusAnim->setDuration(duration);
            state.focusAnim->setEasingCurve(QEasingCurve::OutQuad);
            state.focusAnim->start();
            return;
        }
    }

    state.focusingIn = false;
    state.expandProgress = 1.0;
    state.opacityFactor = 0.0;
    state.focusFrame->setWidget(nullptr);
}

void clearStateResources(TextFieldState &state, bool restoreWidgetProperties)
{
    for (const QMetaObject::Connection &conn : std::as_const(state.connections)) {
        QObject::disconnect(conn);
    }
    state.connections.clear();

    if (state.focusAnim) {
        state.focusAnim->stop();
        delete state.focusAnim;
        state.focusAnim = nullptr;
    }
    if (state.blinkTimer) {
        state.blinkTimer->stop();
        delete state.blinkTimer;
        state.blinkTimer = nullptr;
    }
    if (state.focusFrame) {
        if (state.lineEdit) {
            state.focusFrame->setWidget(nullptr);
        } else {
            state.focusFrame->hide();
        }
        delete state.focusFrame;
        state.focusFrame = nullptr;
    }

    if (restoreWidgetProperties && state.lineEdit) {
        if (state.managedFont) {
            state.applyingFont = true;
            state.lineEdit->setFont(QFont());
            state.applyingFont = false;
            state.managedFont = false;
        }
        if (state.managedPalette) {
            state.applyingPalette = true;
            state.lineEdit->setPalette(QPalette());
            state.applyingPalette = false;
            state.managedPalette = false;
        }
    }
}

void drawIBeam(QPainter *painter,
               const QLineEdit *lineEdit,
               const QRectF &targetRect,
               const TextFieldMetrics &metrics,
               const QColor &accentColor)
{
    const QRect cursorRect = lineEdit->inputMethodQuery(Qt::ImCursorRectangle).toRect();
    // The text is drawn inside SE_LineEditContents, which is inset from the
    // frame; the cursor rectangle only accounts for the frame width.
    const int leftInset = qMax(0, metrics.leftPad - 2);

    qreal beamH = static_cast<qreal>(metrics.beamHeight);
    if (cursorRect.isValid() && cursorRect.height() > beamH) {
        beamH = static_cast<qreal>(cursorRect.height());
    }
    beamH = qMin(beamH, qMax<qreal>(1.0, targetRect.height() - 2.0));

    qreal beamX = targetRect.left() + leftInset;
    if (cursorRect.isValid()) {
        beamX = targetRect.left() + leftInset + static_cast<qreal>(cursorRect.x());
    }

    const qreal minX = targetRect.left() + 2.0;
    const qreal maxX = qMax(minX, targetRect.right() - 2.0 - kIBeamWidth);
    beamX = qBound(minX, beamX, maxX);

    qreal beamY = targetRect.center().y() - beamH / 2.0;
    if (cursorRect.isValid() && !(lineEdit->alignment() & Qt::AlignVCenter)) {
        beamY = targetRect.top() + static_cast<qreal>(cursorRect.center().y()) - beamH / 2.0;
        const qreal minY = targetRect.top() + 1.0;
        const qreal maxY = qMax(minY, targetRect.bottom() - 1.0 - beamH);
        beamY = qBound(minY, beamY, maxY);
    }

    const QRectF beamRect(beamX, beamY, kIBeamWidth, beamH);
    const QPainterPath beamPath =
        style::smoothRoundedRectPath(beamRect, kIBeamRadius, style::kSquircleSmoothing);
    painter->fillPath(beamPath, accentColor);
}

QFont multilineEditorFont(const QWidget *editor)
{
    const TextFieldMetrics metrics = metricsTable(TextFieldSize::Regular);
    QFont target = editor->font();
    target.setWeight(QFont::Normal);
    target.setPixelSize(metrics.fontPixelSize);
    return target;
}

void syncMultilineFont(MultilineEditorState &state)
{
    QWidget *editor = state.editor;
    if (editor == nullptr) {
        return;
    }
    if (!state.managedFont && editor->testAttribute(Qt::WA_SetFont)) {
        return;
    }

    const QFont target = multilineEditorFont(editor);
    if (state.managedFont && editor->font() == target) {
        return;
    }

    if (!state.managedFont) {
        state.originalDocumentFont = editor->font();
    }
    state.managedFont = true;
    state.appliedFont = target;
    state.applyingFont = true;
    editor->setFont(target);
    if (auto *textEdit = qobject_cast<QTextEdit *>(editor)) {
        textEdit->document()->setDefaultFont(target);
    } else if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(editor)) {
        plainTextEdit->document()->setDefaultFont(target);
    }
    state.applyingFont = false;
}

void syncMultilinePalette(MultilineEditorState &state, bool resetToApplicationPalette = false)
{
    QWidget *editor = state.editor;
    if (editor == nullptr) {
        return;
    }
    if (!state.managedPalette && editor->testAttribute(Qt::WA_SetPalette)) {
        return;
    }

    if (resetToApplicationPalette && state.managedPalette) {
        state.applyingPalette = true;
        editor->setPalette(QPalette());
        state.applyingPalette = false;
    }

    const QPalette pal = styledTextPalette(editor->palette());
    if (!state.managedPalette || pal != editor->palette()) {
        state.managedPalette = true;
        state.appliedPalette = pal;
        state.applyingPalette = true;
        editor->setPalette(pal);
        state.applyingPalette = false;
    }
}

void syncMultilineViewport(MultilineEditorState &state)
{
    auto *scrollArea = qobject_cast<QAbstractScrollArea *>(state.editor.data());
    if (scrollArea == nullptr || scrollArea->viewport() == nullptr) {
        return;
    }

    QWidget *viewport = scrollArea->viewport();
    if (!state.changedViewportBackground) {
        state.viewport = viewport;
        state.viewportAutoFill = viewport->autoFillBackground();
        state.changedViewportBackground = true;
    }
    // The frame paints the surface; the viewport must not cover the rounded
    // corners with its own square background.
    viewport->setAutoFillBackground(false);
}

void clearMultilineState(MultilineEditorState &state, bool restoreWidgetProperties)
{
    for (const QMetaObject::Connection &conn : std::as_const(state.connections)) {
        QObject::disconnect(conn);
    }
    state.connections.clear();

    if (restoreWidgetProperties && state.editor) {
        if (state.managedFont) {
            state.applyingFont = true;
            state.editor->setFont(state.originalDocumentFont);
            if (auto *textEdit = qobject_cast<QTextEdit *>(state.editor.data())) {
                textEdit->document()->setDefaultFont(state.originalDocumentFont);
            } else if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(state.editor.data())) {
                plainTextEdit->document()->setDefaultFont(state.originalDocumentFont);
            }
            state.applyingFont = false;
            state.managedFont = false;
        }
        if (state.managedPalette) {
            state.applyingPalette = true;
            state.editor->setPalette(QPalette());
            state.applyingPalette = false;
            state.managedPalette = false;
        }
    }

    if (state.changedViewportBackground && state.viewport) {
        state.viewport->setAutoFillBackground(state.viewportAutoFill);
    }
    state.changedViewportBackground = false;
}

} // namespace

bool polishTextField(QLineEdit *lineEdit, QStyle *style)
{
    if (lineEdit == nullptr || style == nullptr || isEmbeddedLineEdit(lineEdit)) {
        return false;
    }

    const QLineEdit *key = lineEdit;
    TextFieldState &state = states()[key];
    state.lineEdit = lineEdit;
    state.style = style;

    lineEdit->removeEventFilter(style);
    lineEdit->installEventFilter(style);

    if (state.connections.isEmpty()) {
        state.connections.append(QObject::connect(lineEdit, &QObject::destroyed, [key]() {
            auto it = states().find(key);
            if (it == states().end()) {
                return;
            }
            TextFieldState st = std::move(it.value());
            states().erase(it);
            clearStateResources(st, false);
        }));

        auto refreshCursor = [key]() {
            auto it = states().find(key);
            if (it == states().end()) {
                return;
            }
            if (it->lineEdit && it->lineEdit->hasFocus() && canShowTypingState(it->lineEdit)) {
                resetCursorBlink(*it);
            } else if (it->focusFrame) {
                it->focusFrame->update();
            }
        };

        state.connections.append(
            QObject::connect(lineEdit, &QLineEdit::cursorPositionChanged, lineEdit, [refreshCursor](int, int) {
                refreshCursor();
            }));
        state.connections.append(
            QObject::connect(lineEdit, &QLineEdit::textChanged, lineEdit, [refreshCursor](const QString &) {
                refreshCursor();
            }));
        state.connections.append(
            QObject::connect(lineEdit, &QLineEdit::selectionChanged, lineEdit, [refreshCursor]() {
                refreshCursor();
            }));
    }

    syncManagedFont(state);
    syncManagedPalette(state);

    if (lineEdit->hasFocus() && canShowTypingState(lineEdit)) {
        startFocusIn(state, false);
    }

    return true;
}

bool unpolishTextField(QLineEdit *lineEdit, QStyle *style)
{
    if (lineEdit == nullptr) {
        return false;
    }

    if (style != nullptr) {
        lineEdit->removeEventFilter(style);
    }

    auto it = states().find(lineEdit);
    if (it == states().end()) {
        return !isEmbeddedLineEdit(lineEdit);
    }

    TextFieldState st = std::move(it.value());
    states().erase(it);
    clearStateResources(st, true);
    return true;
}

bool handleTextFieldEvent(QLineEdit *lineEdit, QEvent *event)
{
    if (lineEdit == nullptr || event == nullptr) {
        return false;
    }

    auto it = states().find(lineEdit);
    if (it == states().end()) {
        return false;
    }

    TextFieldState &state = it.value();

    switch (event->type()) {
    case QEvent::FocusIn:
        if (canShowTypingState(lineEdit)) {
            startFocusIn(state, true);
        } else {
            startFocusOut(state, false);
        }
        break;

    case QEvent::FocusOut:
        startFocusOut(state, true);
        break;

    case QEvent::Hide:
        startFocusOut(state, false);
        break;

    case QEvent::Show:
        syncManagedFont(state);
        if (lineEdit->hasFocus() && canShowTypingState(lineEdit)) {
            startFocusIn(state, false);
        }
        break;

    case QEvent::EnabledChange:
    case QEvent::ReadOnlyChange:
        if (lineEdit->hasFocus() && canShowTypingState(lineEdit)) {
            startFocusIn(state, true);
        } else {
            startFocusOut(state, lineEdit->isVisible());
        }
        break;

    case QEvent::Resize:
        syncManagedFont(state);
        if (state.focusFrame && state.focusFrame->isVisible()) {
            state.focusFrame->update();
        }
        break;

    case QEvent::FontChange:
        if (!state.applyingFont && lineEdit->font() != state.appliedFont) {
            state.managedFont = false;
        }
        break;

    case QEvent::PaletteChange:
        if (!state.applyingPalette && lineEdit->palette() != state.appliedPalette) {
            state.managedPalette = false;
        }
        if (state.focusFrame && state.focusFrame->isVisible()) {
            state.focusFrame->update();
        }
        break;

    case QEvent::ApplicationPaletteChange:
    case QEvent::ThemeChange:
        if (state.managedPalette) {
            syncManagedPalette(state, true);
        }
        if (state.focusFrame && state.focusFrame->isVisible()) {
            state.focusFrame->update();
        }
        break;

    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::InputMethod:
        if (lineEdit->hasFocus() && canShowTypingState(lineEdit)) {
            resetCursorBlink(state);
        }
        break;

    case QEvent::WindowActivate:
    case QEvent::WindowDeactivate:
        if (state.focusFrame && state.focusFrame->isVisible()) {
            state.focusFrame->update();
        }
        break;

    case QEvent::Paint:
        if (state.focusFrame && state.focusFrame->isVisible()) {
            const QRect currentCursor = lineEdit->inputMethodQuery(Qt::ImCursorRectangle).toRect();
            if (currentCursor != state.lastCursorRect) {
                state.lastCursorRect = currentCursor;
                QFocusFrame *ff = state.focusFrame;
                QMetaObject::invokeMethod(ff, qOverload<>(&QWidget::update), Qt::QueuedConnection);
            }
        }
        break;

    case QEvent::Destroy:
        {
            TextFieldState st = std::move(it.value());
            states().erase(it);
            clearStateResources(st, false);
        }
        break;

    default:
        break;
    }

    return false;
}

void destroyAllTextFieldFocusRings()
{
    auto all = std::exchange(states(), {});
    for (auto it = all.begin(); it != all.end(); ++it) {
        clearStateResources(it.value(), false);
    }

    auto allEditors = std::exchange(multilineStates(), {});
    for (auto it = allEditors.begin(); it != allEditors.end(); ++it) {
        clearMultilineState(it.value(), false);
    }
}

bool polishMultilineTextEditor(QWidget *editor, QStyle *style)
{
    if (!isMultilineTextEditor(editor) || style == nullptr) {
        return false;
    }

    const QWidget *key = editor;
    MultilineEditorState &state = multilineStates()[key];
    state.editor = editor;
    state.style = style;

    editor->removeEventFilter(style);
    editor->installEventFilter(style);

    if (state.connections.isEmpty()) {
        state.connections.append(QObject::connect(editor, &QObject::destroyed, [key]() {
            auto it = multilineStates().find(key);
            if (it == multilineStates().end()) {
                return;
            }
            MultilineEditorState st = std::move(it.value());
            multilineStates().erase(it);
            clearMultilineState(st, false);
        }));
    }

    syncMultilineFont(state);
    syncMultilinePalette(state);
    syncMultilineViewport(state);
    return true;
}

bool unpolishMultilineTextEditor(QWidget *editor, QStyle *style)
{
    if (editor == nullptr) {
        return false;
    }

    if (style != nullptr) {
        editor->removeEventFilter(style);
    }

    auto it = multilineStates().find(editor);
    if (it == multilineStates().end()) {
        return isMultilineTextEditor(editor);
    }

    MultilineEditorState st = std::move(it.value());
    multilineStates().erase(it);
    clearMultilineState(st, true);
    return true;
}

bool handleMultilineTextEditorEvent(QWidget *editor, QEvent *event)
{
    if (editor == nullptr || event == nullptr) {
        return false;
    }

    auto it = multilineStates().find(editor);
    if (it == multilineStates().end()) {
        return false;
    }

    MultilineEditorState &state = it.value();
    switch (event->type()) {
    case QEvent::FontChange:
        if (!state.applyingFont && editor->font() != state.appliedFont) {
            state.managedFont = false;
        }
        break;

    case QEvent::PaletteChange:
        if (!state.applyingPalette && editor->palette() != state.appliedPalette) {
            state.managedPalette = false;
        }
        break;

    case QEvent::ApplicationPaletteChange:
    case QEvent::ThemeChange:
        if (state.managedPalette) {
            syncMultilinePalette(state, true);
        }
        if (state.managedFont) {
            syncMultilineFont(state);
        }
        break;

    case QEvent::Destroy:
        {
            MultilineEditorState st = std::move(it.value());
            multilineStates().erase(it);
            clearMultilineState(st, false);
        }
        break;

    default:
        break;
    }

    return false;
}

QColor textFieldFillColor(const QPalette &palette, bool enabled)
{
    return resolveBackgroundColor(palette, enabled, style::isDarkPalette(palette));
}

QColor textFieldBorderColor(const QPalette &palette, bool enabled)
{
    return resolveBorderColor(enabled, style::isDarkPalette(palette));
}

int textFieldPixelMetric(QStyle::PixelMetric metric,
                         const QStyleOption *option,
                         const QWidget *widget,
                         bool &handled)
{
    handled = false;
    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);

    switch (metric) {
    case QStyle::PM_FocusFrameHMargin:
    case QStyle::PM_FocusFrameVMargin: {
        if (const auto *focusFrame = qobject_cast<const QFocusFrame *>(effectiveWidget)) {
            if (isStandaloneFramedLineEdit(focusFrame->widget())) {
                handled = true;
                return kFocusRingMargin;
            }
        } else if (isStandaloneFramedLineEdit(effectiveWidget)) {
            handled = true;
            return kFocusRingMargin;
        }
        return 0;
    }

    case QStyle::PM_DefaultFrameWidth:
        if (const auto *lineEdit = qobject_cast<const QLineEdit *>(effectiveWidget)) {
            if (!isEmbeddedLineEdit(lineEdit)) {
                handled = true;
                return lineEdit->hasFrame() ? 1 : 0;
            }
        }
        return 0;

    case QStyle::PM_TextCursorWidth:
        if (isStandaloneFramedLineEdit(effectiveWidget)) {
            // Suppress Qt's sharp flat caret so FocusFrame renders the spec's rounded accent I-beam.
            if (states().contains(static_cast<const QLineEdit *>(effectiveWidget))) {
                handled = true;
                return 0;
            }
            handled = true;
            return static_cast<int>(kIBeamWidth);
        }
        return 0;

    case QStyle::PM_LineEditIconSize:
        if (isStandaloneFramedLineEdit(effectiveWidget)) {
            handled = true;
            return metricsFor(option, effectiveWidget).iconSize;
        }
        return 0;

    case QStyle::PM_LineEditIconMargin:
        if (isStandaloneFramedLineEdit(effectiveWidget)) {
            handled = true;
            return metricsFor(option, effectiveWidget).iconMargin;
        }
        return 0;

    default:
        return 0;
    }
}

int textFieldStyleHint(QStyle::StyleHint hint,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled)
{
    handled = false;
    if (hint == QStyle::SH_FocusFrame_AboveWidget) {
        const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
        if (const auto *focusFrame = qobject_cast<const QFocusFrame *>(effectiveWidget)) {
            if (isStandaloneFramedLineEdit(focusFrame->widget())) {
                handled = true;
                return 1;
            }
        } else if (isStandaloneFramedLineEdit(effectiveWidget)) {
            handled = true;
            return 1;
        }
    }
    return 0;
}

QSize textFieldSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                const QWidget *widget,
                                bool &handled)
{
    handled = false;
    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
    if (!isStandaloneFramedLineEdit(effectiveWidget)) {
        return {};
    }

    const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (frame != nullptr && frame->lineWidth <= 0) {
        return {};
    }

    const TextFieldMetrics metrics = metricsFor(nullptr, effectiveWidget, false);
    const int extraH = qMax(0, (metrics.leftPad + metrics.rightPad) - 4);

    int extraV = 0;
    int minTextH = size.height() + 2;
    if (const auto *lineEdit = qobject_cast<const QLineEdit *>(effectiveWidget)) {
        const QMargins tm = lineEdit->textMargins();
        extraV = tm.top() + tm.bottom();
        minTextH = lineEdit->fontMetrics().height() + 4 + extraV;
    }

    const int targetH = metrics.height + extraV;
    handled = true;
    return QSize(size.width() + extraH, qMax(targetH, minTextH));
}

QRect textFieldSubElementRect(const QStyle *style,
                              QStyle::SubElement element,
                              const QStyleOption *option,
                              const QWidget *widget,
                              bool &handled)
{
    handled = false;
    Q_UNUSED(style);

    if (element != QStyle::SE_LineEditContents || option == nullptr) {
        return {};
    }

    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
    if (isEmbeddedLineEdit(effectiveWidget)) {
        return {};
    }

    const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (frame == nullptr
        || (frame->lineWidth <= 0
            && qobject_cast<const QLineEdit *>(effectiveWidget) != nullptr)) {
        return {};
    }

    // Custom widgets that paint a line-edit panel (e.g. KUrlNavigator) have no
    // text-field size of their own; give them the regular text field metrics so
    // their corners match standard text fields. Real line edits follow the
    // height-based size tiers.
    const TextFieldMetrics metrics =
        qobject_cast<const QLineEdit *>(effectiveWidget) != nullptr
        ? metricsFor(option, effectiveWidget)
        : metricsTable(TextFieldSize::Regular);
    const int leftInset = qMax(0, metrics.leftPad - 2);
    const int rightInset = qMax(0, metrics.rightPad - 2);
    const QRect contentsRect = frame->rect.adjusted(leftInset, 1, -rightInset, -1);

    handled = true;
    return QStyle::visualRect(frame->direction, frame->rect, contentsRect);
}

bool drawTextFieldPanel(const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    if (option == nullptr || painter == nullptr) {
        return false;
    }

    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
    if (isEmbeddedLineEdit(effectiveWidget)) {
        // The owning combo box / spin box paints the field (border, radius and
        // surface) around this line edit; stay transparent so it shows.
        return true;
    }

    const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
    if (frame == nullptr) {
        return false;
    }

    const bool isLineEdit = qobject_cast<const QLineEdit *>(effectiveWidget) != nullptr;

    // A frameless line edit stays flat, but custom widgets that paint a line
    // edit panel (e.g. KUrlNavigator) report lineWidth 0 from the base style;
    // they still want the rounded field and border.
    if (frame->lineWidth <= 0 && isLineEdit) {
        painter->fillRect(frame->rect, frame->palette.brush(QPalette::Base));
        return true;
    }

    // Custom widgets that paint a line-edit panel have no text-field size of
    // their own; give them the regular text field metrics so their corners
    // match standard text fields. Real line edits follow the height-based
    // size tiers.
    const TextFieldMetrics metrics = isLineEdit
        ? metricsFor(option, effectiveWidget)
        : metricsTable(TextFieldSize::Regular);
    const QRectF bounds(frame->rect);
    if (bounds.width() <= 2.0 || bounds.height() <= 2.0) {
        return true;
    }

    const bool enabled = (frame->state & QStyle::State_Enabled);
    const bool dark = style::isDarkPalette(frame->palette);
    const QColor fillColor = resolveBackgroundColor(frame->palette, enabled, dark);
    const QColor borderColor = resolveBorderColor(enabled, dark);

    const QRectF fillRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal outerRadius = metrics.radius;
    const qreal innerRadius = qMax<qreal>(0.0, outerRadius - 1.0);

    const QPainterPath outerPath =
        style::smoothRoundedRectPath(bounds, outerRadius, style::kSquircleSmoothing);
    const QPainterPath fillPath =
        style::smoothRoundedRectPath(fillRect, innerRadius, style::kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->fillPath(fillPath, fillColor);

    QPainterPath borderBand;
    borderBand.setFillRule(Qt::OddEvenFill);
    borderBand.addPath(outerPath);
    borderBand.addPath(fillPath);
    painter->fillPath(borderBand, borderColor);
    painter->restore();

    return true;
}

bool drawTextFieldFrame(const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget)
{
    Q_UNUSED(painter);
    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
    // The frame is drawn by the text field panel, or by the owning combo box /
    // spin box for embedded line edits; never let the base style add another.
    return qobject_cast<const QLineEdit *>(effectiveWidget) != nullptr;
}

bool drawMultilineTextEditorFrame(const QStyleOption *option,
                                  QPainter *painter,
                                  const QWidget *widget)
{
    const QWidget *effectiveWidget = effectiveTextFieldWidget(option, widget);
    if (!isMultilineTextEditor(effectiveWidget)) {
        return false;
    }
    return drawTextFieldPanel(option, painter, widget);
}

bool drawTextFieldFocusFrame(const QStyle *style,
                             const QStyleOption *option,
                             QPainter *painter,
                             const QWidget *widget)
{
    Q_UNUSED(style);
    if (option == nullptr || painter == nullptr) {
        return false;
    }

    const auto *focusFrame = qobject_cast<const QFocusFrame *>(effectiveTextFieldWidget(option, widget));
    if (focusFrame == nullptr) {
        return false;
    }

    const auto *lineEdit = qobject_cast<const QLineEdit *>(focusFrame->widget());
    if (!isStandaloneFramedLineEdit(lineEdit)) {
        return false;
    }

    auto it = states().find(lineEdit);
    if (it == states().end()) {
        return true;
    }

    const TextFieldState &state = it.value();
    if (!lineEdit->isVisible() || !lineEdit->isEnabled() || lineEdit->isReadOnly()) {
        return true;
    }

    const QRectF targetRect = QRectF(option->rect).adjusted(
        kFocusRingMargin, kFocusRingMargin, -kFocusRingMargin, -kFocusRingMargin);
    if (targetRect.width() <= 2.0 || targetRect.height() <= 2.0) {
        return true;
    }

    QStyleOptionFrame sizeOpt;
    sizeOpt.rect = targetRect.toRect();
    const TextFieldMetrics metrics = metricsFor(&sizeOpt, lineEdit);
    const QColor accentColor = resolveAccentColor(lineEdit->palette());

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (state.opacityFactor > 0.001) {
        const qreal t = qBound(0.0, state.expandProgress, 1.0);
        const qreal outerOutset = kFocusRingRestingOuter + kFocusRingStartExtraOuter * (1.0 - t);
        const qreal innerInset = kFocusRingRestingInner - kFocusRingStartExtraInner * (1.0 - t);

        const QRectF outerRect =
            targetRect.adjusted(-outerOutset, -outerOutset, outerOutset, outerOutset);
        const QRectF innerRect =
            targetRect.adjusted(innerInset, innerInset, -innerInset, -innerInset);

        const qreal outerRadius = qMax<qreal>(0.0, metrics.radius + outerOutset);
        const qreal innerRadius = qMax<qreal>(0.0, metrics.radius - innerInset);

        QPainterPath ringPath;
        ringPath.setFillRule(Qt::OddEvenFill);
        ringPath.addPath(
            style::smoothRoundedRectPath(outerRect, outerRadius, style::kSquircleSmoothing));
        ringPath.addPath(
            style::smoothRoundedRectPath(innerRect, innerRadius, style::kSquircleSmoothing));

        const qreal alpha = kFocusRingMaxOpacity * qBound(0.0, state.opacityFactor, 1.0);
        painter->fillPath(ringPath, style::withAlpha(accentColor, alpha));
    }

    if (state.cursorVisible
        && lineEdit->hasFocus()
        && lineEdit->isActiveWindow()
        && !lineEdit->hasSelectedText()
        && lineEdit->inputMask().isEmpty()) {
        drawIBeam(painter, lineEdit, targetRect, metrics, accentColor);
    }

    painter->restore();
    return true;
}

} // namespace davey::controls
