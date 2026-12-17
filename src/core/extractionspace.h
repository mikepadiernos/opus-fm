// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include <chrono>

/// Estimates whether extracting a local archive may run out of space, from
/// the sizes the archive records. The result is an estimate: compression,
/// file system overhead and other programs writing at the same time all
/// change what is really needed, so write errors must still be reported.
namespace ExtractionSpace
{
/// What extracts the archive, which decides where it writes.
enum class Extractor {
    /// KIO's archive worker. Its tar worker first writes an uncompressed copy
    /// of the whole tar archive, compressed or not, to the temporary folder.
    KioWorker,
    /// Ark, which writes into the destination.
    Ark,
    /// Plasma Opus's own extraction of password-protected archives, which
    /// writes into the destination.
    Protected,
};

struct Estimate {
    /// False when the archive's entries could not be read, such as a format
    /// libarchive doesn't know or a 7z archive whose list of files is
    /// encrypted.
    bool readable = false;
    QString error;
    /// The space the extracted items take, each rounded up to a 4 KiB block.
    qint64 bytes = 0;
    qint64 entries = 0;
    /// Entries whose size the archive doesn't record.
    qint64 unsized = 0;
    /// Reading stopped at the time limit before the last entry.
    bool partial = false;
    /// The space the extractor needs in the temporary folder.
    qint64 temporaryBytes = 0;

    /// Whether the real total may be larger than bytes and temporaryBytes.
    bool isLowerBound() const;
};

/**
 * Reads the list of entries of @p archivePath without extracting it.
 * Compressed tar archives must be decompressed to be listed, so reading
 * stops after @p limit and the estimate is then a lower bound. A single
 * compressed file such as `dump.sql.gz` records no size, so it's
 * decompressed, also until @p limit.
 */
Estimate estimate(const QString &archivePath, Extractor extractor, std::chrono::milliseconds limit = std::chrono::seconds(5));

/// Free space on the file system of a folder.
struct Volume {
    /// The folder shown to the user.
    QString path;
    /// Identifies the file system; empty when unknown.
    QString id;
    /// Bytes available to the user, or -1 when unknown.
    qint64 available = -1;
};

/// The volume of the nearest existing folder at or above @p path.
Volume localVolume(const QString &path);
/// The folder KIO's tar worker writes its uncompressed copy to.
QString temporaryFolder();

struct Assessment {
    /// Whether the estimate exceeds the free space, with a margin.
    bool mayNotFit = false;
    /// Whether nothing could be concluded because the sizes or the free
    /// space are unknown.
    bool unknown = false;
    /// Plain text explaining the estimate, for the warning or status.
    QString text;
};

/**
 * Compares @p estimate with the free space of @p destination and, when the
 * extractor needs one, @p temporary. When both are on the same file system
 * their needs are added. A margin of 1% plus 16 MiB allows for file system
 * overhead the estimate doesn't know.
 */
Assessment assess(const QString &archiveName, const Estimate &estimate, const Volume &destination, const Volume &temporary);

/// The estimate with the margin assess() adds.
qint64 withMargin(qint64 bytes);
}
