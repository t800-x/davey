#include "style/DaveyStyle.h"
#include "style/controls/ButtonStyle.h"
#include "style/controls/CheckBoxStyle.h"
#include "style/controls/ColorWellStyle.h"
#include "style/controls/ComboBoxStyle.h"
#include "style/controls/DisclosureStyle.h"
#include "style/controls/GroupBoxStyle.h"
#include "style/controls/MenuStyle.h"
#include "style/controls/ProgressStyle.h"
#include "style/controls/RadioButtonStyle.h"
#include "style/controls/ScrollbarStyle.h"
#include "style/controls/SidebarStyle.h"
#include "style/controls/SliderStyle.h"
#include "style/controls/SpinBoxStyle.h"
#include "style/controls/TabBarStyle.h"
#include "style/controls/TextFieldStyle.h"
#include "style/controls/ToggleAnimation.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QStyleFactory>
#include <QTextEdit>
#include <QToolButton>

namespace davey {

DaveyStyle::DaveyStyle(QStyle *baseStyle)
    : QProxyStyle(resolveBaseStyle(baseStyle))
{
    setObjectName(QStringLiteral("davey"));
}

DaveyStyle::~DaveyStyle()
{
    controls::destroyAllMenuShadows();
    controls::destroyAllTextFieldFocusRings();
}

QStyle *DaveyStyle::resolveBaseStyle(QStyle *explicitBaseStyle)
{
    if (explicitBaseStyle != nullptr) {
        return explicitBaseStyle;
    }

    const QStringList available = QStyleFactory::keys();
    if (available.contains(QStringLiteral("breeze"), Qt::CaseInsensitive)) {
        if (QStyle *breeze = QStyleFactory::create(QStringLiteral("breeze"))) {
            return breeze;
        }
    }

    if (available.contains(QStringLiteral("Fusion"), Qt::CaseInsensitive)) {
        if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"))) {
            return fusion;
        }
    }

    return nullptr;
}

void DaveyStyle::polish(QPalette &palette)
{
    // Keep the system palette (including its accent color). The design
    // reference colors are a separate color theme, not part of the controls.
    QProxyStyle::polish(palette);
}

void DaveyStyle::polish(QWidget *widget)
{
    if (auto *menu = qobject_cast<QMenu *>(widget)) {
        controls::polishMenu(menu, this);
        return;
    }

    if (auto *scrollBar = qobject_cast<QScrollBar *>(widget)) {
        controls::polishScrollBar(scrollBar);
        return;
    }

    if (auto *toolButton = qobject_cast<QToolButton *>(widget)) {
        controls::polishButton(toolButton);
        return;
    }

    if (auto *pushButton = qobject_cast<QPushButton *>(widget)) {
        controls::polishButton(pushButton);
        return;
    }

    if (auto *lineEdit = qobject_cast<QLineEdit *>(widget)) {
        if (controls::polishTextField(lineEdit, this)) {
            return;
        }
    }

    if (auto *textEdit = qobject_cast<QTextEdit *>(widget)) {
        if (controls::polishMultilineTextEditor(textEdit, this)) {
            return;
        }
    }

    if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(widget)) {
        if (controls::polishMultilineTextEditor(plainTextEdit, this)) {
            return;
        }
    }

    if (auto *comboBox = qobject_cast<QComboBox *>(widget)) {
        if (controls::polishComboBox(comboBox, this)) {
            return;
        }
    }

    if (auto *checkBox = qobject_cast<QCheckBox *>(widget)) {
        controls::polishToggleAnimation(checkBox, this);
    } else if (auto *radioButton = qobject_cast<QRadioButton *>(widget)) {
        controls::polishToggleAnimation(radioButton, this);
    }

    if (auto *slider = qobject_cast<QSlider *>(widget)) {
        controls::polishSlider(slider, this);
    }

    if (auto *progressBar = qobject_cast<QProgressBar *>(widget)) {
        controls::polishProgressBar(progressBar);
    }

    QProxyStyle::polish(widget);
}

