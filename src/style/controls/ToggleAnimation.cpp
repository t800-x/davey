#include "style/controls/ToggleAnimation.h"

#include <QAbstractButton>
#include <QEasingCurve>
#include <QHash>
#include <QPointer>
#include <QVariantAnimation>
#include <QWidget>

namespace davey::controls {

namespace {

constexpr int kToggleDurationMs = 140;

struct ToggleState {
    QPointer<QVariantAnimation> animation;
    qreal progress = 1.0;
    bool target = false;
    bool connected = false;
};

QHash<const QWidget *, ToggleState> &states()
{
    static QHash<const QWidget *, ToggleState> s_states;
    return s_states;
}

void animateTo(ToggleState &state, QAbstractButton *button, bool on)
{
    if (state.animation) {
        state.animation->stop();
    }

    const qreal start = state.progress;
    const qreal end = on ? 1.0 : 0.0;
    state.target = on;

    if (qFuzzyCompare(start + 1.0, end + 1.0) || !button->isVisible()) {
        state.progress = end;
        button->update();
        return;
    }

    if (!state.animation) {
        auto *animation = new QVariantAnimation(button);
        const QWidget *key = button;
        QObject::connect(animation, &QVariantAnimation::valueChanged, button,
                         [key, button](const QVariant &value) {
                             auto it = states().find(key);
                             if (it == states().end()) {
                                 return;
                             }
                             it->progress = qBound(0.0, value.toReal(), 1.0);
                             button->update();
                         });
        state.animation = animation;
    }

    state.animation->stop();
    state.animation->setStartValue(start);
    state.animation->setEndValue(end);
    state.animation->setDuration(qMax(1, qRound(kToggleDurationMs * qAbs(end - start))));
    state.animation->setEasingCurve(QEasingCurve::OutCubic);
    state.animation->start();
}

} // namespace

void polishToggleAnimation(QWidget *widget, QStyle *style)
{
    Q_UNUSED(style);
    auto *button = qobject_cast<QAbstractButton *>(widget);
    if (button == nullptr) {
        return;
    }

    ToggleState &state = states()[widget];
    if (!state.connected) {
        state.connected = true;
        state.progress = button->isChecked() ? 1.0 : 0.0;
        state.target = button->isChecked();

        const QWidget *key = widget;
        QPointer<QAbstractButton> guard(button);
        QObject::connect(button, &QAbstractButton::toggled, button, [key, guard](bool checked) {
            auto it = states().find(key);
            if (it == states().end() || guard.isNull()) {
                return;
            }
            animateTo(it.value(), guard.data(), checked);
        });
        QObject::connect(button, &QObject::destroyed, [key]() {
            states().remove(key);
        });
    }
}

void unpolishToggleAnimation(QWidget *widget)
{
    states().remove(widget);
}

qreal toggleAnimationProgress(const QWidget *widget)
{
    if (widget == nullptr) {
        return 1.0;
    }
    auto it = states().constFind(widget);
    if (it == states().constEnd()) {
        return 1.0;
    }
    return qBound(0.0, it->progress, 1.0);
}

} // namespace davey::controls
