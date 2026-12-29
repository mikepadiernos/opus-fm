// SPDX-License-Identifier: GPL-3.0-or-later

// A read-only KIO worker that lists every application in the application
// menu, like the Applications folder on macOS (M35). The root holds a folder
// for each kind of installation and every application; /all lists only the
// applications. Each entry points at its desktop file, or at the AppImage
// itself for AppImages, so opening it starts the application.

#include "installedapplications.h"

#include <KIO/WorkerBase>
#include <KLocalizedString>

#include <QCoreApplication>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QDir>
#include <QFileInfo>
#include <QUrl>

#include <optional>

#include <sys/stat.h>

using namespace Qt::StringLiterals;
using InstalledApplications::Application;
using InstalledApplications::Source;

class KIOPluginForMetaData : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.kio.worker.opus-applications" FILE "opus-applications.json")
};

namespace
{
const QString AllFolder = u"all"_s;

/// Where a URL points: the root, a folder, or an application in one.
struct Location {
    /// Empty for the root; "all" or a source identifier.
    QString folder;
    /// The application's identifier, or empty for a folder.
    QString application;
};

std::optional<Location> parse(const QUrl &url)
{
    const QStringList parts = QDir::cleanPath(u"/"_s + url.path()).split(u'/', Qt::SkipEmptyParts);
    if (parts.size() > 2) {
        return std::nullopt;
    }
    Location location;
    if (parts.isEmpty()) {
        return location;
    }
    Source source;
    const bool isFolder = parts.first() == AllFolder || InstalledApplications::fromId(parts.first(), &source);
    if (parts.size() == 1) {
        if (isFolder) {
            location.folder = parts.first();
        } else {
            location.application = parts.first();
        }
        return location;
    }
    if (!isFolder) {
        return std::nullopt;
    }
    location.folder = parts.at(0);
    location.application = parts.at(1);
    return location;
}

class ApplicationsWorker : public KIO::WorkerBase
{
public:
    ApplicationsWorker(const QByteArray &poolSocket, const QByteArray &appSocket)
        : KIO::WorkerBase("opus-applications", poolSocket, appSocket)
    {
    }

