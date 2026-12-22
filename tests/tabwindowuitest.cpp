// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "pane.h"
#include "tabmodel.h"

#include <KSharedConfig>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QMenu>
#include <QMouseEvent>
#include <QPointer>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

class TabWindowUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QUrl url(const QString &relative) const
    {
        return QUrl::fromLocalFile(QDir(m_root.path()).filePath(relative));
    }

    /// Opens the first and second test folders as the active pane's tabs.
    static Pane *paneWithTwoTabs(MainWindow &window, const QUrl &first, const QUrl &second)
    {
        window.openUrls({});
        Pane *pane = window.activePane();
        pane->setUrl(first);
        pane->openInNewTab(second, true);
        return pane;
    }

    static void sendMouse(QWidget *widget, QEvent::Type type, const QPoint &pos, Qt::MouseButton button, Qt::MouseButtons buttons)
    {
        QMouseEvent event(type, QPointF(pos), QPointF(widget->mapToGlobal(pos)), button, buttons, Qt::NoModifier);
        QApplication::sendEvent(widget, &event);
    }

    static bool sessionSaved()
    {
        KSharedConfig::openStateConfig()->reparseConfiguration();
        return KSharedConfig::openStateConfig()->hasGroup(QStringLiteral("Session"));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        for (const QString &folder : {QStringLiteral("a"), QStringLiteral("b/sub"), QStringLiteral("c")}) {
            QVERIFY(QDir(m_root.path()).mkpath(folder));
        }
    }

    void init()
    {
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->syncNow();
    }

    void movedTabKeepsHistoryNameAndPin()
    {
        QPointer<MainWindow> moved;
        {
            MainWindow window;
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            Pane *pane = paneWithTwoTabs(window, url(QStringLiteral("a")), url(QStringLiteral("b")));
            pane->setUrl(url(QStringLiteral("b/sub")));
            pane->openInNewTab(url(QStringLiteral("c")), false);
            TabModel *tabs = pane->tabs();
            QCOMPARE(tabs->count(), 3);
            tabs->setName(1, QStringLiteral("Work"));
            tabs->setPinned(1, true);
            QCOMPARE(tabs->urlAt(0), url(QStringLiteral("b/sub")));
            // A tab closed earlier stays the one Reopen Closed Tab restores.
            QVERIFY(tabs->closeTab(2));
            pane->openInNewTab(url(QStringLiteral("a")), false);

            moved = window.moveTabToNewWindow(pane, 0);
            QVERIFY(moved);
            QCOMPARE(window.secondaryWindows(), QList<MainWindow *>{moved.data()});
            QCOMPARE(moved->primaryWindow(), &window);
            QVERIFY(QTest::qWaitForWindowExposed(moved.data()));
            QVERIFY(!moved->isDualLayout());

            QCOMPARE(tabs->count(), 2);
            QCOMPARE(tabs->urls(), (QList<QUrl>{url(QStringLiteral("a")), url(QStringLiteral("a"))}));
            QCOMPARE(tabs->pinnedCount(), 0);

            TabModel *movedTabs = moved->activePane()->tabs();
            QCOMPARE(movedTabs->count(), 1);
            QCOMPARE(movedTabs->currentUrl(), url(QStringLiteral("b/sub")));
            QCOMPARE(movedTabs->nameAt(0), QStringLiteral("Work"));
            QVERIFY(movedTabs->isPinned(0));
            QVERIFY(movedTabs->canGoBack());
            movedTabs->goBack();
            QCOMPARE(movedTabs->currentUrl(), url(QStringLiteral("b")));
            // The new window's replaced placeholder tab is not a closed tab.
            QCOMPARE(movedTabs->reopenClosedTab(), -1);

            QCOMPARE(tabs->reopenClosedTab(), 2);
            QCOMPARE(tabs->currentUrl(), url(QStringLiteral("c")));
            QCOMPARE(tabs->reopenClosedTab(), -1);

            // Closing the new window leaves the session of the first one alone.
            QVERIFY(moved->close());
            QTRY_VERIFY(moved.isNull());
            QVERIFY(!sessionSaved());
            QVERIFY(window.secondaryWindows().isEmpty());

            moved = window.moveTabToNewWindow(pane, 1);
            QVERIFY(moved);
        }
        // Windows opened for moved tabs close with the first window, whose services they use.
        QVERIFY(moved.isNull());
    }

    void lastTabStays()
    {
        MainWindow window;
        window.openUrls({url(QStringLiteral("a"))});
        Pane *pane = window.activePane();
        while (pane->tabs()->count() > 1) {
            pane->tabs()->closeTab(0);
        }
        QCOMPARE(window.moveTabToNewWindow(pane, 0), nullptr);
        QCOMPARE(pane->tabs()->count(), 1);
        QVERIFY(window.secondaryWindows().isEmpty());
        QVERIFY(window.statusBar()->currentMessage().contains(QStringLiteral("last tab")));
    }

    void contextMenuMovesTab()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = paneWithTwoTabs(window, url(QStringLiteral("a")), url(QStringLiteral("b")));
        QTabBar *tabBar = pane->tabBar();
        QTRY_VERIFY(tabBar->isVisible());

        bool enabled = false;
        QTimer::singleShot(0, &window, [&enabled] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            if (auto *action = menu->findChild<QAction *>(QStringLiteral("moveTabToNewWindow"))) {
                enabled = action->isEnabled();
                action->trigger();
            }
            menu->close();
        });
        QVERIFY(QMetaObject::invokeMethod(tabBar, "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, tabBar->tabRect(0).center())));
        QVERIFY(enabled);
        QTRY_COMPARE(window.secondaryWindows().size(), 1);
        MainWindow *moved = window.secondaryWindows().constFirst();
        QCOMPARE(moved->activePane()->tabs()->currentUrl(), url(QStringLiteral("a")));
        QCOMPARE(pane->tabs()->urls(), QList<QUrl>{url(QStringLiteral("b"))});

        // With one tab left, the entry is offered but unavailable.
        bool offered = false;
        enabled = true;
        QTimer::singleShot(0, &window, [&offered, &enabled] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            if (auto *action = menu->findChild<QAction *>(QStringLiteral("moveTabToNewWindow"))) {
                offered = true;
                enabled = action->isEnabled();
            }
            menu->close();
        });
        QVERIFY(QMetaObject::invokeMethod(tabBar, "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, tabBar->tabRect(0).center())));
        QVERIFY(offered);
        QVERIFY(!enabled);
    }

    void draggingTabOutOfTheBarMovesIt()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = paneWithTwoTabs(window, url(QStringLiteral("a")), url(QStringLiteral("b")));
        QTabBar *tabBar = pane->tabBar();
        QTRY_VERIFY(tabBar->isVisible());

        // A drag along the bar only reorders the tabs.
        const QPoint start = tabBar->tabRect(0).center();
        sendMouse(tabBar, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseMove, start + QPoint(4, 0), Qt::NoButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseButtonRelease, start + QPoint(4, 0), Qt::LeftButton, Qt::NoButton);
        QTest::qWait(50);
        QVERIFY(window.secondaryWindows().isEmpty());
        QCOMPARE(pane->tabs()->count(), 2);

        // Dragged away from the bar, the tab opens in a new window.
        const QPoint outside(start.x(), tabBar->height() + 4 * qMax(24, tabBar->height()));
        sendMouse(tabBar, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseMove, start + QPoint(0, 10), Qt::NoButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseMove, outside, Qt::NoButton, Qt::LeftButton);
        QCOMPARE(tabBar->cursor().shape(), Qt::DragMoveCursor);
        sendMouse(tabBar, QEvent::MouseButtonRelease, outside, Qt::LeftButton, Qt::NoButton);
        QVERIFY(tabBar->cursor().shape() != Qt::DragMoveCursor);
        QTRY_COMPARE(window.secondaryWindows().size(), 1);
        MainWindow *moved = window.secondaryWindows().constFirst();
        QCOMPARE(moved->activePane()->tabs()->currentUrl(), url(QStringLiteral("a")));
        QCOMPARE(pane->tabs()->urls(), QList<QUrl>{url(QStringLiteral("b"))});

        // The last tab stays, however far it is dragged.
        const QPoint last = tabBar->tabRect(0).center();
        sendMouse(tabBar, QEvent::MouseButtonPress, last, Qt::LeftButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseMove, outside, Qt::NoButton, Qt::LeftButton);
        sendMouse(tabBar, QEvent::MouseButtonRelease, outside, Qt::LeftButton, Qt::NoButton);
        QTest::qWait(50);
        QCOMPARE(window.secondaryWindows().size(), 1);
        QCOMPARE(pane->tabs()->count(), 1);
    }

    void newWindowSharesTheFirstWindowsServices()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = paneWithTwoTabs(window, url(QStringLiteral("a")), url(QStringLiteral("b")));
        MainWindow *moved = window.moveTabToNewWindow(pane, 1);
        QVERIFY(moved);
        // The new window shares the first window's services rather than starting its own.
        QCOMPARE(moved->desktopTray(), window.desktopTray());
        QCOMPARE(moved->cloudSync(), window.cloudSync());
        QCOMPARE(moved->kwinIntegration(), window.kwinIntegration());
        QCOMPARE(moved->dropDownWindow(), window.dropDownWindow());
        QCOMPARE(moved->property("opusServiceOwner").value<QObject *>(), &window);
    }
};

QTEST_MAIN(TabWindowUiTest)

#include "tabwindowuitest.moc"
