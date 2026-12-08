#pragma once

#include <QRect>
#include <QSize>
#include <QStyle>
#include <QColor>

class QEvent;
class QLineEdit;
class QPainter;
class QStyleOption;
class QWidget;

namespace davey::controls {

bool polishTextField(QLineEdit *lineEdit, QStyle *style);
bool unpolishTextField(QLineEdit *lineEdit, QStyle *style);
bool handleTextFieldEvent(QLineEdit *lineEdit, QEvent *event);

// Multi-line editors (QTextEdit / QPlainTextEdit) share the text field
// material: same surface, ink, font and rounded frame.
bool polishMultilineTextEditor(QWidget *editor, QStyle *style);
bool unpolishMultilineTextEditor(QWidget *editor, QStyle *style);
bool handleMultilineTextEditorEvent(QWidget *editor, QEvent *event);
bool drawMultilineTextEditorFrame(const QStyleOption *option,
                                  QPainter *painter,
                                  const QWidget *widget);

void destroyAllTextFieldFocusRings();

int textFieldPixelMetric(QStyle::PixelMetric metric,
                         const QStyleOption *option,
                         const QWidget *widget,
                         bool &handled);

// Shared field material for composite controls (combo boxes, spin boxes).
QColor textFieldFillColor(const QPalette &palette, bool enabled);
QColor textFieldBorderColor(const QPalette &palette, bool enabled);

int textFieldStyleHint(QStyle::StyleHint hint,
                       const QStyleOption *option,
                       const QWidget *widget,
                       bool &handled);

QSize textFieldSizeFromContents(const QStyleOption *option,
                                const QSize &size,
                                const QWidget *widget,
                                bool &handled);

QRect textFieldSubElementRect(const QStyle *style,
                              QStyle::SubElement element,
                              const QStyleOption *option,
                              const QWidget *widget,
                              bool &handled);

bool drawTextFieldPanel(const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

bool drawTextFieldFrame(const QStyleOption *option,
                        QPainter *painter,
                        const QWidget *widget);

bool drawTextFieldFocusFrame(const QStyle *style,
                             const QStyleOption *option,
                             QPainter *painter,
                             const QWidget *widget);

} // namespace davey::controls