void DaveyStyle::unpolish(QWidget *widget)
{
    if (auto *menu = qobject_cast<QMenu *>(widget)) {
        controls::unpolishMenu(menu, this);
        return;
    }

    if (auto *scrollBar = qobject_cast<QScrollBar *>(widget)) {
        controls::unpolishScrollBar(scrollBar);
        return;
    }

    if (auto *toolButton = qobject_cast<QToolButton *>(widget)) {
        controls::unpolishButton(toolButton);
        return;
    }

    if (auto *pushButton = qobject_cast<QPushButton *>(widget)) {
        controls::unpolishButton(pushButton);
        return;
    }

    if (auto *lineEdit = qobject_cast<QLineEdit *>(widget)) {
        if (controls::unpolishTextField(lineEdit, this)) {
            return;
        }
    }

    if (auto *textEdit = qobject_cast<QTextEdit *>(widget)) {
        if (controls::unpolishMultilineTextEditor(textEdit, this)) {
            return;
        }
    }

    if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(widget)) {
        if (controls::unpolishMultilineTextEditor(plainTextEdit, this)) {
            return;
        }
    }

    if (auto *comboBox = qobject_cast<QComboBox *>(widget)) {
        if (controls::unpolishComboBox(comboBox, this)) {
            return;
        }
    }

    if (auto *checkBox = qobject_cast<QCheckBox *>(widget)) {
        controls::unpolishToggleAnimation(checkBox);
    } else if (auto *radioButton = qobject_cast<QRadioButton *>(widget)) {
        controls::unpolishToggleAnimation(radioButton);
    }

    if (auto *slider = qobject_cast<QSlider *>(widget)) {
        controls::unpolishSlider(slider, this);
    }

    if (auto *progressBar = qobject_cast<QProgressBar *>(widget)) {
        controls::unpolishProgressBar(progressBar);
    }

    QProxyStyle::unpolish(widget);
}

bool DaveyStyle::eventFilter(QObject *watched, QEvent *event)
{
    if (auto *menu = qobject_cast<QMenu *>(watched)) {
        controls::handleMenuEvent(menu, event);
    } else if (auto *lineEdit = qobject_cast<QLineEdit *>(watched)) {
        if (controls::handleTextFieldEvent(lineEdit, event)) {
            return true;
        }
    } else if (auto *textEdit = qobject_cast<QTextEdit *>(watched)) {
        if (controls::handleMultilineTextEditorEvent(textEdit, event)) {
            return true;
        }
    } else if (auto *plainTextEdit = qobject_cast<QPlainTextEdit *>(watched)) {
        if (controls::handleMultilineTextEditorEvent(plainTextEdit, event)) {
            return true;
        }
    } else if (auto *comboBox = qobject_cast<QComboBox *>(watched)) {
        if (controls::handleComboBoxEvent(comboBox, event)) {
            return true;
        }
    } else if (auto *slider = qobject_cast<QSlider *>(watched)) {
        if (controls::handleSliderEvent(slider, event)) {
            return true;
        }
    }

    return QProxyStyle::eventFilter(watched, event);
}

