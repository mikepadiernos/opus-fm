// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "motion.h"

class KMessageWidget;
class QWidget;

/**
 * Animated transitions for widgets, following Motion's rules (#469).
 *
 * Each helper falls back to showing or hiding at once when motion is off, so
 * callers get the same end state either way. Bars hide at once, so a closed
 * bar is gone as soon as it is closed; messages keep KMessageWidget's slide in
 * both directions when movement is allowed.
 */
namespace MotionEffects
{
/// The duration of a @p kind transition for @p widget, in milliseconds, or 0.
int duration(const QWidget *widget, Motion::Kind kind);

/// Shows @p widget, growing it open from no height when movement is allowed and its window is visible.
void reveal(QWidget *widget);
/// Hides @p widget at once, stopping a reveal.
void conceal(QWidget *widget);
/// Whether a reveal of @p widget is running.
bool isRevealing(const QWidget *widget);

/// Shows @p message, sliding it open only when movement is allowed.
void showMessage(KMessageWidget *message);
/// Hides @p message, sliding it closed only when movement is allowed.
void hideMessage(KMessageWidget *message);
}
