// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

class KConfigGroup;

/**
 * When interface transitions animate (#469).
 *
 * Two kinds of transition follow the desktop and the Animations setting in
 * Preferences › Themes › Motion and Accessibility. Movement, such as a bar
 * sliding open or a panel moving into place, needs Follow Plasma. Fades only
 * change opacity, so they also run, more briefly, with Reduced. Off, or
 * Plasma's animation speed set to instant, turns both off. A transition that
 * does not animate happens at once, so no state depends on motion.
 */
namespace Motion
{
enum class Kind {
    Movement,
    Fade,
};

/**
 * The duration of a transition in milliseconds, or 0 when it happens at once.
 *
 * @param styleDuration the widget style's animation duration, already
 *        shortened or turned off by the Animations setting
 * @param movementAllowed whether the Animations setting allows movement,
 *        which only Follow Plasma does
 * @param desktopFactor Plasma's animation speed factor; 0 or less is instant
 */
int duration(Kind kind, int styleDuration, bool movementAllowed, double desktopFactor);

/// Plasma's animation speed factor from the [KDE] group of kdeglobals: 1 when unset or unreadable, and 0 for instant.
double desktopFactor(const KConfigGroup &kdeGroup);
/// desktopFactor() of the user's kdeglobals.
double desktopFactor();
}
