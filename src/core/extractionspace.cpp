// SPDX-License-Identifier: GPL-3.0-or-later

#include "extractionspace.h"

#include "compressedfile.h"

#include <KIO/Global>
#include <KLocalizedString>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStorageInfo>

#include <archive.h>
#include <archive_entry.h>

#include <memory>

namespace
{
constexpr qint64 Block = 4096;
constexpr qint64 TarBlock = 512;
constexpr qint64 TarRecord = 10240;
constexpr qint64 MarginBytes = 16 * 1024 * 1024;

qint64 roundUp(qint64 value, qint64 unit)
{
    return value <= 0 ? 0 : (value + unit - 1) / unit * unit;
}

QString size(qint64 bytes)
{
    return KIO::convertSize(KIO::filesize_t(qMax<qint64>(0, bytes)));
}

// A single compressed file records no size, so it's decompressed until the
// time limit, which gives its size or a lower bound.
ExtractionSpace::Estimate estimateSingleCompressed(const QString &archivePath, const QString &mimeType, std::chrono::milliseconds limit)
{
    ExtractionSpace::Estimate result;
    CompressedFile::Reader reader(archivePath, mimeType);
    if (!reader.open()) {
        result.error = reader.errorString();
        return result;
    }
    QElapsedTimer timer;
    timer.start();
    QByteArray buffer(256 * 1024, Qt::Uninitialized);
    qint64 bytes = 0;
    qint64 read = 0;
    while ((read = reader.read(buffer.data(), buffer.size())) > 0) {
        bytes += read;
        if (limit.count() <= 0 || timer.hasExpired(limit.count())) {
            result.partial = true;
            break;
        }
    }
    if (read < 0) {
        result.error = reader.errorString();
        return result;
    }
    result.readable = true;
    result.entries = 1;
    result.bytes = roundUp(bytes, Block);
    return result;
}
}

bool ExtractionSpace::Estimate::isLowerBound() const
{
    return partial || unsized > 0;
}

ExtractionSpace::Estimate ExtractionSpace::estimate(const QString &archivePath, Extractor extractor, std::chrono::milliseconds limit)
{
    if (const QString mime = QMimeDatabase().mimeTypeForFile(archivePath).name(); CompressedFile::isSingleCompressed(mime)) {
        return estimateSingleCompressed(archivePath, mime, limit);
    }
    Estimate result;
    using ReadPtr = std::unique_ptr<archive, decltype(&archive_read_free)>;
    ReadPtr reader(archive_read_new(), archive_read_free);
    const QByteArray path = QFile::encodeName(archivePath);
    if (!reader || archive_read_support_filter_all(reader.get()) != ARCHIVE_OK || archive_read_support_format_all(reader.get()) != ARCHIVE_OK
        || archive_read_open_filename(reader.get(), path.constData(), 64 * 1024) != ARCHIVE_OK) {
        const char *text = reader ? archive_error_string(reader.get()) : nullptr;
        result.error = text ? QString::fromLocal8Bit(text) : i18nc("@info", "The archive could not be read.");
        return result;
    }
    QElapsedTimer timer;
    timer.start();
    const auto expired = [&timer, limit] {
        return limit.count() <= 0 || timer.hasExpired(limit.count());
    };
    // A compressed archive must be decompressed to reach its next entry, which
    // reading the data shows progress through; other formats seek past it.
    bool compressed = false;
    qint64 tarBytes = 2 * TarBlock;
    archive_entry *entry = nullptr;
    int status = ARCHIVE_OK;
    while ((status = archive_read_next_header(reader.get(), &entry)) == ARCHIVE_OK || status == ARCHIVE_WARN) {
        if (result.entries == 0) {
            compressed = archive_filter_count(reader.get()) > 1;
        }
        ++result.entries;
        const auto type = archive_entry_filetype(entry);
        const bool hardLink = archive_entry_hardlink(entry) != nullptr;
        if (type == AE_IFDIR) {
            result.bytes += Block;
        } else if (hardLink) {
            // A hard link shares its target's data.
        } else if (archive_entry_size_is_set(entry)) {
            const qint64 bytes = archive_entry_size(entry);
            result.bytes += roundUp(bytes, Block);
            tarBytes += TarBlock + roundUp(bytes, TarBlock);
        } else if (type == AE_IFREG || type == 0) {
            ++result.unsized;
        }
        tarBytes += hardLink || type == AE_IFDIR ? TarBlock : 0;
        if (expired()) {
            result.partial = true;
            break;
        }
        if (compressed) {
            const void *buffer = nullptr;
            size_t length = 0;
            la_int64_t offset = 0;
            int read = ARCHIVE_OK;
            while ((read = archive_read_data_block(reader.get(), &buffer, &length, &offset)) == ARCHIVE_OK || read == ARCHIVE_WARN) {
                if (expired()) {
                    result.partial = true;
                    break;
                }
            }
            if (result.partial) {
                break;
            }
            if (read != ARCHIVE_EOF) {
                status = read;
                break;
            }
        }
    }
    const bool tar = result.entries > 0 && (archive_format(reader.get()) & ARCHIVE_FORMAT_BASE_MASK) == ARCHIVE_FORMAT_TAR;
    if (!result.partial && status != ARCHIVE_EOF) {
        const char *text = archive_error_string(reader.get());
        result.error = text ? QString::fromLocal8Bit(text) : i18nc("@info", "The archive could not be read.");
        return result;
    }
    result.readable = true;
    if (extractor == Extractor::KioWorker && tar) {
        // KArchive's KTar copies the whole tar archive, decompressed, to a
        // temporary file before listing or extracting it.
        result.temporaryBytes = compressed ? roundUp(tarBytes, TarRecord) : QFileInfo(archivePath).size();
    }
    return result;
}

