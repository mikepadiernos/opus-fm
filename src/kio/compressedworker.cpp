// SPDX-License-Identifier: GPL-3.0-or-later

// A read-only KIO worker that lists a single compressed file, such as
// dump.sql.gz, as a folder holding one file named without the suffix, and
// streams that file decompressed through KCompressionDevice.

#include "compressedfile.h"

#include <KIO/WorkerBase>
#include <KLocalizedString>

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QMimeDatabase>

#include <optional>

#include <sys/stat.h>

class KIOPluginForMetaData : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.kio.worker.opus-compressed" FILE "opus-compressed.json")
};

namespace
{
/// Where a URL points: the compressed file listed as a folder, or the file inside it.
struct Location {
    QString archive;
    QString mimeType;
    bool inner = false;
};

class CompressedWorker : public KIO::WorkerBase
{
public:
    CompressedWorker(const QByteArray &poolSocket, const QByteArray &appSocket)
        : KIO::WorkerBase(CompressedFile::scheme().toLatin1(), poolSocket, appSocket)
    {
    }

    KIO::WorkerResult stat(const QUrl &url) override
    {
        Location location;
        if (const auto other = resolve(url, &location)) {
            return *other;
        }
        statEntry(location.inner ? innerEntry(location) : rootEntry(location));
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult listDir(const QUrl &url) override
    {
        Location location;
        if (const auto other = resolve(url, &location)) {
            return *other;
        }
        if (location.inner) {
            return KIO::WorkerResult::fail(KIO::ERR_IS_FILE, url.toDisplayString());
        }
        KIO::UDSEntry dot = rootEntry(location);
        dot.replace(KIO::UDSEntry::UDS_NAME, QStringLiteral("."));
        listEntry(dot);
        listEntry(innerEntry(location));
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult mimetype(const QUrl &url) override
    {
        Location location;
        if (const auto other = resolve(url, &location)) {
            return *other;
        }
        mimeType(location.inner ? innerMimeType(location) : QStringLiteral("inode/directory"));
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult get(const QUrl &url) override
    {
        Location location;
        if (const auto other = resolve(url, &location)) {
            return *other;
        }
        if (!location.inner) {
            return KIO::WorkerResult::fail(KIO::ERR_IS_DIRECTORY, url.toDisplayString());
        }
        CompressedFile::Reader reader(location.archive, location.mimeType);
        if (!reader.open()) {
            return KIO::WorkerResult::fail(KIO::ERR_CANNOT_OPEN_FOR_READING, reader.errorString());
        }
        mimeType(innerMimeType(location));
        QByteArray buffer(64 * 1024, Qt::Uninitialized);
        KIO::filesize_t processed = 0;
        while (!wasKilled()) {
            const qint64 read = reader.read(buffer.data(), buffer.size());
            if (read < 0) {
                return KIO::WorkerResult::fail(KIO::ERR_CANNOT_READ, reader.errorString());
            }
            if (read == 0) {
                break;
            }
            data(QByteArray(buffer.constData(), read));
            processed += KIO::filesize_t(read);
            processedSize(processed);
        }
        data(QByteArray());
        return KIO::WorkerResult::pass();
    }

private:
    /// Fills @p location, or returns the result to give instead: a redirection
    /// for a plain folder, as when going up, or an error.
    std::optional<KIO::WorkerResult> resolve(const QUrl &url, Location *location)
    {
        const QString path = url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments).path();
        const QFileInfo info(path);
        if (info.isDir()) {
            redirection(QUrl::fromLocalFile(path));
            return KIO::WorkerResult::pass();
        }
        QString archive = path;
        if (!info.isFile()) {
            const QFileInfo parent(info.path());
            if (!parent.isFile() || CompressedFile::innerName(parent.fileName()) != info.fileName()) {
                return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
            }
            archive = parent.filePath();
            location->inner = true;
        }
        location->archive = archive;
        location->mimeType = QMimeDatabase().mimeTypeForFile(archive).name();
        if (!CompressedFile::isSingleCompressed(location->mimeType)) {
            return KIO::WorkerResult::fail(KIO::ERR_UNSUPPORTED_ACTION, i18nc("@info", "%1 is not a supported compressed file.", archive));
        }
        if (!QFileInfo(archive).isReadable()) {
            return KIO::WorkerResult::fail(KIO::ERR_CANNOT_OPEN_FOR_READING, archive);
        }
        return std::nullopt;
    }

    static QString innerMimeType(const Location &location)
    {
        const QString name = CompressedFile::innerName(QFileInfo(location.archive).fileName());
        return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension).name();
    }

    static KIO::UDSEntry rootEntry(const Location &location)
    {
        const QFileInfo info(location.archive);
        KIO::UDSEntry entry;
        entry.reserveStrings(2);
        entry.reserveNumbers(3);
        entry.fastInsert(KIO::UDSEntry::UDS_NAME, info.fileName());
        entry.fastInsert(KIO::UDSEntry::UDS_FILE_TYPE, S_IFDIR);
        entry.fastInsert(KIO::UDSEntry::UDS_ACCESS, 0555);
        entry.fastInsert(KIO::UDSEntry::UDS_MIME_TYPE, QStringLiteral("inode/directory"));
        entry.fastInsert(KIO::UDSEntry::UDS_MODIFICATION_TIME, info.lastModified().toSecsSinceEpoch());
        return entry;
    }

    // The decompressed size is known only after reading the whole file, so
    // the entry has no size.
    static KIO::UDSEntry innerEntry(const Location &location)
    {
        const QFileInfo info(location.archive);
        KIO::UDSEntry entry;
        entry.reserveStrings(2);
        entry.reserveNumbers(3);
        entry.fastInsert(KIO::UDSEntry::UDS_NAME, CompressedFile::innerName(info.fileName()));
        entry.fastInsert(KIO::UDSEntry::UDS_FILE_TYPE, S_IFREG);
        entry.fastInsert(KIO::UDSEntry::UDS_ACCESS, 0444);
        entry.fastInsert(KIO::UDSEntry::UDS_MIME_TYPE, innerMimeType(location));
        entry.fastInsert(KIO::UDSEntry::UDS_MODIFICATION_TIME, info.lastModified().toSecsSinceEpoch());
        return entry;
    }
};
}

extern "C" Q_DECL_EXPORT int kdemain(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kio_opus_compressed"));
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("opus-file-manager"));
    if (argc != 4) {
        fprintf(stderr, "Usage: kio_opus_compressed protocol domain-socket1 domain-socket2\n");
        return -1;
    }
    CompressedWorker worker(argv[2], argv[3]);
    worker.dispatchLoop();
    return 0;
}

#include "compressedworker.moc"
