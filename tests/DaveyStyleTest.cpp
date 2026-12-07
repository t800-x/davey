#include "style/DaveyStyle.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOptionButton>
#include <QStyleOptionComboBox>
#include <QStyleOptionFrame>
#include <QStyleOptionGroupBox>
#include <QStyleOptionMenuItem>
#include <QStyleOptionSlider>
#include <QStyleOptionSpinBox>
#include <QStyleOptionTab>
#include <QStyleOptionTitleBar>
#include <QStyleOptionViewItem>
#include <QTabBar>
#include <QToolBar>
#include <QtTest>

class DaveyStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QCoreApplication::addLibraryPath(QStringLiteral(DAVEY_PLUGIN_DIR));
    }

    void directInstantiation()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.objectName(), QStringLiteral("davey"));
        QVERIFY(style.baseStyle() != nullptr);
    }

    void pluginDiscoveryAndCreation()
    {
        const QStringList keys = QStyleFactory::keys();
        QVERIFY2(keys.contains(QStringLiteral("davey"), Qt::CaseInsensitive),
                 qPrintable(QStringLiteral("Available styles: %1").arg(keys.join(QStringLiteral(", ")))));

        std::unique_ptr<QStyle> style(QStyleFactory::create(QStringLiteral("davey")));
        QVERIFY(style != nullptr);
        QCOMPARE(style->objectName(), QStringLiteral("davey"));
    }

    void basicMetricsAndPolish()
    {
        davey::DaveyStyle style;
        QPushButton button(QStringLiteral("Test"));
        button.setStyle(&style);

        style.polish(&button);
        const int margin = style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &button);
        QVERIFY(margin >= 0);

        QStyleOptionButton option;
        option.initFrom(&button);
        const QSize size = style.sizeFromContents(QStyle::CT_PushButton, &option, QSize(80, 24), &button);
        QVERIFY(size.isValid());

        style.unpolish(&button);
    }

    void menuMetricsSizingAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuHMargin), 5);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuVMargin), 5);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuPanelWidth), 1);

        QMenu menu(QStringLiteral("File"));
        menu.setStyle(&style);
        style.polish(&menu);
        QVERIFY(menu.testAttribute(Qt::WA_TranslucentBackground));

        QAction *openAction = menu.addAction(QStringLiteral("Open\tCtrl+O"));
        openAction->setCheckable(true);
        openAction->setChecked(true);
        menu.addSeparator();
        menu.addSection(QStringLiteral("Recent"));
        QMenu *sub = menu.addMenu(QStringLiteral("Export"));
        sub->addAction(QStringLiteral("PDF"));

        QStyleOptionMenuItem itemOpt;
        itemOpt.initFrom(&menu);
        itemOpt.menuItemType = QStyleOptionMenuItem::Normal;
        itemOpt.text = QStringLiteral("Open\tCtrl+O");
        const QSize itemSize = style.sizeFromContents(QStyle::CT_MenuItem, &itemOpt, QSize(100, 16), &menu);
        QVERIFY(itemSize.height() >= 24);

        QStyleOptionMenuItem sepOpt;
        sepOpt.initFrom(&menu);
        sepOpt.menuItemType = QStyleOptionMenuItem::Separator;
        const QSize sepSize = style.sizeFromContents(QStyle::CT_MenuItem, &sepOpt, QSize(100, 4), &menu);
        QCOMPARE(sepSize.height(), 11);

        QStyleOptionMenuItem headerOpt;
        headerOpt.initFrom(&menu);
        headerOpt.menuItemType = QStyleOptionMenuItem::Separator;
        headerOpt.text = QStringLiteral("Recent");
        const QSize headerSize = style.sizeFromContents(QStyle::CT_MenuItem, &headerOpt, QSize(100, 16), &menu);
        QVERIFY(headerSize.height() >= 24);

        // Render menu onto a pixmap to exercise PE_PanelMenu and CE_MenuItem
        menu.adjustSize();
        QPixmap canvas(menu.size());
        canvas.fill(Qt::transparent);
        menu.render(&canvas);
        QVERIFY(!canvas.isNull());

        style.unpolish(&menu);
        QVERIFY(!menu.testAttribute(Qt::WA_TranslucentBackground));
    }

    void scrollBarMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_ScrollBarExtent), 12);

        QScrollBar vBar(Qt::Vertical);
        vBar.setStyle(&style);
        vBar.setRange(0, 100);
        vBar.setPageStep(25);
        vBar.resize(12, 120);

        QStyleOptionSlider vOpt;
        vOpt.initFrom(&vBar);
        vOpt.orientation = Qt::Vertical;
        vOpt.minimum = 0;
        vOpt.maximum = 100;
        vOpt.pageStep = 25;
        vOpt.sliderPosition = 20;
        vOpt.subControls = QStyle::SC_All;

        QVERIFY(style.subControlRect(QStyle::CC_ScrollBar, &vOpt, QStyle::SC_ScrollBarAddLine, &vBar).isEmpty());
        QVERIFY(style.subControlRect(QStyle::CC_ScrollBar, &vOpt, QStyle::SC_ScrollBarSubLine, &vBar).isEmpty());
        QCOMPARE(style.subControlRect(QStyle::CC_ScrollBar, &vOpt, QStyle::SC_ScrollBarGroove, &vBar), vBar.rect());

        const QRect vSlider = style.subControlRect(QStyle::CC_ScrollBar, &vOpt, QStyle::SC_ScrollBarSlider, &vBar);
        QVERIFY(vSlider.isValid());
        QCOMPARE(vSlider.width(), 12);
        QVERIFY(vSlider.height() > 0 && vSlider.height() < 120);

        QPixmap vCanvas(vBar.size());
        vCanvas.fill(Qt::transparent);
        vBar.render(&vCanvas);
        QVERIFY(!vCanvas.isNull());

        QScrollBar hBar(Qt::Horizontal);
        hBar.setStyle(&style);
        hBar.setRange(0, 100);
        hBar.setPageStep(25);
        hBar.resize(120, 12);

        QPixmap hCanvas(hBar.size());
        hCanvas.fill(Qt::transparent);
        hBar.render(&hCanvas);
        QVERIFY(!hCanvas.isNull());
    }

    void groupBoxRectsAndPainting()
    {
        davey::DaveyStyle style;
        QGroupBox box(QStringLiteral("Group Box"));
        box.setStyle(&style);
        box.resize(220, 140);

        QStyleOptionGroupBox option;
        option.initFrom(&box);
        option.text = box.title();
        option.textAlignment = Qt::AlignLeft;
        option.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;

        const QRect contents =
            style.subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxContents, &box);
        QVERIFY(box.rect().contains(contents));
        QVERIFY(contents.top() > box.rect().top());
        QVERIFY(contents.left() > box.rect().left());

        const QRect label =
            style.subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxLabel, &box);
        QVERIFY(!label.isEmpty());
        QVERIFY(box.rect().contains(label));

        QPixmap canvas(box.size());
        canvas.fill(Qt::transparent);
        box.render(&canvas);
        QVERIFY(!canvas.isNull());
    }

    void tooltipMetricsPaletteAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.styleHint(QStyle::SH_ToolTip_Mask), 0);
        QCOMPARE(style.styleHint(QStyle::SH_ToolTipLabel_Opacity), 255);

        QPalette palette;
        style.polish(palette);
        QCOMPARE(palette.color(QPalette::Inactive, QPalette::ToolTipText),
                 QColor(0x4C, 0x4C, 0x4C));

        QLabel label(QStringLiteral("This is a tooltip."));
        label.setWindowFlags(Qt::ToolTip);
        QStyleOption option;
        option.initFrom(&label);
        option.rect = QRect(0, 0, 98, 19);

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawPrimitive(QStyle::PE_PanelTipLabel, &option, &painter, &label);
        painter.end();
        QVERIFY(!canvas.isNull());
        QVERIFY(qAlpha(canvas.toImage().pixel(49, 9)) > 0);
    }

    void checkBoxMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth), 16);
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorHeight), 16);
        QCOMPARE(style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing), 5);

        QCheckBox box(QStringLiteral("Checkbox Label"));
        box.setStyle(&style);
        box.setProperty("sizeTier", QStringLiteral("mini"));
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &box), 12);
        box.setProperty("sizeTier", QStringLiteral("xl"));
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &box), 18);
        box.setProperty("sizeTier", QVariant());

        QStyleOptionButton option;
        option.initFrom(&box);
        option.text = box.text();
        option.rect = QRect(0, 0, 200, 24);

        const QSize size = style.sizeFromContents(QStyle::CT_CheckBox, &option, QSize(120, 16), &box);
        QCOMPARE(size.height(), 24);
        QVERIFY(size.width() >= 16 + 5 + 120);

        const QRect indicator =
            style.subElementRect(QStyle::SE_CheckBoxIndicator, &option, &box);
        QCOMPARE(indicator.size(), QSize(16, 16));
        const QRect contents =
            style.subElementRect(QStyle::SE_CheckBoxContents, &option, &box);
        QVERIFY(contents.left() > indicator.right());

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_CheckBox, &option, &painter, &box);
        painter.end();
        QVERIFY(!canvas.isNull());

        // Active + checked indicator must use the accent fill.
        QStyleOptionButton activeOption;
        activeOption.rect = QRect(0, 0, 16, 16);
        activeOption.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_On;
        QPalette palette;
        palette.setColor(QPalette::Active, QPalette::Highlight, QColor(0x00, 0x88, 0xFF));
        activeOption.palette = palette;

        QImage activeImage(16, 16, QImage::Format_ARGB32_Premultiplied);
        activeImage.fill(Qt::transparent);
        QPainter activePainter(&activeImage);
        style.drawPrimitive(QStyle::PE_IndicatorCheckBox, &activeOption, &activePainter, nullptr);
        activePainter.end();
        const QColor fill = activeImage.pixelColor(2, 8);
        QVERIFY(fill.alpha() > 200);
        QVERIFY(fill.blue() > fill.red());
    }

    void switchMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCheckBox box(QStringLiteral("Switch"));
        box.setStyle(&style);
        box.setProperty("switch", true);

        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &box), 54);
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorHeight, nullptr, &box), 24);
        QCOMPARE(style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, &box), 5);

        box.setProperty("sizeTier", QStringLiteral("xl"));
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &box), 80);
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorHeight, nullptr, &box), 36);
        box.setProperty("sizeTier", QVariant());

        QStyleOptionButton option;
        option.initFrom(&box);
        option.text = box.text();
        option.rect = QRect(0, 0, 200, 24);

        const QSize size = style.sizeFromContents(QStyle::CT_CheckBox, &option, QSize(40, 16), &box);
        QCOMPARE(size.height(), 24);
        QVERIFY(size.width() >= 54 + 5 + 40);

        const QRect indicator =
            style.subElementRect(QStyle::SE_CheckBoxIndicator, &option, &box);
        QCOMPARE(indicator.size(), QSize(54, 24));

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_CheckBox, &option, &painter, &box);
        painter.end();
        QVERIFY(!canvas.isNull());

        QLabel regular(QStringLiteral("Regular"));
        QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &regular), 16);
    }

    void radioButtonMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_ExclusiveIndicatorWidth), 16);
        QCOMPARE(style.pixelMetric(QStyle::PM_ExclusiveIndicatorHeight), 16);
        QCOMPARE(style.pixelMetric(QStyle::PM_RadioButtonLabelSpacing), 3);

        QRadioButton button(QStringLiteral("Radio Button Label"));
        button.setStyle(&style);
        button.setProperty("sizeTier", QStringLiteral("large"));
        QCOMPARE(style.pixelMetric(QStyle::PM_ExclusiveIndicatorWidth, nullptr, &button), 18);
        button.setProperty("sizeTier", QVariant());

        QStyleOptionButton option;
        option.initFrom(&button);
        option.text = button.text();
        option.rect = QRect(0, 0, 200, 24);

        const QSize size = style.sizeFromContents(QStyle::CT_RadioButton, &option, QSize(120, 16), &button);
        QCOMPARE(size.height(), 24);
        QVERIFY(size.width() >= 16 + 3 + 120);

        const QRect indicator =
            style.subElementRect(QStyle::SE_RadioButtonIndicator, &option, &button);
        QCOMPARE(indicator.size(), QSize(16, 16));
        const QRect contents =
            style.subElementRect(QStyle::SE_RadioButtonContents, &option, &button);
        QVERIFY(contents.left() > indicator.right());

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_RadioButton, &option, &painter, &button);
        painter.end();
        QVERIFY(!canvas.isNull());

        QStyleOptionButton activeOption;
        activeOption.rect = QRect(0, 0, 16, 16);
        activeOption.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_On;
        QPalette palette;
        palette.setColor(QPalette::Active, QPalette::Highlight, QColor(0x00, 0x88, 0xFF));
        activeOption.palette = palette;

        QImage activeImage(16, 16, QImage::Format_ARGB32_Premultiplied);
        activeImage.fill(Qt::transparent);
        QPainter activePainter(&activeImage);
        style.drawPrimitive(QStyle::PE_IndicatorRadioButton, &activeOption, &activePainter, nullptr);
        activePainter.end();
        const QColor fill = activeImage.pixelColor(2, 8);
        QVERIFY(fill.alpha() > 200);
        QVERIFY(fill.blue() > fill.red());
    }

    void sliderMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_SliderThickness), 24);
        QCOMPARE(style.pixelMetric(QStyle::PM_SliderLength), 20);
        QCOMPARE(style.pixelMetric(QStyle::PM_SliderControlThickness), 16);

        QSlider slider(Qt::Horizontal);
        slider.setStyle(&style);
        slider.setRange(0, 100);
        slider.setValue(40);
        slider.resize(140, 24);

        QStyleOptionSlider option;
        option.initFrom(&slider);
        option.orientation = Qt::Horizontal;
        option.minimum = 0;
        option.maximum = 100;
        option.sliderPosition = 40;
        option.sliderValue = 40;
        option.pageStep = 10;
        option.singleStep = 1;
        option.subControls = QStyle::SC_All;

        const QRect groove =
            style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, &slider);
        QCOMPARE(groove.height(), 6);
        QVERIFY(groove.width() > 0);

        const QRect handle =
            style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, &slider);
        QCOMPARE(handle.size(), QSize(20, 16));
        QVERIFY(groove.contains(handle.center()));
        QCOMPARE(style.hitTestComplexControl(QStyle::CC_Slider, &option, handle.center(), &slider),
                 QStyle::SC_SliderHandle);

        option.sliderPosition = 0;
        QCOMPARE(style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, &slider).left(), 0);
        option.sliderPosition = 100;
        QCOMPARE(style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, &slider).right(), 139);
        option.sliderPosition = 40;

        QPixmap canvas(slider.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawComplexControl(QStyle::CC_Slider, &option, &painter, &slider);
        painter.end();
        QVERIFY(!canvas.isNull());

        option.orientation = Qt::Vertical;
        const QRect vGroove =
            style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, &slider);
        QCOMPARE(vGroove.width(), 6);
        const QRect vHandle =
            style.subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderHandle, &slider);
        QCOMPARE(vHandle.size(), QSize(16, 20));
    }

    void progressBarMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_ProgressBarChunkWidth), 10);

        QProgressBar bar;
        bar.setStyle(&style);
        bar.setRange(0, 100);
        bar.setValue(40);
        bar.resize(140, 10);

        QStyleOptionProgressBar option;
        option.initFrom(&bar);
        option.state |= QStyle::State_Horizontal;
        option.minimum = 0;
        option.maximum = 100;
        option.progress = 40;
        option.text = QStringLiteral("40%");
        option.textVisible = true;

        QCOMPARE(style.sizeFromContents(QStyle::CT_ProgressBar, &option, QSize(100, 20), &bar),
                 QSize(140, 10));

        const QRect groove =
            style.subElementRect(QStyle::SE_ProgressBarGroove, &option, &bar);
        QCOMPARE(groove, option.rect);

        QPixmap canvas(bar.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_ProgressBar, &option, &painter, &bar);
        painter.end();
        QVERIFY(!canvas.isNull());

        // Indeterminate (busy) state must paint without a range.
        option.minimum = 0;
        option.maximum = 0;
        QPixmap busyCanvas(bar.size());
        busyCanvas.fill(Qt::transparent);
        QPainter busyPainter(&busyCanvas);
        style.drawControl(QStyle::CE_ProgressBar, &option, &busyPainter, &bar);
        busyPainter.end();
        QVERIFY(!busyCanvas.isNull());

        // Circular variant.
        QProgressBar circular;
        circular.setStyle(&style);
        circular.setProperty("circular", true);
        circular.setRange(0, 100);
        circular.setValue(65);
        circular.resize(32, 32);

        QStyleOptionProgressBar circularOption;
        circularOption.initFrom(&circular);
        circularOption.minimum = 0;
        circularOption.maximum = 100;
        circularOption.progress = 65;
        QCOMPARE(style.sizeFromContents(QStyle::CT_ProgressBar, &circularOption, QSize(100, 20), &circular),
                 QSize(32, 32));

        QPixmap circularCanvas(circular.size());
        circularCanvas.fill(Qt::transparent);
        QPainter circularPainter(&circularCanvas);
        style.drawControl(QStyle::CE_ProgressBar, &circularOption, &circularPainter, &circular);
        circularPainter.end();
        QVERIFY(!circularCanvas.isNull());
    }

    void comboBoxMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_ComboBoxFrameWidth), 1);

        QComboBox combo;
        combo.setStyle(&style);
        combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
        combo.resize(120, 24);

        QStyleOptionComboBox option;
        option.initFrom(&combo);
        option.rect = QRect(0, 0, 120, 24);
        option.currentText = QStringLiteral("One");
        option.editable = false;
        option.frame = true;

        const QRect editField =
            style.subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxEditField, &combo);
        const QRect arrow =
            style.subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, &combo);
        QCOMPARE(arrow.width(), 28);
        QCOMPARE(editField.width(), 120 - 28);
        QCOMPARE(arrow.right(), option.rect.right());

        QCOMPARE(style.hitTestComplexControl(QStyle::CC_ComboBox, &option, arrow.center(), &combo),
                 QStyle::SC_ComboBoxArrow);
        QCOMPARE(style.hitTestComplexControl(QStyle::CC_ComboBox, &option, editField.center(), &combo),
                 QStyle::SC_ComboBoxEditField);

        QCOMPARE(style.sizeFromContents(QStyle::CT_ComboBox, &option, QSize(80, 14), &combo).height(), 24);

        QPixmap canvas(combo.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawComplexControl(QStyle::CC_ComboBox, &option, &painter, &combo);
        style.drawControl(QStyle::CE_ComboBoxLabel, &option, &painter, &combo);
        painter.end();
        QVERIFY(!canvas.isNull());
    }

    void spinBoxMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_SpinBoxFrameWidth), 1);
        QCOMPARE(style.styleHint(QStyle::SH_SpinBox_ButtonsInsideFrame), 1);

        QSpinBox spin;
        spin.setStyle(&style);
        spin.setRange(0, 999);
        spin.setValue(42);
        spin.resize(120, 24);

        QStyleOptionSpinBox option;
        option.initFrom(&spin);
        option.rect = QRect(0, 0, 120, 24);
        option.subControls = QStyle::SC_All;
        option.buttonSymbols = QAbstractSpinBox::UpDownArrows;
        option.frame = true;

        const QRect editField =
            style.subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxEditField, &spin);
        const QRect up =
            style.subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxUp, &spin);
        const QRect down =
            style.subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxDown, &spin);

        QCOMPARE(editField.width(), 120 - 20);
        QCOMPARE(up.size(), QSize(20, 12));
        QCOMPARE(down.size(), QSize(20, 12));
        QCOMPARE(up.right(), option.rect.right());
        QCOMPARE(down.bottom(), option.rect.bottom());

        QCOMPARE(style.sizeFromContents(QStyle::CT_SpinBox, &option, QSize(60, 16), &spin).height(), 24);

        QPixmap canvas(spin.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawComplexControl(QStyle::CC_SpinBox, &option, &painter, &spin);
        painter.end();
        QVERIFY(!canvas.isNull());
    }

    void segmentedControlSizingAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_TabBarTabHSpace), 0);
        QCOMPARE(style.pixelMetric(QStyle::PM_TabBarTabOverlap), 0);

        QTabBar bar;
        bar.setStyle(&style);
        bar.addTab(QStringLiteral("One"));
        bar.addTab(QStringLiteral("Two"));
        bar.addTab(QStringLiteral("Three"));
        bar.setCurrentIndex(1);
        bar.resize(240, 24);

        QStyleOptionTab option;
        option.initFrom(&bar);
        option.rect = QRect(0, 0, 80, 24);
        option.text = QStringLiteral("One");
        option.shape = QTabBar::RoundedNorth;
        option.position = QStyleOptionTab::Beginning;
        option.selectedPosition = QStyleOptionTab::NotAdjacent;
        option.tabIndex = 0;

        const QSize size = style.sizeFromContents(QStyle::CT_TabBarTab, &option, QSize(10, 10), &bar);
        QCOMPARE(size.height(), 24);
        QVERIFY(size.width() >= 30);

        const QRect textRect = style.subElementRect(QStyle::SE_TabBarTabText, &option, &bar);
        QVERIFY(option.rect.contains(textRect));

        QPixmap canvas(bar.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_TabBarTab, &option, &painter, &bar);
        option.rect = QRect(80, 0, 80, 24);
        option.position = QStyleOptionTab::Middle;
        option.selectedPosition = QStyleOptionTab::PreviousIsSelected;
        option.state |= QStyle::State_Selected;
        option.tabIndex = 1;
        style.drawControl(QStyle::CE_TabBarTab, &option, &painter, &bar);
        painter.end();
        QVERIFY(!canvas.isNull());
    }

    void menuBarItemsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuBarHMargin), 10);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuBarVMargin), 10);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuBarPanelWidth), 0);

        QMenuBar menuBar;
        menuBar.setStyle(&style);
        menuBar.addMenu(QStringLiteral("File"));
        menuBar.addMenu(QStringLiteral("Edit"));

        QStyleOptionMenuItem option;
        option.initFrom(&menuBar);
        option.rect = QRect(0, 0, 60, 24);
        option.text = QStringLiteral("File");
        option.menuItemType = QStyleOptionMenuItem::Normal;
        option.state |= QStyle::State_Enabled;

        QCOMPARE(style.sizeFromContents(QStyle::CT_MenuBarItem, &option, QSize(35, 15), &menuBar),
                 QSize(35 + 18, 24));

        QPixmap idle(option.rect.size());
        idle.fill(Qt::transparent);
        {
            QPainter painter(&idle);
            style.drawControl(QStyle::CE_MenuBarItem, &option, &painter, &menuBar);
        }

        QPixmap selected(option.rect.size());
        selected.fill(Qt::transparent);
        {
            option.state |= QStyle::State_Selected;
            QPainter painter(&selected);
            style.drawControl(QStyle::CE_MenuBarItem, &option, &painter, &menuBar);
        }

        QVERIFY(idle.toImage() != selected.toImage());
        QCOMPARE(menuBar.sizeHint().height(), 44);
    }

    void titleBarAndToolBarMetricsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_TitleBarHeight), 24);
        QCOMPARE(style.pixelMetric(QStyle::PM_TitleBarButtonSize), 10);
        QCOMPARE(style.pixelMetric(QStyle::PM_ToolBarFrameWidth), 0);
        QCOMPARE(style.pixelMetric(QStyle::PM_ToolBarHandleExtent), 8);

        QWidget host;
        QStyleOptionTitleBar option;
        option.initFrom(&host);
        option.rect = QRect(0, 0, 240, 24);
        option.text = QStringLiteral("Window Title");
        option.titleBarFlags = Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint
            | Qt::WindowMaximizeButtonHint;
        option.titleBarState = Qt::WindowActive;
        option.state |= QStyle::State_Active;

        const QRect closeRect =
            style.subControlRect(QStyle::CC_TitleBar, &option, QStyle::SC_TitleBarCloseButton, &host);
        const QRect minRect =
            style.subControlRect(QStyle::CC_TitleBar, &option, QStyle::SC_TitleBarMinButton, &host);
        const QRect maxRect =
            style.subControlRect(QStyle::CC_TitleBar, &option, QStyle::SC_TitleBarMaxButton, &host);
        QCOMPARE(closeRect.size(), QSize(10, 10));
        QVERIFY(minRect.left() > closeRect.right());
        QVERIFY(maxRect.left() > minRect.right());
        QCOMPARE(closeRect.left(), 7);
        QCOMPARE(style.hitTestComplexControl(QStyle::CC_TitleBar, &option, closeRect.center(), &host),
                 QStyle::SC_TitleBarCloseButton);

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawComplexControl(QStyle::CC_TitleBar, &option, &painter, &host);
        painter.end();
        QVERIFY(!canvas.isNull());

        QToolBar toolBar;
        toolBar.setStyle(&style);
        toolBar.addAction(QStringLiteral("Open"));
        toolBar.addSeparator();
        toolBar.addAction(QStringLiteral("Save"));
        toolBar.resize(200, 28);

        QPixmap toolCanvas(toolBar.size());
        toolCanvas.fill(Qt::transparent);
        QPainter toolPainter(&toolCanvas);
        toolBar.render(&toolPainter);
        toolPainter.end();
        QVERIFY(!toolCanvas.isNull());
    }

    void windowMetricsAndFrame()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_MdiSubWindowFrameWidth), 1);
        QCOMPARE(style.pixelMetric(QStyle::PM_MdiSubWindowMinimizedWidth), 196);

        QWidget host;
        QStyleOptionFrame option;
        option.initFrom(&host);
        option.rect = QRect(0, 0, 200, 120);
        option.state |= QStyle::State_Active;

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawPrimitive(QStyle::PE_FrameWindow, &option, &painter, &host);
        painter.end();
        QVERIFY(!canvas.isNull());
    }

    void searchFieldMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QLineEdit field;
        field.setStyle(&style);
        field.setProperty("searchField", true);
        field.setPlaceholderText(QStringLiteral("Search"));
        field.resize(160, 24);

        QCOMPARE(style.pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, &field), 8);
        QCOMPARE(style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &field), 1);

        QStyleOptionFrame option;
        option.initFrom(&field);
        option.rect = QRect(0, 0, 160, 24);
        option.lineWidth = 1;

        const QRect contents =
            style.subElementRect(QStyle::SE_LineEditContents, &option, &field);
        QVERIFY(option.rect.contains(contents));
        QVERIFY(contents.left() >= 8);

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawPrimitive(QStyle::PE_PanelLineEdit, &option, &painter, &field);
        painter.end();
        QVERIFY(!canvas.isNull());

        // Pill: the top-left corner stays transparent while the middle is filled.
        const QImage image = canvas.toImage();
        QVERIFY(qAlpha(image.pixel(1, 1)) < qAlpha(image.pixel(80, 12)));
    }

    void disclosureIndicators()
    {
        davey::DaveyStyle style;
        QWidget host;

        QStyleOption option;
        option.initFrom(&host);
        option.rect = QRect(0, 0, 16, 16);
        option.state |= QStyle::State_Enabled | QStyle::State_Children;

        auto render = [&](QStyle::PrimitiveElement element, const QStyleOption &opt) {
            QImage image(opt.rect.size(), QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            style.drawPrimitive(element, &opt, &painter, &host);
            painter.end();
            return image;
        };

        QStyleOption openOption(option);
        openOption.state |= QStyle::State_Open;
        const QImage closed = render(QStyle::PE_IndicatorBranch, option);
        const QImage open = render(QStyle::PE_IndicatorBranch, openOption);
        QVERIFY(closed != open);
        QVERIFY(!closed.isNull());

        const QImage arrow = render(QStyle::PE_IndicatorArrowDown, option);
        QVERIFY(!arrow.isNull());
    }

    void popoverPanelVariant()
    {
        davey::DaveyStyle style;
        QMenu menu;
        menu.setStyle(&style);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuHMargin, nullptr, &menu), 5);

        menu.setProperty("popover", true);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuHMargin, nullptr, &menu), 16);
        QCOMPARE(style.pixelMetric(QStyle::PM_MenuVMargin, nullptr, &menu), 16);

        QStyleOption option;
        option.initFrom(&menu);
        option.rect = QRect(0, 0, 230, 230);

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawPrimitive(QStyle::PE_PanelMenu, &option, &painter, &menu);
        painter.end();

        const QImage image = canvas.toImage();
        QVERIFY(qAlpha(image.pixel(1, 1)) < qAlpha(image.pixel(115, 115)));
    }

    void sidebarItemsMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_TreeViewIndentation), 12);
        QCOMPARE(style.styleHint(QStyle::SH_ItemView_ShowDecorationSelected), 1);

        QWidget host;
        QStyleOptionViewItem option;
        option.initFrom(&host);
        option.rect = QRect(0, 0, 240, 32);
        option.text = QStringLiteral("Documents");
        option.displayAlignment = Qt::AlignLeft | Qt::AlignVCenter;
        option.decorationAlignment = Qt::AlignCenter;
        option.decorationPosition = QStyleOptionViewItem::Left;
        option.decorationSize = QSize(16, 16);
        option.features = QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration;
        option.textElideMode = Qt::ElideRight;
        option.state |= QStyle::State_Enabled;

        const QSize size = style.sizeFromContents(QStyle::CT_ItemViewItem, &option, QSize(40, 16), &host);
        QCOMPARE(size.height(), 32);

        const QRect textRect = style.subElementRect(QStyle::SE_ItemViewItemText, &option, &host);
        QVERIFY(option.rect.contains(textRect));
        const QRect decorationRect =
            style.subElementRect(QStyle::SE_ItemViewItemDecoration, &option, &host);
        QCOMPARE(decorationRect.size(), QSize(20, 20));

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawControl(QStyle::CE_ItemViewItem, &option, &painter, &host);
        option.state |= QStyle::State_Selected;
        style.drawControl(QStyle::CE_ItemViewItem, &option, &painter, &host);
        painter.end();
        QVERIFY(!canvas.isNull());
        QVERIFY(canvas.toImage().pixelColor(120, 16).alpha() > 0);
    }

    void dialogButtonLayoutHint()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.styleHint(QStyle::SH_DialogButtonLayout),
                 int(QDialogButtonBox::MacLayout));
        QCOMPARE(style.styleHint(QStyle::SH_DialogButtonBox_ButtonsHaveIcons), 0);
        QCOMPARE(style.styleHint(QStyle::SH_MessageBox_CenterButtons), 1);
    }

    void colorWellSizingAndPainting()
    {
        davey::DaveyStyle style;
        QPushButton button;
        button.setStyle(&style);
        button.setProperty("colorWell", true);
        button.setProperty("color", QColor(0x34, 0xC7, 0x59));
        QCOMPARE(button.sizeHint(), QSize(48, 24));

        QStyleOptionButton option;
        option.initFrom(&button);
        option.rect = QRect(0, 0, 48, 24);

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawPrimitive(QStyle::PE_PanelButtonCommand, &option, &painter, &button);
        painter.end();

        const QImage image = canvas.toImage();
        QCOMPARE(image.pixelColor(24, 12), QColor(0x34, 0xC7, 0x59));
        QVERIFY(image.pixelColor(24, 12) != image.pixelColor(1, 1));
    }

    void designPaletteColors()
    {
        davey::DaveyStyle style;

        QPalette light;
        light.setColor(QPalette::Window, Qt::white);
        style.polish(light);
        QCOMPARE(light.color(QPalette::Active, QPalette::Window), QColor(Qt::white));
        QCOMPARE(light.color(QPalette::Active, QPalette::Text), QColor(0x36, 0x36, 0x36));
        QCOMPARE(light.color(QPalette::Active, QPalette::PlaceholderText), QColor(0x73, 0x73, 0x73));
        QCOMPARE(light.color(QPalette::Active, QPalette::Highlight), QColor(0x00, 0x88, 0xFF));
        QCOMPARE(light.color(QPalette::Active, QPalette::HighlightedText), QColor(Qt::white));
        QCOMPARE(light.color(QPalette::Disabled, QPalette::Text).rgba(),
                 QColor(0x36, 0x36, 0x36, 64).rgba());

        QPalette dark;
        dark.setColor(QPalette::Window, QColor(0x1E, 0x1E, 0x1E));
        style.polish(dark);
        QCOMPARE(dark.color(QPalette::Active, QPalette::Window), QColor(0x1E, 0x1E, 0x1E));
        QCOMPARE(dark.color(QPalette::Active, QPalette::Base), QColor(0x1E, 0x1E, 0x1E));
        QCOMPARE(dark.color(QPalette::Active, QPalette::Text).rgba(),
                 QColor(255, 255, 255, 245).rgba());
        QCOMPARE(dark.color(QPalette::Active, QPalette::PlaceholderText), QColor(0x8A, 0x8A, 0x8A));
        QCOMPARE(dark.color(QPalette::Active, QPalette::Highlight), QColor(0x00, 0x91, 0xFF));
    }
};

QTEST_MAIN(DaveyStyleTest)
#include "DaveyStyleTest.moc"
