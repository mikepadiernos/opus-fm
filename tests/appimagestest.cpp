// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimagemanager.h"
#include "appimageupdate.h"
#include "appimageupdater.h"
#include "apppackages.h"
#include "settings.h"

#include <KDesktopFile>

#include <QCryptographicHash>
#include <QFile>
#include <QHostAddress>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

using namespace Qt::StringLiterals;
using Status = AppImageUpdater::Check::Status;

namespace
{
template<typename T>
void put(QByteArray &data, qsizetype offset, T value, bool bigEndian)
{
    if (data.size() < offset + qsizetype(sizeof(T))) {
        data.resize(offset + qsizetype(sizeof(T)), '\0');
    }
    auto *bytes = reinterpret_cast<uchar *>(data.data() + offset);
    if (bigEndian) {
        qToBigEndian(value, bytes);
    } else {
        qToLittleEndian(value, bytes);
    }
}

/// A minimal ELF file, typed as an AppImage, with a .upd_info section holding @p information.
QByteArray elfWithUpdateInformation(const QByteArray &information, bool is64 = true, bool bigEndian = false)
{
    const QByteArray names = QByteArray("\0.shstrtab\0.upd_info\0", 21);
    QByteArray section = information;
    section.append(QByteArray(1024 - information.size(), '\0'));
    QByteArray data(is64 ? 64 : 52, '\0');
    data[0] = 0x7f;
    data[1] = 'E';
    data[2] = 'L';
    data[3] = 'F';
    data[4] = is64 ? 2 : 1;
    data[5] = bigEndian ? 2 : 1;
    data[8] = 'A';
    data[9] = 'I';
    data[10] = 2;
    const qsizetype namesOffset = data.size();
    data.append(names);
    const qsizetype sectionOffset = data.size();
    data.append(section);
    const qsizetype tableOffset = data.size();
    const int entrySize = is64 ? 64 : 40;
    data.append(QByteArray(entrySize * 3, '\0'));
    const auto entry = [&](int index, quint32 name, quint64 offset, quint64 size) {
        const qsizetype base = tableOffset + index * entrySize;
        put<quint32>(data, base, name, bigEndian);
        if (is64) {
            put<quint64>(data, base + 24, offset, bigEndian);
            put<quint64>(data, base + 32, size, bigEndian);
        } else {
            put<quint32>(data, base + 16, quint32(offset), bigEndian);
            put<quint32>(data, base + 20, quint32(size), bigEndian);
        }
    };
    entry(1, 1, quint64(namesOffset), quint64(names.size()));
    entry(2, 11, quint64(sectionOffset), quint64(section.size()));
    if (is64) {
        put<quint64>(data, 0x28, quint64(tableOffset), bigEndian);
        put<quint16>(data, 0x3A, quint16(entrySize), bigEndian);
        put<quint16>(data, 0x3C, 3, bigEndian);
        put<quint16>(data, 0x3E, 1, bigEndian);
    } else {
        put<quint32>(data, 0x20, quint32(tableOffset), bigEndian);
        put<quint16>(data, 0x2E, quint16(entrySize), bigEndian);
        put<quint16>(data, 0x30, 3, bigEndian);
        put<quint16>(data, 0x32, 1, bigEndian);
    }
    return data;
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QByteArray sha1(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex();
}

/// Serves fixed bodies by path over HTTP/1.1.
class HttpServer : public QObject
{
public:
    QHash<QByteArray, QByteArray> bodies;

    HttpServer()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                    m_buffers[socket] += socket->readAll();
                    const qsizetype end = m_buffers[socket].indexOf("\r\n\r\n");
                    if (end < 0) {
                        return;
                    }
                    const QByteArray path = m_buffers.take(socket).split(' ').value(1);
                    QByteArray response;
                    if (bodies.contains(path)) {
                        const QByteArray body = bodies.value(path);
                        response = "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: " + QByteArray::number(body.size())
                            + "\r\nConnection: close\r\n\r\n" + body;
                    } else {
                        response = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
                    }
                    socket->write(response);
                    socket->disconnectFromHost();
                });
                // A later socket can reuse this address, so it must not inherit this request.
                connect(socket, &QObject::destroyed, this, [this, socket] {
                    m_buffers.remove(socket);
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    bool listen()
    {
        return m_server.listen(QHostAddress::LocalHost);
    }

    QByteArray url(const QByteArray &path) const
    {
        return "http://127.0.0.1:" + QByteArray::number(m_server.serverPort()) + path;
    }

private:
    QTcpServer m_server;
    QHash<QTcpSocket *, QByteArray> m_buffers;
};

AppPackages::Locations locationsIn(const QTemporaryDir &dir)
{
    return {dir.filePath(u"flatpak"_s), dir.filePath(u"system-flatpak"_s), dir.filePath(u"snap"_s), dir.filePath(u"applications"_s), dir.filePath(u"icons"_s)};
}
}

class AppImagesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // Separate worker processes can't outlive the test, unlike worker threads.
        qputenv("KIO_ENABLE_WORKER_THREADS", "0");
        QStandardPaths::setTestModeEnabled(true);
    }

    void readsTheUpdateInformationSection_data()
    {
        QTest::addColumn<bool>("is64");
        QTest::addColumn<bool>("bigEndian");
        QTest::newRow("64-bit little-endian") << true << false;
        QTest::newRow("32-bit little-endian") << false << false;
        QTest::newRow("64-bit big-endian") << true << true;
    }

    void readsTheUpdateInformationSection()
    {
        QFETCH(bool, is64);
        QFETCH(bool, bigEndian);
        QTemporaryDir dir;
        const QString path = dir.filePath(u"App.AppImage"_s);
        QVERIFY(writeFile(path, elfWithUpdateInformation("gh-releases-zsync|owner|repo|latest|App-*x86_64.AppImage.zsync", is64, bigEndian)));
        QCOMPARE(AppImageUpdate::readUpdateInformation(path), u"gh-releases-zsync|owner|repo|latest|App-*x86_64.AppImage.zsync"_s);
    }

    void readsType1AndMissingInformation()
    {
        QTemporaryDir dir;
        QByteArray type1(40000, '\0');
        type1.replace(0,
                      11,
                      QByteArray("\x7f"
                                 "ELF\2\1\1\0AI\1",
                                 11));
        type1.replace(33651, 22, "zsync|https://e.x/a.zs");
        QVERIFY(writeFile(dir.filePath(u"type1"_s), type1));
        QCOMPARE(AppImageUpdate::readUpdateInformation(dir.filePath(u"type1"_s)), u"zsync|https://e.x/a.zs"_s);
        QVERIFY(writeFile(dir.filePath(u"plain"_s), "not an elf file"));
        QVERIFY(AppImageUpdate::readUpdateInformation(dir.filePath(u"plain"_s)).isEmpty());
        QVERIFY(AppImageUpdate::readUpdateInformation(dir.filePath(u"missing"_s)).isEmpty());
        // A corrupt section table is ignored rather than read past the file.
        QByteArray corrupt = elfWithUpdateInformation("zsync|https://e.x/a.zs");
        put<quint64>(corrupt, 0x28, 0xFFFFFFFFFFull, false);
        QVERIFY(writeFile(dir.filePath(u"corrupt"_s), corrupt));
        QVERIFY(AppImageUpdate::readUpdateInformation(dir.filePath(u"corrupt"_s)).isEmpty());
    }

    void parsesUpdateInformation()
    {
        using Transport = AppImageUpdate::UpdateInformation::Transport;
        QCOMPARE(AppImageUpdate::parseUpdateInformation(QString()).transport, Transport::None);
        const auto zsync = AppImageUpdate::parseUpdateInformation(u"zsync|https://download.example/App-latest.AppImage.zsync"_s);
        QCOMPARE(zsync.transport, Transport::Zsync);
        QCOMPARE(zsync.zsyncUrl, QUrl(u"https://download.example/App-latest.AppImage.zsync"_s));
        const auto github = AppImageUpdate::parseUpdateInformation(u"gh-releases-zsync|probonopd|Etcher|latest|Etcher-*x86_64.AppImage.zsync"_s);
        QCOMPARE(github.transport, Transport::GitHubReleases);
        QCOMPARE(github.owner, u"probonopd"_s);
        QCOMPARE(github.pattern, u"Etcher-*x86_64.AppImage.zsync"_s);
        QCOMPARE(AppImageUpdate::parseUpdateInformation(u"pling-v1-zsync|123|*.zsync"_s).transport, Transport::Unsupported);
        QCOMPARE(AppImageUpdate::parseUpdateInformation(u"zsync|file:///etc/passwd"_s).transport, Transport::Unsupported);
        QCOMPARE(AppImageUpdate::parseUpdateInformation(u"gh-releases-zsync|../x|repo|latest|*.zsync"_s).transport, Transport::Unsupported);

        QCOMPARE(AppImageUpdate::gitHubReleaseUrl(github), QUrl(u"https://api.github.com/repos/probonopd/Etcher/releases/latest"_s));
        auto tagged = github;
        tagged.release = u"v1.2"_s;
        QCOMPARE(AppImageUpdate::gitHubReleaseUrl(tagged), QUrl(u"https://api.github.com/repos/probonopd/Etcher/releases/tags/v1.2"_s));
        tagged.release = u"latest-pre"_s;
        QCOMPARE(AppImageUpdate::gitHubReleaseUrl(tagged, QUrl(u"http://127.0.0.1:9/api/"_s)),
                 QUrl(u"http://127.0.0.1:9/api/repos/probonopd/Etcher/releases"_s));
    }

    void findsTheControlFileInGitHubReleases()
    {
        auto information = AppImageUpdate::parseUpdateInformation(u"gh-releases-zsync|o|r|latest|App-*.AppImage.zsync"_s);
        const QByteArray latest =
            "{\"assets\": ["
            "{\"name\": \"App-2-x86_64.AppImage\", \"browser_download_url\": \"https://github.com/o/r/releases/download/2/App-2-x86_64.AppImage\"},"
            "{\"name\": \"App-2-x86_64.AppImage.zsync\", \"browser_download_url\": "
            "\"https://github.com/o/r/releases/download/2/App-2-x86_64.AppImage.zsync\"}]}";
        QCOMPARE(AppImageUpdate::zsyncUrlFromGitHub(latest, information), QUrl(u"https://github.com/o/r/releases/download/2/App-2-x86_64.AppImage.zsync"_s));
        const QByteArray list =
            "[{\"draft\": true, \"prerelease\": true, \"assets\": [{\"name\": \"App-4.AppImage.zsync\", \"browser_download_url\": \"https://e.x/4\"}]},"
            "{\"prerelease\": false, \"assets\": [{\"name\": \"App-3.AppImage.zsync\", \"browser_download_url\": \"https://e.x/3\"}]},"
            "{\"prerelease\": true, \"assets\": [{\"name\": \"App-3b.AppImage.zsync\", \"browser_download_url\": \"https://e.x/3b\"}]}]";
        information.release = u"latest-all"_s;
        QCOMPARE(AppImageUpdate::zsyncUrlFromGitHub(list, information), QUrl(u"https://e.x/3"_s));
        information.release = u"latest-pre"_s;
        QCOMPARE(AppImageUpdate::zsyncUrlFromGitHub(list, information), QUrl(u"https://e.x/3b"_s));
        QVERIFY(
            AppImageUpdate::zsyncUrlFromGitHub("{\"assets\": [{\"name\": \"App-1.AppImage.zsync\", \"browser_download_url\": \"http://e.x/1\"}]}", information)
                .isEmpty());
    }

    void readsZsyncHeaders()
    {
        const QByteArray control =
            "zsync: 0.6.2\nFilename: App-2-x86_64.AppImage\nMTime: Tue, 01 Dec 2026 00:00:00 +0000\nBlocksize: 2048\n"
            "Length: 1234\nHash-Lengths: 2,2,5\nURL: App-2-x86_64.AppImage\nSHA-1: 0123456789ABCDEF0123456789abcdef01234567\n\n"
            "\x01\x02"
            "binary";
        const auto header = AppImageUpdate::parseZsyncHeader(control, QUrl(u"https://e.x/releases/App.zsync"_s));
        QVERIFY(header.isValid());
        QCOMPARE(header.fileName, u"App-2-x86_64.AppImage"_s);
        QCOMPARE(header.length, 1234);
        QCOMPARE(header.sha1, QByteArray("0123456789abcdef0123456789abcdef01234567"));
        QCOMPARE(header.url, QUrl(u"https://e.x/releases/App-2-x86_64.AppImage"_s));
        QVERIFY(!AppImageUpdate::parseZsyncHeader("Filename: x\nURL: file:///etc/shadow\nSHA-1: 0123456789abcdef0123456789abcdef01234567\n\n",
                                                  QUrl(u"https://e.x/a"_s))
                     .isValid());
        QVERIFY(!AppImageUpdate::parseZsyncHeader("Filename: ../../x\nURL: x\nSHA-1: nothex\n\n", QUrl(u"https://e.x/a"_s)).isValid());
        QCOMPARE(AppImageUpdate::parseZsyncHeader("Filename: ../../evil\n\n", QUrl(u"https://e.x/a"_s)).fileName, u"evil"_s);
    }

    void checksAndInstallsUpdates()
    {
        HttpServer server;
        QVERIFY(server.listen());
        QTemporaryDir dir;
        const AppPackages::Locations locations = locationsIn(dir);
        const QString appImage = dir.filePath(u"App-1-x86_64.AppImage"_s);
        const QByteArray current = elfWithUpdateInformation("zsync|" + server.url("/App.zsync"));
        QVERIFY(writeFile(appImage, current));
        QVERIFY(QFile::setPermissions(appImage, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(AppPackages::writeIntegration(appImage, {}, {}, locations).isEmpty());
        const QByteArray next = "the second version";
        server.bodies.insert("/App-2-x86_64.AppImage", next);
        server.bodies.insert("/App.zsync",
                             "zsync: 0.6.2\nFilename: App-2-x86_64.AppImage\nLength: " + QByteArray::number(next.size())
                                 + "\nURL: App-2-x86_64.AppImage\nSHA-1: " + sha1(next) + "\n\n");

        AppImageUpdater updater(locations);
        QSignalSpy checked(&updater, &AppImageUpdater::checked);
        updater.check(appImage);
        QVERIFY(checked.wait(20000));
        const auto check = checked.first().at(1).value<AppImageUpdater::Check>();
        QCOMPARE(check.status, Status::Available);
        QCOMPARE(check.target.fileName, u"App-2-x86_64.AppImage"_s);

        QSignalSpy updated(&updater, &AppImageUpdater::updated);
        updater.update(appImage, check);
        QVERIFY(updated.wait(20000));
        QCOMPARE(updated.first().at(2).toString(), QString());
        const QString newPath = dir.filePath(u"App-2-x86_64.AppImage"_s);
        QCOMPARE(updated.first().at(1).toString(), newPath);
        QFile updatedFile(newPath);
        QVERIFY(updatedFile.open(QIODevice::ReadOnly));
        QCOMPARE(updatedFile.readAll(), next);
        QVERIFY(QFileInfo(newPath).isExecutable());
        QVERIFY(!QFile::exists(appImage));
        // The menu entry follows the AppImage to its new name.
        QVERIFY(AppPackages::integrationFiles(appImage, locations).isEmpty());
        const QStringList entries = AppPackages::integrationFiles(newPath, locations);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(KDesktopFile(entries.first()).desktopGroup().readEntry("X-AppImage-Path"), newPath);
        QVERIFY(KDesktopFile(entries.first()).desktopGroup().readEntry("Exec").contains(newPath));
        QCOMPARE(AppPackages::integratedAppImages(locations), QStringList{newPath});
    }

    void refusesDownloadsThatDontMatch()
    {
        HttpServer server;
        QVERIFY(server.listen());
        QTemporaryDir dir;
        const QString appImage = dir.filePath(u"App.AppImage"_s);
        const QByteArray current = elfWithUpdateInformation("zsync|" + server.url("/App.zsync"));
        QVERIFY(writeFile(appImage, current));
        server.bodies.insert("/App-2.AppImage", "tampered");
        server.bodies.insert("/App.zsync", "Filename: App-2.AppImage\nURL: App-2.AppImage\nSHA-1: " + sha1("expected") + "\n\n");
        AppImageUpdater updater(locationsIn(dir));
        QSignalSpy checked(&updater, &AppImageUpdater::checked);
        updater.check(appImage);
        QVERIFY(checked.wait(20000));
        QSignalSpy updated(&updater, &AppImageUpdater::updated);
        updater.update(appImage, checked.first().at(1).value<AppImageUpdater::Check>());
        QVERIFY(updated.wait(20000));
        QVERIFY(!updated.first().at(2).toString().isEmpty());
        QVERIFY(updated.first().at(1).toString().isEmpty());
        QFile original(appImage);
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), current);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden), QStringList{u"App.AppImage"_s});

        // An AppImage that already is the published version is up to date.
        server.bodies.insert("/App.zsync", "Filename: App.AppImage\nURL: App.AppImage\nSHA-1: " + sha1(current) + "\n\n");
        checked.clear();
        updater.check(appImage);
        QVERIFY(checked.wait(20000));
        QCOMPARE(checked.first().at(1).value<AppImageUpdater::Check>().status, Status::UpToDate);
    }

    void reportsAppImagesWithoutUpdates()
    {
        QTemporaryDir dir;
        const QString appImage = dir.filePath(u"Plain.AppImage"_s);
        QVERIFY(writeFile(appImage, elfWithUpdateInformation("")));
        AppImageUpdater updater(locationsIn(dir));
        QSignalSpy checked(&updater, &AppImageUpdater::checked);
        updater.check(appImage);
        QCOMPARE(checked.size(), 1);
        const auto check = checked.first().at(1).value<AppImageUpdater::Check>();
        QCOMPARE(check.status, Status::NoUpdateInformation);
        QVERIFY(!AppImageUpdater::statusText(check).isEmpty());
    }

    void managesTheAppImagesFolder()
    {
        QTemporaryDir dir;
        const QString folder = dir.filePath(u"Applications"_s);
        const QString downloads = dir.filePath(u"Downloads"_s);
        QVERIFY(QDir().mkpath(downloads));
        const QString appImage = downloads + u"/Tool.AppImage"_s;
        QVERIFY(writeFile(appImage, "tool"));
        QCOMPARE(AppImageManager::integrationTarget(appImage, folder), folder + u"/Tool.AppImage"_s);
        QVERIFY(QDir().mkpath(folder));
        QVERIFY(writeFile(folder + u"/Tool.AppImage"_s, "older"));
        QCOMPARE(AppImageManager::integrationTarget(appImage, folder), folder + u"/Tool (1).AppImage"_s);
        QVERIFY(AppImageManager::integrationTarget(folder + u"/Tool.AppImage"_s, folder + u"/"_s).isEmpty());

        QVERIFY(!QFileInfo(appImage).isExecutable());
        QCOMPARE(AppImageManager::makeExecutable(appImage), QString());
        QVERIFY(QFileInfo(appImage).isExecutable());
        QVERIFY(!AppImageManager::makeExecutable(dir.filePath(u"missing"_s)).isEmpty());

        const QString target = AppImageManager::integrationTarget(appImage, folder);
        QCOMPARE(AppImageManager::move(appImage, target), QString());
        QVERIFY(!QFile::exists(appImage));
        QVERIFY(QFileInfo(target).isExecutable());
        QVERIFY(!AppImageManager::move(target, folder + u"/Tool.AppImage"_s).isEmpty());

        Settings::setAppImageFolder(QUrl());
        QCOMPARE(AppImageManager::folder(), QDir::home().filePath(u"Applications"_s));
        Settings::setAppImageFolder(QUrl::fromLocalFile(folder));
        QCOMPARE(AppImageManager::folder(), folder);
        Settings::setAppImageFolder(QUrl(u"sftp://host/apps"_s));
        QCOMPARE(AppImageManager::folder(), AppImageManager::defaultFolder());
        Settings::self()->setDefaults();
    }
};

QTEST_GUILESS_MAIN(AppImagesTest)

#include "appimagestest.moc"
