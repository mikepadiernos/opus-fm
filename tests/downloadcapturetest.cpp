// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadcapture.h"
#include "browserintegration.h"
#include "downloadlinks.h"
#include "settings.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using DownloadCapture::BrowserRequest;

namespace
{
DownloadCapture::Values takingOver()
{
    DownloadCapture::Values values;
    values.browserTakeover = true;
    values.categories = DownloadCapture::allCategories();
    return values;
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QString header(const DownloadLinks::Link &link, const QString &name)
{
    for (const DownloadLinks::Header &header : link.headers) {
        if (header.name.compare(name, Qt::CaseInsensitive) == 0) {
            return header.value;
        }
    }
    return {};
}
}

class DownloadCaptureTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void normalizesSites_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("site");
        QTest::newRow("plain") << u"example.org"_s << u"example.org"_s;
        QTest::newRow("www") << u"www.Example.org"_s << u"example.org"_s;
        QTest::newRow("address") << u"https://cdn.example.org/files/a.zip"_s << u"cdn.example.org"_s;
        QTest::newRow("path") << u"example.org/downloads"_s << u"example.org"_s;
        QTest::newRow("wildcard") << u"*.example.org"_s << u"example.org"_s;
        QTest::newRow("idn") << u"bücher.example"_s << u"xn--bcher-kva.example"_s;
        QTest::newRow("spaces") << u"not a site"_s << QString();
        QTest::newRow("empty") << QString() << QString();
        QTest::newRow("dots") << u".example.org."_s << QString();
    }

    void normalizesSites()
    {
        QFETCH(QString, text);
        QFETCH(QString, site);
        QCOMPARE(DownloadCapture::normalizedSite(text), site);
    }

    void matchesSites()
    {
        QVERIFY(DownloadCapture::siteMatches(u"example.org"_s, u"example.org"_s));
        QVERIFY(DownloadCapture::siteMatches(u"CDN.example.org"_s, u"example.org"_s));
        QVERIFY(!DownloadCapture::siteMatches(u"badexample.org"_s, u"example.org"_s));
        QVERIFY(!DownloadCapture::siteMatches(u"example.org"_s, QString()));
    }

    void decidesWhatToTakeOver()
    {
        DownloadCapture::Values values = takingOver();
        BrowserRequest video{QUrl(u"https://cdn.example.org/clip.mp4"_s), {}, {}, 50 * 1024 * 1024, QUrl(u"https://example.org/watch"_s), {}, {}};
        QVERIFY(DownloadCapture::shouldTakeOver(video, values));
        values.browserTakeover = false;
        QVERIFY(!DownloadCapture::shouldTakeOver(video, values));
        values = takingOver();

        // Only the chosen categories, judged by the browser's file name when it has one.
        values.categories = {u"archive"_s};
        QVERIFY(!DownloadCapture::shouldTakeOver(video, values));
        BrowserRequest named = video;
        named.fileName = u"clip.zip"_s;
        QVERIFY(DownloadCapture::shouldTakeOver(named, values));
        values.categories.clear();
        QVERIFY(!DownloadCapture::shouldTakeOver(named, values));
        values = takingOver();

        // The smallest size applies when the size is known.
        values.minimumSizeMiB = 100;
        QVERIFY(!DownloadCapture::shouldTakeOver(video, values));
        BrowserRequest unknownSize = video;
        unknownSize.size = -1;
        QVERIFY(DownloadCapture::shouldTakeOver(unknownSize, values));
        values = takingOver();

        // Excluded sites keep their downloads and those linked from their pages.
        values.excludedSites = {u"example.org"_s};
        QVERIFY(!DownloadCapture::shouldTakeOver(video, values));
        BrowserRequest elsewhere = video;
        elsewhere.url = QUrl(u"https://other.net/a.mp4"_s);
        QVERIFY(!DownloadCapture::shouldTakeOver(elsewhere, values));
        elsewhere.referrer = QUrl(u"https://other.net/"_s);
        QVERIFY(DownloadCapture::shouldTakeOver(elsewhere, values));
        values = takingOver();

        // Data, blob and local addresses can't be downloaded again.
        for (const QString &address : {u"blob:https://example.org/1234"_s, u"data:text/plain,hi"_s, u"file:///etc/passwd"_s}) {
            BrowserRequest other = video;
            other.url = QUrl(address);
            QVERIFY2(!DownloadCapture::shouldTakeOver(other, values), qPrintable(address));
        }
    }

    void readsAndWritesSettings()
    {
        DownloadCapture::Values values;
        values.browserTakeover = true;
        values.categories = {u"video"_s, u"archive"_s};
        values.minimumSizeMiB = 5;
        values.excludedSites = {u"example.org"_s};
        values.clipboard = true;
        values.clipboardMagnets = false;
        DownloadCapture::apply(values);
        QCOMPARE(DownloadCapture::current(), values);
        // Unknown categories and invalid sites from a hand-edited file are dropped.
        Settings::setBrowserCategories({u"video"_s, u"nonsense"_s, u"video"_s});
        Settings::setBrowserExcludedSites({u"https://www.Example.org/x"_s, u"not a site"_s});
        QCOMPARE(DownloadCapture::current().categories, QStringList{u"video"_s});
        QCOMPARE(DownloadCapture::current().excludedSites, QStringList{u"example.org"_s});
        Settings::self()->setDefaults();
        DownloadCapture::Values defaults;
        defaults.categories = DownloadCapture::allCategories();
        QCOMPARE(DownloadCapture::current(), defaults);
    }

    void writesLinksForDownloads()
    {
        const QByteArray json = DownloadCapture::linksJson({{QUrl(u"https://example.org/a b.zip"_s),
                                                             u"a b.zip"_s,
                                                             {},
                                                             -1,
                                                             QUrl(u"https://example.org/page"_s),
                                                             u"session=1; theme=dark"_s,
                                                             u"Mozilla/5.0 Test"_s},
                                                            {QUrl(u"magnet:?xt=urn:btih:0123456789abcdef0123456789abcdef01234567"_s), {}, {}, -1, {}, {}, {}}});
        const QList<DownloadLinks::Link> links = DownloadLinks::parseJson(json);
        QCOMPARE(links.size(), 2);
        QCOMPARE(links.first().url, QUrl(u"https://example.org/a b.zip"_s));
        QCOMPARE(links.first().fileName, u"a b.zip"_s);
        QCOMPARE(header(links.first(), u"Cookie"_s), u"session=1; theme=dark"_s);
        QCOMPARE(header(links.first(), u"Referer"_s), u"https://example.org/page"_s);
        QCOMPARE(header(links.first(), u"User-Agent"_s), u"Mozilla/5.0 Test"_s);
        QCOMPARE(links.last().kind, DownloadLinks::Kind::Magnet);
    }

    void offersOnlyDownloadLinksFromTheClipboard()
    {
        DownloadCapture::Values values;
        QVERIFY(DownloadCapture::clipboardLinks(u"https://example.org/news/today"_s, values).isEmpty());
        QCOMPARE(DownloadCapture::clipboardLinks(u"https://example.org/files/setup.tar.gz"_s, values).size(), 1);
        QCOMPARE(DownloadCapture::clipboardLinks(u"see magnet:?xt=urn:btih:0123456789abcdef0123456789abcdef01234567"_s, values).size(), 1);
        // A Git commit or a checksum isn't a torrent.
        QVERIFY(DownloadCapture::clipboardLinks(u"0123456789abcdef0123456789abcdef01234567"_s, values).isEmpty());
        QCOMPARE(DownloadCapture::clipboardLinks(u"https://video.example.org/live/index.m3u8"_s, values).size(), 1);
        QCOMPARE(DownloadCapture::clipboardLinks(u"curl -o page.html -H 'Cookie: a=b' https://example.org/"_s, values).size(), 1);
        QVERIFY(DownloadCapture::clipboardLinks(u"just some text"_s, values).isEmpty());
        QVERIFY(DownloadCapture::clipboardLinks(QString(70 * 1024, u'a') + u" https://example.org/a.zip"_s, values).isEmpty());

        values.clipboardFiles = false;
        QVERIFY(DownloadCapture::clipboardLinks(u"https://example.org/files/setup.tar.gz"_s, values).isEmpty());
        values.clipboardMagnets = false;
        QVERIFY(DownloadCapture::clipboardLinks(u"magnet:?xt=urn:btih:0123456789abcdef0123456789abcdef01234567"_s, values).isEmpty());
        values.clipboardStreams = false;
        QVERIFY(DownloadCapture::clipboardLinks(u"https://video.example.org/live/index.m3u8"_s, values).isEmpty());
    }

    void writesHostManifests()
    {
        const QJsonObject firefox = QJsonDocument::fromJson(BrowserIntegration::manifest(BrowserIntegration::Family::Firefox, u"/usr/bin/host"_s)).object();
        QCOMPARE(firefox.value(u"name"_s).toString(), QString(BrowserIntegration::hostName));
        QCOMPARE(firefox.value(u"path"_s).toString(), u"/usr/bin/host"_s);
        QCOMPARE(firefox.value(u"type"_s).toString(), u"stdio"_s);
        QCOMPARE(firefox.value(u"allowed_extensions"_s).toArray().first().toString(), QString(BrowserIntegration::firefoxExtensionId));
        const QJsonObject chromium = QJsonDocument::fromJson(BrowserIntegration::manifest(BrowserIntegration::Family::Chromium, u"/usr/bin/host"_s)).object();
        QCOMPARE(chromium.value(u"allowed_origins"_s).toArray().first().toString(), u"chrome-extension://"_s + BrowserIntegration::chromiumExtensionId + u'/');
        QVERIFY(!chromium.contains(u"allowed_extensions"_s));
    }

    void matchesTheExtensionIds()
    {
        QFile file(QStringLiteral(OPUSFM_EXTENSION_DIR) + u"/manifest.json"_s);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject manifest = QJsonDocument::fromJson(file.readAll()).object();
        QCOMPARE(manifest.value(u"browser_specific_settings"_s).toObject().value(u"gecko"_s).toObject().value(u"id"_s).toString(),
                 QString(BrowserIntegration::firefoxExtensionId));
        // Chromium derives the id from the SHA-256 of the public key, written with the letters a to p.
        const QByteArray key = QByteArray::fromBase64(manifest.value(u"key"_s).toString().toLatin1());
        const QByteArray hash = QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex().left(32);
        QString id;
        for (const char digit : hash) {
            id.append(QChar(u'a' + QByteArray(1, digit).toInt(nullptr, 16)));
        }
        QCOMPARE(id, QString(BrowserIntegration::chromiumExtensionId));
        QVERIFY(QFile::exists(QStringLiteral(OPUSFM_EXTENSION_DIR) + u"/background.js"_s));
    }

    void installsForBrowsersInUse()
    {
        QTemporaryDir home;
        const QString host = home.filePath(u"bin/opus-fm-browser-host"_s);
        QVERIFY(!BrowserIntegration::install(home.path(), host).isEmpty());
        QVERIFY(writeFile(host, "#!/bin/sh\n"));
        QFile::setPermissions(host, QFileDevice::ReadOwner | QFileDevice::ExeOwner);
        // No browser has been used yet.
        QVERIFY(!BrowserIntegration::install(home.path(), host).isEmpty());
        QVERIFY(QDir().mkpath(home.filePath(u".mozilla/firefox"_s)));
        QVERIFY(QDir().mkpath(home.filePath(u".config/chromium/Default"_s)));
        QStringList installed;
        QCOMPARE(BrowserIntegration::install(home.path(), host, &installed), QString());
        QCOMPARE(installed, (QStringList{u"Firefox"_s, u"Chromium"_s}));
        const QList<BrowserIntegration::Browser> detected = BrowserIntegration::detected(home.path());
        QCOMPARE(detected.size(), 2);
        for (const BrowserIntegration::Browser &browser : detected) {
            QVERIFY(BrowserIntegration::isInstalled(browser, home.path(), host));
            QVERIFY(!BrowserIntegration::isInstalled(browser, home.path(), u"/elsewhere"_s));
        }
        QVERIFY(QFile::exists(home.filePath(u".mozilla/native-messaging-hosts/org.kde.opusfilemanager.downloads.json"_s)));
        QVERIFY(QFile::exists(home.filePath(u".config/chromium/NativeMessagingHosts/org.kde.opusfilemanager.downloads.json"_s)));
        QCOMPARE(BrowserIntegration::uninstall(home.path()), QString());
        for (const BrowserIntegration::Browser &browser : detected) {
            QVERIFY(!BrowserIntegration::isInstalled(browser, home.path(), host));
        }
    }

    void framesNativeMessages()
    {
        QByteArray buffer = BrowserIntegration::encodeMessage({{u"type"_s, u"ping"_s}});
        buffer += BrowserIntegration::encodeMessage({{u"type"_s, u"second"_s}});
        const QByteArray complete = buffer;
        QByteArray partial = complete.left(6);
        QVERIFY(!BrowserIntegration::takeMessage(partial));
        QCOMPARE(partial.size(), 6);
        std::optional<QJsonObject> first = BrowserIntegration::takeMessage(buffer);
        QVERIFY(first);
        QCOMPARE(first->value(u"type"_s).toString(), u"ping"_s);
        QCOMPARE(BrowserIntegration::takeMessage(buffer)->value(u"type"_s).toString(), u"second"_s);
        QVERIFY(buffer.isEmpty());

        QString error;
        QByteArray tooLong(4, '\xff');
        QVERIFY(!BrowserIntegration::takeMessage(tooLong, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(tooLong.isEmpty());
        QByteArray notObject = BrowserIntegration::encodeMessage({});
        notObject = notObject.left(4);
        const quint32 length = 5;
        std::memcpy(notObject.data(), &length, sizeof(length));
        notObject += "[1,2]";
        error.clear();
        QVERIFY(!BrowserIntegration::takeMessage(notObject, &error));
        QVERIFY(!error.isEmpty());
    }

    void answersTheExtension()
    {
        QByteArray delivered;
        QString refusal;
        const BrowserIntegration::Deliver deliver = [&](const QByteArray &json) {
            delivered = json;
            return refusal;
        };
        const DownloadCapture::Values values = takingOver();
        QJsonObject answer = BrowserIntegration::handle({{u"type"_s, u"ping"_s}}, values, deliver, u"9.9"_s);
        QVERIFY(answer.value(u"ok"_s).toBool());
        QCOMPARE(answer.value(u"version"_s).toString(), u"9.9"_s);

        answer =
            BrowserIntegration::handle({{u"type"_s, u"shouldTakeOver"_s}, {u"url"_s, u"https://example.org/a.iso"_s}, {u"size"_s, 1024}}, values, deliver, {});
        QVERIFY(answer.value(u"takeOver"_s).toBool());
        answer =
            BrowserIntegration::handle({{u"type"_s, u"shouldTakeOver"_s}, {u"url"_s, u"https://example.org/a.iso"_s}}, DownloadCapture::Values{}, deliver, {});
        QVERIFY(answer.value(u"ok"_s).toBool());
        QVERIFY(!answer.value(u"takeOver"_s).toBool());

        answer = BrowserIntegration::handle(
            {{u"type"_s, u"download"_s},
             {u"links"_s,
              QJsonArray{QJsonObject{{u"url"_s, u"https://example.org/a.iso"_s}, {u"filename"_s, u"../../etc/a.iso"_s}, {u"cookie"_s, u"k=v"_s}},
                         QJsonObject{{u"url"_s, u"javascript:alert(1)"_s}}}}},
            values,
            deliver,
            {});
        QVERIFY(answer.value(u"ok"_s).toBool());
        const QList<DownloadLinks::Link> links = DownloadLinks::parseJson(delivered);
        QCOMPARE(links.size(), 1);
        // A file name can't reach outside the download folder.
        QCOMPARE(links.first().fileName, u"a.iso"_s);
        QCOMPARE(header(links.first(), u"Cookie"_s), u"k=v"_s);

        refusal = u"Plasma Opus is busy"_s;
        answer = BrowserIntegration::handle({{u"type"_s, u"download"_s}, {u"links"_s, QJsonArray{QJsonObject{{u"url"_s, u"https://example.org/b"_s}}}}},
                                            values,
                                            deliver,
                                            {});
        QVERIFY(!answer.value(u"ok"_s).toBool());
        QCOMPARE(answer.value(u"error"_s).toString(), refusal);
        answer = BrowserIntegration::handle({{u"type"_s, u"download"_s}, {u"links"_s, QJsonArray{}}}, values, deliver, {});
        QVERIFY(!answer.value(u"ok"_s).toBool());
        answer = BrowserIntegration::handle({{u"type"_s, u"format-disk"_s}}, values, deliver, {});
        QVERIFY(!answer.value(u"ok"_s).toBool());
    }

    void runsTheHostProgram()
    {
        QTemporaryDir config;
        QVERIFY(writeFile(config.filePath(u"opus-file-managerrc"_s), "[Downloads]\nBrowserTakeover=true\nBrowserCategories=archive\n"));
        QProcess host;
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert(u"XDG_CONFIG_HOME"_s, config.path());
        host.setProcessEnvironment(environment);
        host.start(QStringLiteral(OPUSFM_BROWSER_HOST), {u"chrome-extension://hlmdomiichgjongbhgpmmegmjclebfdc/"_s});
        QVERIFY(host.waitForStarted());
        host.write(BrowserIntegration::encodeMessage({{u"type"_s, u"ping"_s}}));
        host.write(BrowserIntegration::encodeMessage({{u"type"_s, u"shouldTakeOver"_s}, {u"url"_s, u"https://example.org/a.zip"_s}}));
        host.write(BrowserIntegration::encodeMessage({{u"type"_s, u"shouldTakeOver"_s}, {u"url"_s, u"https://example.org/a.mp4"_s}}));
        host.closeWriteChannel();
        QVERIFY(host.waitForFinished(30000));
        QCOMPARE(host.exitCode(), 0);
        QByteArray output = host.readAllStandardOutput();
        const std::optional<QJsonObject> ping = BrowserIntegration::takeMessage(output);
        QVERIFY(ping);
        QVERIFY(ping->value(u"ok"_s).toBool());
        QVERIFY(!ping->value(u"version"_s).toString().isEmpty());
        QVERIFY(BrowserIntegration::takeMessage(output)->value(u"takeOver"_s).toBool());
        QVERIFY(!BrowserIntegration::takeMessage(output)->value(u"takeOver"_s).toBool());
        QVERIFY(output.isEmpty());
    }
};

QTEST_GUILESS_MAIN(DownloadCaptureTest)
#include "downloadcapturetest.moc"
