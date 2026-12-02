// SPDX-License-Identifier: GPL-3.0-or-later

#include "motioneffects.h"
#include "appearancestyle.h"

#include <KMessageWidget>

#include <QApplication>
#include <QPropertyAnimation>
#include <QStyle>
#include <QWidget>

namespace
{
const char RevealName[] = "motionReveal";
const char OriginalMaximumProperty[] = "motionOriginalMaximumHeight";

QPropertyAnimation *runningReveal(const QWidget *widget)
{
    return widget ? widget->findChild<QPropertyAnimation *>(QLatin1String(RevealName), Qt::FindDirectChildrenOnly) : nullptr;
}

/// Ends a reveal, giving the widget back the height limit it had before.
void finishReveal(QWidget *widget, QPropertyAnimation *animation)
{
    animation->setObjectName(QString());
    animation->stop();
    widget->setMaximumHeight(animation->property(OriginalMaximumProperty).toInt());
    animation->deleteLater();
}
}

int MotionEffects::duration(const QWidget *widget, Motion::Kind kind)
{
    const QStyle *style = widget ? widget->style() : QApplication::style();
    const int styleDuration = style ? style->styleHint(QStyle::SH_Widget_Animation_Duration, nullptr, widget) : 0;
    return Motion::duration(kind, styleDuration, AppearanceStyle::panelAnimationsEnabled(widget), Motion::desktopFactor());
}

void MotionEffects::reveal(QWidget *widget)
{
    if (!widget) {
        return;
    }
    if (runningReveal(widget)) {
        return;
    }
    if (widget->isVisible()) {
        return;
    }
    const int ms = duration(widget, Motion::Kind::Movement);
    if (ms <= 0 || !widget->window()->isVisible()) {
        widget->show();
        return;
    }
    const int original = widget->maximumHeight();
    widget->setMaximumHeight(0);
    widget->show();
    // The height the layout gives the widget once open, never more than it allowed before.
    const int target = qMin(original, qMax(1, widget->sizeHint().height()));
    auto *animation = new QPropertyAnimation(widget, "maximumHeight", widget);
    animation->setObjectName(QLatin1String(RevealName));
    animation->setProperty(OriginalMaximumProperty, original);
    animation->setStartValue(0);
    animation->setEndValue(target);
    animation->setDuration(ms);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(animation, &QAbstractAnimation::finished, widget, [widget, animation] {
        if (!animation->objectName().isEmpty()) {
            finishReveal(widget, animation);
        }
    });
    animation->start();
}

void MotionEffects::conceal(QWidget *widget)
{
    if (!widget) {
        return;
    }
    if (QPropertyAnimation *animation = runningReveal(widget)) {
        finishReveal(widget, animation);
    }
    widget->hide();
}

bool MotionEffects::isRevealing(const QWidget *widget)
{
    return runningReveal(widget);
}

void MotionEffects::showMessage(KMessageWidget *message)
{
    if (!message) {
        return;
    }
    if (duration(message, Motion::Kind::Movement) > 0) {
        message->animatedShow();
    } else {
        message->show();
    }
}

void MotionEffects::hideMessage(KMessageWidget *message)
{
    if (!message) {
        return;
    }
    if (duration(message, Motion::Kind::Movement) > 0) {
        message->animatedHide();
    } else {
        message->hide();
    }
}
