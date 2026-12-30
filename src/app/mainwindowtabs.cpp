// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: tab actions and moving a tab into a new window.

#include "mainwindow.h"

#include "pane.h"
#include "session.h"
#include "symbolicicon.h"
#include "tabmodel.h"

#include <KActionCollection>
#include <KLocalizedString>
#include <KToggleAction>

#include <QGuiApplication>
#include <QScreen>
#include <QStatusBar>

MainWindow *MainWindow::primaryWindow()
{
    return m_primary ? m_primary.data() : this;
}

QList<MainWindow *> MainWindow::secondaryWindows() const
{
    const MainWindow *primary = m_primary ? m_primary.data() : this;
    QList<MainWindow *> windows;
    for (const QPointer<MainWindow> &window : primary->m_secondaryWindows) {
        if (window) {
            windows.append(window.data());
        }
    }
    return windows;
}

MainWindow *MainWindow::moveTabToNewWindow(Pane *pane, int index, const QPoint &globalPos)
{
    if ((pane != m_left && pane != m_right) || index < 0 || index >= pane->tabs()->count()) {
        return nullptr;
    }
    if (pane->tabs()->count() <= 1) {
        statusBar()->showMessage(i18nc("@info:status", "A pane keeps its last tab, so the tab was not moved to a new window."), 5000);
        return nullptr;
    }
    // The view options of the pane, read before the tab leaves it.
    PaneSession view = pane->saveState();
    const std::optional<TabModel::DetachedTab> tab = pane->tabs()->takeTab(index);
    if (!tab) {
        return nullptr;
    }
    view.tabs = {tab->history.current()};
    view.currentTab = 0;
    view.pinnedCount = 0;
    view.lockedTabs.clear();
    view.names.clear();
    view.filterText.clear();
    view.filterScope = -1;

    auto *window = new MainWindow(nullptr, primaryWindow());
    // The new window shows the moved tab instead of the saved session.
    window->m_sessionRestored = true;
    window->m_startupLinkAttempted = true;
    window->m_left->restoreState(view);
    window->m_left->replaceTabsWith(*tab);
    // The second pane opens the same folder for when Dual Pane is turned on.
    window->m_right->restoreState(view);
    for (Pane *target : {window->m_left, window->m_right}) {
        target->copyListingOptions(*pane);
    }
    window->setActivePane(window->m_left);
    window->m_dualLayoutAction->setChecked(false);
    window->resize(size());
    if (!globalPos.isNull()) {
        // Where the platform lets applications place windows, the window opens under the pointer.
        QRect frame(globalPos - QPoint(window->width() / 2, 16), window->size());
        if (const QScreen *screen = QGuiApplication::screenAt(globalPos)) {
            const QRect available = screen->availableGeometry();
            frame.moveLeft(qBound(available.left(), frame.left(), qMax(available.left(), available.right() - frame.width())));
            frame.moveTop(qBound(available.top(), frame.top(), qMax(available.top(), available.bottom() - frame.height())));
        }
        window->move(frame.topLeft());
    }
    window->show();
    window->raise();
    window->activateWindow();
    return window;
}

void MainWindow::setupTabActions(KActionCollection *actions)
{
    QAction *newTab = actions->addAction(QStringLiteral("new_tab"), this, [this] {
        activePane()->newTab();
    });
    newTab->setText(i18nc("@action", "New Tab"));
    newTab->setToolTip(i18nc("@info:tooltip", "Open a new tab in the active pane"));
    newTab->setIcon(QIcon::fromTheme(QStringLiteral("tab-new")));
    actions->setDefaultShortcut(newTab, Qt::CTRL | Qt::Key_T);

    QAction *closeTab = actions->addAction(QStringLiteral("close_tab"), this, [this] {
        activePane()->closeCurrentTab();
    });
    closeTab->setText(i18nc("@action", "Close Tab"));
    closeTab->setIcon(QIcon::fromTheme(QStringLiteral("tab-close")));
    actions->setDefaultShortcut(closeTab, Qt::CTRL | Qt::Key_W);

    QAction *reopenTab = actions->addAction(QStringLiteral("reopen_closed_tab"), this, [this] {
        activePane()->tabs()->reopenClosedTab();
    });
    reopenTab->setText(i18nc("@action", "Reopen Closed Tab"));
    reopenTab->setIcon(QIcon::fromTheme(QStringLiteral("edit-undo")));
    actions->setDefaultShortcut(reopenTab, Qt::CTRL | Qt::SHIFT | Qt::Key_T);

    QAction *nextTab = actions->addAction(QStringLiteral("next_tab"), this, [this] {
        activePane()->tabs()->activateNext();
    });
    nextTab->setText(i18nc("@action", "Next Tab"));
    actions->setDefaultShortcut(nextTab, Qt::CTRL | Qt::Key_Tab);

    QAction *previousTab = actions->addAction(QStringLiteral("previous_tab"), this, [this] {
        activePane()->tabs()->activatePrevious();
    });
    previousTab->setText(i18nc("@action", "Previous Tab"));
    actions->setDefaultShortcut(previousTab, Qt::CTRL | Qt::SHIFT | Qt::Key_Tab);

    QAction *lastTab = actions->addAction(QStringLiteral("activate_last_tab"), this, [this] {
        TabModel *tabs = activePane()->tabs();
        tabs->setCurrentIndex(tabs->count() - 1);
    });
    lastTab->setText(i18nc("@action", "Activate Last Tab"));
    lastTab->setIcon(SymbolicIcon::fromTheme(QStringLiteral("go-last-view")));

    for (int i = 1; i <= 9; ++i) {
        QAction *tabN = actions->addAction(QStringLiteral("activate_tab_%1").arg(i), this, [this, i] {
            activePane()->tabs()->setCurrentIndex(i - 1);
        });
        tabN->setText(i18nc("@action %1 is a tab number", "Activate Tab %1", i));
        actions->setDefaultShortcut(tabN, QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_0 + i)));
    }
}
