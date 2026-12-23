// SPDX-License-Identifier: GPL-3.0-or-later

#include "colorschemes.h"
#include "folderview.h"
#include "labelcolor.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"
#include "tabcolors.h"
#include "tabmodel.h"

#include <KActionCollection>
#include <KSharedConfig>

#include <QAbstractItemView>
#include <QDir>
#include <QFile>
#include <QPointer>
#include <QScopeGuard>
#include <QScrollBar>
#include <QSet>
#include <QSplitter>
#include <QStandardPaths>
#include <QStyle>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

class TabsTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    QUrl m_a;
    QUrl m_b;
    QUrl m_c;

    /// The active pane, showing exactly @p urls as tabs.
    static Pane *paneWith(MainWindow &window, const QList<QUrl> &urls)
    {
        window.openUrls({urls.first()});
        Pane *pane = window.activePane();
        while (pane->tabs()->count() > 1) {
            pane->tabs()->closeTab(0);
        }
        for (int i = 1; i < urls.size(); ++i) {
            pane->openInNewTab(urls.at(i));
        }
        return pane;
    }

    static QTabBar *tabBarOf(Pane *pane)
    {
        return pane->findChild<QTabBar *>();
    }

    static QWidget *closeButton(QTabBar *bar, int index)
    {
        const auto side = static_cast<QTabBar::ButtonPosition>(bar->style()->styleHint(QStyle::SH_TabBar_CloseButtonPosition, nullptr, bar));
        return bar->tabButton(index, side);
    }

    static QStringList tabTexts(QTabBar *bar)
    {
        QStringList texts;
        for (int i = 0; i < bar->count(); ++i) {
            texts.append(bar->tabText(i).remove(u'&'));
        }
        return texts;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        for (const char *name : {"a", "b", "c"}) {
            QVERIFY(QDir(m_root.path()).mkpath(QLatin1String(name)));
        }
        m_a = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("a")));
        m_b = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("b")));
        m_c = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("c")));
    }

    void init()
    {
        Settings::setConfirmClosingMultipleTabs(false);
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->syncNow();
        KSharedConfig::openConfig()->deleteGroup(QStringLiteral("TabColors"));
        KSharedConfig::openConfig()->group(QStringLiteral("Confirmations")).writeEntry("ConfirmClosingMultipleTabs", false);
        KSharedConfig::openConfig()->syncNow();
    }

    void pinnedAndLockedTabsShowStateAndNoCloseButton()
    {
        MainWindow window;
        Pane *pane = paneWith(window, {m_a, m_b, m_c});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        pane->tabs()->setPinned(0, true);
        pane->tabs()->setPinned(1, true);
        pane->tabs()->setLocked(1, true);

        QTabBar *bar = tabBarOf(pane);
        QCOMPARE(bar->tabIcon(0).name(), QStringLiteral("pin"));
        QCOMPARE(bar->tabIcon(1).name(), QStringLiteral("pin"));
        QVERIFY(bar->tabToolTip(1).contains(QStringLiteral("Pinned")));
        QVERIFY(bar->tabToolTip(1).contains(QStringLiteral("Locked")));
        QVERIFY(!closeButton(bar, 0)->isVisible());
        QVERIFY(!closeButton(bar, 1)->isVisible());
        QVERIFY(closeButton(bar, 2)->isVisible());

        pane->tabs()->setLocked(1, false);
        pane->tabs()->setPinned(1, false);
        QVERIFY(closeButton(bar, 1)->isVisible());
    }

    void lockedTabOpensFoldersInNewTabs()
    {
        MainWindow window;
        Pane *pane = paneWith(window, {m_a});
        pane->tabs()->setLocked(0, true);
        pane->setUrl(m_b);
        QCOMPARE(pane->tabs()->urls(), (QList<QUrl>{m_a, m_b}));
        QCOMPARE(pane->url(), m_b);
    }

    void customNameReplacesTheFolderName()
    {
        MainWindow window;
        Pane *pane = paneWith(window, {m_a});
        pane->tabs()->setName(0, QStringLiteral("Work"));
        QCOMPARE(tabBarOf(pane)->tabText(0), QStringLiteral("Work"));
        pane->tabs()->setName(0, QString());
        QCOMPARE(tabBarOf(pane)->tabText(0), QStringLiteral("a"));
    }

    void colourAppliesToEveryTabOfTheFolder()
    {
        MainWindow window;
        window.openUrls({m_a, m_a});
        const int active = window.activePane()->tabs()->urls().indexOf(m_a);
        const int inactive = window.inactivePane()->tabs()->urls().indexOf(m_a);
        window.tabColors()->setColor(m_a, LabelColor::Green);
        // Coloured tab text keeps its hue but stays readable on the tab bar.
        const QColor green = ColorSchemes::readable(LabelColors::rgb(LabelColor::Green), tabBarOf(window.activePane())->palette().color(QPalette::Window), 4.5);
        QCOMPARE(tabBarOf(window.activePane())->tabTextColor(active), green);
        QCOMPARE(tabBarOf(window.inactivePane())->tabTextColor(inactive), green);
        Settings::setShowTabColors(false);
        window.applySettings();
        QVERIFY(!tabBarOf(window.activePane())->tabTextColor(active).isValid());
        QCOMPARE(window.tabColors()->colorFor(m_a), LabelColor::Green);
        Settings::setShowTabColors(true);
        window.applySettings();
        QCOMPARE(tabBarOf(window.activePane())->tabTextColor(active), green);
        window.tabColors()->setColor(m_a, LabelColor::None);
        QVERIFY(!tabBarOf(window.activePane())->tabTextColor(active).isValid());
    }

    void draggingAcrossThePinnedBoundaryIsUndone()
    {
        MainWindow window;
        Pane *pane = paneWith(window, {m_a, m_b});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        pane->tabs()->setPinned(0, true);
        QTabBar *bar = tabBarOf(pane);
        bar->moveTab(1, 0);
        QCOMPARE(pane->tabs()->urls(), (QList<QUrl>{m_a, m_b}));
        QCOMPARE(tabTexts(bar), QStringList({QStringLiteral("a"), QStringLiteral("b")}));
    }

    void sessionKeepsPinsLocksAndNames()
    {
        Settings::setNewTabsAfterCurrent(false);
        {
            MainWindow window;
            Pane *pane = paneWith(window, {m_a, m_b, m_c});
            pane->tabs()->setPinned(2, true);
            pane->tabs()->setLocked(1, true);
            pane->tabs()->setName(2, QStringLiteral("Bee"));
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(window.close());
        }
        MainWindow window;
        window.openUrls({});
        TabModel *tabs = window.activePane()->tabs();
        QCOMPARE(tabs->urls(), (QList<QUrl>{m_c, m_a, m_b}));
        QCOMPARE(tabs->pinnedCount(), 1);
        QVERIFY(tabs->isLocked(1));
        QCOMPARE(tabs->nameAt(2), QStringLiteral("Bee"));
    }

    void restoredStackedTabRemainsVisible_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("underscores") << QStringLiteral("__ Records");
        QTest::newRow("plain") << QStringLiteral("Records");
    }

    void restoredStackedTabRemainsVisible()
    {
        QFETCH(QString, name);
        QVERIFY(QDir(m_root.path()).mkdir(name));
        const QUrl records = QUrl::fromLocalFile(m_root.filePath(name));
        const bool originalTogether = Settings::stackedTabBarsTogether();
        const bool originalAlways = Settings::alwaysShowTabBar();
        const auto originalStartup = Settings::startupMode();
        const auto restore = qScopeGuard([=] {
            Settings::setStackedTabBarsTogether(originalTogether);
            Settings::setAlwaysShowTabBar(originalAlways);
            Settings::setStartupMode(originalStartup);
        });
        Settings::setStackedTabBarsTogether(true);
        Settings::setAlwaysShowTabBar(true);
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        {
            MainWindow window;
            window.setAttribute(Qt::WA_DeleteOnClose, false);
            window.openUrls({m_a});
            window.actionCollection()->action(QStringLiteral("dual_layout"))->setChecked(true);
            window.setStackedLayout(true);
            auto *splitter = window.findChild<QSplitter *>(QStringLiteral("paneSplitter"));
            QVERIFY(splitter);
            auto *second = qobject_cast<Pane *>(splitter->widget(1));
            QVERIFY(second);
            second->setUrl(records);
            window.resize(1280, 900);
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(window.close());
        }
        MainWindow restored;
        restored.openUrls({});
        restored.resize(1280, 900);
        restored.show();
        QVERIFY(QTest::qWaitForWindowExposed(&restored));
        auto *splitter = restored.findChild<QSplitter *>(QStringLiteral("paneSplitter"));
        QVERIFY(splitter);
        auto *second = qobject_cast<Pane *>(splitter->widget(1));
        QVERIFY(second);
        QCOMPARE(second->url(), records);
        QTabBar *bar = tabBarOf(second);
        QVERIFY(bar);
        QCOMPARE(bar->count(), 1);
        QCOMPARE(bar->tabText(0), name);
        QTRY_VERIFY(bar->isVisible());
        QTRY_VERIFY(bar->width() > 0 && bar->height() > 0);
        QTRY_VERIFY(bar->rect().intersects(bar->tabRect(0)));
        const QRect tabArea(bar->mapTo(&restored, bar->tabRect(0).topLeft()), bar->tabRect(0).size());
        const QImage withLabel = restored.grab(tabArea).toImage();
        bar->setTabText(0, QString());
        const QImage withoutLabel = restored.grab(tabArea).toImage();
        QVERIFY(withLabel != withoutLabel);
    }

    void historyRestoresSelectionAndScroll()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("a")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("b")));
        for (int i = 0; i < 80; ++i) {
            QFile file(root.filePath(QStringLiteral("a/%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QFile other(root.filePath(QStringLiteral("b/other.txt")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl first = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/005.txt")));
        const QUrl missing = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/006.txt")));
        const QUrl otherUrl = QUrl::fromLocalFile(other.fileName());
        MainWindow window;
        Pane *pane = paneWith(window, {a});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 80);
        view->selectUrls({first, missing});
        auto *scroll = view->currentView()->verticalScrollBar();
        QTRY_VERIFY(scroll->maximum() > 5);
        scroll->setValue(5);
        QCOMPARE(scroll->value(), 5);
        pane->setUrl(b);
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({otherUrl});
        QVERIFY(QFile::remove(missing.toLocalFile()));
        pane->goBack();
        QTRY_COMPARE(view->itemCount(), 79);
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QTRY_COMPARE(view->selectedItems().first().url(), first);
        QTRY_COMPARE(scroll->value(), 5);
        pane->goForward();
        QTRY_COMPARE(view->itemCount(), 1);
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QTRY_COMPARE(view->selectedItems().first().url(), otherUrl);
    }

    void historyRestorePreferences_data()
    {
        QTest::addColumn<bool>("selection");
        QTest::addColumn<bool>("scrollPosition");
        QTest::newRow("selection only") << true << false;
        QTest::newRow("scroll only") << false << true;
        QTest::newRow("neither") << false << false;
    }

    void historyRestorePreferences()
    {
        QFETCH(bool, selection);
        QFETCH(bool, scrollPosition);
        Settings::setRestoreHistorySelection(selection);
        Settings::setRestoreHistoryScroll(scrollPosition);
        const auto restore = qScopeGuard([] {
            Settings::setRestoreHistorySelection(true);
            Settings::setRestoreHistoryScroll(true);
        });
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("a")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("b")));
        for (int i = 0; i < 80; ++i) {
            QFile file(root.filePath(QStringLiteral("a/%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        MainWindow window;
        Pane *pane = paneWith(window, {QUrl::fromLocalFile(root.filePath(QStringLiteral("a")))});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 80);
        const QUrl selected = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/005.txt")));
        view->selectUrls({selected});
        auto *scroll = view->currentView()->verticalScrollBar();
        QTRY_VERIFY(scroll->maximum() > 5);
        scroll->setValue(5);
        pane->setUrl(QUrl::fromLocalFile(root.filePath(QStringLiteral("b"))));
        QTRY_COMPARE(view->itemCount(), 0);
        pane->goBack();
        QTRY_COMPARE(view->itemCount(), 80);
        QTRY_COMPARE(view->selectedItems().size(), selection ? 1 : 0);
        QTRY_COMPARE(scroll->value(), scrollPosition ? 5 : 0);
        if (selection) {
            QCOMPARE(view->selectedItems().first().url(), selected);
        }
    }

    void sameFolderTabsKeepIndependentSelections()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        for (const QString &name : {QStringLiteral("first"), QStringLiteral("second")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const QUrl folder = QUrl::fromLocalFile(root.path());
        const QUrl first = QUrl::fromLocalFile(root.filePath(QStringLiteral("first")));
        const QUrl second = QUrl::fromLocalFile(root.filePath(QStringLiteral("second")));
        MainWindow window;
        Pane *pane = paneWith(window, {folder});
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 2);
        view->selectUrls({first});
        pane->openInNewTab(folder, true);
        QCOMPARE(pane->tabs()->historyAt(0).currentViewState().selectedUrls, QList<QUrl>{first});
        QVERIFY(view->selectedItems().isEmpty());
        view->selectUrls({second});
        pane->tabs()->setCurrentIndex(0);
        QVERIFY(pane->tabs()->historyAt(0).currentViewState().valid);
        QTRY_VERIFY(!view->isLoading());
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QTRY_COMPARE(view->selectedItems().first().url(), first);
        pane->tabs()->setCurrentIndex(1);
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QTRY_COMPARE(view->selectedItems().first().url(), second);
    }

    void tabChangesDuringLoadingKeepEachTabsState()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("a")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("b")));
        for (int i = 0; i < 80; ++i) {
            QFile file(root.filePath(QStringLiteral("a/%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QFile other(root.filePath(QStringLiteral("b/other.txt")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl selected = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/005.txt")));
        const QUrl revealed = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/070.txt")));
        const QUrl otherUrl = QUrl::fromLocalFile(other.fileName());
        MainWindow window;
        Pane *pane = paneWith(window, {a});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        auto *scroll = view->currentView()->verticalScrollBar();

        // The first tab remembers a selection and scroll position in a, then shows b.
        QTRY_COMPARE(view->itemCount(), 80);
        view->selectUrls({selected});
        QTRY_VERIFY(scroll->maximum() > 5);
        scroll->setValue(5);
        pane->setUrl(b);
        QTRY_COMPARE(view->itemCount(), 1);
        QTRY_VERIFY(!view->isLoading());
        // A second tab shows b with its own selection.
        pane->openInNewTab(b, true);
        QTRY_VERIFY(!view->isLoading());
        view->selectUrls({otherUrl});

        // Going back in the first tab, then switching away before its listing finishes.
        pane->tabs()->setCurrentIndex(0);
        QTRY_VERIFY(!view->isLoading());
        pane->goBack();
        QCOMPARE(pane->url(), a);
        pane->tabs()->setCurrentIndex(1);
        // A late end of the first tab's listing doesn't restore its state into the second tab.
        Q_EMIT view->loadingChanged(false);
        QTRY_COMPARE(view->url(), b);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QCOMPARE(view->selectedItems().size(), 1);
        QCOMPARE(view->selectedItems().first().url(), otherUrl);

        // The first tab still gets its own state back once it is shown.
        pane->tabs()->setCurrentIndex(0);
        QTRY_COMPARE(view->itemCount(), 80);
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QCOMPARE(view->selectedItems().first().url(), selected);
        QTRY_COMPARE(scroll->value(), 5);

        // A reveal started in one tab isn't finished in another tab showing the same folder.
        pane->openInNewTab(b, true);
        QTRY_VERIFY(!view->isLoading());
        pane->revealUrl(revealed);
        QCOMPARE(pane->url(), a);
        pane->tabs()->setCurrentIndex(0);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QCOMPARE(view->selectedItems().size(), 1);
        QCOMPARE(view->selectedItems().first().url(), selected);

        // Moving a tab while its folder loads keeps its state with it.
        pane->tabs()->setCurrentIndex(1);
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        view->selectUrls({otherUrl});
        pane->tabs()->setCurrentIndex(0);
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        pane->goBack();
        QVERIFY(pane->tabs()->moveTab(0, 2));
        QCOMPARE(pane->tabs()->currentIndex(), 2);
        QTRY_COMPARE(view->itemCount(), 80);
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QCOMPARE(view->selectedItems().first().url(), selected);

        // Closing the loading tab leaves the tab shown next with its own state.
        const int loading = pane->tabs()->currentIndex();
        const int next = loading == pane->tabs()->count() - 1 ? loading - 1 : loading + 1;
        pane->tabs()->setCurrentIndex(next);
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        view->selectUrls({otherUrl});
        pane->tabs()->setCurrentIndex(loading);
        QTRY_VERIFY(!view->isLoading());
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        pane->goBack();
        QVERIFY(pane->tabs()->closeTab(loading));
        Q_EMIT view->loadingChanged(false);
        QCOMPARE(pane->tabs()->count(), 2);
        QTRY_COMPARE(view->url(), b);
        QTRY_VERIFY(!view->isLoading());
        QTRY_COMPARE(view->selectedItems().size(), 1);
        QTest::qWait(100);
        QCOMPARE(view->selectedItems().first().url(), otherUrl);
    }

    /// Folders a, with 80 files and a subfolder sub, and b, with one file, for the loading tests (#497).
    static bool makeLoadingFolders(const QTemporaryDir &root)
    {
        if (!QDir(root.path()).mkpath(QStringLiteral("a/sub")) || !QDir(root.path()).mkdir(QStringLiteral("b"))) {
            return false;
        }
        for (int i = 0; i < 80; ++i) {
            QFile file(root.filePath(QStringLiteral("a/%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            if (!file.open(QIODevice::WriteOnly)) {
                return false;
            }
        }
        QFile other(root.filePath(QStringLiteral("b/other.txt")));
        return other.open(QIODevice::WriteOnly);
    }

    static QList<QUrl> selectedUrls(FolderView *view)
    {
        QList<QUrl> urls;
        for (const KFileItem &item : view->selectedItems()) {
            urls.append(item.url());
        }
        return urls;
    }

    void closingARevealingTabDoesNotRevealInTheNextTab()
    {
        QTemporaryDir root;
        QVERIFY(makeLoadingFolders(root));
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl revealed = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/070.txt")));
        MainWindow window;
        Pane *pane = paneWith(window, {b});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_VERIFY(!view->isLoading());

        // A tab for a that was never shown takes the revealing tab's place when it closes.
        pane->openInNewTab(a, false);
        pane->revealUrl(revealed);
        QCOMPARE(pane->url(), a);
        QVERIFY(pane->tabs()->closeTab(0));
        QCOMPARE(pane->tabs()->currentIndex(), 0);
        QCOMPARE(pane->url(), a);
        QTRY_COMPARE(view->itemCount(), 81);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QVERIFY2(view->selectedItems().isEmpty(), "the closed tab's reveal isn't finished in the tab shown next");
        QCOMPARE(view->currentView()->verticalScrollBar()->value(), 0);
    }

    void closingAnEarlierTabKeepsTheCurrentTabsReveal()
    {
        QTemporaryDir root;
        QVERIFY(makeLoadingFolders(root));
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl revealed = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/070.txt")));
        MainWindow window;
        Pane *pane = paneWith(window, {b});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        pane->openInNewTab(b, true);
        QTRY_VERIFY(!view->isLoading());

        // Closing an earlier tab shifts the revealing tab's index, but it is still the same tab.
        pane->revealUrl(revealed);
        QVERIFY(pane->tabs()->closeTab(0));
        QCOMPARE(pane->url(), a);
        QTRY_COMPARE(selectedUrls(view), QList<QUrl>{revealed});

        // Moving the revealing tab keeps its reveal too.
        pane->openInNewTab(b, false);
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        pane->revealUrl(revealed);
        QVERIFY(pane->tabs()->moveTab(0, 1));
        QCOMPARE(pane->tabs()->currentIndex(), 1);
        QTRY_COMPARE(selectedUrls(view), QList<QUrl>{revealed});
    }

    void goingUpThenSwitchingToASameFolderTabKeepsItsSelection()
    {
        QTemporaryDir root;
        QVERIFY(makeLoadingFolders(root));
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl sub = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/sub")));
        MainWindow window;
        Pane *pane = paneWith(window, {sub});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_VERIFY(!view->isLoading());

        // Go Up selects the folder left in its own tab, not in another tab showing the parent.
        pane->openInNewTab(a, false);
        pane->goUp();
        QCOMPARE(pane->url(), a);
        pane->tabs()->setCurrentIndex(1);
        QCOMPARE(pane->url(), a);
        QTRY_COMPARE(view->itemCount(), 81);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QVERIFY2(!selectedUrls(view).contains(sub), "the other tab's Go Up doesn't select its folder here");

        // In its own tab, Go Up still selects the folder left.
        pane->tabs()->setCurrentIndex(0);
        pane->setUrl(sub);
        QTRY_VERIFY(!view->isLoading());
        pane->goUp();
        QTRY_COMPARE(selectedUrls(view), QList<QUrl>{sub});
    }

    void movingALoadingTabToANewWindowKeepsItsState()
    {
        QTemporaryDir root;
        QVERIFY(makeLoadingFolders(root));
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl selected = QUrl::fromLocalFile(root.filePath(QStringLiteral("a/005.txt")));
        const QUrl otherUrl = QUrl::fromLocalFile(root.filePath(QStringLiteral("b/other.txt")));
        MainWindow window;
        Pane *pane = paneWith(window, {a});
        window.resize(600, 300);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 81);
        view->selectUrls({selected});
        pane->setUrl(b);
        QTRY_VERIFY(!view->isLoading());
        pane->openInNewTab(b, true);
        QTRY_VERIFY(!view->isLoading());
        view->selectUrls({otherUrl});

        // The first tab goes back to a, and moves to a new window before its listing finishes.
        pane->tabs()->setCurrentIndex(0);
        QTRY_VERIFY(!view->isLoading());
        pane->goBack();
        QCOMPARE(pane->url(), a);
        QPointer<MainWindow> moved = window.moveTabToNewWindow(pane, 0);
        QVERIFY(moved);
        const auto closeMoved = qScopeGuard([&moved] {
            delete moved.data();
        });
        Q_EMIT view->loadingChanged(false);

        // The tab left behind keeps its own selection.
        QCOMPARE(pane->url(), b);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QCOMPARE(selectedUrls(view), QList<QUrl>{otherUrl});

        // The moved tab gets its state back in the new window. The new window lists the folder while the old
        // pane may still be listing it, and KIO can then report some items to the new lister twice; see
        // "Folders listed twice at once" in docs/CAVEATS.md. This test is about the tab's state, so it counts
        // each item once.
        FolderView *movedView = moved->activePane()->view();
        QCOMPARE(moved->activePane()->url(), a);
        QTRY_VERIFY(movedView->itemCount() >= 81 && !movedView->isLoading());
        const auto selectedOnce = [movedView] {
            const QList<QUrl> urls = selectedUrls(movedView);
            return QSet<QUrl>(urls.cbegin(), urls.cend());
        };
        QTRY_COMPARE(selectedOnce(), QSet<QUrl>{selected});

        // A late end of loading in one pane leaves the other pane's selection alone.
        Pane *other = window.inactivePane();
        QVERIFY(other && other != pane);
        other->setUrl(b);
        QTRY_VERIFY(!other->view()->isLoading());
        other->view()->selectUrls({otherUrl});
        pane->setUrl(a);
        Q_EMIT view->loadingChanged(false);
        QTRY_VERIFY(!view->isLoading());
        QTest::qWait(100);
        QCOMPARE(other->url(), b);
        QCOMPARE(selectedUrls(other->view()), QList<QUrl>{otherUrl});
    }

    void historyRestoresSelectionInsideExpandedFolders()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("a/one/two")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("a/three")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("b")));
        QFile file(root.filePath(QStringLiteral("a/one/two/item.txt")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QFile other(root.filePath(QStringLiteral("a/three/other.txt")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.close();
        QFile missing(root.filePath(QStringLiteral("a/one/two/missing.txt")));
        QVERIFY(missing.open(QIODevice::WriteOnly));
        missing.close();
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a")));
        const QUrl b = QUrl::fromLocalFile(root.filePath(QStringLiteral("b")));
        const QUrl item = QUrl::fromLocalFile(file.fileName());
        const QUrl otherItem = QUrl::fromLocalFile(other.fileName());
        const QUrl missingItem = QUrl::fromLocalFile(missing.fileName());
        MainWindow window;
        Pane *pane = paneWith(window, {a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 2);
        auto *tree = qobject_cast<QTreeView *>(view->currentView());
        QVERIFY(tree);
        QModelIndex one = tree->model()->match(tree->model()->index(0, 0), Qt::DisplayRole, QStringLiteral("one")).first();
        tree->expand(one);
        QTRY_COMPARE(tree->model()->rowCount(one), 1);
        QModelIndex two = tree->model()->index(0, 0, one);
        tree->expand(two);
        QTRY_COMPARE(tree->model()->rowCount(two), 2);
        QModelIndex three = tree->model()->match(tree->model()->index(0, 0), Qt::DisplayRole, QStringLiteral("three")).first();
        tree->expand(three);
        QTRY_COMPARE(tree->model()->rowCount(three), 1);
        view->selectUrls({item, otherItem, missingItem});
        QCOMPARE(view->selectedItems().size(), 3);
        pane->setUrl(b);
        QTRY_COMPARE(view->itemCount(), 0);
        QVERIFY(QFile::remove(missing.fileName()));
        pane->goBack();
        QTRY_COMPARE(view->selectedItems().size(), 2);
        QList<QUrl> selected;
        for (const KFileItem &selectedItem : view->selectedItems()) {
            selected.append(selectedItem.url());
        }
        QVERIFY(selected.contains(item));
        QVERIFY(selected.contains(otherItem));
    }
};

QTEST_MAIN(TabsTest)

#include "tabstest.moc"