int DaveyStyle::pixelMetric(PixelMetric metric,
                            const QStyleOption *option,
                            const QWidget *widget) const
{
    bool handled = false;
    int value = controls::menuPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::scrollBarPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::comboBoxPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::buttonPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::textFieldPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::checkBoxPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::radioButtonPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::sliderPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::progressBarPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::spinBoxPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::tabBarPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::sidebarPixelMetric(metric, option, widget, handled);
    if (handled) {
        return value;
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}

int DaveyStyle::styleHint(StyleHint hint,
                          const QStyleOption *option,
                          const QWidget *widget,
                          QStyleHintReturn *returnData) const
{
    bool handled = false;
    int value = controls::menuStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    value = controls::scrollBarStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    value = controls::buttonStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    value = controls::textFieldStyleHint(hint, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::groupBoxStyleHint(hint, option, widget, handled);
    if (handled) {
        return value;
    }

    value = controls::spinBoxStyleHint(hint, handled);
    if (handled) {
        return value;
    }

    value = controls::sidebarStyleHint(hint, option, widget, handled);
    if (handled) {
        return value;
    }

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

QSize DaveyStyle::sizeFromContents(ContentsType type,
                                   const QStyleOption *option,
                                   const QSize &size,
                                   const QWidget *widget) const
{
    if (type == CT_Menu) {
        return size;
    }

    if (type == CT_MenuItem) {
        bool handled = false;
        const QSize result = controls::menuItemSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_ScrollBar) {
        bool handled = false;
        const QSize result = controls::scrollBarSizeFromContents(option, size, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_PushButton || type == CT_ToolButton) {
        bool handled = false;
        QSize result = controls::colorWellSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
        result = controls::buttonSizeFromContents(type, option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_LineEdit) {
        bool handled = false;
        const QSize result = controls::textFieldSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_GroupBox) {
        bool handled = false;
        const QSize result = controls::groupBoxSizeFromContents(option, size, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_CheckBox) {
        bool handled = false;
        const QSize result = controls::checkBoxSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_RadioButton) {
        bool handled = false;
        const QSize result = controls::radioButtonSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_ProgressBar) {
        bool handled = false;
        const QSize result = controls::progressBarSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_ComboBox) {
        bool handled = false;
        const QSize result = controls::comboBoxSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    if (type == CT_SpinBox) {
        bool handled = false;
        const QSize result = controls::spinBoxSizeFromContents(option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    {
        bool handled = false;
        const QSize result = controls::tabBarSizeFromContents(type, option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    {
        bool handled = false;
        const QSize result = controls::sidebarSizeFromContents(
            baseStyle(), type, option, size, widget, handled);
        if (handled) {
            return result;
        }
    }

    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

QRect DaveyStyle::subElementRect(SubElement element,
                                 const QStyleOption *option,
                                 const QWidget *widget) const
{
    bool handled = false;
    QRect rect = controls::buttonSubElementRect(this, element, option, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::textFieldSubElementRect(this, element, option, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::checkBoxSubElementRect(option, element, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::radioButtonSubElementRect(option, element, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::progressBarSubElementRect(option, element, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::tabBarSubElementRect(element, option, widget, handled);
    if (handled) {
        return rect;
    }

    rect = controls::sidebarSubElementRect(element, option, widget, handled);
    if (handled) {
        return rect;
    }

    return QProxyStyle::subElementRect(element, option, widget);
}

void DaveyStyle::drawPrimitive(PrimitiveElement element,
                               const QStyleOption *option,
                               QPainter *painter,
                               const QWidget *widget) const
{
    switch (element) {
    case PE_PanelMenu:
        controls::drawMenuPanel(option, painter);
        return;
    case PE_FrameMenu:
        return;
    case PE_PanelScrollAreaCorner:
        controls::drawScrollAreaCorner(option, painter);
        return;
    case PE_PanelButtonCommand:
    case PE_PanelButtonBevel:
        if (controls::drawColorWell(option, painter, widget)) {
            return;
        }
        controls::drawButtonPanel(option, painter, widget);
        return;
    case PE_FrameDefaultButton:
        return;
    case PE_PanelButtonTool:
        controls::drawToolButtonPanel(option, painter, widget);
        return;
    case PE_PanelLineEdit:
        if (controls::drawTextFieldPanel(option, painter, widget)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_FrameGroupBox:
        controls::drawGroupBoxPanel(option, painter);
        return;
    case PE_FrameTabBarBase:
        // Segmented controls have no base line; the container fill covers it.
        return;
    case PE_IndicatorCheckBox:
        controls::drawCheckBoxIndicator(option, painter, widget);
        return;
    case PE_IndicatorRadioButton:
        controls::drawRadioButtonIndicator(option, painter, widget);
        return;
    case PE_IndicatorSpinUp:
    case PE_IndicatorSpinDown:
    case PE_IndicatorSpinPlus:
    case PE_IndicatorSpinMinus:
        controls::drawSpinIndicator(element, option, painter, widget);
        return;
    case PE_IndicatorArrowUp:
    case PE_IndicatorArrowDown:
    case PE_IndicatorArrowLeft:
    case PE_IndicatorArrowRight:
        if (controls::drawArrowIndicator(element, option, painter, widget)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_IndicatorBranch:
        if (controls::drawBranchIndicator(option, painter, widget)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_IndicatorTabClose:
        controls::drawTabBarCloseButton(option, painter, widget);
        return;
    case PE_PanelItemViewItem:
        if (controls::drawSidebarItemPanel(option, painter)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_IndicatorItemViewItemCheck:
        controls::drawCheckBoxIndicator(option, painter, widget);
        return;
    case PE_FrameLineEdit:
        if (controls::drawTextFieldFrame(option, painter, widget)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    case PE_Frame:
        if (controls::drawMultilineTextEditorFrame(option, painter, widget)) {
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    default:
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
}

void DaveyStyle::drawControl(ControlElement element,
                             const QStyleOption *option,
                             QPainter *painter,
                             const QWidget *widget) const
{
    switch (element) {
    case CE_MenuEmptyArea:
        return;
    case CE_MenuItem:
        controls::drawMenuItem(this, option, painter, widget);
        return;
    case CE_MenuScroller:
        controls::drawMenuScroller(option, painter);
        return;
    case CE_MenuTearoff:
        controls::drawMenuTearoff(option, painter);
        return;
    case CE_ScrollBarAddLine:
    case CE_ScrollBarSubLine:
    case CE_ScrollBarAddPage:
    case CE_ScrollBarSubPage:
    case CE_ScrollBarFirst:
    case CE_ScrollBarLast:
        return;
    case CE_ScrollBarSlider:
        controls::drawScrollBarSlider(option, painter);
        return;
    case CE_PushButton:
        if (controls::drawColorWellLabel(option, painter, widget)) {
            return;
        }
        controls::drawPushButton(this, option, painter, widget);
        return;
    case CE_PushButtonBevel:
        if (controls::drawColorWell(option, painter, widget)) {
            return;
        }
        controls::drawPushButtonBevel(this, option, painter, widget);
        return;
    case CE_PushButtonLabel:
        if (controls::drawColorWellLabel(option, painter, widget)) {
            return;
        }
        controls::drawPushButtonLabel(this, option, painter, widget);
        return;
    case CE_ToolButtonLabel:
        controls::drawToolButtonLabel(this, option, painter, widget);
        return;
    case CE_CheckBox:
        controls::drawCheckBox(this, option, painter, widget);
        return;
    case CE_RadioButton:
        controls::drawRadioButton(this, option, painter, widget);
        return;
    case CE_ProgressBar:
        controls::drawProgressBar(this, option, painter, widget);
        return;
    case CE_ProgressBarGroove:
        controls::drawProgressBarGroove(option, painter);
        return;
    case CE_ProgressBarContents:
        controls::drawProgressBarContents(option, painter, widget);
        return;
    case CE_ProgressBarLabel:
        controls::drawProgressBarLabel(option, painter);
        return;
    case CE_ComboBoxLabel:
        controls::drawComboBoxLabel(this, option, painter, widget);
        return;
    case CE_TabBarTab:
        controls::drawTabBarTab(this, option, painter, widget);
        return;
    case CE_TabBarTabShape:
        controls::drawTabBarTabShape(this, option, painter, widget);
        return;
    case CE_TabBarTabLabel:
        controls::drawTabBarTabLabel(this, option, painter, widget);
        return;
    case CE_ItemViewItem:
        if (controls::drawSidebarItem(this, option, painter, widget)) {
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    case CE_FocusFrame:
        if (controls::drawTextFieldFocusFrame(this, option, painter, widget)) {
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    default:
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
}

void DaveyStyle::drawComplexControl(ComplexControl control,
                                    const QStyleOptionComplex *option,
                                    QPainter *painter,
                                    const QWidget *widget) const
{
    switch (control) {
    case CC_ScrollBar:
        controls::drawScrollBar(this, option, painter, widget);
        return;
    case CC_ToolButton:
        controls::drawToolButton(this, option, painter, widget);
        return;
    case CC_GroupBox:
        controls::drawGroupBox(this, option, painter, widget);
        return;
    case CC_Slider:
        controls::drawSlider(this, option, painter, widget);
        return;
    case CC_ComboBox:
        controls::drawComboBox(this, option, painter, widget);
        return;
    case CC_SpinBox:
        controls::drawSpinBox(this, option, painter, widget);
        return;
    default:
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }
}

QRect DaveyStyle::subControlRect(ComplexControl control,
                                 const QStyleOptionComplex *option,
                                 SubControl subControl,
                                 const QWidget *widget) const
{
    if (control == CC_ScrollBar) {
        bool handled = false;
        const QRect rect = controls::scrollBarSubControlRect(this, option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    if (control == CC_GroupBox) {
        bool handled = false;
        const QRect rect = controls::groupBoxSubControlRect(this, option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    if (control == CC_Slider) {
        bool handled = false;
        const QRect rect = controls::sliderSubControlRect(this, option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    if (control == CC_ComboBox) {
        bool handled = false;
        const QRect rect = controls::comboBoxSubControlRect(option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    if (control == CC_SpinBox) {
        bool handled = false;
        const QRect rect = controls::spinBoxSubControlRect(option, subControl, widget, handled);
        if (handled) {
            return rect;
        }
    }

    return QProxyStyle::subControlRect(control, option, subControl, widget);
}

QStyle::SubControl DaveyStyle::hitTestComplexControl(ComplexControl control,
                                                    const QStyleOptionComplex *option,
                                                    const QPoint &pos,
                                                    const QWidget *widget) const
{
    if (control == CC_ScrollBar) {
        bool handled = false;
        const SubControl sc = controls::scrollBarHitTestComplexControl(this, option, pos, widget, handled);
        if (handled) {
            return sc;
        }
    }

    if (control == CC_Slider) {
        bool handled = false;
        const SubControl sc = controls::sliderHitTestComplexControl(option, pos, handled);
        if (handled) {
            return sc;
        }
    }

    if (control == CC_ComboBox) {
        bool handled = false;
        const SubControl sc = controls::comboBoxHitTestComplexControl(option, pos, handled);
        if (handled) {
            return sc;
        }
    }

    return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
}

} // namespace davey
