// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QPersistentModelIndex>
#include <QString>

#include <functional>

class QAbstractItemModel;
class QModelIndex;

/**
 * Which rows of a configuration list a filter shows, as typed into the filter
 * field above long lists in Preferences.
 *
 * A row matches when every word of the filter appears in the text of one of
 * its columns, ignoring case and accents (see TextMatch). A matching row
 * shows its descendants, so a heading such as Images shows its properties,
 * and a row with a matching descendant stays shown so the match can be
 * reached. Rows its owner hides stay hidden and never match.
 */
namespace ListFilter
{
struct Result {
    /// The rows to hide, including those @c excluded hides.
    QList<QPersistentModelIndex> hidden;
    /// The rows that match the filter themselves, in the order they are shown; empty without filter words.
    QList<QPersistentModelIndex> matches;
};

/// Whether the owner of a list hides a row, whatever the filter.
using Excluded = std::function<bool(const QModelIndex &)>;

/// The rows of @p model to hide for @p query. An empty @p query hides only the rows @p excluded hides.
Result apply(const QAbstractItemModel &model, const QString &query, const Excluded &excluded = {});
}
