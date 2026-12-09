#include "style/DaveyStyle.h"
#include "style/controls/ToggleAnimation.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QGroupBox>
#include <QLineEdit>
#include <QMenu>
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
#include <QStyleOptionGroupBox>
#include <QStyleOptionMenuItem>
#include <QStyleOptionSlider>
#include <QStyleOptionSpinBox>
#include <QStyleOptionTab>
#include <QStyleOptionViewItem>
#include <QTabBar>
#include <QListView>
#include <QTreeView>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QTimer>
#include <QtTest>

// Dolphin's places panel (KFilePlacesView) is the widget the sidebar
// treatment is meant for.
class KFilePlacesView : public QListView
{
    Q_OBJECT
};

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

    void multilineTextEditorsAndSurface()
    {
        davey::DaveyStyle style;

        QTextEdit textEdit;
        textEdit.setStyle(&style);
        textEdit.resize(200, 80);
        textEdit.ensurePolished();
        QVERIFY(!textEdit.viewport()->autoFillBackground());
        QCOMPARE(textEdit.font().weight(), QFont::Normal);
        QCOMPARE(textEdit.font().pixelSize(), 13);

        QPlainTextEdit plainTextEdit;
        plainTextEdit.setStyle(&style);
        plainTextEdit.resize(200, 80);
        plainTextEdit.ensurePolished();
        QVERIFY(!plainTextEdit.viewport()->autoFillBackground());

        // Dark themes with a pure-black Base get a lifted, neutral surface.
        QStyleOptionFrame option;
        option.initFrom(&textEdit);
        option.rect = QRect(0, 0, 200, 80);
        option.lineWidth = 1;
        QPalette dark = option.palette;
        dark.setColor(QPalette::Window, QColor(0x20, 0x20, 0x20));
        dark.setColor(QPalette::Base, Qt::black);
        dark.setColor(QPalette::WindowText, Qt::white);
        option.palette = dark;

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        {
            QPainter painter(&canvas);
            style.drawPrimitive(QStyle::PE_Frame, &option, &painter, &textEdit);
        }
        const QImage image = canvas.toImage();
        const QColor center = image.pixelColor(100, 40);
        QVERIFY(center.lightness() > 0);
        QVERIFY(center.lightness() < 80);
        QCOMPARE(qAlpha(image.pixel(0, 0)), 0);
    }

    void customLineEditPanels()
    {
        davey::DaveyStyle style;
        QWidget host;
        host.resize(200, 40);

        QStyleOptionFrame option;
        option.initFrom(&host);
        option.rect = QRect(0, 0, 200, 40);
        // KUrlNavigator gets 0 from the base style's PM_DefaultFrameWidth.
        option.lineWidth = 0;

        QPixmap canvas(option.rect.size());
        canvas.fill(Qt::transparent);
        {
            QPainter painter(&canvas);
            style.drawPrimitive(QStyle::PE_PanelLineEdit, &option, &painter, &host);
        }
        const QImage image = canvas.toImage();
        // A custom widget (e.g. KUrlNavigator) gets the regular text field
        // metrics, so a tall widget keeps the 6px corner radius instead of
        // picking the XL tier.
        QVERIFY(qAlpha(image.pixel(2, 2)) > 0);
        QVERIFY(qAlpha(image.pixel(100, 20)) > 0);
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

    void toggleAnimations()
    {
        davey::DaveyStyle style;
        QCheckBox box(QStringLiteral("Animated"));
        box.setStyle(&style);
        box.show();
        box.ensurePolished();

        QCOMPARE(davey::controls::toggleAnimationProgress(&box), 0.0);
        box.setChecked(true);
        QTest::qWait(40);
        const qreal mid = davey::controls::toggleAnimationProgress(&box);
        QVERIFY(mid > 0.0);
        QVERIFY(mid < 1.0);
        QTest::qWait(300);
        QCOMPARE(davey::controls::toggleAnimationProgress(&box), 1.0);

        box.setChecked(false);
        QTest::qWait(300);
        QCOMPARE(davey::controls::toggleAnimationProgress(&box), 0.0);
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

    void circularSliderDial()
    {
        davey::DaveyStyle style;
        QSlider slider(Qt::Horizontal);
        slider.setStyle(&style);
        slider.setRange(0, 100);
        slider.setProperty("circular", true);
        slider.resize(36, 36);
        slider.show();
        slider.ensurePolished();

        // Top of the dial is the middle of the 270 degree sweep.
        QTest::mouseClick(&slider, Qt::LeftButton, {}, QPoint(18, 1));
        QCOMPARE(slider.value(), 50);

        // Right side is near the end of the sweep.
        QTest::mouseClick(&slider, Qt::LeftButton, {}, QPoint(35, 18));
        QCOMPARE(slider.value(), 83);

        QStyleOptionSlider option;
        option.initFrom(&slider);
        option.orientation = Qt::Horizontal;
        option.minimum = 0;
        option.maximum = 100;
        option.sliderValue = slider.value();
        option.sliderPosition = slider.value();
        option.subControls = QStyle::SC_All;

        QPixmap canvas(slider.size());
        canvas.fill(Qt::transparent);
        QPainter painter(&canvas);
        style.drawComplexControl(QStyle::CC_Slider, &option, &painter, &slider);
        painter.end();
        const QImage image = canvas.toImage();
        QVERIFY(qAlpha(image.pixel(18, 18)) > 0);
        QCOMPARE(qAlpha(image.pixel(0, 0)), 0);
    }

    void progressBarMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;
        QCOMPARE(style.pixelMetric(QStyle::PM_ProgressBarChunkWidth), 6);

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
                 QSize(140, 6));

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

    void comboBoxMenuPopup()
    {
        davey::DaveyStyle style;
        QComboBox combo;
        combo.setStyle(&style);
        combo.addItems({QStringLiteral("First"), QStringLiteral("Second"), QStringLiteral("Third")});
        combo.resize(160, 24);
        combo.ensurePolished();
        combo.show();

        bool menuSeen = false;
        QTimer::singleShot(50, &combo, [&menuSeen]() {
            QWidget *popup = QApplication::activePopupWidget();
            if (popup == nullptr) {
                return;
            }
            if (auto *menu = qobject_cast<QMenu *>(popup)) {
                menuSeen = true;
                menu->setActiveAction(menu->actions().at(1));
                QTest::keyClick(menu, Qt::Key_Return);
            } else {
                popup->close();
            }
        });

        QTest::mouseClick(&combo, Qt::LeftButton, {}, combo.rect().center());
        QTest::qWait(100);
        QVERIFY(menuSeen);
        QCOMPARE(combo.currentIndex(), 1);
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

    void sidebarItemsMetricsRectsAndPainting()
    {
        davey::DaveyStyle style;

        KFilePlacesView host;
        QCOMPARE(style.pixelMetric(QStyle::PM_TreeViewIndentation, nullptr, &host), 12);
        QCOMPARE(style.styleHint(QStyle::SH_ItemView_ShowDecorationSelected, nullptr, &host), 1);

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
        // The base style's default item height (Breeze: 25px).
        QCOMPARE(size.height(), 25);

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

        // The places delegate paints the pill without passing the widget; the
        // option's styleObject identifies the view.
        QStyleOptionViewItem panelOption(option);
        panelOption.state |= QStyle::State_Selected;
        QPixmap panel(panelOption.rect.size());
        panel.fill(Qt::transparent);
        {
            QPainter panelPainter(&panel);
            style.drawPrimitive(QStyle::PE_PanelItemViewItem, &panelOption, &panelPainter, nullptr);
        }
        const QColor placesPill = panel.toImage().pixelColor(120, 16);
        QVERIFY(placesPill.alpha() > 0);

        // Ordinary item views keep the base style's selection look.
        QTreeView plainView;
        QStyleOptionViewItem plainOption(option);
        plainOption.initFrom(&plainView);
        plainOption.rect = QRect(0, 0, 240, 32);
        QCOMPARE(style.pixelMetric(QStyle::PM_TreeViewIndentation, nullptr, &plainView),
                 style.baseStyle()->pixelMetric(QStyle::PM_TreeViewIndentation, nullptr, &plainView));
        QCOMPARE(style.sizeFromContents(QStyle::CT_ItemViewItem, &plainOption, QSize(40, 16), &plainView),
                 style.baseStyle()->sizeFromContents(QStyle::CT_ItemViewItem, &plainOption,
                                                     QSize(40, 16), &plainView));

        QStyleOptionViewItem plainPanelOption(plainOption);
        plainPanelOption.state |= QStyle::State_Selected;
        QPixmap plainPanel(plainPanelOption.rect.size());
        plainPanel.fill(Qt::transparent);
        {
            QPainter plainPainter(&plainPanel);
            style.drawPrimitive(QStyle::PE_PanelItemViewItem, &plainPanelOption, &plainPainter, nullptr);
        }
        QVERIFY(plainPanel.toImage().pixelColor(120, 16) != placesPill);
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

    void systemPaletteAndAccentPreserved()
    {
        davey::DaveyStyle style;

        QPalette palette;
        const QColor window(0x24, 0x26, 0x2A);
        const QColor accent(0xFF, 0x2D, 0x55);
        palette.setColor(QPalette::Window, window);
        palette.setColor(QPalette::Active, QPalette::Window, window);
        palette.setColor(QPalette::Active, QPalette::Highlight, accent);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        palette.setColor(QPalette::Active, QPalette::Accent, accent);
#endif
        style.polish(palette);

        // The style must not replace the system palette or its accent.
        QCOMPARE(palette.color(QPalette::Active, QPalette::Window), window);
        QCOMPARE(palette.color(QPalette::Active, QPalette::Highlight), accent);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        QCOMPARE(palette.color(QPalette::Active, QPalette::Accent), accent);
#endif
    }
};

QTEST_MAIN(DaveyStyleTest)
#include "DaveyStyleTest.moc"
