// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "yazimode.h"

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QUrl>
#include <QWidget>

class QAction;
class QActionGroup;
class FolderView;
class KNewFileMenu;
class KUrlNavigator;
class QMenu;
class QVBoxLayout;
class YaziColumns;

/**
 * A chooser's folder browser, with Details, Grid and Yazi presentations and
 * navigation, visibility, sorting and folder-creation actions. Presentation
 * choices last for this browser and do not write folder formats.
 */
class ChooserBrowser : public QWidget
{
    Q_OBJECT

public:
    /**
     * Creates a browser whose navigation follows @p navigator.
     * @param navigator the chooser's location bar
     * @param multiple whether the request permits selecting several files
     * @param parent owning widget
     */
    explicit ChooserBrowser(KUrlNavigator *navigator, bool multiple, QWidget *parent = nullptr);
    /// The folder listing shared by all three presentations.
    FolderView *view() const;
    /// The actions for Details, Grid and Yazi presentation.
    QList<QAction *> viewActions() const;

Q_SIGNALS:
    /// Requests confirmation of the selection in the middle Yazi column.
    void selectionConfirmed();

protected:
    /// Handles chooser confirmation keys sent to @p watched in @p event.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class ViewMode {
        Details,
        Grid,
        Yazi
    };

    /// Creates a themed action with @p name, @p text, @p icon and optional @p shortcut.
    QAction *action(const QString &name, const QString &text, const QString &icon, const QKeySequence &shortcut = {});
    /// Creates the shared view actions and their exclusive group.
    void createViewActions();
    /// Creates the context menu and chooser navigation actions.
    void createContextMenu();
    /// Adds the folder-creation action and its native KDE prompt.
    void addNewFolderAction();
    /// Adds selection and properties actions to the chooser menu.
    void addSelectionActions();
    /// Adds the sort key, direction and folders-first actions to @p menu.
    void addSortingMenu(QMenu *menu);
    /// Creates buttons for the shared view actions and context menu.
    QWidget *createControls();
    /// Keeps actions in step with the listing and location bar.
    void connectView();
    /// Applies @p mode without replacing the folder model or selection.
    void setViewMode(ViewMode mode);
    /// Creates and connects the borrowed-view Yazi columns.
    void initializeColumns();
    /// Restricts the configured Yazi key preset to chooser-supported commands.
    void configureYaziKeys();
    /// Runs a supported Yazi @p command, repeating movement @p count times.
    void runYaziCommand(YaziMode::Command command, int count);
    /// Reflects navigation, selection, visibility and sorting in the actions.
    void updateActions();
    /// Navigates to @p folder and selects @p item after listing it.
    void showItem(const QUrl &folder, const QUrl &item);
    /// Selects the pending item once its folder has finished listing.
    void applyPendingSelection();

    KUrlNavigator *m_navigator;
    FolderView *m_view;
    QVBoxLayout *m_layout;
    bool m_multiple;
    ViewMode m_mode = ViewMode::Details;
    QActionGroup *m_viewActions = nullptr;
    QActionGroup *m_sortActions = nullptr;
    QMenu *m_menu = nullptr;
    QAction *m_back = nullptr;
    QAction *m_forward = nullptr;
    QAction *m_up = nullptr;
    QAction *m_hidden = nullptr;
    QAction *m_reverse = nullptr;
    QAction *m_foldersFirst = nullptr;
    QAction *m_newFolder = nullptr;
    QAction *m_properties = nullptr;
    KNewFileMenu *m_newFileMenu = nullptr;
    YaziColumns *m_columns = nullptr;
    QHash<YaziMode::Command, QAction *> m_commandActions;
    QUrl m_pendingFolder;
    QUrl m_pendingItem;
};
