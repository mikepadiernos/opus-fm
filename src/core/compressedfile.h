// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QUrl>

#include <functional>
#include <memory>

class QObject;

/**
 * Single compressed files that aren't archives, such as `dump.sql.gz`, shown
 * as a folder holding one file named without the compression suffix. The
 * Plasma Opus KIO worker serves them under scheme(); it doesn't claim these
 * MIME types, so other applications such as Dolphin are unaffected.
 */
namespace CompressedFile
{
/// The URL scheme of the Plasma Opus KIO worker for single compressed files.
QString scheme();

/**
 * Whether @p mimeType is a single compressed file, matched exactly or by
 * alias: gzip, bzip2, xz, zstd and lzip. Subclasses such as compressed SVG
 * images and compressed tar archives aren't.
 */
bool isSingleCompressed(const QString &mimeType);

/// @p fileName without its compression suffix, or unchanged when it has none.
QString innerName(const QString &fileName);

/// The folder that lists the single compressed file @p localPath.
QUrl browseUrl(const QString &localPath);

/// The decompressed file inside browseUrl().
QUrl innerUrl(const QString &localPath);

/// The partial file KIO writes while copying to @p localTarget, which a failed copy leaves behind.
QString partialCopyPath(const QString &localTarget);

/**
 * Removes the partial file a failed copy to @p localTarget left behind. A
 * partial file that was already there before the copy began, @p existedBefore,
 * isn't the copy's to remove and is kept. Returns false only when a partial
 * file from the copy could not be removed.
 */
bool discardPartialCopy(const QString &localTarget, bool existedBefore);

/**
 * Keeps discarding the partial file of a failed copy to @p localTarget for
 * @p window milliseconds. A copy job reports its error as soon as reading
 * fails, while KIO's worker for the destination may still be writing, and it
 * keeps a partial file of a few kilobytes or more; so the partial file can
 * appear after the copy has failed. Stops early when @p superseded returns
 * true, such as when a new copy to the same target starts and the partial
 * file is its own. Calls @p done once, with false only when a partial file
 * from the copy could not be removed. Only call this when no partial file
 * existed before the copy began.
 */
void discardLatePartialCopy(const QString &localTarget,
                            QObject *context,
                            const std::function<bool()> &superseded,
                            const std::function<void(bool discarded)> &done,
                            int window = 3000);

/**
 * Reads the decompressed data of a single compressed file with libarchive,
 * which reports damaged and truncated data as errors rather than ending the
 * data early.
 */
class Reader
{
public:
    Reader(const QString &localPath, const QString &mimeType);
    ~Reader();
    Reader(const Reader &) = delete;
    Reader &operator=(const Reader &) = delete;

    /**
     * Opens the file, returning false and setting errorString() when it can't
     * be read, its compression doesn't match its type, or this system's
     * libarchive can't decompress it.
     */
    bool open();

    /// Reads up to @p size bytes, returning 0 at the end and -1 on an error.
    qint64 read(char *data, qint64 size);

    QString errorString() const;

private:
    struct Private;
    std::unique_ptr<Private> d;
};

/// Decompresses @p localPath to its end, returning an error or an empty string.
QString verify(const QString &localPath, const QString &mimeType);
}
