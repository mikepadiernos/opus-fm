// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QUrl>

/**
 * Which item to select after selected items leave a listing (#738).
 *
 * Deleting, trashing or moving items out of a pane selects the remaining item
 * that takes the place of the first one removed, so keyboard work continues
 * from there. When nothing follows, the nearest item before it is selected.
 */
namespace RemovalSelection
{
/**
 * The items that could be selected once @p removed leave @p order, best first:
 * the items after the first removed one, in order, then those before it,
 * nearest first. Removed items and items inside removed folders are left out.
 *
 * @param order the listed items in view order
 * @param removed the items leaving the listing, in any order
 */
QList<QUrl> successors(const QList<QUrl> &order, const QList<QUrl> &removed);
}