ExtractionSpace::Volume ExtractionSpace::localVolume(const QString &path)
{
    Volume volume;
    volume.path = path;
    QFileInfo info(path);
    while (!info.exists() && !info.absolutePath().isEmpty() && info.absoluteFilePath() != info.absolutePath()) {
        info.setFile(info.absolutePath());
    }
    const QStorageInfo storage(info.absoluteFilePath());
    if (storage.isValid() && storage.isReady()) {
        volume.id = QString::fromLocal8Bit(storage.device()) + u'\n' + storage.rootPath();
        volume.available = storage.bytesAvailable();
    }
    return volume;
}

QString ExtractionSpace::temporaryFolder()
{
    return QDir::tempPath();
}

qint64 ExtractionSpace::withMargin(qint64 bytes)
{
    return bytes + bytes / 100 + MarginBytes;
}

ExtractionSpace::Assessment ExtractionSpace::assess(const QString &archiveName, const Estimate &estimate, const Volume &destination, const Volume &temporary)
{
    Assessment result;
    if (!estimate.readable) {
        result.unknown = true;
        result.text = i18nc("@info %1 is a file name",
                            "The space needed to extract “%1” could not be estimated, because its list of files could not be read.",
                            archiveName);
        return result;
    }
    const bool needsTemporary = estimate.temporaryBytes > 0;
    const bool sameVolume = needsTemporary && !destination.id.isEmpty() && destination.id == temporary.id;
    const qint64 destinationNeeds = estimate.bytes + (sameVolume ? estimate.temporaryBytes : 0);
    const bool lower = estimate.isLowerBound();
    const bool destinationShort = destination.available >= 0 && withMargin(destinationNeeds) > destination.available;
    const bool temporaryShort = needsTemporary && !sameVolume && temporary.available >= 0 && withMargin(estimate.temporaryBytes) > temporary.available;
    result.mayNotFit = destinationShort || temporaryShort;
    result.unknown = (destination.available < 0 && (!needsTemporary || sameVolume || temporary.available < 0)) || (estimate.bytes == 0 && estimate.unsized > 0);

    QStringList lines;
    if (destination.available >= 0) {
        lines.append(lower ? i18nc("@info %1 is a file name, %3 a folder",
                                   "Extracting “%1” needs at least %2 in %3, which has %4 free.",
                                   archiveName,
                                   size(destinationNeeds),
                                   destination.path,
                                   size(destination.available))
                           : i18nc("@info %1 is a file name, %3 a folder",
                                   "Extracting “%1” needs about %2 in %3, which has %4 free.",
                                   archiveName,
                                   size(destinationNeeds),
                                   destination.path,
                                   size(destination.available)));
    } else {
        lines.append(lower ? i18nc("@info %1 is a file name, %3 a folder",
                                   "Extracting “%1” needs at least %2 in %3, whose free space is unknown.",
                                   archiveName,
                                   size(destinationNeeds),
                                   destination.path)
                           : i18nc("@info %1 is a file name, %3 a folder",
                                   "Extracting “%1” needs about %2 in %3, whose free space is unknown.",
                                   archiveName,
                                   size(destinationNeeds),
                                   destination.path));
    }
    if (sameVolume) {
        lines.append(i18nc("@info %2 is a folder",
                           "This includes about %1 for an uncompressed copy of the archive that KIO writes to the temporary folder %2, on the same "
                           "file system.",
                           size(estimate.temporaryBytes),
                           temporary.path));
    } else if (needsTemporary && temporary.available >= 0) {
        lines.append(i18nc("@info %2 is a folder",
                           "It also needs about %1 for an uncompressed copy of the archive that KIO writes to the temporary folder %2, which has %3 "
                           "free.",
                           size(estimate.temporaryBytes),
                           temporary.path,
                           size(temporary.available)));
    } else if (needsTemporary) {
        lines.append(i18nc("@info %2 is a folder",
                           "It also needs about %1 for an uncompressed copy of the archive that KIO writes to the temporary folder %2, whose free "
                           "space is unknown.",
                           size(estimate.temporaryBytes),
                           temporary.path));
    }
    if (estimate.partial) {
        lines.append(i18nc("@info", "Not every entry could be read in time, so more space may be needed."));
    }
    if (estimate.unsized > 0) {
        lines.append(i18ncp("@info",
                            "The archive does not record the size of one file, so more space may be needed.",
                            "The archive does not record the size of %1 files, so more space may be needed.",
                            estimate.unsized));
    }
    lines.append(i18nc("@info",
                       "This is an estimate from the sizes the archive records. If space runs out, the extraction stops with an error and a "
                       "partial folder may remain."));
    result.text = lines.join(u' ');
    return result;
}
