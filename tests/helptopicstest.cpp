// SPDX-License-Identifier: GPL-3.0-or-later

// Context-sensitive help (#541): where each part of the application finds its
// help in the installed documentation, and how the viewer reads it.

#include "helptopics.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{
/// The anchors of the headings of the source document @p document, as GitHub makes them.
QStringList sourceAnchors(const QString &document)
{
    QFile file(QStringLiteral(OPUSFM_SOURCE_DIR "/") + document);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    static const QRegularExpression heading(u"^#{1,6}\\s+(.*?)\\s*#*\\s*$"_s);
    static const QRegularExpression link(u"\\[([^\\]]*)\\]\\([^)]*\\)"_s);
    static const QRegularExpression tag(u"<[^>]+>"_s);
    QStringList headings;
    bool fenced = false;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    for (const QString &line : lines) {
        if (line.startsWith(u"```"_s) || line.startsWith(u"~~~"_s)) {
            fenced = !fenced;
            continue;
        }
        const QRegularExpressionMatch match = heading.match(line);
        if (fenced || !match.hasMatch()) {
            continue;
        }
        QString text = match.captured(1);
        text.replace(link, u"\\1"_s);
        text.remove(tag);
        headings.append(text);
    }
    return HelpTopics::slugs(headings);
}

QList<HelpTopics::Topic> everyTopic()
{
    QList<HelpTopics::Topic> topics;
    for (const HelpTopics::Context context : {HelpTopics::Context::MainWindow,
                                              HelpTopics::Context::YaziMode,
                                              HelpTopics::Context::TagPanel,
                                              HelpTopics::Context::KeyboardMap,
                                              HelpTopics::Context::KeymapImport,
                                              HelpTopics::Context::NextcloudAccounts}) {
        topics.append(HelpTopics::forContext(context));
    }
    for (const QString &id : HelpTopics::settingsPageIds()) {
        topics.append(HelpTopics::forSettingsPage(id, QString()));
        for (const QString &key : HelpTopics::settingsTabKeys(id)) {
            topics.append(HelpTopics::forSettingsPage(id, key));
        }
    }
    return topics;
}
}

class HelpTopicsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void slugsFollowGitHub_data()
    {
        QTest::addColumn<QString>("heading");
        QTest::addColumn<QString>("slug");
        QTest::newRow("words") << u"Keyboard map"_s << u"keyboard-map"_s;
        QTest::newRow("punctuation") << u"Search, Yazi mode and global shortcuts"_s << u"search-yazi-mode-and-global-shortcuts"_s;
        QTest::newRow("parentheses") << u"Nextcloud settings (M30)"_s << u"nextcloud-settings-m30"_s;
        QTest::newRow("code") << u"`YaziMode` group"_s << u"yazimode-group"_s;
        QTest::newRow("dash") << u"Tabs — and panes"_s << u"tabs--and-panes"_s;
        QTest::newRow("hyphen and underscore") << u"Vim-style keys_list"_s << u"vim-style-keys_list"_s;
        QTest::newRow("accents") << u"Café Ünïcode"_s << u"café-ünïcode"_s;
        QTest::newRow("trimmed") << u"  Settings  "_s << u"settings"_s;
    }

    void slugsFollowGitHub()
    {
        QFETCH(QString, heading);
        QFETCH(QString, slug);
        QCOMPARE(HelpTopics::slug(heading), slug);
    }

    void repeatedHeadingsAreNumbered()
    {
        QCOMPARE(HelpTopics::slugs({u"Keyboard"_s, u"Settings"_s, u"Keyboard"_s, u"Keyboard"_s}),
                 (QStringList{u"keyboard"_s, u"settings"_s, u"keyboard-1"_s, u"keyboard-2"_s}));
    }

    void linksResolveInTheSourceTree_data()
    {
        QTest::addColumn<QString>("from");
        QTest::addColumn<QString>("link");
        QTest::addColumn<QString>("document");
        QTest::addColumn<QString>("section");
        QTest::newRow("anchor") << u"docs/guides/keyboard.md"_s << u"#keyboard-map"_s << u"docs/guides/keyboard.md"_s << u"keyboard-map"_s;
        QTest::newRow("sibling") << u"docs/guides/keyboard.md"_s << u"yazi-mode.md#settings"_s << u"docs/guides/yazi-mode.md"_s << u"settings"_s;
        QTest::newRow("parent") << u"docs/guides/keyboard.md"_s << u"../CAVEATS.md#contextual-help"_s << u"docs/CAVEATS.md"_s << u"contextual-help"_s;
        QTest::newRow("root") << u"docs/integrations/nextcloud.md"_s << u"../../README.md"_s << u"README.md"_s << QString();
        QTest::newRow("from root") << u"README.md"_s << u"docs/guides/tagging.md#settings"_s << u"docs/guides/tagging.md"_s << u"settings"_s;
        QTest::newRow("absolute") << u"docs/guides/keyboard.md"_s << u"/docs/ROADMAP.md"_s << u"docs/ROADMAP.md"_s << QString();
        QTest::newRow("outside") << u"docs/guides/keyboard.md"_s << u"../../../etc/passwd"_s << QString() << QString();
        QTest::newRow("web") << u"README.md"_s << u"https://kde.org/"_s << QString() << QString();
        QTest::newRow("mail") << u"README.md"_s << u"mailto:someone@example.org"_s << QString() << QString();
        QTest::newRow("scheme relative") << u"README.md"_s << u"//example.org/x.md"_s << QString() << QString();
    }

    void linksResolveInTheSourceTree()
    {
        QFETCH(QString, from);
        QFETCH(QString, link);
        QFETCH(QString, document);
        QFETCH(QString, section);
        const HelpTopics::Topic topic = HelpTopics::resolveLink(from, link);
        QCOMPARE(topic.document, document);
        QCOMPARE(topic.section, section);
    }

    void onlineAddressesPointAtTheRepository()
    {
        QCOMPARE(HelpTopics::onlineUrl({u"docs/guides/keyboard.md"_s, u"keyboard-map"_s}),
                 QUrl(u"https://github.com/mikepadiernos/opus-fm/blob/main/docs/guides/keyboard.md#keyboard-map"_s));
        QCOMPARE(HelpTopics::onlineUrl({u"README.md"_s, QString()}), QUrl(u"https://github.com/mikepadiernos/opus-fm/blob/main/README.md"_s));
    }

    void markdownLosesImagesButKeepsTheirText()
    {
        const QString markdown =
            u"<picture>\n  <source srcset=\"dark.svg\">\n  <img src=\"logo.svg\" alt=\"Plasma Opus\" width=\"480\">\n</picture>\n"
            "<a href=\"#features\"><img alt=\"Features\" src=\"https://img.shields.io/x\"></a>\n"
            "![Dual panes](preview.png)\n"
            "[![M15](https://img.shields.io/badge)](docs/ROADMAP.md#m15)\n"
            "| [![Card view][s9]][s9] |\n"
            "<img src=\"no-alt.png\">\n"
            "> [!NOTE]\n> Text\n"
            "  > [!WARNING]\n"_s;
        const QString prepared = HelpTopics::prepareMarkdown(markdown);
        QVERIFY2(!prepared.contains(u"<img"_s) && !prepared.contains(u"<source"_s) && !prepared.contains(u"picture"_s), qPrintable(prepared));
        QVERIFY2(!prepared.contains(u"!["_s), qPrintable(prepared));
        QVERIFY(prepared.contains(u"Plasma Opus"_s));
        QVERIFY(prepared.contains(u"[Features](#features)"_s));
        QVERIFY(prepared.contains(u"Dual panes\n"_s));
        QVERIFY(prepared.contains(u"[M15](docs/ROADMAP.md#m15)"_s));
        QVERIFY(prepared.contains(u"| [Card view][s9] |"_s));
        QVERIFY(prepared.contains(u"> **Note**\n> Text"_s));
        QVERIFY(prepared.contains(u"  > **Warning**"_s));
        QVERIFY(!prepared.contains(u"[!"_s));
    }

    void installedImagesAreKept()
    {
        const QString root = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-file-manager/help/"_s;
        QVERIFY(QDir().mkpath(root + u"docs/screenshots"_s));
        QFile readme(root + u"README.md"_s);
        QVERIFY(readme.open(QIODevice::WriteOnly));
        readme.close();
        QFile shot(root + u"docs/screenshots/shot.png"_s);
        QVERIFY(shot.open(QIODevice::WriteOnly));
        shot.close();
        const auto cleanup = qScopeGuard([&root] {
            QDir(root).removeRecursively();
        });
        const QString markdown =
            u"[![Shot][s1]][s1]\n![Inline](docs/screenshots/shot.png \"title\")\n![Missing](docs/screenshots/missing.png)\n"
            "![Badge](https://img.shields.io/badge.png)\n![Text](docs/guides/keyboard.md)\n\n[s1]: docs/screenshots/shot.png\n"_s;
        const QString file = QString::fromUtf8(QUrl::fromLocalFile(HelpTopics::localPath(u"docs/screenshots/shot.png"_s)).toEncoded());

        // Images installed with the help stay, pointing at their file; the others become their text (#840).
        const QString prepared = HelpTopics::prepareMarkdown(markdown, u"README.md"_s);
        QVERIFY2(prepared.contains(u"[![Shot]("_s + file + u")][s1]"_s), qPrintable(prepared));
        QVERIFY2(prepared.contains(u"![Inline]("_s + file + u")"_s), qPrintable(prepared));
        QVERIFY(prepared.contains(u"Missing\n"_s));
        QVERIFY(prepared.contains(u"Badge\n"_s));
        QVERIFY(prepared.contains(u"Text\n"_s));
        QCOMPARE(prepared.count(u"![("_s), 0);
        QCOMPARE(prepared.count(u"](file:"_s), 2);

        // A document elsewhere resolves the path from its own folder, and without a document every image is text.
        QCOMPARE(HelpTopics::prepareMarkdown(u"![Shot](../screenshots/shot.png)"_s, u"docs/guides/keyboard.md"_s).count(u"](file:"_s), 1);
        QCOMPARE(HelpTopics::prepareMarkdown(markdown).count(u"](file:"_s), 0);
        QCOMPARE(QFileInfo(HelpTopics::installedRoot()).canonicalFilePath(), QFileInfo(root).canonicalFilePath());
    }

    void htmlBlocksBecomeMarkdown()
    {
        const QString markdown =
            u"<p align=\"center\">\n  <strong>A file manager</strong><br>\n  <a href=\"docs/README.md\">Docs</a>\n</p>\n\n"
            "<details>\n<summary>More</summary>\n\nText with <kbd>F1</kbd>.\n</details>\n"_s;
        const QString prepared = HelpTopics::prepareMarkdown(markdown);
        QVERIFY2(!prepared.contains(u"<p"_s) && !prepared.contains(u"</p>"_s) && !prepared.contains(u"<br"_s) && !prepared.contains(u"details"_s),
                 qPrintable(prepared));
        QVERIFY(prepared.contains(u"**A file manager**"_s));
        QVERIFY(prepared.contains(u"[Docs](docs/README.md)"_s));
        QVERIFY(prepared.contains(u"**More**"_s));
        // Inline keys stay, as Qt shows them.
        QVERIFY(prepared.contains(u"<kbd>F1</kbd>"_s));
    }

    void unknownSettingsPagesGetTheInterfaceHelp()
    {
        QCOMPARE(HelpTopics::forSettingsPage(u"no-such-page"_s, u"shortcuts"_s), (HelpTopics::Topic{u"README.md"_s, u"customize-the-interface"_s}));
        // A tab without help of its own gets its page's.
        QCOMPARE(HelpTopics::forSettingsPage(u"input-keyboard"_s, u"no-such-tab"_s), (HelpTopics::Topic{u"docs/guides/keyboard.md"_s, QString()}));
    }

    void everyTopicIsAnInstalledSection()
    {
        const QStringList installed = HelpTopics::installedDocuments();
        for (const HelpTopics::Topic &topic : everyTopic()) {
            QVERIFY2(installed.contains(topic.document), qPrintable(topic.document));
            const QStringList anchors = sourceAnchors(topic.document);
            QVERIFY2(!anchors.isEmpty(), qPrintable(topic.document));
            QVERIFY2(topic.section.isEmpty() || anchors.contains(topic.section), qPrintable(topic.document + u'#' + topic.section));
        }
    }

    void everyInstalledDocumentIsInstalledByCMake()
    {
        QFile cmake(QStringLiteral(OPUSFM_SOURCE_DIR "/src/app/CMakeLists.txt"));
        QVERIFY(cmake.open(QIODevice::ReadOnly));
        const QString rules = QString::fromUtf8(cmake.readAll());
        for (const QString &document : HelpTopics::installedDocuments()) {
            QVERIFY2(rules.contains(u"${PROJECT_SOURCE_DIR}/"_s + document), qPrintable(document));
            QVERIFY2(QFile::exists(QStringLiteral(OPUSFM_SOURCE_DIR "/") + document), qPrintable(document));
        }
    }

    void installedDocumentsAreFoundInTheDataFolders()
    {
        const QString root = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-file-manager/help/"_s;
        const QString document = u"docs/guides/helptopicstest.md"_s;
        QVERIFY(QDir().mkpath(root + u"docs/guides"_s));
        QFile file(root + document);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("# Test\n");
        file.close();
        QCOMPARE(QFileInfo(HelpTopics::localPath(document)).canonicalFilePath(), QFileInfo(file.fileName()).canonicalFilePath());
        QVERIFY(QFile::remove(file.fileName()));
        QVERIFY(HelpTopics::localPath(document).isEmpty());
        QVERIFY(HelpTopics::localPath(QString()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(HelpTopicsTest)
#include "helptopicstest.moc"