    KIO::WorkerResult stat(const QUrl &url) override
    {
        const auto location = parse(url);
        if (!location) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        if (location->application.isEmpty()) {
            statEntry(folderEntry(location->folder, true));
            return KIO::WorkerResult::pass();
        }
        const auto application = find(*location);
        if (!application) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        statEntry(applicationEntry(*application));
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult listDir(const QUrl &url) override
    {
        const auto location = parse(url);
        if (!location) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        if (!location->application.isEmpty()) {
            return KIO::WorkerResult::fail(KIO::ERR_IS_FILE, url.toDisplayString());
        }
        const QList<Application> applications = InstalledApplications::list(environment());
        KIO::UDSEntry dot = folderEntry(location->folder, false);
        dot.replace(KIO::UDSEntry::UDS_NAME, u"."_s);
        listEntry(dot);
        if (location->folder.isEmpty()) {
            for (const Source source : InstalledApplications::sources()) {
                const bool present = std::any_of(applications.cbegin(), applications.cend(), [source](const Application &application) {
                    return application.source == source;
                });
                if (present) {
                    listEntry(folderEntry(InstalledApplications::id(source), false));
                }
            }
        }
        Source source = Source::Distribution;
        const bool filtered = InstalledApplications::fromId(location->folder, &source);
        for (const Application &application : applications) {
            if (!filtered || application.source == source) {
                listEntry(applicationEntry(application));
            }
        }
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult mimetype(const QUrl &url) override
    {
        const auto location = parse(url);
        if (!location) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        if (location->application.isEmpty()) {
            mimeType(u"inode/directory"_s);
            return KIO::WorkerResult::pass();
        }
        const auto application = find(*location);
        if (!application) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        mimeType(mimeTypeOf(*application));
        return KIO::WorkerResult::pass();
    }

    KIO::WorkerResult get(const QUrl &url) override
    {
        const auto location = parse(url);
        const auto application = location && !location->application.isEmpty() ? find(*location) : std::nullopt;
        if (!application) {
            return KIO::WorkerResult::fail(KIO::ERR_DOES_NOT_EXIST, url.toDisplayString());
        }
        redirection(QUrl::fromLocalFile(localPath(*application)));
        return KIO::WorkerResult::pass();
    }

private:
    /// Reading foreign packages runs pacman twice, so the result is kept for a while.
    InstalledApplications::Environment environment()
    {
        InstalledApplications::Environment result = InstalledApplications::Environment::system();
        if (m_foreignExpiry.hasExpired()) {
            m_foreign = InstalledApplications::foreignPackageFiles();
            m_foreignExpiry.setRemainingTime(std::chrono::minutes(2));
        }
        result.foreignFiles = m_foreign;
        return result;
    }

    std::optional<Application> find(const Location &location)
    {
        const QList<Application> applications = InstalledApplications::list(environment());
        for (const Application &application : applications) {
            if (application.id == location.application) {
                return application;
            }
        }
        return std::nullopt;
    }

    static QString localPath(const Application &application)
    {
        return !application.appImage.isEmpty() && QFileInfo(application.appImage).isFile() ? application.appImage : application.desktopFile;
    }

    static QString mimeTypeOf(const Application &application)
    {
        return localPath(application) == application.appImage ? u"application/vnd.appimage"_s : u"application/x-desktop"_s;
    }

    static KIO::UDSEntry folderEntry(const QString &folder, bool forStat)
    {
        KIO::UDSEntry entry;
        entry.reserveStrings(4);
        entry.reserveNumbers(2);
        Source source = Source::Distribution;
        if (folder.isEmpty()) {
            entry.fastInsert(KIO::UDSEntry::UDS_NAME, forStat ? u"/"_s : u"."_s);
            entry.fastInsert(KIO::UDSEntry::UDS_DISPLAY_NAME, i18nc("@title the Applications place", "Applications"));
            entry.fastInsert(KIO::UDSEntry::UDS_ICON_NAME, u"applications-all"_s);
        } else if (InstalledApplications::fromId(folder, &source)) {
            entry.fastInsert(KIO::UDSEntry::UDS_NAME, folder);
            entry.fastInsert(KIO::UDSEntry::UDS_DISPLAY_NAME, InstalledApplications::title(source));
            entry.fastInsert(KIO::UDSEntry::UDS_ICON_NAME, InstalledApplications::iconName(source));
        } else {
            entry.fastInsert(KIO::UDSEntry::UDS_NAME, folder);
            entry.fastInsert(KIO::UDSEntry::UDS_DISPLAY_NAME, i18nc("@title the Applications place without folders", "Applications"));
            entry.fastInsert(KIO::UDSEntry::UDS_ICON_NAME, u"applications-all"_s);
        }
        entry.fastInsert(KIO::UDSEntry::UDS_MIME_TYPE, u"inode/directory"_s);
        entry.fastInsert(KIO::UDSEntry::UDS_FILE_TYPE, S_IFDIR);
        entry.fastInsert(KIO::UDSEntry::UDS_ACCESS, 0555);
        return entry;
    }

    static KIO::UDSEntry applicationEntry(const Application &application)
    {
        const QString path = localPath(application);
        const QFileInfo info(path);
        KIO::UDSEntry entry;
        entry.reserveStrings(8);
        entry.reserveNumbers(4);
        entry.fastInsert(KIO::UDSEntry::UDS_NAME, application.id);
        entry.fastInsert(KIO::UDSEntry::UDS_DISPLAY_NAME, application.name);
        entry.fastInsert(KIO::UDSEntry::UDS_DISPLAY_TYPE, InstalledApplications::title(application.source));
        entry.fastInsert(KIO::UDSEntry::UDS_MIME_TYPE, mimeTypeOf(application));
        // Icon themes look up names; icons given as paths are left to the MIME type's.
        if (!application.icon.isEmpty() && !QDir::isAbsolutePath(application.icon)) {
            entry.fastInsert(KIO::UDSEntry::UDS_ICON_NAME, application.icon);
        }
        const QString comment = !application.comment.isEmpty() ? application.comment : application.genericName;
        if (!comment.isEmpty()) {
            entry.fastInsert(KIO::UDSEntry::UDS_COMMENT, comment);
        }
        entry.fastInsert(KIO::UDSEntry::UDS_LOCAL_PATH, path);
        entry.fastInsert(KIO::UDSEntry::UDS_TARGET_URL, QUrl::fromLocalFile(path).toString());
        entry.fastInsert(KIO::UDSEntry::UDS_FILE_TYPE, S_IFREG);
        entry.fastInsert(KIO::UDSEntry::UDS_ACCESS, 0444);
        entry.fastInsert(KIO::UDSEntry::UDS_SIZE, info.size());
        entry.fastInsert(KIO::UDSEntry::UDS_MODIFICATION_TIME, info.lastModified().toSecsSinceEpoch());
        return entry;
    }

    QSet<QString> m_foreign;
    QDeadlineTimer m_foreignExpiry{0};
};
}

extern "C" Q_DECL_EXPORT int kdemain(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kio_opus_applications"));
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("opus-file-manager"));
    if (argc != 4) {
        fprintf(stderr, "Usage: kio_opus_applications protocol domain-socket1 domain-socket2\n");
        return -1;
    }
    ApplicationsWorker worker(argv[2], argv[3]);
    worker.dispatchLoop();
    return 0;
}

#include "applicationsworker.moc"
