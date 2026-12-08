#include "style/controls/ComboBoxStyle.h"
#include "style/controls/TextFieldStyle.h"
#include "style/StyleHelpers.h"

#include <QAbstractItemModel>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPointer>
#include <QStyleOptionComboBox>
#include <QTimer>
#include <QtMath>

namespace davey::controls {

namespace {

using style::accentColor;
using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::overlayColor;
using style::smoothRoundedRectPath;
using style::systemColor;
using style::withAlpha;

enum class ComboTier {
    Mini,
    Small,
    Regular,
    Large,
    ExtraLarge,
};

// combo-boxes.md
// tier: total height / field radius / menu button width / button bg inset /
//       button bg radius / label
//  1 Mn: 16 / 4 / 20 / 2 / 2.5 / 9px Bold
//  2 Sm: 20 / 5 / 24 / 2 / 3.5 / 10px Bold
//  3 Rg: 24 / 6 / 28 / 2 / 4.5 / 10px Bold
//  4 Lg: 28 / 7 / 28 / 2 / 5.5 / 12.5px Bold
//  5 XL: 36 / 9 / 36 / 3 / 6.5 / 13px Bold
//
// The label now follows the text field (Medium, same pixel sizes) instead of
// the reference's Bold: the bold small text rendered blurry and did not match
// the other input controls.
struct ComboMetrics {
    int height;
    qreal radius;
    int arrowWidth;
    int arrowInset;
    qreal arrowRadius;
    int fontPixelSize;
    int textLeftPad;
};

constexpr ComboMetrics kMiniCombo {16, 4.0, 20, 2, 2.5, 10, 6};
constexpr ComboMetrics kSmallCombo {20, 5.0, 24, 2, 3.5, 11, 6};
constexpr ComboMetrics kRegularCombo {24, 6.0, 28, 2, 4.5, 13, 6};
constexpr ComboMetrics kLargeCombo {28, 7.0, 28, 2, 5.5, 13, 8};
constexpr ComboMetrics kExtraLargeCombo {36, 9.0, 36, 3, 6.5, 13, 10};

const ComboMetrics &metricsFor(ComboTier tier)
{
    switch (tier) {
    case ComboTier::Mini:
        return kMiniCombo;
    case ComboTier::Small:
        return kSmallCombo;
    case ComboTier::Large:
        return kLargeCombo;
    case ComboTier::ExtraLarge:
        return kExtraLargeCombo;
    case ComboTier::Regular:
    default:
        return kRegularCombo;
    }
}

ComboTier tierFromNumber(int number)
{
    switch (number) {
    case 1:
        return ComboTier::Mini;
    case 2:
        return ComboTier::Small;
    case 3:
        return ComboTier::Regular;
    case 4:
        return ComboTier::Large;
    case 5:
        return ComboTier::ExtraLarge;
    default:
        return ComboTier::Regular;
    }
}

bool tierFromString(const QString &value, ComboTier &tier)
{
    const QString name = value.trimmed().toLower();
    if (name == QLatin1String("mini") || name == QLatin1String("mn")
        || name == QLatin1String("1 mn") || name == QLatin1String("xs")) {
        tier = ComboTier::Mini;
        return true;
    }
    if (name == QLatin1String("small") || name == QLatin1String("sm")
        || name == QLatin1String("2 sm")) {
        tier = ComboTier::Small;
        return true;
    }
    if (name == QLatin1String("regular") || name == QLatin1String("rg")
        || name == QLatin1String("3 rg") || name == QLatin1String("normal")
        || name == QLatin1String("md") || name == QLatin1String("medium")) {
        tier = ComboTier::Regular;
        return true;
    }
    if (name == QLatin1String("large") || name == QLatin1String("lg")
        || name == QLatin1String("4 lg")) {
        tier = ComboTier::Large;
        return true;
    }
    if (name == QLatin1String("xl") || name == QLatin1String("5 xl")
        || name == QLatin1String("extralarge") || name == QLatin1String("extra-large")
        || name == QLatin1String("extra_large")) {
        tier = ComboTier::ExtraLarge;
        return true;
    }
    return false;
}

ComboTier resolveTier(const QStyleOption *option, const QWidget *widget)
{
    if (option != nullptr) {
        if (option->state & QStyle::State_Mini) {
            return ComboTier::Mini;
        }
        if (option->state & QStyle::State_Small) {
            return ComboTier::Small;
        }
    }

    if (widget != nullptr) {
        if (widget->testAttribute(Qt::WA_MacMiniSize)) {
            return ComboTier::Mini;
        }
        if (widget->testAttribute(Qt::WA_MacSmallSize)) {
            return ComboTier::Small;
        }
        if (widget->testAttribute(Qt::WA_MacNormalSize)) {
            return ComboTier::Regular;
        }

        for (const char *name : {"sizeTier", "controlSize", "sizeVariant", "daveySize"}) {
            const QVariant value = widget->property(name);
            if (!value.isValid()) {
                continue;
            }
            if (value.typeId() == QMetaType::Int || value.typeId() == QMetaType::UInt) {
                return tierFromNumber(value.toInt());
            }
            ComboTier tier = ComboTier::Regular;
            if (tierFromString(value.toString(), tier)) {
                return tier;
            }
        }
    }

    return ComboTier::Regular;
}

QRect arrowRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect logical(combo->rect.right() - m.arrowWidth + 1,
                        combo->rect.top(),
                        m.arrowWidth,
                        combo->rect.height());
    return QStyle::visualRect(combo->direction, combo->rect, logical);
}

QRect arrowBackgroundRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect arrow = arrowRect(combo, m);
    return arrow.adjusted(m.arrowInset, m.arrowInset, -m.arrowInset, -m.arrowInset);
}

