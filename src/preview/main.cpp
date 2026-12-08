#include "style/DaveyStyle.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Davey Style Preview"));
    app.setStyle(new davey::DaveyStyle());

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Davey QProxyStyle Preview"));

    auto *central = new QWidget(&window);
    auto *rootLayout = new QVBoxLayout(central);

    auto *tabs = new QTabWidget(central);
    auto *controlsPage = new QWidget(tabs);
    auto *controlsLayout = new QVBoxLayout(controlsPage);

    auto *buttonsBox = new QGroupBox(QStringLiteral("Buttons & Toggles"), controlsPage);
    auto *buttonsLayout = new QHBoxLayout(buttonsBox);
    auto *defaultButton = new QPushButton(QStringLiteral("Primary"), buttonsBox);
    defaultButton->setDefault(true);
    buttonsLayout->addWidget(defaultButton);
    buttonsLayout->addWidget(new QPushButton(QStringLiteral("Secondary"), buttonsBox));
    auto *checkBox = new QCheckBox(QStringLiteral("Checkable"), buttonsBox);
    checkBox->setChecked(true);
    buttonsLayout->addWidget(checkBox);
    auto *radioButton = new QRadioButton(QStringLiteral("Option"), buttonsBox);
    radioButton->setChecked(true);
    buttonsLayout->addWidget(radioButton);
    controlsLayout->addWidget(buttonsBox);

    auto *inputsBox = new QGroupBox(QStringLiteral("Inputs & Ranges"), controlsPage);
    auto *inputsLayout = new QVBoxLayout(inputsBox);
    auto *lineEdit = new QLineEdit(inputsBox);
    lineEdit->setPlaceholderText(QStringLiteral("Enter text..."));
    inputsLayout->addWidget(lineEdit);

    auto *textEdit = new QTextEdit(inputsBox);
    textEdit->setPlaceholderText(QStringLiteral("Multi-line text..."));
    textEdit->setMaximumHeight(80);
    inputsLayout->addWidget(textEdit);

    auto *combo = new QComboBox(inputsBox);
    combo->addItems({QStringLiteral("KDE Plasma"), QStringLiteral("Breeze"), QStringLiteral("Davey")});
    inputsLayout->addWidget(combo);

    auto *spinBox = new QSpinBox(inputsBox);
    spinBox->setValue(42);
    inputsLayout->addWidget(spinBox);

    auto *slider = new QSlider(Qt::Horizontal, inputsBox);
    slider->setRange(0, 100);
    slider->setValue(60);
    inputsLayout->addWidget(slider);

    auto *progress = new QProgressBar(inputsBox);
    progress->setRange(0, 100);
    progress->setValue(60);
    inputsLayout->addWidget(progress);
    controlsLayout->addWidget(inputsBox);

    tabs->addTab(controlsPage, QStringLiteral("Controls"));
    auto *aboutPage = new QLabel(QStringLiteral("Davey QProxyStyle (Linux/KDE)"), tabs);
    aboutPage->setAlignment(Qt::AlignCenter);
    tabs->addTab(aboutPage, QStringLiteral("About"));

    rootLayout->addWidget(tabs);
    window.setCentralWidget(central);
    window.resize(480, 420);
    window.show();

    return app.exec();
}
