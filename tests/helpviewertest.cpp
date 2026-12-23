// SPDX-License-Identifier: GPL-3.0-or-later

// Context-sensitive help (#541): the help viewer opens installed topics at
// their section, follows links, explains missing help, and the main window,
// Preferences and supported dialogs open the topic for where help was asked.

#include "helpviewer.h"
#include "helptopics.h"
#include "keyboardmapdialog.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"
#include "settingsdialog.h"

#include <KActionCollection>
#include <KFilePlacesModel>
#include <KHelpMenu>
#include <KSharedConfig>
#include <KStandardAction>
#include <KStandardShortcut>

#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPushButton>
#include <QScopeGuard>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextDocument>

using namespace Qt::StringLiterals;

namespace
{
QString helpRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-file-manager/help/"_s;
}

bool writeDocument(const QString &document, const QByteArray &contents)
{
    const QString path = helpRoot() + document;
    if (!QDir().mkpath(QFileInfo(path).path())) {
        return false;
    }
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

QByteArray longDocument(const QByteArray &title, const QList<QByteArray> &headings)
{
    QByteArray text = "# " + title + "\n\n";
    for (const QByteArray &heading : headings) {
        text += "## " + heading + "\n\n";
        for (int i = 0; i < 60; ++i) {
            text += "Line " + QByteArray::number(i) + " of " + heading + ".\n\n";
        }
    }
    return text;
}

QPushButton *dialogHelpButton(const QWidget *dialog)
{
    const auto boxes = dialog->findChildren<QDialogButtonBox *>();
    for (const QDialogButtonBox *box : boxes) {
        if (QPushButton *help = box->button(QDialogButtonBox::Help)) {
            return help;
        }
    }
    return nullptr;
}

HelpViewer *viewerOf(QWidget *window)
{
    return window->findChild<HelpViewer *>(QString(), Qt::FindDirectChildrenOnly);
}
}

class HelpViewerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"a"_s));
        QVERIFY(QDir(m_root.path()).mkpath(u"b"_s));
        Settings::self()->setDefaults();
        Settings::self()->save();
        QDir(helpRoot()).removeRecursively();
        QVERIFY(writeDocument(u"README.md"_s,
                              longDocument("Plasma Opus", {"Features", "Customize the interface"})
                                  + "See the [keyboard guide](docs/guides/keyboard.md#vim-style-navigation), the [roadmap](docs/ROADMAP.md#m32) and "
                                    "[KDE](https://kde.org/).\n"));
        QVERIFY(writeDocument(u"docs/guides/keyboard.md"_s,
                              longDocument("Keyboard", {"Keyboard map", "Vim-style navigation", "Import and export", "Navigation", "The Shortcuts tab"})
                                  + "Back to the [map](#keyboard-map).\n"));
        QVERIFY(writeDocument(u"docs/guides/yazi-mode.md"_s, longDocument("Yazi mode", {"Settings", "Keyboard", "Keyboard"})));
    }

    void cleanupTestCase()
    {
        QDir(helpRoot()).removeRecursively();
    }

    void opensATopicAtItsSection()
    {
        HelpViewer viewer;
        viewer.show();
        QVERIFY(QTest::qWaitForWindowExposed(&viewer));
        viewer.showTopic({u"docs/guides/keyboard.md"_s, u"vim-style-navigation"_s});
        QVERIFY(!viewer.isShowingMissingHelp());
        QCOMPARE(viewer.browser()->textCursor().block().text(), u"Vim-style navigation"_s);
        QVERIFY(viewer.browser()->verticalScrollBar()->value() > 0);

        // A repeated heading is found by its numbered anchor.
        viewer.showTopic({u"docs/guides/yazi-mode.md"_s, u"keyboard-1"_s});
        const QTextBlock block = viewer.browser()->textCursor().block();
        QCOMPARE(block.text(), u"Keyboard"_s);
        QVERIFY(block.previous().isValid());
        QVERIFY(viewer.browser()->document()->toPlainText().indexOf(u"Keyboard"_s) < block.position());

        // An unknown section opens the document at its start.
        viewer.showTopic({u"docs/guides/keyboard.md"_s, u"no-such-section"_s});
        QCOMPARE(viewer.browser()->verticalScrollBar()->value(), 0);
        QCOMPARE(viewer.browser()->textCursor().position(), 0);
    }

    void followsLinksAndGoesBack()
    {
        HelpViewer viewer;
        QList<QUrl> opened;
        viewer.setUrlOpener([&opened](const QUrl &url) {
            opened.append(url);
        });
        viewer.showTopic({u"README.md"_s, u"features"_s});
        QVERIFY(viewer.browser()->document()->toPlainText().contains(u"keyboard guide"_s));

        viewer.followLink(QUrl(u"docs/guides/keyboard.md#vim-style-navigation"_s));
        QCOMPARE(viewer.topic(), (HelpTopics::Topic{u"docs/guides/keyboard.md"_s, u"vim-style-navigation"_s}));
        QCOMPARE(viewer.browser()->textCursor().block().text(), u"Vim-style navigation"_s);

        // An anchor stays in the document.
        viewer.followLink(QUrl(u"#keyboard-map"_s));
        QCOMPARE(viewer.topic().document, u"docs/guides/keyboard.md"_s);
        QCOMPARE(viewer.browser()->textCursor().block().text(), u"Keyboard map"_s);

        auto *back = viewer.findChild<QPushButton *>(u"helpBack"_s);
        QVERIFY(back && back->isEnabled());
        back->click();
        QCOMPARE(viewer.topic(), (HelpTopics::Topic{u"README.md"_s, u"features"_s}));
        QVERIFY(!back->isEnabled());

        // Documents that aren't installed, and other sites, open in the browser only when followed.
        QVERIFY(opened.isEmpty());
        viewer.followLink(QUrl(u"docs/ROADMAP.md#m32"_s));
        viewer.followLink(QUrl(u"https://kde.org/"_s));
        QCOMPARE(opened, (QList<QUrl>{QUrl(u"https://github.com/mikepadiernos/opus-fm/blob/main/docs/ROADMAP.md#m32"_s), QUrl(u"https://kde.org/"_s)}));
        QCOMPARE(viewer.topic().document, u"README.md"_s);

        // Links that leave the documentation are ignored.
        viewer.followLink(QUrl(u"../../etc/passwd"_s));
        QCOMPARE(opened.size(), 2);
        QCOMPARE(viewer.topic().document, u"README.md"_s);
    }

    void showsInstalledScreenshotsButNotRemoteImages()
    {
        QImage wide(1200, 300, QImage::Format_RGB32);
        wide.fill(Qt::red);
        QVERIFY(QDir().mkpath(helpRoot() + u"docs/screenshots"_s));
        QVERIFY(wide.save(helpRoot() + u"docs/screenshots/wide.png"_s));
        QVERIFY(writeDocument(u"docs/guides/tagging.md"_s,
                              "# Tagging\n\n![Wide](../screenshots/wide.png)\n\n![Badge](https://img.shields.io/badge.png)\n\n"
                              "[Full size](../screenshots/wide.png)\n"));
        const auto cleanup = qScopeGuard([] {
            QFile::remove(helpRoot() + u"docs/guides/tagging.md"_s);
            QDir(helpRoot() + u"docs/screenshots"_s).removeRecursively();
        });
        HelpViewer viewer;
        QList<QUrl> opened;
        viewer.setUrlOpener([&opened](const QUrl &url) {
            opened.append(url);
        });
        viewer.showTopic({u"docs/guides/tagging.md"_s, QString()});
        QTextDocument *document = viewer.browser()->document();

        // The installed screenshot is shown, narrowed to the reading width (#840).
        const QUrl local = QUrl::fromLocalFile(HelpTopics::localPath(u"docs/screenshots/wide.png"_s));
        const QImage shown = document->resource(QTextDocument::ImageResource, local).value<QImage>();
        QCOMPARE(shown.width(), 640);
        QCOMPARE(shown.pixelColor(10, 10), QColor(Qt::red));
        QVERIFY(document->toPlainText().contains(u"Badge"_s));
        QVERIFY(document->toPlainText().contains(u"Full size"_s));
        QVERIFY2(document->toHtml().contains(u"<img src=\""_s + QString::fromUtf8(local.toEncoded())), qPrintable(document->toHtml()));

        // Remote images and files outside the help aren't loaded.
        QCOMPARE(viewer.browser()->loadResource(QTextDocument::ImageResource, QUrl(u"https://img.shields.io/badge.png"_s)).value<QImage>().size(), QSize(1, 1));
        QCOMPARE(viewer.browser()->loadResource(QTextDocument::ImageResource, QUrl::fromLocalFile(m_root.filePath(u"a"_s))).value<QImage>().size(),
                 QSize(1, 1));

        // A link to the screenshot opens it in the image viewer rather than as a document.
        viewer.followLink(QUrl(u"../screenshots/wide.png"_s));
        QCOMPARE(opened, QList<QUrl>{local});
        QCOMPARE(viewer.topic().document, u"docs/guides/tagging.md"_s);
    }

    void explainsMissingHelp()
    {
        HelpViewer viewer;
        QList<QUrl> opened;
        viewer.setUrlOpener([&opened](const QUrl &url) {
            opened.append(url);
        });
        const HelpTopics::Topic missing{u"docs/guides/tagging.md"_s, u"settings"_s};
        viewer.showTopic(missing);
        QVERIFY(viewer.isShowingMissingHelp());
        const QString text = viewer.browser()->document()->toPlainText();
        QVERIFY2(text.contains(u"docs/guides/tagging.md"_s), qPrintable(text));
        QVERIFY(text.contains(u"online"_s));
        QVERIFY(opened.isEmpty());

        // The page's link is the only way it opens the online documentation.
        viewer.followLink(HelpTopics::onlineUrl(missing));
        QCOMPARE(opened, QList<QUrl>{HelpTopics::onlineUrl(missing)});

        // Installed help replaces the explanation.
        viewer.showTopic({u"README.md"_s, QString()});
        QVERIFY(!viewer.isShowingMissingHelp());
    }

    void reusesTheWindowsViewer()
    {
        QWidget window;
        HelpViewer *first = HelpViewer::open(&window, {u"README.md"_s, QString()});
        HelpViewer *second = HelpViewer::open(&window, {u"docs/guides/keyboard.md"_s, QString()});
        QCOMPARE(first, second);
        QCOMPARE(second->topic().document, u"docs/guides/keyboard.md"_s);
        QVERIFY(second->testAttribute(Qt::WA_DeleteOnClose));
    }

    void helpButtonsOpenTheirTopicOnTheHelpKey()
    {
        QDialog dialog;
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
        const HelpTopics::Topic topic{u"docs/guides/keyboard.md"_s, u"import-and-export"_s};
        QPushButton *help = HelpViewer::addHelpButton(buttons, topic);
        QCOMPARE(buttons->button(QDialogButtonBox::Help), help);
        QCOMPARE(help->shortcut(), KStandardShortcut::shortcut(KStandardShortcut::Help).value(0));
        help->click();
        HelpViewer *viewer = viewerOf(&dialog);
        QVERIFY(viewer);
        QCOMPARE(viewer->topic(), topic);

        // A key the button already has is kept.
        QPushButton other;
        other.setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
        HelpViewer::useHelpShortcut(&other);
        QCOMPARE(other.shortcut(), QKeySequence(Qt::CTRL | Qt::Key_H));
    }

    void keyboardMapHasHelp()
    {
        KeyboardMapDialog dialog(nullptr);
        QPushButton *help = dialogHelpButton(&dialog);
        QVERIFY(help);
        help->click();
        QVERIFY(viewerOf(&dialog));
        QCOMPARE(viewerOf(&dialog)->topic(), HelpTopics::forContext(HelpTopics::Context::KeyboardMap));
    }

    void preferencesHelpFollowsThePageAndTab_data()
    {
        QTest::addColumn<QString>("page");
        QTest::addColumn<QString>("tab");
        QTest::addColumn<QString>("title");
        QTest::addColumn<QString>("document");
        QTest::addColumn<QString>("section");
        QTest::newRow("vim") << u"input-keyboard"_s << u"vim-mode"_s << u"Vim Mode"_s << u"docs/guides/keyboard.md"_s << u"vim-style-navigation"_s;
        QTest::newRow("keyboard hints") << u"input-keyboard"_s << u"keyboard-hints"_s << u"Keyboard Hints"_s << u"docs/guides/keyboard.md"_s
                                        << u"keyboard-hint-settings"_s;
        QTest::newRow("yazi keyboard") << u"view-file-columns"_s << u"keyboard"_s << u"Keyboard"_s << u"docs/guides/yazi-mode.md"_s << u"keyboard-1"_s;
        QTest::newRow("yazi layouts") << u"view-file-columns"_s << u"workspace-layouts"_s << u"Workspace Layouts"_s << u"docs/guides/yazi-mode.md"_s
                                      << u"workspace-layouts"_s;
        QTest::newRow("tag privacy") << u"tag"_s << u"privacy"_s << u"Privacy"_s << u"docs/guides/tagging.md"_s << u"privacy-tab"_s;
        QTest::newRow("embedded metadata") << u"tag"_s << u"embedded-metadata"_s << u"Embedded Metadata"_s << u"docs/guides/tagging.md"_s
                                           << u"embedded-metadata-tab"_s;
        QTest::newRow("terminal") << u"utilities-terminal"_s << u"embedded-terminal"_s << u"Embedded Terminal"_s << u"docs/integrations/kde-plasma.md"_s
                                  << u"terminals-and-command-history"_s;
        QTest::newRow("tools") << u"utilities-terminal"_s << u"search"_s << u"Search"_s << u"README.md"_s << u"manage-files"_s;
        QTest::newRow("baloo") << u"plasma"_s << u"baloo"_s << u"Baloo"_s << u"docs/integrations/kde-plasma.md"_s << u"search-and-indexing"_s;
        QTest::newRow("terminal integration") << u"applications-other"_s << u"terminal"_s << u"Terminal"_s << u"docs/integrations/kde-plasma.md"_s
                                              << u"terminals-and-command-history"_s;
        QTest::newRow("packages") << u"applications-other"_s << u"packages"_s << u"Packages"_s << u"docs/integrations/kde-plasma.md"_s
                                  << u"archives-and-application-packages"_s;
        QTest::newRow("nextcloud") << u"folder-cloud"_s << u"nextcloud"_s << u"Nextcloud"_s << u"docs/integrations/nextcloud.md"_s
                                   << u"nextcloud-settings-m30"_s;
        QTest::newRow("interface") << u"window"_s << u"folders-and-tabs"_s << u"Folders and Tabs"_s << u"README.md"_s << u"customize-the-interface"_s;
    }

    void preferencesHelpFollowsThePageAndTab()
    {
        QFETCH(QString, page);
        QFETCH(QString, tab);
        QFETCH(QString, title);
        QFETCH(QString, document);
        QFETCH(QString, section);
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QVERIFY(dialog.showPageRef({page, tab}));
        QCOMPARE(dialog.currentPageRef(), (SettingsPages::PageRef{page, tab}));
        bool titled = false;
        const auto tabWidgets = dialog.currentPage()->widget()->findChildren<QTabWidget *>();
        for (const QTabWidget *tabs : tabWidgets) {
            titled = titled || tabs->tabText(tabs->currentIndex()).remove(u'&') == title;
        }
        QVERIFY2(titled, qPrintable(title));
        QCOMPARE(dialog.helpTopic(), (HelpTopics::Topic{document, section}));

        QPushButton *help = dialogHelpButton(&dialog);
        QVERIFY(help);
        help->click();
        HelpViewer *viewer = viewerOf(&dialog);
        QVERIFY(viewer);
        QCOMPARE(viewer->topic(), (HelpTopics::Topic{document, section}));
    }

    void everyPreferencesPageHasHelp()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QCOMPARE(dialog.pageIds(), HelpTopics::settingsPageIds());
        // Help is looked up by tab key, so each key must name a tab of the dialog.
        const QList<SettingsPages::PageRef> refs = dialog.pageRefs();
        for (const QString &page : HelpTopics::settingsPageIds()) {
            for (const QString &tab : HelpTopics::settingsTabKeys(page)) {
                QVERIFY2(refs.contains({page, tab}), qPrintable(page + u'/' + tab));
            }
        }
        QPushButton *help = dialogHelpButton(&dialog);
        QVERIFY(help);
        QCOMPARE(help->shortcut(), KStandardShortcut::shortcut(KStandardShortcut::Help).value(0));
    }

    void handbookOpensTheHelpForTheFocus()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAction *handbook = window.actionCollection()->action(KStandardAction::name(KStandardAction::HelpContents));
        QVERIFY(handbook);
        QVERIFY(handbook->isEnabled());
        const QList<QKeySequence> keys = handbook->shortcuts();
        QCOMPARE(keys, KStandardShortcut::shortcut(KStandardShortcut::Help));
        // KDE's Help menu no longer asks KHelpCenter for a handbook that isn't there.
        auto *helpMenu = window.findChild<KHelpMenu *>();
        QVERIFY(helpMenu);
        QVERIFY(!QObject::disconnect(handbook, &QAction::triggered, helpMenu, nullptr));

        handbook->trigger();
        HelpViewer *viewer = viewerOf(&window);
        QVERIFY(viewer);
        QCOMPARE(viewer->topic(), HelpTopics::forContext(HelpTopics::Context::MainWindow));
        QVERIFY(!viewer->isShowingMissingHelp());
        QCOMPARE(viewer->browser()->textCursor().block().text(), u"Features"_s);

        window.activePane()->setYaziMode(true);
        handbook->trigger();
        QCOMPARE(viewerOf(&window), viewer);
        QCOMPARE(viewer->topic(), HelpTopics::forContext(HelpTopics::Context::YaziMode));
        window.activePane()->setYaziMode(false);

        // Rerouting the action keeps the shortcuts the user gave it.
        QCOMPARE(handbook->shortcuts(), keys);
    }

    void realDocumentationOpensAtEveryTopic()
    {
        // Qt renders the headings as GitHub does, so each topic finds its heading.
        for (const QString &document : HelpTopics::installedDocuments()) {
            QFile source(QStringLiteral(OPUSFM_SOURCE_DIR "/") + document);
            QVERIFY(source.open(QIODevice::ReadOnly));
            QVERIFY(writeDocument(document, source.readAll()));
        }
        QList<HelpTopics::Topic> topics;
        for (const QString &id : HelpTopics::settingsPageIds()) {
            topics.append(HelpTopics::forSettingsPage(id, QString()));
            for (const QString &key : HelpTopics::settingsTabKeys(id)) {
                topics.append(HelpTopics::forSettingsPage(id, key));
            }
        }
        for (const HelpTopics::Context context : {HelpTopics::Context::MainWindow,
                                                  HelpTopics::Context::YaziMode,
                                                  HelpTopics::Context::TagPanel,
                                                  HelpTopics::Context::KeyboardMap,
                                                  HelpTopics::Context::KeymapImport,
                                                  HelpTopics::Context::NextcloudAccounts}) {
            topics.append(HelpTopics::forContext(context));
        }
        HelpViewer viewer;
        for (const HelpTopics::Topic &topic : std::as_const(topics)) {
            viewer.showTopic(topic);
            QVERIFY2(!viewer.isShowingMissingHelp(), qPrintable(topic.document));
            if (!topic.section.isEmpty()) {
                const QTextBlock block = viewer.browser()->textCursor().block();
                QVERIFY2(block.blockFormat().headingLevel() > 0, qPrintable(topic.document + u'#' + topic.section));
                // A repeated heading's anchor is its slug and a number.
                const QString heading = HelpTopics::slug(block.text());
                QVERIFY2(topic.section == heading || topic.section.startsWith(heading + u'-'), qPrintable(topic.section + u" at "_s + heading));
            }
        }
        QVERIFY(!viewer.browser()->document()->toPlainText().contains(u"<img"_s));
    }

private:
    QTemporaryDir m_root;
};

QTEST_MAIN(HelpViewerTest)
#include "helpviewertest.moc"
