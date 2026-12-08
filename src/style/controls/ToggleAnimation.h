#pragma once

#include <QtGlobal>

class QEvent;
class QStyle;
class QWidget;

namespace davey::controls {

// Per-widget toggle progress for check boxes and radio buttons. The style owns
// a short animation on each widget so the mark can grow/fade when toggled.
// `toggleAnimationProgress` returns 1.0 for unmanaged widgets (e.g. item view
// indicators), so static painting is unchanged there.
void polishToggleAnimation(QWidget *widget, QStyle *style);
void unpolishToggleAnimation(QWidget *widget);
qreal toggleAnimationProgress(const QWidget *widget);

} // namespace davey::controls
