// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloaddetails.h"
#include "downloadlinks.h"

#include <QFile>
#include <QMimeData>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
QString valueOf(const QList<DownloadDetails::Row> &rows, const QString &label)
{
    for (const DownloadDetails::Row &row : rows) {
        if (row.label == label) {
            return row.value;
        }
    }
    return {};
}

bool hasRow(const QList<DownloadDetails::Row> &rows, const QString &label)
{
    return std::any_of(rows.cbegin(), rows.cend(), [&label](const DownloadDetails::Row &row) {
        return row.label == label;
    });
}
}

class DownloadDetailsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
    }

    void progressAndTimeLeft()
    {
        DownloadManager::Download download;
        download.state = State::Running;
        download.totalBytes = 1000;
        download.receivedBytes = 250;
        download.speed = 100;
        QCOMPARE(DownloadDetails::percent(download), 25);
        QCOMPARE(DownloadDetails::secondsLeft(download), 8);
        QVERIFY(DownloadDetails::summary(download).contains(u"25%"_s));

        download.speed = 0;
        QCOMPARE(DownloadDetails::secondsLeft(download), -1);
        download.totalBytes = -1;
        QCOMPARE(DownloadDetails::percent(download), -1);
        download.state = State::Completed;
        QCOMPARE(DownloadDetails::percent(download), 100);
        download.state = State::Failed;
        download.error = u"Connection refused"_s;
        QVERIFY(DownloadDetails::summary(download).contains(u"Connection refused"_s));
    }

    void downloadRowsDescribeTheDownload()
    {
        DownloadManager::Download download;
        download.link = {QUrl(u"https://user:secret@example.com/a.zip"_s), DownloadLinks::Kind::File, {}, {{u"Cookie"_s, u"k=v"_s}}};
        download.category = DownloadCategories::Category::Archive;
        download.state = State::Running;
        download.totalBytes = 2048;
        download.receivedBytes = 1024;
        download.speed = 512;
        download.added = QDateTime::currentDateTimeUtc();
        const QList<DownloadDetails::Row> rows = DownloadDetails::downloadRows(download);
        // The password never shows.
        QCOMPARE(valueOf(rows, u"Address:"_s), u"https://user@example.com/a.zip"_s);
        QCOMPARE(valueOf(rows, u"Category:"_s), DownloadCategories::name(DownloadCategories::Category::Archive));
        QVERIFY(hasRow(rows, u"Speed:"_s));
        QVERIFY(hasRow(rows, u"Time left:"_s));
        QVERIFY(hasRow(rows, u"Request headers:"_s));
        QVERIFY(!hasRow(rows, u"Finished:"_s));

        download.state = State::Completed;
        download.finished = QDateTime::currentDateTimeUtc();
        const QList<DownloadDetails::Row> done = DownloadDetails::downloadRows(download);
        QVERIFY(!hasRow(done, u"Speed:"_s));
        QVERIFY(hasRow(done, u"Finished:"_s));

        download.link.kind = DownloadLinks::Kind::Magnet;
        QVERIFY(!hasRow(DownloadDetails::downloadRows(download), u"Size:"_s));
    }

    void fileRowsDescribeTheLocalFile()
    {
        DownloadManager::Download download;
        download.link = {QUrl(u"https://example.com/notes.txt"_s), DownloadLinks::Kind::File, {}, {}};
        download.folder = QUrl::fromLocalFile(m_dir.path());
        download.fileName = u"notes.txt"_s;
        download.state = State::Paused;
        QCOMPARE(valueOf(DownloadDetails::fileRows(download), u"File:"_s), u"Not created yet"_s);

        QFile partial(m_dir.filePath(u"notes.txt.part"_s));
        QVERIFY(partial.open(QIODevice::WriteOnly));
        partial.write("half");
        partial.close();
        QList<DownloadDetails::Row> rows = DownloadDetails::fileRows(download);
        QVERIFY(valueOf(rows, u"File:"_s).contains(u"notes.txt.part"_s));
        QVERIFY(valueOf(rows, u"Size on disk:"_s).contains(u"4"_s));

        QVERIFY(QFile::rename(partial.fileName(), m_dir.filePath(u"notes.txt"_s)));
        download.state = State::Completed;
        rows = DownloadDetails::fileRows(download);
        QCOMPARE(valueOf(rows, u"File:"_s), u"Saved"_s);
        QVERIFY(valueOf(rows, u"Type:"_s).contains(u"text/plain"_s));
        QVERIFY(hasRow(rows, u"Modified:"_s));

        QVERIFY(QFile::remove(m_dir.filePath(u"notes.txt"_s)));
        QVERIFY(valueOf(DownloadDetails::fileRows(download), u"File:"_s).contains(u"Moved or deleted"_s));

        download.folder = QUrl(u"sftp://host.example/srv"_s);
        QVERIFY(valueOf(DownloadDetails::fileRows(download), u"File:"_s).contains(u"remote"_s));
    }

    void droppedLinksComeFromEveryBrowserFormat()
    {
        // Plasma Opus Browser and Chromium: an address list and plain text.
        QMimeData list;
        list.setUrls({QUrl(u"https://example.com/a.zip"_s), QUrl::fromLocalFile(u"/tmp/local.txt"_s), QUrl(u"https://example.com/a.zip"_s)});
        list.setText(u"A file"_s);
        QCOMPARE(DownloadLinks::textFromMimeData(&list), u"https://example.com/a.zip"_s);

        // Firefox: UTF-16 address and title lines.
        QMimeData firefox;
        const QString mozUrl = u"https://example.com/b.iso\nThe ISO\nmagnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a\nA torrent"_s;
        firefox.setData(u"text/x-moz-url"_s, QByteArray(reinterpret_cast<const char *>(mozUrl.utf16()), mozUrl.size() * 2));
        QCOMPARE(DownloadLinks::textFromMimeData(&firefox), u"https://example.com/b.iso\nmagnet:?xt=urn:btih:c12fe1c06bba254a9dc9f519b335aa7c1367a88a"_s);

        // Text, such as a selected address.
        QMimeData text;
        text.setText(u"  https://example.com/c.pdf  "_s);
        QCOMPARE(DownloadLinks::textFromMimeData(&text), u"https://example.com/c.pdf"_s);
        QVERIFY(DownloadLinks::textFromMimeData(nullptr).isEmpty());
        QMimeData empty;
        QVERIFY(DownloadLinks::textFromMimeData(&empty).isEmpty());
    }

private:
    QTemporaryDir m_dir;
};

QTEST_GUILESS_MAIN(DownloadDetailsTest)
#include "downloaddetailstest.moc"