QRect editFieldRect(const QStyleOptionComboBox *combo, const ComboMetrics &m)
{
    const QRect logical(combo->rect.left(),
                        combo->rect.top(),
                        qMax(0, combo->rect.width() - m.arrowWidth),
                        combo->rect.height());
    return QStyle::visualRect(combo->direction, combo->rect, logical);
}

QColor labelInk(const QStyleOptionComboBox *combo)
{
    const bool enabled = (combo->state & QStyle::State_Enabled) != 0;
    const QColor ink = systemColor(combo->palette, QPalette::Text);
    return enabled ? ink : withAlpha(ink, 0.25);
}

void drawChevron(QPainter *painter, const QRect &rect, const QColor &color)
{
    if (rect.isEmpty()) {
        return;
    }
    const QRectF r(rect);
    const qreal cx = r.center().x();
    const qreal cy = r.center().y();
    const qreal s = qBound(2.2, qMin(r.width(), r.height()) * 0.22, 4.4);

    QPainterPath path;
    path.moveTo(cx - s, cy - s * 0.45);
    path.lineTo(cx, cy + s * 0.55);
    path.lineTo(cx + s, cy - s * 0.45);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

void showComboBoxMenu(QComboBox *combo)
{
    if (combo == nullptr || !combo->isEnabled()) {
        return;
    }

    QMenu menu(combo);
    menu.setStyle(combo->style());
    menu.setFont(combo->font());
    menu.setMinimumWidth(combo->width());

    QAbstractItemModel *model = combo->model();
    const int current = combo->currentIndex();
    if (model != nullptr) {
        const int column = combo->modelColumn();
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex index = model->index(row, column);
            if (!index.isValid()) {
                continue;
            }
            if (model->data(index, Qt::AccessibleDescriptionRole).toString()
                == QLatin1String("separator")) {
                menu.addSeparator();
                continue;
            }

            const QString text = model->data(index, Qt::DisplayRole).toString();
            const QIcon icon = qvariant_cast<QIcon>(model->data(index, Qt::DecorationRole));
            QAction *action = icon.isNull() ? menu.addAction(text) : menu.addAction(icon, text);
            action->setEnabled((model->flags(index) & Qt::ItemIsEnabled) != 0);
            action->setCheckable(true);
            action->setChecked(row == current);
            action->setData(row);
        }
    }

    if (menu.actions().isEmpty()) {
        return;
    }

    QAction *chosen = menu.exec(combo->mapToGlobal(QPoint(0, combo->height())));
    if (chosen != nullptr && chosen->data().isValid()) {
        combo->setCurrentIndex(chosen->data().toInt());
    }
}

