#include "style/controls/GroupBoxStyle.h"
#include "style/StyleHelpers.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QStyleOptionButton>
#include <QStyleOptionGroupBox>

namespace davey::controls {

namespace {

using style::isDarkPalette;
using style::kSquircleSmoothing;
using style::smoothRoundedRectPath;

// group-boxes.md:
//   Light: fill:rgba(0,0,0,0.03)    radius:12 smooth=0.6
//   Dark:  fill:rgba(255,255,255,0.03) radius:12 smooth=0.6
constexpr qreal kGroupBoxRadius = 12.0;
constexpr int kGroupBoxPadding = 12;
constexpr int kGroupBoxTitleTop = 10;
constexpr int kGroupBoxTitleGap = 4;

QColor panelFillColor(const QPalette &palette)
{
    const int alpha = qRound(0.03 * 255.0);
    return isDarkPalette(palette) ? QColor(255, 255, 255, alpha) : QColor(0, 0, 0, alpha);
}

QFont titleFont(const QWidget *widget)
{
    QFont font = (widget != nullptr) ? widget->font() : QApplication::font();
    if (font.weight() < QFont::Medium) {
        font.setWeight(QFont::Medium);
    }
    return font;
}

int titleHeight(const QStyle *style, const QStyleOptionGroupBox *groupBox, const QWidget *widget)
{
    int height = QFontMetrics(titleFont(widget)).height();
    if (groupBox->subControls & QStyle::SC_GroupBoxCheckBox) {
        height = qMax(height, style->pixelMetric(QStyle::PM_IndicatorHeight, groupBox, widget));
    }
    return height;
}

bool hasTitleContent(const QStyleOptionGroupBox *groupBox)
{
    return !groupBox->text.isEmpty()
        || (groupBox->subControls & QStyle::SC_GroupBoxCheckBox) != 0;
}

QColor titleColor(const QStyleOptionGroupBox *groupBox)
{
    if (groupBox->textColor.isValid()) {
        return (groupBox->state & QStyle::State_Enabled)
            ? groupBox->textColor
            : style::withAlpha(groupBox->textColor, groupBox->textColor.alphaF() * 0.5);
    }
    const QPalette::ColorGroup group = (groupBox->state & QStyle::State_Enabled)
        ? QPalette::Active
        : QPalette::Disabled;
    return groupBox->palette.color(group, QPalette::WindowText);
}

} // namespace

int groupBoxStyleHint(QStyle::StyleHint hint,
                      const QStyleOption *option,
                      const QWidget *widget,
                      bool &handled)
{
    Q_UNUSED(widget);
    switch (hint) {
    case QStyle::SH_GroupBox_TextLabelVerticalAlignment:
        handled = true;
        return Qt::AlignTop;
    case QStyle::SH_GroupBox_TextLabelColor:
        handled = true;
        if (option != nullptr) {
            const auto *groupBox = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
            if (groupBox != nullptr) {
                return static_cast<int>(titleColor(groupBox).rgba());
            }
            return static_cast<int>(option->palette.color(QPalette::WindowText).rgba());
        }
        return 0;
    default:
        handled = false;
        return 0;
    }
}

QSize groupBoxSizeFromContents(const QStyleOption *option, const QSize &size, bool &handled)
{
    if (qstyleoption_cast<const QStyleOptionGroupBox *>(option) == nullptr) {
        handled = false;
        return size;
    }

    // Horizontal breathing room for the 12px panel padding on both sides.
    handled = true;
    return QSize(size.width() + 2 * kGroupBoxPadding, size.height());
}

QRect groupBoxSubControlRect(const QStyle *style,
                             const QStyleOptionComplex *option,
                             QStyle::SubControl subControl,
                             const QWidget *widget,
                             bool &handled)
{
    const auto *groupBox = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    if (groupBox == nullptr || style == nullptr) {
        handled = false;
        return {};
    }

    const int titleH = titleHeight(style, groupBox, widget);

    switch (subControl) {
    case QStyle::SC_GroupBoxFrame:
        handled = true;
        return groupBox->rect;

    case QStyle::SC_GroupBoxContents: {
        handled = true;
        const int top = hasTitleContent(groupBox)
            ? kGroupBoxTitleTop + titleH + kGroupBoxTitleGap
            : kGroupBoxPadding;
        return groupBox->rect.adjusted(kGroupBoxPadding, top, -kGroupBoxPadding, -kGroupBoxPadding);
    }

    case QStyle::SC_GroupBoxLabel:
    case QStyle::SC_GroupBoxCheckBox: {
        handled = true;
        const bool hasCheckBox = (groupBox->subControls & QStyle::SC_GroupBoxCheckBox) != 0;
        const QFontMetrics fm(titleFont(widget));
        const int textW = groupBox->text.isEmpty()
            ? 0
            : fm.size(Qt::TextShowMnemonic, groupBox->text + QLatin1Char(' ')).width();
        const int indicatorW = hasCheckBox
            ? style->pixelMetric(QStyle::PM_IndicatorWidth, groupBox, widget)
            : 0;
        const int indicatorSpace = hasCheckBox
            ? qMax(0, style->pixelMetric(QStyle::PM_CheckBoxLabelSpacing, groupBox, widget) - 1)
            : 0;
        const int totalW = textW + (hasCheckBox ? indicatorW + indicatorSpace : 0);
        const int h = titleH;

        const QRect bounds(groupBox->rect.left() + kGroupBoxPadding,
                           groupBox->rect.top() + kGroupBoxTitleTop,
                           qMax(0, groupBox->rect.width() - 2 * kGroupBoxPadding),
                           h);
        const QRect totalRect = QStyle::alignedRect(
            groupBox->direction, groupBox->textAlignment, QSize(totalW, h), bounds);

        if (subControl == QStyle::SC_GroupBoxCheckBox) {
            const bool ltr = (groupBox->direction == Qt::LeftToRight);
            const int x = ltr ? totalRect.left() : (totalRect.right() - indicatorW + 1);
            return QRect(x, totalRect.top(), indicatorW, h);
        }

        const bool ltr = (groupBox->direction == Qt::LeftToRight);
        const int x = hasCheckBox
            ? (ltr ? totalRect.left() + indicatorW + indicatorSpace : totalRect.left())
            : totalRect.left();
        const int w = hasCheckBox
            ? qMax(0, totalRect.width() - indicatorW - indicatorSpace)
            : totalRect.width();
        return QRect(x, totalRect.top(), w, h);
    }

    default:
        handled = false;
        return {};
    }
}

void drawGroupBoxPanel(const QStyleOption *option, QPainter *painter)
{
    if (option == nullptr || painter == nullptr || option->rect.isEmpty()) {
        return;
    }

    QRectF panelRect(option->rect);
    panelRect.adjust(0.5, 0.5, -0.5, -0.5);
    if (panelRect.width() <= 0.0 || panelRect.height() <= 0.0) {
        return;
    }

    const QPainterPath path =
        smoothRoundedRectPath(panelRect, kGroupBoxRadius, kSquircleSmoothing);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->fillPath(path, panelFillColor(option->palette));
    painter->restore();
}

void drawGroupBox(const QStyle *style,
                  const QStyleOptionComplex *option,
                  QPainter *painter,
                  const QWidget *widget)
{
    const auto *groupBox = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    if (groupBox == nullptr || painter == nullptr || style == nullptr) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Rounded 12px panel (PE_FrameGroupBox is also routed here for direct calls).
    if ((groupBox->features & QStyleOptionFrame::Flat) == 0) {
        drawGroupBoxPanel(groupBox, painter);
    }

    // Title label.
    if ((groupBox->subControls & QStyle::SC_GroupBoxLabel) && !groupBox->text.isEmpty()) {
        bool rectHandled = false;
        const QRect textRect = groupBoxSubControlRect(
            style, groupBox, QStyle::SC_GroupBoxLabel, widget, rectHandled);
        if (rectHandled && !textRect.isEmpty()) {
            int alignment = static_cast<int>(groupBox->textAlignment);
            if (!style->styleHint(QStyle::SH_UnderlineShortcut, groupBox, widget)) {
                alignment |= Qt::TextHideMnemonic;
            }
            painter->setFont(titleFont(widget));
            painter->setPen(titleColor(groupBox));
            painter->drawText(textRect,
                              Qt::TextShowMnemonic | Qt::AlignVCenter | alignment,
                              groupBox->text);
        }
    }

    // Checkable group boxes reuse the checkbox indicator renderer.
    if (groupBox->subControls & QStyle::SC_GroupBoxCheckBox) {
        bool rectHandled = false;
        const QRect checkRect = groupBoxSubControlRect(
            style, groupBox, QStyle::SC_GroupBoxCheckBox, widget, rectHandled);
        if (rectHandled && !checkRect.isEmpty()) {
            QStyleOptionButton checkOption;
            checkOption.QStyleOption::operator=(*groupBox);
            checkOption.rect = checkRect;
            style->drawPrimitive(QStyle::PE_IndicatorCheckBox, &checkOption, painter, widget);
        }
    }

    painter->restore();
}

} // namespace davey::controls
