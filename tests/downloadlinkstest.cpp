// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadlinks.h"
#include "downloadcategories.h"

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;
using DownloadLinks::Header;
using DownloadLinks::Kind;
using DownloadLinks::Link;

class DownloadLinksTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void parsesAddressesOnLinesAndBetweenWords()
    {
        const auto links = DownloadLinks::parse(
            u"https://example.com/a.zip\n\n  ftp://files.example.org/b.iso, see <https://example.com/c.pdf>\n# comment https://example.com/skipped.zip\nmailto:someone@example.com file:///etc/passwd https://example.com/a.zip"_s);
        QCOMPARE(links.size(), 3);
        QCOMPARE(links.at(0).url, QUrl(u"https://example.com/a.zip"_s));
        QCOMPARE(links.at(0).kind, Kind::File);
        QCOMPARE(links.at(1).url, QUrl(u"ftp://files.example.org/b.iso"_s));
        QCOMPARE(links.at(2).url, QUrl(u"https://example.com/c.pdf"_s));
    }

    void ignoresTextWithoutAddresses()
    {
        QVERIFY(DownloadLinks::parse(u"   "_s).isEmpty());
        QVERIFY(DownloadLinks::parse(u"just some words http:// and https:///nohost"_s).isEmpty());
    }

    void decodesThunderFlashGetAndQqdlAliases()
    {
        QCOMPARE(DownloadLinks::decodeAlias(u"thunder://QUFodHRwOi8vZXhhbXBsZS5jb20vZmlsZS56aXBaWg=="_s), QUrl(u"http://example.com/file.zip"_s));
        QCOMPARE(DownloadLinks::decodeAlias(u"Flashget://W0ZMQVNIR0VUXWh0dHA6Ly9leGFtcGxlLmNvbS9hLmlzb1tGTEFTSEdFVF0=&abc"_s),
                 QUrl(u"http://example.com/a.iso"_s));
        QCOMPARE(DownloadLinks::decodeAlias(u"qqdl://aHR0cDovL2V4YW1wbGUuY29tL3EuZXhl/"_s), QUrl(u"http://example.com/q.exe"_s));
        // Percent-encoded padding, as some pages write it.
        QCOMPARE(DownloadLinks::decodeAlias(u"thunder://QUFodHRwOi8vZXhhbXBsZS5jb20vZmlsZS56aXBaWg%3D%3D"_s), QUrl(u"http://example.com/file.zip"_s));
        QVERIFY(DownloadLinks::decodeAlias(u"thunder://not base64!"_s).isEmpty());
        QVERIFY(DownloadLinks::decodeAlias(u"qqdl://"_s + QString::fromLatin1(QByteArrayLiteral("file:///etc/passwd").toBase64())).isEmpty());
        QVERIFY(DownloadLinks::decodeAlias(u"https://example.com"_s).isEmpty());

        const auto links = DownloadLinks::parse(u"thunder://QUFodHRwOi8vZXhhbXBsZS5jb20vZmlsZS56aXBaWg=="_s);
        QCOMPARE(links.size(), 1);
        QCOMPARE(links.first().url, QUrl(u"http://example.com/file.zip"_s));
    }

    void recognizesMagnetsAndInfoHashes()
    {
        const QString hash = u"c12fe1c06bba254a9dc9f519b335aa7c1367a88a"_s;
        const auto links = DownloadLinks::parse(u"magnet:?xt=urn:btih:"_s + hash + u"&dn=Some%20Name\n"_s + hash.toUpper() + u"\nmagnet:?dn=no-hash"_s);
        QCOMPARE(links.size(), 2);
        QCOMPARE(links.at(0).kind, Kind::Magnet);
        QCOMPARE(DownloadLinks::fileNameFor(links.at(0)), u"Some Name"_s);
        QCOMPARE(links.at(1).kind, Kind::Magnet);
        QCOMPARE(links.at(1).url.toString(), u"magnet:?xt=urn:btih:"_s + hash.toUpper());
        QVERIFY(DownloadLinks::isInfoHash(u"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567"_s));
        QVERIFY(!DownloadLinks::isInfoHash(u"c12fe1c06bba254a9dc9f519b335aa7c1367a88"_s));
    }

    void recognizesStreams()
    {
        QCOMPARE(DownloadLinks::kindFor(QUrl(u"https://cdn.example.com/live/index.M3U8?token=1"_s)), Kind::Stream);
        QCOMPARE(DownloadLinks::kindFor(QUrl(u"https://cdn.example.com/manifest.mpd"_s)), Kind::Stream);
        QCOMPARE(DownloadLinks::kindFor(QUrl(u"https://cdn.example.com/video.mp4"_s)), Kind::File);
    }

    void splitsShellArguments()
    {
        QCOMPARE(DownloadLinks::splitArguments(u"curl 'a b' \"c \\\"d\\\"\" e\\ f $'g\\nh' \\\n i"_s),
                 QStringList({u"curl"_s, u"a b"_s, u"c \"d\""_s, u"e f"_s, u"g\nh"_s, u"i"_s}));
        QCOMPARE(DownloadLinks::splitArguments(u"  "_s), QStringList());
        QCOMPARE(DownloadLinks::splitArguments(u"''"_s), QStringList({QString()}));
    }

    void parsesCurlCommands()
    {
        const auto links = DownloadLinks::parse(
            u"curl 'https://example.com/file.bin?x=1' \\\n  -H 'Accept: */*' -H 'X-Token: abc' -A 'Agent/1.0' -e 'https://example.com/page;auto' \\\n  -b 'session=42; theme=dark' --compressed -sSL -o renamed.bin -X GET"_s);
        QCOMPARE(links.size(), 1);
        const Link &link = links.first();
        QCOMPARE(link.url, QUrl(u"https://example.com/file.bin?x=1"_s));
        QCOMPARE(link.fileName, u"renamed.bin"_s);
        QCOMPARE(link.headers,
                 QList<Header>({{u"Accept"_s, u"*/*"_s},
                                {u"X-Token"_s, u"abc"_s},
                                {u"User-Agent"_s, u"Agent/1.0"_s},
                                {u"Referer"_s, u"https://example.com/page"_s},
                                {u"Cookie"_s, u"session=42; theme=dark"_s}}));
        // -b without "=" names a cookie file, and -d's value is never an address.
        const auto withFile = DownloadLinks::parseCommand(u"curl -b cookies.txt -d https://example.com/not-a-download --url https://example.com/real.zip"_s);
        QCOMPARE(withFile.size(), 1);
        QCOMPARE(withFile.first().url, QUrl(u"https://example.com/real.zip"_s));
        QVERIFY(withFile.first().headers.isEmpty());
    }

    void parsesWgetAria2AndAxelCommands()
    {
        const auto wget = DownloadLinks::parseCommand(u"wget -c --header='Cookie: a=b' --user-agent=UA -O /tmp/out.iso https://example.com/in.iso"_s);
        QCOMPARE(wget.size(), 1);
        QCOMPARE(wget.first().fileName, u"out.iso"_s);
        QCOMPARE(wget.first().headers, QList<Header>({{u"Cookie"_s, u"a=b"_s}, {u"User-Agent"_s, u"UA"_s}}));

        const auto aria2 = DownloadLinks::parseCommand(u"aria2c -x16 -s 16 --header=\"Referer: https://r.example\" -o name.zip https://a.example/x.zip"_s);
        QCOMPARE(aria2.size(), 1);
        QCOMPARE(aria2.first().fileName, u"name.zip"_s);
        QCOMPARE(aria2.first().headers, QList<Header>({{u"Referer"_s, u"https://r.example"_s}}));

        const auto axel = DownloadLinks::parseCommand(u"/usr/bin/axel -n 8 -H 'X-A: 1' https://a.example/1.bin https://a.example/2.bin -o ignored"_s);
        QCOMPARE(axel.size(), 2);
        // The output name only applies to a single download.
        QVERIFY(axel.at(0).fileName.isEmpty());
        QCOMPARE(axel.at(1).headers, QList<Header>({{u"X-A"_s, u"1"_s}}));

        QVERIFY(DownloadLinks::parseCommand(u"ls https://example.com/a.zip"_s).isEmpty());
    }

    void parsesJson()
    {
        const auto links = DownloadLinks::parse(
            u"{\"tasks\": ["
            " {\"url\": \"https://example.com/a.mkv\", \"filename\": \"Movie.mkv\","
            "  \"headers\": {\"Authorization\": \"Bearer x\"}, \"cookie\": \"c=1\", \"referer\": \"https://example.com/\", \"user_agent\": \"UA\"},"
            " {\"urls\": [\"https://example.com/1.bin\", \"https://example.com/2.bin\"], \"filename\": \"ignored\"},"
            " \"magnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a\","
            " {\"url\": \"javascript:alert(1)\"}"
            "]}"_s);
        QCOMPARE(links.size(), 4);
        QCOMPARE(links.at(0).fileName, u"Movie.mkv"_s);
        QCOMPARE(links.at(0).headers,
                 QList<Header>(
                     {{u"Authorization"_s, u"Bearer x"_s}, {u"User-Agent"_s, u"UA"_s}, {u"Referer"_s, u"https://example.com/"_s}, {u"Cookie"_s, u"c=1"_s}}));
        QVERIFY(links.at(1).fileName.isEmpty());
        QCOMPARE(links.at(3).kind, Kind::Magnet);

        QString error;
        QVERIFY(DownloadLinks::parseJson("{not json", &error).isEmpty());
        QVERIFY(!error.isEmpty());
        // Text that only looks like JSON is still read as addresses.
        QCOMPARE(DownloadLinks::parse(u"[broken https://example.com/x.zip"_s).size(), 1);
    }

    void extractsLinksFromPages()
    {
        const QString html =
            u"<html><head><base href=\"/files/\"></head><body>\n"
            "<a href=\"a.zip\">A</a> <a href='https://other.example/b.iso'>B</a> <a href=c.pdf>C</a>\n"
            "<a href=\"page.html\">page</a> <a href=\"#top\">top</a> <a href=\"javascript:void(0)\">js</a>\n"
            "<video src=\"https://cdn.example/v.m3u8\"></video> <a href=\"a.zip\">again</a>\n"
            "<a href=\"dl?id=1&amp;name=x.tar.gz\">entity</a>\n"
            "Plain text magnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a&amp;dn=x here.\n"
            "</body></html>"_s;
        const auto links = DownloadLinks::extractFromHtml(html, QUrl(u"https://site.example/dir/index.html"_s));
        QStringList urls;
        for (const Link &link : links) {
            urls.append(link.url.toString());
        }
        QCOMPARE(urls,
                 QStringList({u"https://site.example/files/a.zip"_s,
                              u"https://other.example/b.iso"_s,
                              u"https://site.example/files/c.pdf"_s,
                              u"https://site.example/files/page.html"_s,
                              u"https://cdn.example/v.m3u8"_s,
                              u"https://site.example/files/dl?id=1&name=x.tar.gz"_s,
                              u"magnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a&dn=x"_s}));
        QVERIFY(DownloadLinks::looksLikeFile(links.at(0).url));
        QVERIFY(!DownloadLinks::looksLikeFile(links.at(3).url));
        QVERIFY(DownloadLinks::looksLikeFile(links.at(4).url));
        QVERIFY(!DownloadLinks::looksLikeFile(QUrl(u"https://site.example/"_s)));
    }

    void derivesSafeFileNames()
    {
        QCOMPARE(DownloadLinks::fileNameFor({QUrl(u"https://e.example/dir/My%20File.zip?x=1"_s), Kind::File, {}, {}}), u"My File.zip"_s);
        QCOMPARE(DownloadLinks::fileNameFor({QUrl(u"https://e.example/"_s), Kind::File, {}, {}}), u"e.example"_s);
        QCOMPARE(DownloadLinks::fileNameFor({QUrl(u"https://e.example/a"_s), Kind::File, u"../../etc/passwd"_s, {}}), u".._.._etc_passwd"_s);
        QCOMPARE(DownloadLinks::fileNameFor({QUrl(u"https://e.example/a"_s), Kind::File, u".."_s, {}}), u"download"_s);
        QCOMPARE(DownloadLinks::fileNameFor({QUrl(u"https://e.example/a"_s), Kind::File, u"bad\nname"_s, {}}), u"bad_name"_s);
    }

    void categorizesByType()
    {
        using DownloadCategories::Category;
        QCOMPARE(DownloadCategories::categoryFor(u"movie.mkv"_s), Category::Video);
        QCOMPARE(DownloadCategories::categoryFor(u"song.flac"_s), Category::Audio);
        QCOMPARE(DownloadCategories::categoryFor(u"photo.jpg"_s), Category::Image);
        QCOMPARE(DownloadCategories::categoryFor(u"paper.pdf"_s), Category::Document);
        QCOMPARE(DownloadCategories::categoryFor(u"source.tar.xz"_s), Category::Archive);
        QCOMPARE(DownloadCategories::categoryFor(u"tool.AppImage"_s), Category::Program);
        QCOMPARE(DownloadCategories::categoryFor(u"distro.torrent"_s), Category::Torrent);
        QCOMPARE(DownloadCategories::categoryFor(u"unknown.zzzz"_s), Category::Other);
        for (const Category category : DownloadCategories::all()) {
            QCOMPARE(DownloadCategories::fromId(DownloadCategories::id(category)), category);
            QVERIFY(!DownloadCategories::name(category).isEmpty());
        }
    }
};

QTEST_GUILESS_MAIN(DownloadLinksTest)

#include "downloadlinkstest.moc"
