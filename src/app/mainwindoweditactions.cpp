// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: Edit menu actions.

#include "mainwindow.h"

#include "folderview.h"
#include "pane.h"
#include "symbolicicon.h"

#include <KActionCollection>
#include <KIO/FileUndoManager>
#include <KLocalizedString>
#include <KStandardAction>

#include <QApplication>
#include <QClipboard>
#include <QMenu>

void MainWindow::setupEditActions(KActionCollection *actions)
{
    // KIO's undo history is shared by every window; parent its prompts and
    // errors to the window that asked, and skip a stale trigger, which KIO
    // would assert on. KIO's redo isn't offered: see the redo evaluation in
    // docs/refinements/03-interaction.md.
    m_undoAction = KStandardAction::undo(
        this,
        [this] {
            KIO::FileUndoManager *undo = KIO::FileUndoManager::self();
            if (undo->isUndoAvailable()) {
                undo->uiInterface()->setParentWidget(this);
                undo->undo();
            }
        },
        actions);
    m_undoAction->setEnabled(KIO::FileUndoManager::self()->isUndoAvailable());
    // The platform alternates (Shift+Delete for cut, Backspace for back…)
    // collide with the file-manager bindings below, so pin single keys.
    QAction *cutAction = KStandardAction::cut(this, &MainWindow::cut, actions);
    actions->setDefaultShortcut(cutAction, Qt::CTRL | Qt::Key_X);
    QAction *copyAction = KStandardAction::copy(this, &MainWindow::copy, actions);
    actions->setDefaultShortcut(copyAction, Qt::CTRL | Qt::Key_C);
    m_pasteAction = KStandardAction::paste(this, &MainWindow::paste, actions);
    actions->setDefaultShortcut(m_pasteAction, Qt::CTRL | Qt::Key_V);
    actions->setDefaultShortcut(m_undoAction, Qt::CTRL | Qt::Key_Z);
    KStandardAction::selectAll(
        this,
        [this] {
            activePane()->view()->selectAll();
        },
        actions);
    // Navigation actions have no default shortcuts; Preferences › Keyboard › Navigation can give them keys no other action uses.
    QAction *deselectAll = actions->addAction(QStringLiteral("deselect_all"), this, [this] {
        activePane()->view()->clearSelection();
    });
    deselectAll->setText(i18nc("@action", "Deselect All"));
    deselectAll->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-select-none")));
    QAction *invertSelection = actions->addAction(QStringLiteral("invert_selection"), this, [this] {
        activePane()->view()->invertSelection();
    });
    invertSelection->setText(i18nc("@action", "Invert Selection"));
    invertSelection->setToolTip(i18nc("@info:tooltip", "Select the items that aren't selected and deselect the others"));
    invertSelection->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-select-invert")));

    auto *selectMenu = new QMenu(i18nc("@menu", "Select"), this);
    QAction *selectPattern = selectMenu->addAction(i18nc("@action:inmenu", "Select by Pattern…"));
    connect(selectPattern, &QAction::triggered, this, [this] {
        selectByPattern(true);
    });
    QAction *deselectPattern = selectMenu->addAction(i18nc("@action:inmenu", "Deselect by Pattern…"));
    connect(deselectPattern, &QAction::triggered, this, [this] {
        selectByPattern(false);
    });
    QAction *selectPaths = actions->addAction(QStringLiteral("select_by_path_filter"));
    selectPaths->setText(i18nc("@action:inmenu", "Select by Path Filter…"));
    selectMenu->addAction(selectPaths);
    connect(selectPaths, &QAction::triggered, this, [this] {
        selectByPathFilter(true);
    });
    QAction *deselectPaths = actions->addAction(QStringLiteral("deselect_by_path_filter"));
    deselectPaths->setText(i18nc("@action:inmenu", "Deselect by Path Filter…"));
    selectMenu->addAction(deselectPaths);
    connect(deselectPaths, &QAction::triggered, this, [this] {
        selectByPathFilter(false);
    });
    QAction *selectQuery = actions->addAction(QStringLiteral("select_by_query"));
    selectQuery->setText(i18nc("@action:inmenu", "Select by Query…"));
    selectQuery->setToolTip(i18nc("@info:tooltip", "Select items that match a search query, such as tag:holiday type:image/*"));
    selectMenu->addAction(selectQuery);
    connect(selectQuery, &QAction::triggered, this, [this] {
        selectByQuery(true);
    });
    QAction *deselectQuery = actions->addAction(QStringLiteral("deselect_by_query"));
    deselectQuery->setText(i18nc("@action:inmenu", "Deselect by Query…"));
    selectMenu->addAction(deselectQuery);
    connect(deselectQuery, &QAction::triggered, this, [this] {
        selectByQuery(false);
    });
    selectMenu->addSeparator();
    QAction *saveSelection = selectMenu->addAction(i18nc("@action:inmenu", "Save Selection Filter…"));
    connect(saveSelection, &QAction::triggered, this, &MainWindow::saveSelectionFilter);
    m_selectionFiltersMenu = selectMenu->addMenu(i18nc("@menu", "Saved Selection Filters"));
    connect(m_selectionFiltersMenu, &QMenu::aboutToShow, this, &MainWindow::populateSelectionFilters);
    actions->addAction(QStringLiteral("select_menu"), selectMenu->menuAction());

    QAction *copyPath = actions->addAction(QStringLiteral("copy_path"), this, [this] {
        const KFileItemList items = actionItemsOrRoot();
        QStringList paths;
        for (const KFileItem &item : items) {
            paths.append(item.url().toDisplayString(QUrl::PreferLocalFile));
        }
        QApplication::clipboard()->setText(paths.join(QLatin1Char('\n')));
    });
    copyPath->setText(i18nc("@action", "Copy Path"));
    copyPath->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy-path")));
}
