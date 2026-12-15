// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

/**
 * The freedesktop.org thumbnail cache, which Plasma Opus, Dolphin and other
 * applications share (#749). Its thumbnails are made again as folders are
 * viewed, so clearing it only costs the time to remake them.
 *
 * measure() and clear() only read and remove files under the folder they are
 * given, never following symbolic links, and are safe to call off the GUI
 * thread.
 */
namespace ThumbnailCache
{
/// $XDG_CACHE_HOME/thumbnails, usually ~/.cache/thumbnails.
QString path();

struct Usage {
    qint64 files = 0;
    qint64 bytes = 0;
};

/// The files under @p folder and their total size; a missing folder is empty.
Usage measure(const QString &folder);

struct Cleared {
    qint64 files = 0;
    qint64 bytes = 0;
    /// Files that couldn't be removed, for example for lack of permission.
    qint64 failed = 0;
};

/// Removes the files under @p folder, keeping its folders, so that applications writing thumbnails still find them.
Cleared clear(const QString &folder);
}