void openComboBoxMenuLater(QComboBox *combo)
{
    QTimer::singleShot(0, combo, [combo]() { showComboBoxMenu(combo); });
}

} // namespace

int comboBoxPixelMetric(QStyle::PixelMetric metric,
                        const QStyleOption *option,
                        const QWidget *widget,
                        bool &handled)
{
    const ComboMetrics &m = metricsFor(resolveTier(option, widget));

    switch (metric) {
    case QStyle::PM_ComboBoxFrameWidth:
        handled = true;
        return 1;
    case QStyle::PM_MenuButtonIndicator:
        if (qstyleoption_cast<const QStyleOptionComboBox *>(option) != nullptr
            || (widget != nullptr && widget->inherits("QComboBox"))) {
            handled = true;
            return qRound(m.arrowRadius * 2.0);
        }
        handled = false;
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize comboBoxSizeFromContents(const QStyleOption *option,
                               const QSize &size,
                               const QWidget *widget,
                               bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return size;
    }

    const ComboMetrics &m = metricsFor(resolveTier(combo, widget));
    handled = true;

    const int textHeight = combo->fontMetrics.height();
    const int height = qMax(m.height, textHeight + 6);
    return QSize(size.width() + m.arrowWidth + 2 * m.textLeftPad + 4, height);
}

QRect comboBoxSubControlRect(const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             const QWidget *widget,
                             bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return {};
    }

    const ComboMetrics &m = metricsFor(resolveTier(combo, widget));
    handled = true;

    switch (subControl) {
    case QStyle::SC_ComboBoxFrame:
        return combo->rect;
    case QStyle::SC_ComboBoxArrow:
        return arrowRect(combo, m);
    case QStyle::SC_ComboBoxEditField:
        return editFieldRect(combo, m);
    case QStyle::SC_ComboBoxListBoxPopup:
        return combo->rect;
    default:
        handled = false;
        return {};
    }
}

QStyle::SubControl comboBoxHitTestComplexControl(const QStyleOptionComplex *option,
                                                 const QPoint &pos,
                                                 bool &handled)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr) {
        handled = false;
        return QStyle::SC_None;
    }

    handled = true;
    const ComboMetrics &m = metricsFor(resolveTier(combo, nullptr));
    if (arrowRect(combo, m).contains(pos)) {
        return QStyle::SC_ComboBoxArrow;
    }
    if (combo->rect.contains(pos)) {
        return QStyle::SC_ComboBoxEditField;
    }
    return QStyle::SC_None;
}

void drawComboBox(const QStyle *style,
                  const QStyleOptionComplex *option,
                  QPainter *painter,
                  const QWidget *widget)
{
    Q_UNUSED(style);
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr || painter == nullptr) {
        return;
    }

    const ComboTier tier = resolveTier(combo, widget);
    const ComboMetrics &m = metricsFor(tier);
    const bool enabled = (combo->state & QStyle::State_Enabled) != 0;
    const bool pressed = (combo->state & QStyle::State_Sunken) != 0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // One continuous text-field surface; the chevron sits directly on it.
    const QRectF bounds(combo->rect);
    const QRectF fillRect = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal innerRadius = qMax<qreal>(0.0, m.radius - 1.0);

    const QColor fillColor = textFieldFillColor(combo->palette, enabled);
    const QColor borderColor = textFieldBorderColor(combo->palette, enabled);
    const QColor overlay = overlayColor(combo->palette);

    const QPainterPath outerPath = smoothRoundedRectPath(bounds, m.radius, kSquircleSmoothing);
    const QPainterPath fillPath = smoothRoundedRectPath(fillRect, innerRadius, kSquircleSmoothing);

    painter->fillPath(fillPath, fillColor);
    QPainterPath borderBand;
    borderBand.setFillRule(Qt::OddEvenFill);
    borderBand.addPath(outerPath);
    borderBand.addPath(fillPath);
    painter->fillPath(borderBand, borderColor);

    // No permanent pill behind the arrow; only a pressed state gets a
    // subtle background for feedback.
    const QRect arrow = arrowRect(combo, m);
    if (enabled && pressed) {
        painter->setPen(Qt::NoPen);
        painter->fillPath(
            smoothRoundedRectPath(QRectF(arrowBackgroundRect(combo, m)), m.arrowRadius,
                                  kSquircleSmoothing),
            withAlpha(overlay, 0.16));
    }

    const QColor chevronColor = !enabled
        ? withAlpha(systemColor(combo->palette, QPalette::Text), 0.25)
        : labelInk(combo);
    drawChevron(painter, arrow, chevronColor);

    if ((combo->state & QStyle::State_HasFocus)
        && (combo->state & QStyle::State_KeyboardFocusChange)) {
        const QRectF ringRect = bounds.adjusted(0.75, 0.75, -0.75, -0.75);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(withAlpha(accentColor(combo->palette), 0.75), 1.5));
        painter->drawPath(smoothRoundedRectPath(
            ringRect, qMax<qreal>(0.0, m.radius - 0.75), kSquircleSmoothing));
    }

    painter->restore();
}

