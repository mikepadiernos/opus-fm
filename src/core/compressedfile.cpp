// SPDX-License-Identifier: GPL-3.0-or-later

#include "compressedfile.h"

#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QTimer>

#include <archive.h>
#include <zlib.h>

#include <climits>

namespace
{
/// The libarchive filter of @p mimeType, matched exactly or by alias, or ARCHIVE_FILTER_NONE.
int filterCode(const QString &mimeType)
{
    const QMimeType mime = QMimeDatabase().mimeTypeForName(mimeType);
    const QString name = mime.isValid() ? mime.name() : mimeType;
    if (name == QLatin1String("application/gzip")) {
        return ARCHIVE_FILTER_GZIP;
    }
    if (name == QLatin1String("application/x-bzip2") || name == QLatin1String("application/x-bzip")) {
        return ARCHIVE_FILTER_BZIP2;
    }
    if (name == QLatin1String("application/x-xz")) {
        return ARCHIVE_FILTER_XZ;
    }
    if (name == QLatin1String("application/zstd")) {
        return ARCHIVE_FILTER_ZSTD;
    }
    if (name == QLatin1String("application/x-lzip")) {
        return ARCHIVE_FILTER_LZIP;
    }
    if (name == QLatin1String("application/x-lzma")) {
        return ARCHIVE_FILTER_LZMA;
    }
    // Unix compress (.Z), as old archives and system dumps still use (#855).
    if (name == QLatin1String("application/x-compress")) {
        return ARCHIVE_FILTER_COMPRESS;
    }
    return ARCHIVE_FILTER_NONE;
}
}

// libarchive ignores the gzip CRC and length trailer, so gzip is read with
// zlib, which checks both; libarchive reads the other compressions, whose
// own integrity checks it applies.
struct CompressedFile::Reader::Private {
    QString path;
    int filter = ARCHIVE_FILTER_NONE;
    archive *reader = nullptr;
    bool atEnd = false;
    QString error;

    QFile file;
    z_stream zlib{};
    bool zlibOpen = false;
    QByteArray input;
    bool inputEnd = false;
    bool memberEnded = false;

    void fail(const QString &fallback)
    {
        const char *text = reader ? archive_error_string(reader) : nullptr;
        error = text ? QString::fromLocal8Bit(text) : fallback;
    }

    void close()
    {
        if (reader) {
            archive_read_free(reader);
            reader = nullptr;
        }
        if (zlibOpen) {
            inflateEnd(&zlib);
            zlibOpen = false;
        }
        file.close();
        atEnd = false;
        inputEnd = false;
        memberEnded = false;
    }

    QString damaged() const
    {
        return i18nc("@info", "The compressed data in %1 is damaged.", QFileInfo(path).fileName());
    }

    bool openGzip()
    {
        file.setFileName(path);
        if (!file.open(QIODevice::ReadOnly)) {
            error = file.errorString();
            return false;
        }
        zlib = z_stream{};
        // 16 selects the gzip wrapper, whose CRC and length zlib checks.
        if (inflateInit2(&zlib, MAX_WBITS + 16) != Z_OK) {
            error = i18nc("@info", "Could not open %1.", QFileInfo(path).fileName());
            return false;
        }
        zlibOpen = true;
        input.resize(64 * 1024);
        return true;
    }

    qint64 readGzip(char *data, qint64 size)
    {
        zlib.next_out = reinterpret_cast<Bytef *>(data);
        zlib.avail_out = uInt(qMin<qint64>(size, UINT_MAX));
        while (zlib.avail_out > 0) {
            if (zlib.avail_in == 0 && !inputEnd) {
                const qint64 count = file.read(input.data(), input.size());
                if (count < 0) {
                    error = file.errorString();
                    return -1;
                }
                inputEnd = count == 0;
                zlib.next_in = reinterpret_cast<Bytef *>(input.data());
                zlib.avail_in = uInt(count);
            }
            if (memberEnded) {
                if (zlib.avail_in == 0) {
                    if (inputEnd) {
                        atEnd = true;
                        break;
                    }
                    continue;
                }
                // Another gzip member follows; other trailing data is ignored, as gzip does.
                if (zlib.next_in[0] != 0x1f) {
                    atEnd = true;
                    break;
                }
                inflateReset(&zlib);
                memberEnded = false;
            }
            const int status = inflate(&zlib, Z_NO_FLUSH);
            if (status == Z_STREAM_END) {
                memberEnded = true;
            } else if (status == Z_BUF_ERROR && zlib.avail_in == 0 && inputEnd) {
                error = i18nc("@info", "The compressed data in %1 ends early.", QFileInfo(path).fileName());
                return -1;
            } else if (status != Z_OK && status != Z_BUF_ERROR) {
                error = zlib.msg ? i18nc("@info %1 file name, %2 zlib error",
                                         "The compressed data in %1 is damaged: %2",
                                         QFileInfo(path).fileName(),
                                         QString::fromLatin1(zlib.msg))
                                 : damaged();
                return -1;
            }
        }
        return size - qint64(zlib.avail_out);
    }
};

QString CompressedFile::scheme()
{
    return QStringLiteral("opus-compressed");
}

bool CompressedFile::isSingleCompressed(const QString &mimeType)
{
    return filterCode(mimeType) != ARCHIVE_FILTER_NONE;
}

