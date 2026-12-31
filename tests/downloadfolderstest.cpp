// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadfolders.h"
#include "downloadmanager.h"
#include "downloadsettings.h"
#include "settings.h"

#include <QMimeDatabase>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using Category = DownloadCategories::Category;

class DownloadFoldersTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
    }

    void defaultsFollowTheUsersFolders()
    {
        const auto standard = [](QStandardPaths::StandardLocation location) {
            const QString path = QStandardPaths::writableLocation(location);
            return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
        };
        QCOMPARE(DownloadFolders::defaultFolder(Category::Video), standard(QStandardPaths::MoviesLocation));
        QCOMPARE(DownloadFolders::defaultFolder(Category::Audio), standard(QStandardPaths::MusicLocation));
        QCOMPARE(DownloadFolders::defaultFolder(Category::Image), standard(QStandardPaths::PicturesLocation));
        QCOMPARE(DownloadFolders::defaultFolder(Category::Document), standard(QStandardPaths::DocumentsLocation));
        for (const Category category : {Category::Archive, Category::Program, Category::Torrent, Category::Other}) {
            QVERIFY(DownloadFolders::defaultFolder(category).isEmpty());
        }
        // A chosen folder replaces the default.
        DownloadFolders::Values values;
        const QUrl chosen = QUrl::fromLocalFile(m_dir.filePath(u"films"_s));
        values.folders.insert(Category::Video, chosen);
        QCOMPARE(DownloadFolders::categoryFolder(Category::Video, values), chosen);
        QCOMPARE(DownloadFolders::categoryFolder(Category::Audio, values), DownloadFolders::defaultFolder(Category::Audio));
    }

    void patternsMatchTypesGroupsAndNames_data()
    {
        QTest::addColumn<QString>("pattern");
        QTest::addColumn<QString>("fileName");
        QTest::addColumn<bool>("valid");
        QTest::addColumn<bool>("matches");

        QTest::newRow("type") << u"application/pdf"_s << u"manual.pdf"_s << true << true;
        QTest::newRow("other type") << u"application/pdf"_s << u"song.mp3"_s << true << false;
        QTest::newRow("group") << u"image/*"_s << u"photo.PNG"_s << true << true;
        QTest::newRow("other group") << u"image/*"_s << u"clip.mkv"_s << true << false;
        QTest::newRow("inherited type") << u"text/plain"_s << u"main.cpp"_s << true << true;
        QTest::newRow("name pattern") << u"*.iso"_s << u"Fedora.ISO"_s << true << true;
        QTest::newRow("other name") << u"*.iso"_s << u"setup.exe"_s << true << false;
        QTest::newRow("name prefix") << u"setup-*"_s << u"setup-1.2.run"_s << true << true;
        QTest::newRow("empty") << QString() << u"a.pdf"_s << false << false;
        QTest::newRow("bare word") << u"pdf"_s << u"a.pdf"_s << false << false;
        QTest::newRow("space") << u"*.tar gz"_s << u"a.tar gz"_s << false << false;
        QTest::newRow("separator") << u"a=b.*"_s << u"a=b.txt"_s << false << false;
        QTest::newRow("no subtype") << u"image/"_s << u"a.png"_s << false << false;
        QTest::newRow("no type") << u"/png"_s << u"a.png"_s << false << false;
    }

    void patternsMatchTypesGroupsAndNames()
    {
        QFETCH(QString, pattern);
        QFETCH(QString, fileName);
        QFETCH(bool, valid);
        QFETCH(bool, matches);
        QCOMPARE(DownloadFolders::isValidPattern(pattern), valid);
        const QMimeType type = QMimeDatabase().mimeTypeForFile(fileName, QMimeDatabase::MatchExtension);
        QCOMPARE(DownloadFolders::matches(pattern, fileName, type), matches);
    }

    void rulesComeFirstThenCategoriesThenTheDownloadFolder()
    {
        const QUrl downloads = QUrl::fromLocalFile(m_dir.filePath(u"downloads"_s));
        const QUrl books = QUrl::fromLocalFile(m_dir.filePath(u"books"_s));
        const QUrl images = QUrl::fromLocalFile(m_dir.filePath(u"images"_s));
        const QUrl isos = QUrl::fromLocalFile(m_dir.filePath(u"isos"_s));
        DownloadFolders::Values values;
        values.rules = {{u"application/pdf"_s, books}, {u"image/*"_s, images}, {u"*.iso"_s, isos}};
        values.folders.insert(Category::Archive, QUrl::fromLocalFile(m_dir.filePath(u"archives"_s)));

        QCOMPARE(DownloadFolders::destination(u"guide.pdf"_s, Category::Document, downloads, values), books);
        QCOMPARE(DownloadFolders::destination(u"cat.jpg"_s, Category::Image, downloads, values), images);
        QCOMPARE(DownloadFolders::destination(u"fedora.iso"_s, Category::Archive, downloads, values), isos);
        QCOMPARE(DownloadFolders::destination(u"a.zip"_s, Category::Archive, downloads, values), QUrl::fromLocalFile(m_dir.filePath(u"archives"_s)));
        QCOMPARE(DownloadFolders::destination(u"setup.exe"_s, Category::Program, downloads, values), downloads);
        // The first matching rule wins.
        values.rules.prepend({u"*.pdf"_s, isos});
        QCOMPARE(DownloadFolders::destination(u"guide.pdf"_s, Category::Document, downloads, values), isos);
        // A category without a default folder of its own uses the download folder.
        values.rules.clear();
        values.folders.clear();
        QCOMPARE(DownloadFolders::destination(u"x.bin"_s, Category::Other, downloads, values), downloads);
    }

    void entriesRoundTripAndSkipInvalidOnes()
    {
        QMap<Category, QUrl> folders;
        folders.insert(Category::Video, QUrl::fromLocalFile(m_dir.filePath(u"films"_s)));
        folders.insert(Category::Archive, QUrl(u"sftp://host.example/archives"_s));
        const QStringList entries = DownloadFolders::folderEntries(folders);
        QCOMPARE(entries.size(), 2);
        QVERIFY(DownloadFolders::foldersFromEntries(entries) == folders);
        QVERIFY(DownloadFolders::foldersFromEntries({u"unknown=file:///tmp"_s, u"video="_s, u"=file:///tmp"_s, u"no separator"_s}).isEmpty());

        const QList<DownloadFolders::Rule> rules{{u"image/*"_s, QUrl::fromLocalFile(m_dir.filePath(u"images"_s))}, {u"*.iso"_s, QUrl(u"smb://nas/isos"_s)}};
        const QStringList ruleEntries = DownloadFolders::ruleEntries(rules);
        QCOMPARE(ruleEntries.size(), 2);
        QVERIFY(ruleEntries.first().startsWith(u"image/*=file://"_s));
        QVERIFY(DownloadFolders::rulesFromEntries(ruleEntries) == rules);
        // The address may itself contain "=".
        const QList<DownloadFolders::Rule> query{{u"*.pdf"_s, QUrl(u"webdav://host.example/dav?x=1"_s)}};
        QVERIFY(DownloadFolders::rulesFromEntries(DownloadFolders::ruleEntries(query)) == query);
        QVERIFY(DownloadFolders::rulesFromEntries({u"pdf=file:///tmp"_s, u"*.pdf="_s, u"no separator"_s}).isEmpty());
    }

    void settingsKeepTheFoldersAndRules()
    {
        Settings::self()->setDefaults();
        DownloadSettings::Values values = DownloadSettings::current();
        QVERIFY(!values.typeFolders);
        QVERIFY(values.folders.folders.isEmpty());
        QVERIFY(values.folders.rules.isEmpty());
        QVERIFY(!DownloadSettings::addOptions(values).typeFolders);

        values.typeFolders = true;
        values.folders.folders.insert(Category::Audio, QUrl::fromLocalFile(m_dir.filePath(u"music"_s)));
        values.folders.rules = {{u"*.iso"_s, QUrl::fromLocalFile(m_dir.filePath(u"isos"_s))}};
        DownloadSettings::apply(values);
        QVERIFY(DownloadSettings::current() == values);
        const DownloadManager::Options options = DownloadSettings::addOptions(values, false);
        QVERIFY(options.typeFolders);
        QVERIFY(*options.typeFolders == values.folders);
        QVERIFY(!options.start);
        Settings::self()->setDefaults();
        Settings::self()->save();
    }

    void managerSavesEachTypeInItsFolder()
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(u"manager-state"_s), KConfig::SimpleConfig);
        DownloadManager manager(config);
        const QUrl downloads = QUrl::fromLocalFile(m_dir.filePath(u"downloads"_s));
        const QUrl isos = QUrl::fromLocalFile(m_dir.filePath(u"isos"_s));
        DownloadFolders::Values values;
        values.rules = {{u"*.iso"_s, isos}};
        values.folders.insert(Category::Archive, QUrl::fromLocalFile(m_dir.filePath(u"archives"_s)));
        DownloadManager::Options options{.start = false};
        options.typeFolders = values;

        const QString iso = manager.add({QUrl(u"https://example.com/fedora.iso"_s), DownloadLinks::Kind::File, {}, {}}, downloads, options);
        QCOMPARE(manager.download(iso).folder, isos);
        const QString zip = manager.add({QUrl(u"https://example.com/a.zip"_s), DownloadLinks::Kind::File, {}, {}}, downloads, options);
        QCOMPARE(manager.download(zip).folder, QUrl::fromLocalFile(m_dir.filePath(u"archives"_s)));
        const QString other = manager.add({QUrl(u"https://example.com/data.bin"_s), DownloadLinks::Kind::File, {}, {}}, downloads, options);
        QCOMPARE(manager.download(other).folder, downloads);
        // Folders by type take precedence over category subfolders.
        options.categoryFolders = true;
        const QString both = manager.add({QUrl(u"https://example.com/b.zip"_s), DownloadLinks::Kind::File, {}, {}}, downloads, options);
        QCOMPARE(manager.download(both).folder, QUrl::fromLocalFile(m_dir.filePath(u"archives"_s)));
    }

private:
    QTemporaryDir m_dir;
};

QTEST_GUILESS_MAIN(DownloadFoldersTest)
#include "downloadfolderstest.moc"
