// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "namefilter.h"

#include <QString>

/**
 * What a pane's name filter hides, in words: how many of the folder's items
 * it shows, which kinds of items it applies to, and which other filters
 * still hide items when it is cleared.
 */
namespace FilterSummary
{
struct Input {
    NameFilter filter;
    /// Items the view shows with the filter.
    int shown = 0;
    /// Items the view would show without the name filter, after its other filters.
    int unfiltered = 0;
    /// Items KIO listed, before the view's own filters.
    int listed = 0;
    /// Whether hidden files are shown.
    bool hiddenFilesShown = false;
    /// The view lists the files of the folder and its subfolders, without folders.
    bool flat = false;
};

/// The kinds of items @p scope applies to, such as "Files".
QString scopeText(NameFilter::Scope scope);

/// The short count for the filter bar, such as "12 of 40"; empty without filter text.
QString countText(const Input &input);

/// The status bar's item count, such as "12 of 40 items shown"; empty without filter text.
QString statusText(const Input &input);

/**
 * Sentences describing the filter, for the count's tooltip and screen
 * readers: what it matches, its scope and what clearing it doesn't show.
 * Empty without filter text.
 */
QString description(const Input &input);
}