QString CompressedFile::innerName(const QString &fileName)
{
    static const QStringList suffixes{
        QStringLiteral(".gz"),
        QStringLiteral(".bz2"),
        QStringLiteral(".bz"),
        QStringLiteral(".xz"),
        QStringLiteral(".zst"),
        QStringLiteral(".zstd"),
        QStringLiteral(".lz"),
        QStringLiteral(".lzma"),
        QStringLiteral(".Z"),
    };
    for (const QString &suffix : suffixes) {
        // Compress's .Z is told apart from pack's .z by its case.
        const Qt::CaseSensitivity sensitivity = suffix == QLatin1String(".Z") ? Qt::CaseSensitive : Qt::CaseInsensitive;
        if (fileName.size() > suffix.size() && fileName.endsWith(suffix, sensitivity)) {
            return fileName.chopped(suffix.size());
        }
    }
    return fileName;
}

QUrl CompressedFile::browseUrl(const QString &localPath)
{
    QUrl url;
    url.setScheme(scheme());
    url.setPath(QDir::cleanPath(localPath) + u'/');
    return url;
}

QUrl CompressedFile::innerUrl(const QString &localPath)
{
    QUrl url = browseUrl(localPath);
    url.setPath(url.path() + innerName(QFileInfo(localPath).fileName()));
    return url;
}

QString CompressedFile::partialCopyPath(const QString &localTarget)
{
    return localTarget + QStringLiteral(".part");
}

bool CompressedFile::discardPartialCopy(const QString &localTarget, bool existedBefore)
{
    const QString partial = partialCopyPath(localTarget);
    if (existedBefore || !QFileInfo::exists(partial)) {
        return true;
    }
    return QFile::remove(partial);
}

void CompressedFile::discardLatePartialCopy(const QString &localTarget,
                                            QObject *context,
                                            const std::function<bool()> &superseded,
                                            const std::function<void(bool discarded)> &done,
                                            int window)
{
    constexpr int Interval = 100;
    auto *timer = new QTimer(context);
    timer->setInterval(Interval);
    auto elapsed = std::make_shared<int>(0);
    const auto finish = [timer, done](bool discarded) {
        timer->stop();
        timer->deleteLater();
        if (done) {
            done(discarded);
        }
    };
    QObject::connect(timer, &QTimer::timeout, timer, [localTarget, superseded, finish, elapsed, window] {
        if (superseded && superseded()) {
            finish(true);
            return;
        }
        if (!discardPartialCopy(localTarget, false)) {
            finish(false);
            return;
        }
        *elapsed += Interval;
        if (*elapsed >= window) {
            finish(true);
        }
    });
    timer->start();
}

CompressedFile::Reader::Reader(const QString &localPath, const QString &mimeType)
    : d(std::make_unique<Private>())
{
    d->path = localPath;
    d->filter = filterCode(mimeType);
}

CompressedFile::Reader::~Reader()
{
    d->close();
}

bool CompressedFile::Reader::open()
{
    const QString name = QFileInfo(d->path).fileName();
    if (d->filter == ARCHIVE_FILTER_NONE) {
        d->error = i18nc("@info", "%1 is not a supported compressed file.", name);
        return false;
    }
    d->close();
    if (d->filter == ARCHIVE_FILTER_GZIP) {
        return d->openGzip();
    }
    d->reader = archive_read_new();
    if (!d->reader) {
        d->error = i18nc("@info", "Could not open %1.", name);
        return false;
    }
    const QByteArray path = QFile::encodeName(d->path);
    archive_entry *entry = nullptr;
    if (archive_read_support_filter_all(d->reader) < ARCHIVE_WARN || archive_read_support_format_raw(d->reader) != ARCHIVE_OK
        || archive_read_support_format_empty(d->reader) != ARCHIVE_OK || archive_read_open_filename(d->reader, path.constData(), 64 * 1024) != ARCHIVE_OK) {
        d->fail(i18nc("@info", "Could not open %1.", name));
        return false;
    }
    const int status = archive_read_next_header(d->reader, &entry);
    if (archive_filter_count(d->reader) < 2 || archive_filter_code(d->reader, 0) != d->filter) {
        d->error = i18nc("@info", "The contents of %1 don't match its compression, or this system can't decompress it.", name);
        return false;
    }
    if (status == ARCHIVE_EOF) {
        d->atEnd = true;
    } else if (status < ARCHIVE_WARN) {
        d->fail(i18nc("@info", "The compressed data in %1 is damaged.", name));
        return false;
    }
    return true;
}

qint64 CompressedFile::Reader::read(char *data, qint64 size)
{
    if (d->atEnd || size <= 0) {
        return 0;
    }
    if (d->zlibOpen) {
        return d->readGzip(data, size);
    }
    if (!d->reader) {
        return -1;
    }
    const la_ssize_t count = archive_read_data(d->reader, data, size_t(size));
    if (count < 0) {
        d->fail(d->damaged());
        return -1;
    }
    if (count == 0) {
        d->atEnd = true;
    }
    return count;
}

QString CompressedFile::Reader::errorString() const
{
    return d->error;
}

QString CompressedFile::verify(const QString &localPath, const QString &mimeType)
{
    Reader reader(localPath, mimeType);
    if (!reader.open()) {
        return reader.errorString();
    }
    QByteArray buffer(64 * 1024, Qt::Uninitialized);
    qint64 read;
    while ((read = reader.read(buffer.data(), buffer.size())) > 0) { }
    return read < 0 ? reader.errorString() : QString();
}
