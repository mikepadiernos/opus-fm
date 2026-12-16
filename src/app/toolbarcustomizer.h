// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "toolbaritems.h"
#include "toolbarreference.h"

#include <KConfigGroup>

#include <QHash>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPoint>
#include <QPointer>
#include <QStringList>

class QAction;
class KActionCollection;
class KToolBar;
class Pane;
class QDockWidget;
class QDomDocument;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QMainWindow;
class QMenu;
class QMenuBar;
class QMimeData;
class QPushButton;
class QToolBar;
class ToolbarItemsEditor;

class ToolbarCustomizer : public QObject
{
    Q_OBJECT

public:
    ToolbarCustomizer(KToolBar *toolbar, KActionCollection *actions, QMainWindow *window, const QList<Pane *> &panes = {});

    void setEditing(bool editing);
    void applyAppearanceSettings();
    void resetToDefaults();
    bool prepareKdeToolbarEditor(QDomDocument &document);
    void finishKdeToolbarEditor();
    void prepareGuiRebuild();
    void toolbarRebuilt(KToolBar *toolbar);
    QStringList toolbarConfiguration() const;
    void setToolbarConfiguration(const QStringList &actions);
    /**
     * Keeps a saved command's place on the main toolbar before its action is
     * deleted, with an unavailable item that is saved under the same name.
     */
    void keepCustomItem(QAction *action);
    /// Connects unavailable custom items on every toolbar to saved commands that exist again.
    void refreshCustomItems();
    /**
     * Whether @p toolbar has changed since customization began. Toolbar edits
     * are saved as they are made, so this compares saved settings.
     */
    bool hasSessionChanges(QToolBar *toolbar) const;
    /// Restores @p toolbar as it was when customization began, leaving other toolbars and menus unchanged.
    void revertToolbar(QToolBar *toolbar);
    /// Restores @p toolbar's default items and appearance, leaving other toolbars and menus unchanged.
    void resetToolbar(QToolBar *toolbar);

Q_SIGNALS:
    void editingChanged(bool editing);
    void toolbarSettingsRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct MenuSnapshot {
        QPointer<QMenu> menu;
        QList<QAction *> actions;
    };

    void populateActions();
    void filterActions(const QString &text);
    QList<QMenu *> menus() const;
    void installButtonFilter(QAction *action);
    QList<QToolBar *> toolbars() const;
    QAction *actionForButton(QObject *button) const;
    QAction *actionForPersistenceName(const QString &name) const;
    QAction *toolbarItem(const QString &name) const;
    QAction *mainToolbarCustomItem(const QString &name);
    QPair<KConfigGroup, KConfigGroup> entryGroups(QAction *action, QToolBar *toolbar) const;
    QToolBar *toolbarFor(QAction *action) const;
    Pane *paneFor(QToolBar *toolbar) const;
    QString persistenceName(QAction *action) const;
    QString kindForAction(QAction *action) const;
    void startActionDrag(QAction *action, QToolBar *toolbar);
    void startPaletteDrag(const QPoint &position);
    void showActionMenu(QAction *action, const QPoint &globalPosition);
    void showToolbarMenu(QToolBar *toolbar, const QPoint &globalPosition);
    /// Adds main-toolbar placement and label choices to @p menu.
    void addToolbarLayoutMenu(QMenu *menu);
    /// Applies the saved main-toolbar area, if one was chosen.
    void applyToolbarLayout();
    void applyAppearance(QAction *action);
    void saveToolbar();
    void restoreToolbar();
    void handleToolbarDrop(const QMimeData *mimeData, const QPoint &position, QToolBar *target, bool append = false);
    void handleMenuDrop(QMenu *target, const QMimeData *mimeData, const QPoint &position);
    void saveMenuCustomizations(QMenu *menu);
    void restoreMenuCustomizations();
    void removeToolbarItem(const QString &kind, const QString &name);
    QString toolbarKey(QToolBar *toolbar) const;
    QString toolbarTitle(QToolBar *toolbar) const;
    KConfigGroup toolbarGroup(QToolBar *toolbar) const;
    ToolbarItems::Snapshot captureToolbar(QToolBar *toolbar) const;
    Pane *paneOwning(QAction *action) const;
    void populateSessionMenu(QMenu *menu, bool reset);
    void confirmResetToolbar(QToolBar *toolbar);
    void restoreMainToolbar(const ToolbarItems::Snapshot *snapshot);
    void restorePaneToolbar(Pane *pane, const ToolbarItems::Snapshot *snapshot);
    void rebuildDefaultToolbar();
    /// The built-in actions that the reference tracks, so actions introduced by updates can be marked new.
    QStringList referenceNames() const;
    /// Remembers the current built-in actions, so they are no longer marked new.
    void rememberReferenceNames();
    /// The menus that contain each menu bar action, such as "View › Sort By".
    QHash<QAction *, QString> menuLocations() const;
    bool canAddItem(QListWidgetItem *item, QToolBar *toolbar) const;
    /// Adds a listed action, separator or spacer to the end of @p toolbar without dragging.
    void addItem(QListWidgetItem *item, QToolBar *toolbar);
    void populateAddMenu(QMenu *menu, bool prefixed);
    void updateAddButton();
    /// The entries of @p toolbar that Items on This Toolbar lists, in order.
    QList<QAction *> listedToolbarItems(QToolBar *toolbar) const;
    QToolBar *toolbarForKey(const QString &key) const;
    /// Lists the current toolbar's entries in Items on This Toolbar.
    void populateToolbarItems();
    /// Lists the entries again once pending toolbar changes are done.
    void scheduleToolbarItems();
    /// Moves @p action one listed place earlier (@p offset -1) or later (+1) on its toolbar, without dragging.
    void moveToolbarItem(QAction *action, int offset);
    /// Removes @p action from its toolbar, keeping the action or saved command it shows.
    void removeFromToolbar(QAction *action);

    QPointer<KToolBar> m_toolbar;
    KActionCollection *m_actions = nullptr;
    QPointer<QMainWindow> m_window;
    QPointer<QMenuBar> m_menuBar;
    QDockWidget *m_dock = nullptr;
    QLineEdit *m_filter = nullptr;
    QListWidget *m_actionList = nullptr;
    QPushButton *m_addButton = nullptr;
    ToolbarItemsEditor *m_itemsEditor = nullptr;
    QLabel *m_newActionsNote = nullptr;
    /// The reference entries of the listed actions, by name, for searching.
    QHash<QString, ToolbarReference::Entry> m_referenceEntries;
    /// Built-in actions that were not available when the toolbars were last customized.
    QStringList m_newActions;
    QList<Pane *> m_panes;
    struct ToolbarSnapshot {
        QPointer<QAction> action;
        QString kind;
    };
    struct EditorAlias {
        QAction *action;
        QPointer<QAction> original;
        QString iconName;
        QString iconText;
    };
    QList<ToolbarSnapshot> m_defaultToolbarActions;
    QList<MenuSnapshot> m_defaultMenus;
    QList<EditorAlias> m_editorAliases;
    /// Each toolbar's saved settings when customization began, by toolbarKey().
    QHash<QString, ToolbarItems::Snapshot> m_sessionSnapshots;
    QPointer<QAction> m_pressedAction;
    QPointer<QMenu> m_pressedMenu;
    QPoint m_pressPosition;
    QPoint m_palettePressPosition;
    bool m_editing = false;
    bool m_forwardingNativeMenu = false;
    bool m_restoring = false;
    bool m_saveScheduled = false;
    bool m_itemsScheduled = false;
    quint64 m_saveGeneration = 0;
};
