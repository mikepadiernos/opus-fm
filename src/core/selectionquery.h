// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "searchquery.h"
#include "tagsearch.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

/**
 * Matches listed local files against a Select by Query query. Reading tags
 * and embedded metadata can take a while in large folders, so match() is safe
 * to run off the GUI thread and can be canceled.
 */
namespace SelectionQuery
{
/// Returns true once the run should stop.
using Cancel = std::function<bool()>;
/// Receives how many of the paths have been checked.
using Progress = std::function<void(int checked)>;

struct Result {
    /// Indexes into the checked paths of the files that match.
    QList<int> matches;
    /// Why the run failed; the matches are then empty.
    QString error;
    bool canceled = false;
};

/// Why @p query can't select items, or an empty string when it can.
QString validate(const SearchQuery::Query &query);

/**
 * Checks each absolute local path in @p paths against @p query, reading tags
 * from @p tagLibraries and the embedded metadata properties @p metadataKeys.
 * It validates @p query first, and calls @p progress every few paths.
 */
Result match(const SearchQuery::Query &query,
             const QStringList &paths,
             const QStringList &tagLibraries,
             const TagSearch::Options &tagOptions,
             const QStringList &metadataKeys,
             const Cancel &cancel = {},
             const Progress &progress = {});
}
