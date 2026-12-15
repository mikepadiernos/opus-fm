// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPair>

/**
 * Size arithmetic that keeps pane and panel layouts recoverable: docked
 * panels regain the size the window took from them, and two widgets beside a
 * divider can be returned to their default balance.
 */
namespace PanelExtent
{
/**
 * Returns the extent to give a docked panel that had @p preferred in a
 * window of @p preferredWindow before the window shrank, and now has
 * @p current in a window of @p window. The panel regains its share of the
 * window, but never more than @p preferred and never less than @p current.
 * @p current is returned when any value is not positive.
 */
int recovered(int preferred, int preferredWindow, int current, int window);

/**
 * Splits @p total between two adjacent widgets in proportion to
 * @p firstWeight and @p secondWeight, keeping each at least its minimum when
 * the total allows. Weights that are not positive count as 1.
 */
QPair<int, int> rebalanced(int total, int firstWeight, int secondWeight, int firstMinimum, int secondMinimum);
}
