// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadmanager.h"
#include "downloadsettings.h"
#include "settings.h"
#include "streamdownloadjob.h"

#include <KConfigGroup>
#include <KCoreConfigSkeleton>

#include <QDebug>
#include <QFile>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
/// A minimal HTTP/1.1 server that serves one body, honouring Range requests.
class HttpServer : public QObject
{
public:
    QByteArray body;
    bool ranges = true;
    QList<QByteArray> requests;

    HttpServer()
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = m_server.nextPendingConnection()) {
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                    serve(socket);
                });
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            }
        });
    }

    bool listen()
    {
        return m_server.listen(QHostAddress::LocalHost);
    }

    QUrl url(const QString &path) const
    {
        return QUrl(u"http://127.0.0.1:%1%2"_s.arg(m_server.serverPort()).arg(path));
    }

    /// The value of a header in the last request, or an empty array.
    QByteArray lastHeader(const QByteArray &name) const
    {
        if (requests.isEmpty()) {
            return {};
        }
        const QList<QByteArray> lines = requests.last().split('\n');
        for (const QByteArray &line : lines) {
            const qsizetype colon = line.indexOf(':');
            if (colon > 0 && line.left(colon).trimmed().compare(name, Qt::CaseInsensitive) == 0) {
                return line.mid(colon + 1).trimmed();
            }
        }
        return {};
    }

private:
    void serve(QTcpSocket *socket)
    {
        QByteArray &buffer = m_buffers[socket];
        buffer += socket->readAll();
        const qsizetype end = buffer.indexOf("\r\n\r\n");
        if (end < 0) {
            return;
        }
        const QByteArray request = buffer.left(end);
        buffer.remove(0, end + 4);
        requests.append(request);
        const QByteArray path = request.split(' ').value(1);
        QByteArray response;
        if (path.startsWith("/missing")) {
            response = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        } else {
            static const QRegularExpression range(u"bytes=(\\d+)-"_s);
            const auto match = range.match(QString::fromLatin1(lastHeader("Range")));
            const qint64 offset = ranges && match.hasMatch() ? match.captured(1).toLongLong() : 0;
            const QByteArray part = body.mid(offset);
            response = offset > 0 ? "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes " + QByteArray::number(offset) + '-'
                    + QByteArray::number(body.size() - 1) + '/' + QByteArray::number(body.size()) + "\r\n"
                                  : QByteArray("HTTP/1.1 200 OK\r\n");
            response += "Content-Type: application/octet-stream\r\nContent-Length: " + QByteArray::number(part.size()) + "\r\n";
            if (ranges) {
                response += "Accept-Ranges: bytes\r\n";
            }
            response += "Connection: close\r\n\r\n" + part;
        }
        socket->write(response);
        socket->disconnectFromHost();
    }

    QTcpServer m_server;
    QHash<QTcpSocket *, QByteArray> m_buffers;
};

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QByteArray sampleBody()
{
    QByteArray body;
    for (int i = 0; i < 20000; ++i) {
        body += char('a' + i % 26);
    }
    return body;
}

bool waitForState(DownloadManager &manager, const QString &id, State state)
{
    const bool reached = QTest::qWaitFor(
        [&] {
            return manager.download(id).state == state;
        },
        20000);
    if (!reached) {
        qWarning() << "Download state" << int(manager.download(id).state) << "error:" << manager.download(id).error;
    }
    return reached;
}
}

class DownloadManagerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
    }

    void init()
    {
        m_config = KSharedConfig::openConfig(m_dir.filePath(u"state-%1"_s.arg(++m_counter)), KConfig::SimpleConfig);
        m_folder = m_dir.filePath(u"downloads-%1"_s.arg(m_counter));
    }

    void downloadsLocalFilesThroughKio()
    {
        const QString source = m_dir.filePath(u"source.bin"_s);
        QVERIFY(writeFile(source, sampleBody()));
        DownloadManager manager(m_config);
        QSignalSpy finished(&manager, &DownloadManager::finished);
        const QString id = manager.add({QUrl::fromLocalFile(source), DownloadLinks::Kind::File, {}, {}}, QUrl::fromLocalFile(m_folder), {});
        QVERIFY(!id.isEmpty());
        QVERIFY(waitForState(manager, id, State::Completed));
        QCOMPARE(finished.size(), 1);
        QCOMPARE(readFile(m_folder + u"/source.bin"_s), sampleBody());
        QCOMPARE(manager.download(id).receivedBytes, sampleBody().size());
        QVERIFY(manager.download(id).finished.isValid());
    }

    void downloadsOverHttpWithRequestHeaders()
    {
        HttpServer server;
        server.body = sampleBody();
        QVERIFY(server.listen());
        DownloadManager manager(m_config);
        DownloadLinks::Link link{server.url(u"/files/data.bin"_s), DownloadLinks::Kind::File, {}, {}};
        link.headers = {{u"User-Agent"_s, u"OpusTest/1.0"_s},
                        {u"Referer"_s, u"https://referrer.example/"_s},
                        {u"Cookie"_s, u"session=42"_s},
                        {u"X-Custom"_s, u"value"_s}};
        const QString id = manager.add(link, QUrl::fromLocalFile(m_folder), {});
        QVERIFY(waitForState(manager, id, State::Completed));
        QCOMPARE(readFile(m_folder + u"/data.bin"_s), sampleBody());
        QCOMPARE(server.lastHeader("User-Agent"), QByteArray("OpusTest/1.0"));
        QCOMPARE(server.lastHeader("Referer"), QByteArray("https://referrer.example/"));
        QVERIFY2(server.lastHeader("Cookie").contains("session=42"), server.requests.last().constData());
        QCOMPARE(server.lastHeader("X-Custom"), QByteArray("value"));
    }

    void resumesFromThePartialFile()
    {
        HttpServer server;
        server.body = sampleBody();
        QVERIFY(server.listen());
        QVERIFY(QDir().mkpath(m_folder));
        // A partial file left by an earlier, interrupted attempt.
        QVERIFY(writeFile(m_folder + u"/data.bin.part"_s, sampleBody().left(7000)));
        DownloadManager manager(m_config);
        // The partial file belongs to this download, so add it paused under that name.
        const QString id =
            manager.add({server.url(u"/data.bin"_s), DownloadLinks::Kind::File, u"other.bin"_s, {}}, QUrl::fromLocalFile(m_folder), {.start = false});
        QCOMPARE(manager.download(id).fileName, u"other.bin"_s);
        QVERIFY(QFile::rename(m_folder + u"/data.bin.part"_s, m_folder + u"/other.bin.part"_s));
        QVERIFY(manager.resume(id));
        QVERIFY(waitForState(manager, id, State::Completed));
        QCOMPARE(server.lastHeader("Range"), QByteArray("bytes=7000-"));
        QCOMPARE(readFile(m_folder + u"/other.bin"_s), sampleBody());
        QVERIFY(!QFile::exists(m_folder + u"/other.bin.part"_s));
    }

    void restartsWhenTheServerIgnoresRanges()
    {
        HttpServer server;
        server.body = sampleBody();
        server.ranges = false;
        QVERIFY(server.listen());
        QVERIFY(QDir().mkpath(m_folder));
        DownloadManager manager(m_config);
        const QString id = manager.add({server.url(u"/r.bin"_s), DownloadLinks::Kind::File, {}, {}}, QUrl::fromLocalFile(m_folder), {.start = false});
        QVERIFY(writeFile(m_folder + u"/r.bin.part"_s, QByteArray(5000, 'X')));
        QVERIFY(manager.resume(id));
        QVERIFY(QTest::qWaitFor(
            [&] {
                const State state = manager.download(id).state;
                return state == State::Completed || state == State::Failed;
            },
            20000));
        // Either KIO starts over, or it reports the failure; it must never append the whole body to the partial file.
        if (manager.download(id).state == State::Completed) {
            QCOMPARE(readFile(m_folder + u"/r.bin"_s), sampleBody());
        } else {
            QVERIFY(!manager.download(id).error.isEmpty());
        }
    }

    void reportsFailuresAndRetriesWithANewAddress()
    {
        HttpServer server;
        server.body = sampleBody();
        QVERIFY(server.listen());
        DownloadManager manager(m_config);
        const QString id = manager.add({server.url(u"/missing/gone.bin"_s), DownloadLinks::Kind::File, {}, {}}, QUrl::fromLocalFile(m_folder), {});
        QVERIFY(waitForState(manager, id, State::Failed));
        QVERIFY(!manager.download(id).error.isEmpty());
        QVERIFY(manager.changeAddress(id, server.url(u"/found.bin"_s)));
        QVERIFY(waitForState(manager, id, State::Completed));
        QCOMPARE(readFile(m_folder + u"/gone.bin"_s), sampleBody());
        QVERIFY(!manager.changeAddress(id, server.url(u"/again.bin"_s)));
        QVERIFY(!manager.changeAddress(id, QUrl(u"magnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a"_s)));
    }

    void choosesUniqueNamesAndCategoryFolders()
    {
        QVERIFY(QDir().mkpath(m_folder));
        QVERIFY(writeFile(m_folder + u"/a.zip"_s, "existing"));
        DownloadManager manager(m_config);
        const DownloadLinks::Link link{QUrl(u"https://example.com/a.zip"_s), DownloadLinks::Kind::File, {}, {}};
        const QString first = manager.add(link, QUrl::fromLocalFile(m_folder), {.start = false});
        const QString second = manager.add(link, QUrl::fromLocalFile(m_folder + u"/"_s), {.start = false});
        QCOMPARE(manager.download(first).fileName, u"a (1).zip"_s);
        QCOMPARE(manager.download(second).fileName, u"a (2).zip"_s);
        QCOMPARE(manager.download(first).category, DownloadCategories::Category::Archive);
        const QString sorted = manager.add(link, QUrl::fromLocalFile(m_folder), {.categoryFolders = true, .start = false});
        QCOMPARE(manager.download(sorted).folder, QUrl::fromLocalFile(m_folder + u"/"_s + DownloadCategories::name(DownloadCategories::Category::Archive)));
        QCOMPARE(manager.download(sorted).fileName, u"a.zip"_s);
        QCOMPARE(manager.download(sorted).state, State::Paused);
    }

    void pausesQueuedDownloadsAndRemovesPartialFiles()
    {
        const QString source = m_dir.filePath(u"queued.bin"_s);
        QVERIFY(writeFile(source, sampleBody()));
        DownloadManager manager(m_config);
        manager.setConcurrency(1);
        const QString first = manager.add({QUrl::fromLocalFile(source), DownloadLinks::Kind::File, u"first.bin"_s, {}}, QUrl::fromLocalFile(m_folder), {});
        const QString second = manager.add({QUrl::fromLocalFile(source), DownloadLinks::Kind::File, u"second.bin"_s, {}}, QUrl::fromLocalFile(m_folder), {});
        QCOMPARE(manager.download(second).state, State::Queued);
        QCOMPARE(manager.activeCount(), 2);
        QVERIFY(manager.pause(second));
        QCOMPARE(manager.download(second).state, State::Paused);
        QVERIFY(!manager.pause(second));
        QVERIFY(waitForState(manager, first, State::Completed));
        QTest::qWait(100);
        QCOMPARE(manager.download(second).state, State::Paused);
        QVERIFY(!QFile::exists(m_folder + u"/second.bin"_s));

        QVERIFY(writeFile(m_folder + u"/second.bin.part"_s, "partial"));
        QSignalSpy removed(&manager, &DownloadManager::removed);
        QVERIFY(manager.remove(second, true));
        QCOMPARE(removed.size(), 1);
        QVERIFY(!QFile::exists(m_folder + u"/second.bin.part"_s));
        // Removing a completed download keeps its file.
        QVERIFY(manager.remove(first, true));
        QVERIFY(QFile::exists(m_folder + u"/first.bin"_s));
        QVERIFY(manager.downloads().isEmpty());
    }

    void savesAndRestoresTheListWithoutSecrets()
    {
        {
            DownloadManager manager(m_config);
            DownloadLinks::Link link{QUrl(u"https://user:secret@example.com/file.iso?token=abc"_s), DownloadLinks::Kind::File, {}, {}};
            link.headers = {{u"Cookie"_s, u"session=42"_s}};
            QVERIFY(!manager.add(link, QUrl::fromLocalFile(m_folder), {.start = false}).isEmpty());
        }
        const QByteArray saved = KConfigGroup(m_config, u"Downloads"_s).readEntry("Entries", QByteArray());
        QVERIFY(!saved.contains("secret"));
        QVERIFY(!saved.contains("session"));
        QVERIFY(saved.contains("token=abc"));

        // A download that was running when Plasma Opus quit is restored paused.
        QJsonArray entries = QJsonDocument::fromJson(saved).array();
        QJsonObject entry = entries.first().toObject();
        entry[u"state"_s] = u"running"_s;
        entries.replace(0, entry);
        entries.append(QJsonObject{{u"id"_s, u"bad"_s}, {u"url"_s, u"https://example.com/x"_s}, {u"folder"_s, m_folder}, {u"fileName"_s, u"../escape"_s}});
        KConfigGroup(m_config, u"Downloads"_s).writeEntry("Entries", QJsonDocument(entries).toJson(QJsonDocument::Compact));
        QVERIFY(QDir().mkpath(m_folder));
        QVERIFY(writeFile(m_folder + u"/file.iso.part"_s, QByteArray(1234, 'x')));

        DownloadManager restored(m_config);
        QCOMPARE(restored.downloads().size(), 1);
        const DownloadManager::Download download = restored.downloads().first();
        QCOMPARE(download.state, State::Paused);
        QCOMPARE(download.link.url, QUrl(u"https://user@example.com/file.iso?token=abc"_s));
        QVERIFY(download.link.headers.isEmpty());
        QCOMPARE(download.fileName, u"file.iso"_s);
        QCOMPARE(download.receivedBytes, 1234);
        QCOMPARE(download.category, DownloadCategories::Category::Program);
    }

    void handsMagnetLinksToTheBitTorrentClient()
    {
        DownloadManager manager(m_config);
        QList<QUrl> opened;
        QString failure = u"No client"_s;
        manager.setHandOff([&](const QUrl &url) {
            opened.append(url);
            return failure;
        });
        const QUrl magnet(u"magnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a&dn=Distro"_s);
        const QString id = manager.add({magnet, DownloadLinks::Kind::Magnet, {}, {}}, QUrl::fromLocalFile(m_folder), {});
        QCOMPARE(opened, QList<QUrl>({magnet}));
        QCOMPARE(manager.download(id).state, State::Failed);
        QCOMPARE(manager.download(id).error, u"No client"_s);
        QCOMPARE(manager.download(id).fileName, u"Distro"_s);
        QCOMPARE(manager.download(id).category, DownloadCategories::Category::Torrent);
        failure.clear();
        QVERIFY(manager.resume(id));
        QCOMPARE(manager.download(id).state, State::HandedOff);
        QVERIFY(!manager.pause(id));
        manager.clearCompleted();
        QVERIFY(manager.downloads().isEmpty());
    }

    void downloadsStreamsWithYtDlp()
    {
        const QString script = m_dir.filePath(u"fake-yt-dlp"_s);
        QVERIFY(writeFile(script,
                          "#!/bin/sh\n"
                          "folder=; output=; header=\n"
                          "while [ $# -gt 0 ]; do\n"
                          "  case \"$1\" in --paths) folder=$2; shift;; --output) output=$2; shift;; --add-header) header=$2; shift;; esac\n"
                          "  shift\n"
                          "done\n"
                          "[ \"$header\" = 'Referer:https://r.example/' ] || { echo 'ERROR: missing header'; exit 2; }\n"
                          "name=$(printf '%s' \"$output\" | sed 's/[.]%(ext)s$/.mp4/')\n"
                          "echo 'opusfm-progress 50 100 10.5'\n"
                          "printf data > \"$folder/$name\"\n"
                          "echo 'opusfm-progress 100 100 NA'\n"
                          "echo \"opusfm-file $folder/$name\"\n"));
        QVERIFY(QFile::setPermissions(script, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        DownloadManager manager(m_config);
        manager.setStreamProgram(script);
        DownloadLinks::Link link{QUrl(u"https://cdn.example/live/master.m3u8"_s), DownloadLinks::Kind::Stream, {}, {}};
        link.headers = {{u"Referer"_s, u"https://r.example/"_s}};
        const QString id = manager.add(link, QUrl::fromLocalFile(m_folder), {});
        QCOMPARE(manager.download(id).fileName, u"master"_s);
        QCOMPARE(manager.download(id).category, DownloadCategories::Category::Video);
        QVERIFY(waitForState(manager, id, State::Completed));
        QCOMPARE(manager.download(id).fileName, u"master.mp4"_s);
        QCOMPARE(readFile(m_folder + u"/master.mp4"_s), QByteArray("data"));

        // Without the header, the fake yt-dlp fails like the real one does.
        const QString failed = manager.add({QUrl(u"https://cdn.example/other.m3u8"_s), DownloadLinks::Kind::Stream, {}, {}}, QUrl::fromLocalFile(m_folder), {});
        QVERIFY(waitForState(manager, failed, State::Failed));
        QCOMPARE(manager.download(failed).error, u"missing header"_s);

        manager.setStreamProgram(m_dir.filePath(u"no-such-program"_s));
        const QString missing =
            manager.add({QUrl(u"https://cdn.example/third.m3u8"_s), DownloadLinks::Kind::Stream, {}, {}}, QUrl::fromLocalFile(m_folder), {});
        QVERIFY(waitForState(manager, missing, State::Failed));
        QVERIFY(!manager.download(missing).error.isEmpty());
    }

    void buildsYtDlpArgumentsAndReadsItsOutput()
    {
        DownloadLinks::Link link{QUrl(u"https://cdn.example/a b.m3u8"_s), DownloadLinks::Kind::Stream, {}, {{u"Cookie"_s, u"c=1"_s}}};
        const QStringList arguments = StreamDownloadJob::arguments(link, u"/tmp/out"_s, u"100% real"_s);
        QCOMPARE(arguments.last(), u"https://cdn.example/a%20b.m3u8"_s);
        QCOMPARE(arguments.at(arguments.size() - 2), u"--"_s);
        QVERIFY(arguments.contains(u"100%% real.%(ext)s"_s));
        QCOMPARE(arguments.at(arguments.indexOf(u"--add-header"_s) + 1), u"Cookie:c=1"_s);
        QCOMPARE(arguments.at(arguments.indexOf(u"--paths"_s) + 1), u"/tmp/out"_s);

        const auto progress = StreamDownloadJob::parseProgress(u"opusfm-progress 12.5 NA 3.0"_s);
        QVERIFY(progress);
        QCOMPARE(progress->downloaded, 12);
        QCOMPARE(progress->total, -1);
        QCOMPARE(progress->speed, 3);
        QVERIFY(!StreamDownloadJob::parseProgress(u"[download] 10%"_s));
        QCOMPARE(StreamDownloadJob::filePathFrom(u"opusfm-file /tmp/out/a b.mp4"_s), u"/tmp/out/a b.mp4"_s);
        QVERIFY(StreamDownloadJob::filePathFrom(u"something else"_s).isEmpty());
    }

    void readsAndValidatesSettings()
    {
        Settings::self()->setDefaults();
        Settings::self()->save();
        QCOMPARE(DownloadSettings::current(), DownloadSettings::Values());
        QCOMPARE(DownloadSettings::folder({}), DownloadSettings::defaultFolder());
        // The schema's range is the one the window's spin box and DownloadSettings use.
        auto *concurrency = static_cast<KCoreConfigSkeleton::ItemInt *>(Settings::self()->findItem(u"DownloadConcurrency"_s));
        QVERIFY(concurrency);
        QCOMPARE(concurrency->minValue().toInt(), 1);
        QCOMPARE(concurrency->maxValue().toInt(), DownloadSettings::maximumConcurrency);

        const DownloadSettings::Values custom{QUrl(u"sftp://host/srv/My Downloads"_s), 5, true};
        DownloadSettings::apply(custom);
        // Saved under the keys the Downloads window has used since M33, so earlier values carry over.
        KConfigGroup group = KSharedConfig::openConfig()->group(u"Downloads"_s);
        QCOMPARE(group.readEntry("Concurrency", 0), 5);
        QVERIFY(group.readEntry("CategoryFolders", false));
        Settings::self()->load();
        QCOMPARE(DownloadSettings::current(), custom);
        QCOMPARE(DownloadSettings::folder(custom), QUrl(u"sftp://host/srv/My Downloads"_s));

        group.writeEntry("Concurrency", 500);
        group.writeEntry("Folder", u"not a url"_s);
        group.syncNow();
        Settings::self()->load();
        QCOMPARE(DownloadSettings::current().concurrency, DownloadSettings::maximumConcurrency);
        QVERIFY(DownloadSettings::current().folder.isEmpty());
        Settings::self()->setDefaults();
        Settings::self()->save();
    }

private:
    QTemporaryDir m_dir;
    KSharedConfig::Ptr m_config;
    QString m_folder;
    int m_counter = 0;
};

QTEST_GUILESS_MAIN(DownloadManagerTest)

#include "downloadmanagertest.moc"