void drawComboBoxLabel(const QStyle *style,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget)
{
    const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
    if (combo == nullptr || painter == nullptr || combo->editable) {
        return;
    }

    const ComboTier tier = resolveTier(combo, widget);
    const ComboMetrics &m = metricsFor(tier);
    QRect editRect = editFieldRect(combo, m);
    if (editRect.isEmpty()) {
        return;
    }

    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    font.setPixelSize(m.fontPixelSize);
    font.setWeight(QFont::Medium);

    const QFontMetrics fm(font);
    const QColor ink = labelInk(combo);

    painter->save();
    painter->setFont(font);
    painter->setPen(ink);
    painter->setClipRect(editRect);

    editRect.adjust(m.textLeftPad, 0, -4, 0);

    if (!combo->currentIcon.isNull()) {
        const QSize iconSize = combo->iconSize.isValid() ? combo->iconSize : QSize(16, 16);
        const QRect iconRect(editRect.left(),
                             editRect.top() + (editRect.height() - iconSize.height()) / 2,
                             iconSize.width(),
                             iconSize.height());
        const QIcon::Mode mode = (combo->state & QStyle::State_Enabled)
            ? QIcon::Normal
            : QIcon::Disabled;
        combo->currentIcon.paint(painter, iconRect, Qt::AlignCenter, mode);
        editRect.setLeft(iconRect.right() + 4);
    }

    if (!combo->currentText.isEmpty() && editRect.width() > 0) {
        int flags = QStyle::visualAlignment(combo->direction, QFlag(Qt::AlignLeft | Qt::AlignVCenter));
        if (style != nullptr && !style->styleHint(QStyle::SH_UnderlineShortcut, combo, widget)) {
            flags |= Qt::TextHideMnemonic;
        }
        const QString text = fm.elidedText(combo->currentText, Qt::ElideRight, editRect.width());
        painter->drawText(editRect, flags, text);
    }

    painter->restore();
}

bool polishComboBox(QComboBox *combo, QStyle *style)
{
    if (combo == nullptr || style == nullptr) {
        return false;
    }
    combo->removeEventFilter(style);
    combo->installEventFilter(style);
    return true;
}

bool unpolishComboBox(QComboBox *combo, QStyle *style)
{
    if (combo == nullptr) {
        return false;
    }
    if (style != nullptr) {
        combo->removeEventFilter(style);
    }
    return true;
}

bool handleComboBoxEvent(QComboBox *combo, QEvent *event)
{
    if (combo == nullptr || event == nullptr || !combo->isEnabled()) {
        return false;
    }

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        const auto *mouse = static_cast<const QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        openComboBoxMenuLater(combo);
        return true;
    }

    case QEvent::KeyPress: {
        const auto *key = static_cast<const QKeyEvent *>(event);
        const bool opens = key->key() == Qt::Key_F4
            || (key->key() == Qt::Key_Down && (key->modifiers() & Qt::AltModifier))
            || (key->key() == Qt::Key_Down && !combo->isEditable());
        if (opens) {
            openComboBoxMenuLater(combo);
            return true;
        }
        break;
    }

    default:
        break;
    }

    return false;
}

} // namespace davey::controls
