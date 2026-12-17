// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

/**
 * Describes why a folder view shows no items: it is loading, can't be listed,
 * is locked, is empty or hides everything it listed.
 */
namespace ListingState
{
struct Input {
    /// The listing of the shown folder is still running.
    bool loading = false;
    /// Why the shown folder could not be listed; empty when it was listed.
    QString error;
    /// The folder is a locked password-protected folder or inside one.
    bool locked = false;
    /// The view lists the files of the folder and its subfolders.
    bool flat = false;
    /// Items KIO listed, before the view's own filters.
    int listed = 0;
    /// Items the view shows.
    int shown = 0;
    /// The active filter text; empty when no filter is active.
    QString filter;
    /// Whether hidden files are shown.
    bool hiddenFilesShown = false;
};

struct Message {
    QString title;
    QString hint;

    bool isEmpty() const
    {
        return title.isEmpty();
    }
};

/// Returns the message to show in place of the items, or an empty message when items are shown.
Message describe(const Input &input);
}
