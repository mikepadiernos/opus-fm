// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: moving a tab into a new window.

#include "mainwindow.h"

#include "pane.h"
#include "session.h"
#include "tabmodel.h"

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
