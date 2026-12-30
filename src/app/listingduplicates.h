// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QModelIndex>

class KDirModel;

/**
 * Finds items a KDirModel shows twice. KIO's directory lister sends some
 * items twice to a lister that joins another lister's listing of the same
 * folder (#1236); listing the folder again once that listing has finished
 * takes them from KIO's cache once.
 */
namespace ListingDuplicates
{
/// How long after a listing finishes items that KIO queued earlier can still arrive, in milliseconds.
inline constexpr int lateItemsWindow = 3000;

/// Whether @p model shows an item more than once among the children of @p parent.
bool hasDuplicates(const KDirModel *model, const QModelIndex &parent = QModelIndex());
}
