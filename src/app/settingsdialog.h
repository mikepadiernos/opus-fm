// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "activityassociations.h"
#include "helptopics.h"
#include "settingsimpact.h"
#include "settingspages.h"
#include "settingspersistence.h"
#include "settingsvalidation.h"
#include "yazimode.h"

#include <KConfigDialog>
#include <KFilePlacesModel>
#include <QHash>
#include <QKeySequence>
#include <QMap>
#include <QPointer>

#include <functional>
#include <optional>

class AccentColorChooser;
class ActivityAssociationsEditor;
class ActivityController;
class ColorSchemeCombo;
class DesktopTray;
class DesktopWorkspacesEditor;
class EmbeddedMetadataKeyList;
class EmbeddedMetadataMappingTable;
class FieldTemplateEditor;
class HiddenItemsList;
class KKeySequenceWidget;
class KMessageWidget;
class KeymapImportDialog;
class SettingsRestoreDialog;
class SettingsSearchField;
class SettingsSidebar;
class KPageWidgetItem;
class KWinIntegration;
class PreviewSizeSpinBox;
class QAction;
class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTabWidget;
class QToolButton;
class QTreeWidget;
class QVBoxLayout;
class RemoteProfilesEditor;
class RuleListEditor;
class StartupWorkspaceCombo;
class TagFieldManagerWidget;
class WorkspaceCombo;
class WorkspaceVaultSettings;
class YaziColumnRatiosEditor;

namespace LibraryConfirmations
{
struct Confirmation;
}

namespace KNSCore
{
class Entry;
}

/**
 * The Preferences dialog: a sidebar of pages, each holding one tab per
 * feature. Widgets named "kcfg_<Entry>" are bound to the Settings singleton
 * by KConfigDialog.
 */
class SettingsDialog : public KConfigDialog
{
    Q_OBJECT

public:
    /// Name under which KConfigDialog::exists() finds the open dialog.
    static constexpr auto Name = "settings";

    /**
     * @param places the window's places model; the Places page shows and
     *        hides its sections, which KIO shares with Dolphin and file dialogs
     * @param parent the main window
     */
    SettingsDialog(KFilePlacesModel *places, QWidget *parent);
    void showToolbarPage();
    /// Shows the KDE Plasma › Activities tab, where Activity associations are edited.
    void showActivitiesPage();
    /// Shows the KDE Plasma › KWin tab, where the KWin script and the drop-down window are configured.
    void showKWinPage();
    /**
     * Sets the appearance options in the dialog to Plasma's defaults, except
     * AppearanceDefaults::keptEntries(). Nothing is saved until they are
     * applied.
     */
    void resetAppearanceToDefaults();
    /// Replaces the yes or no question asked before resetting the appearance, for tests.
    void setConfirmation(std::function<bool(const QString &)> confirm);
    /// Replaces the questions asked before adding, removing or moving a tag library, for tests.
    void setLibraryConfirmation(std::function<bool(const LibraryConfirmations::Confirmation &)> confirm);
    /// Replaces the folder chooser of Add Library, for tests; it returns an empty path when canceled.
    void setLibraryFolderChooser(std::function<QString()> choose);
    /**
     * Replaces the question asked before applying a Yazi mode key preset
     * that shadows window shortcuts or has conflicts of its own, for tests.
     * @p confirm receives the question and the conflicts and returns whether
     * to apply the preset.
     */
    void setYaziKeyConfirmation(std::function<bool(const QString &, const QStringList &)> confirm);
    /// How to close Preferences when it has changes that aren't saved.
    enum class Dismissal {
        /// Apply the pending changes, or save again after a failure, then close.
        Save,
        /// Close without applying or saving.
        Close,
        /// Keep Preferences open.
        Stay,
    };
    /**
     * Replaces the question asked when Cancel, Escape or the window's close
     * button would close Preferences with changes that aren't applied, or
     * applied settings that couldn't be saved, for tests. @p confirm
     * receives the question and whether it is about a failed save.
     */
    void setDismissalConfirmation(std::function<Dismissal(const QString &, bool)> confirm);
    /// Which settings Defaults shows the default values of.
    enum class DefaultsScope {
        /// Leave every setting as it is.
        None,
        /// Only the settings on the tab shown.
        Tab,
        /// The settings on every page.
        AllPages,
    };
    /**
     * Shows the default values of the settings in @p scope, as the Defaults
     * button does once the choice is made. Nothing is saved until the
     * settings are applied.
     */
    void restoreDefaults(DefaultsScope scope);
    /**
     * Replaces the question asked by the Defaults button, for tests.
     * @p choose receives the question and the name of the tab shown, and
     * returns which settings to restore.
     */
    void setDefaultsChoice(std::function<DefaultsScope(const QString &, const QString &)> choose);
    /// Asks before closing with changes that aren't saved, and shows the stored settings again on closing.
    void reject() override;
    /**
     * Sets every Yazi Mode setting in the dialog, that is every entry of the
     * YaziMode settings group, to its default, and has Apply or OK also make
     * open panes drop their own Yazi column choices. Nothing is saved until
     * the settings are applied; saved workspaces, the Yazi mode behavior of
     * new workspaces and other settings are left alone.
     */
    void resetYaziModeToDefaults();
    /// Replaces the yes or no question asked before Restore Yazi Mode Defaults, for tests.
    void setYaziResetConfirmation(std::function<bool(const QString &)> confirm);
    /**
     * Gives every action of the main window whose shortcuts can be configured
     * its default shortcuts, after asking, and saves them right away. Global
     * shortcuts are left alone.
     */
    void resetShortcutsToDefaults();
    /// Replaces the yes or no question asked before resetShortcutsToDefaults(), for tests.
    void setShortcutResetConfirmation(std::function<bool(const QString &)> confirm);
    /**
     * Writes the main window's customized shortcuts and the keyboard settings
     * to the keymap file at @p path (see KeymapFile), and reports the result
     * on the Keyboard › Shortcuts tab.
     */
    void exportShortcuts(const QString &path);
    /**
     * Reads the keymap file at @p path and previews what it changes. When the
     * preview is applied, the main window's actions get the file's shortcuts,
     * saved right away as Configure Keyboard Shortcuts saves them, and the
     * file's keyboard settings are shown in Preferences without being saved.
     * Reports the result on the Keyboard › Shortcuts tab.
     */
    void importShortcuts(const QString &path);
    /// Replaces showing the import preview, for tests; @p review returns whether to apply it.
    void setKeymapImportReview(std::function<bool(KeymapImportDialog &)> review);
    /**
     * Previews restoring the settings backup at @p path against the saved
     * settings and, once confirmed, stages it to apply when Plasma Opus starts
     * again, then offers to quit. Restore Backup… calls this with the file
     * chosen.
     */
    void previewSettingsRestore(const QString &path);
    /**
     * Replaces showing the restore preview and the question asked once the
     * restore is staged, for tests. @p review returns whether to restore, and
     * @p quit whether to quit Plasma Opus.
     */
    void setSettingsRestoreHooks(std::function<bool(SettingsRestoreDialog &)> review, std::function<bool()> quit);
    /**
     * Replaces how KDE Plasma › File Manager checks for and restarts
     * xdg-desktop-portal, and the question asked before restarting it, for tests.
     * @p restart returns an error message, or an empty string on success.
     */
    void setPortalSetupHooks(std::function<bool()> available, std::function<QString()> restart, std::function<bool(const QString &)> confirm);
    /// Replaces the yes or no question asked before removing the KWin script, for tests.
    void setKWinRemovalConfirmation(std::function<bool()> confirm);
    /**
     * Replaces how KDE Plasma › KWin reads and assigns the drop-down window's
     * global shortcut, for tests, and loads the shortcut again.
     */
    void setDropDownShortcutHooks(std::function<QKeySequence()> read, std::function<void(const QKeySequence &)> write);
    /// Replaces the folder chooser of Security › Password-Gated Folders, for tests; it returns an empty path when canceled.
    void setFolderGateChooser(std::function<QString()> choose);
    /// The theme profile options shown in the dialog, which may not be applied yet.
    QVariantMap appearanceValues() const;
    /// Shows Themes options in the dialog without applying them.
    void setAppearanceValues(const QVariantMap &values);
    /// The help for the page and tab shown, which Help opens.
    HelpTopics::Topic helpTopic() const;
    /// The identifiers of the pages, in sidebar order; see HelpTopics::forSettingsPage().
    QStringList pageIds() const;
    /// Shows tab @p tab of the page identified by @p pageId.
    void showPage(const QString &pageId, int tab);
    /// The page and tab shown, by their stable keys.
    SettingsPages::PageRef currentPageRef() const;
    /// Every page and tab, in sidebar and tab order.
    QList<SettingsPages::PageRef> pageRefs() const;
    /// The page and tab titles of @p ref, as "Page › Tab"; empty when it isn't one.
    QString pageRefTitle(const SettingsPages::PageRef &ref) const;
    /// Shows the page and tab of @p ref, ending a search first; false when there is no such tab.
    bool showPageRef(const SettingsPages::PageRef &ref);
    /// Adds the page and tab shown to the favourite pages, or removes it when it is one.
    void toggleFavoritePage();

public Q_SLOTS:
    /// Opens the help for the page and tab shown, in the help viewer.
    void showHelp() override;
    /// Reloads workspace names and assignments after the catalog changes, and the settings the active workspace overrides.
    void reloadWorkspaces();

Q_SIGNALS:
    void customCommandsChanged();
    /// Asks the main window to open its workspace manager.
    void manageWorkspacesRequested();
    /// A tag library was added, removed or had its metadata moved in the Libraries tab, or its fields changed in the Fields tab; this takes effect immediately.
    void libraryChanged(const QString &root);
    /// A tag library was added in the Libraries tab and needs its first refresh.
    void libraryAdded(const QString &root);
    /**
     * Yazi mode defaults restored with Restore Yazi Mode Defaults are being
     * applied, so open panes should drop their own Yazi column choices. The
     * settings are saved right after this signal.
     */
    void yaziDefaultsRestored();
    /// Asks the main window to show local items, such as the MCP audit log, selected in a new tab of their folder.
    void showItemsRequested(const QList<QUrl> &items);

protected:
    void accept() override;
    void updateSettings() override;
    void updateWidgets() override;
    void updateWidgetsDefault() override;
    bool hasChanged() override;
    bool isDefault() override;
    /// Shows or hides the note that changes aren't applied as Apply is enabled or disabled.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /// Whether any page has edits that aren't applied, even ones that can't be applied yet.
    bool changesPending();
    /// Shows the note beside the buttons while changesPending() or a field has an error.
    void updatePendingChanges();
    /// Shows and focuses the first field with an error; false if there's none.
    bool showInvalidInput();
    /**
     * Checks @p field whenever it or the dialog changes, and shows the problem
     * beside it. An error disables Apply and OK; a disabled field isn't checked.
     * @param message the label that shows the problem; one is added below the
     *        field's form row when null
     */
    void addFieldCheck(QWidget *field, std::function<SettingsValidation::Problem()> check, QLabel *message = nullptr);
    /// Registers the checks of the fields on the pages built in the constructor.
    void addSettingsChecks();
    /// Runs the field checks and updates their messages, Apply and OK.
    void validateFields();
    /// Shows the page and tabs that hold @p widget.
    void revealWidget(QWidget *widget);

private:
    /// A tab of a sidebar page.
    struct Tab {
        QWidget *widget = nullptr;
        QString title;
        /// The tab's stable key within its page; see SettingsPages::PageRef.
        QString key;
    };
    /**
     * Adds a sidebar page whose features are tabs.
     * @param tabs each tab's widget, title and key
     * @param title the page title
     * @param iconName the page's theme icon, without the "-symbolic" suffix
     * @param tabsOut receives the page's tab widget when provided
     * @param footer a widget shown below the tabs, whichever tab is selected, or nullptr
     */
    KPageWidgetItem *
    addTabbedPage(const QList<Tab> &tabs, const QString &title, const QString &iconName, QTabWidget **tabsOut = nullptr, QWidget *footer = nullptr);

    /**
     * Lets the dialog shrink below its widest or tallest page, which then
     * scrolls, while it still opens large enough to show the pages without
     * scrolling when the screen allows.
     */
    void allowShrinking();

    /**
     * Applies the saved sidebar settings: titles beside small icons or below
     * large ones, the icon size, and symbolic page icons at 24 px and below.
     */
    /// Updates the buttons for an editor's change, unless updateWidgets() is reloading the editors.
    void editorChanged();
    /// Reloads the editors that no KConfigDialogManager manages.
    void reloadOwnWidgets();
    void applySidebarStyle();
    void applySidebarStyle(int size, bool below);

    QWidget *createSettingsDialogPage();
    /// The KDE Plasma › System Tray tab.
    QWidget *createSystemTrayPage();
    QWidget *createLanguagePage();
    QWidget *createDateLanguagePage();
    QWidget *createToolbarEntriesPage();
    QWidget *createSettingsBackupPage();
    QWidget *createFoldersAndTabsPage();
    QWidget *createPreviewsPage();
    QWidget *createOpeningPage();
    QWidget *createGalleryInformationPage();
    QWidget *createGalleryDisplayPage();
    QWidget *createSlideshowPage();
    QWidget *createImageConversionPage();
    QWidget *createTerminalPage();
    QWidget *createSearchPage();
    QWidget *createDuplicateFinderPage();
    QWidget *createContentChartPage();
    QWidget *createLinkedPanesPage();
    QWidget *createFileDiffPage();
    QWidget *createPaneComparisonPage();
    QWidget *createFileToolDefaultsPage();
    QWidget *createMetadataEditorPage();
    QWidget *createFolderSyncPage();
    QWidget *createBatchRenamePage();
    QWidget *createListingExportPage();
    QWidget *createAutomationPage();
    QWidget *createAssociationsPage();
    QWidget *createTransferQueuePage();
    QWidget *createDownloadsPage();
    QWidget *createAdministratorPage();
    QGroupBox *createBrowserCaptureGroup();
    QGroupBox *createClipboardCaptureGroup();
    QGroupBox *createDownloadFoldersGroup();
    QGroupBox *createDownloadsWindowGroup();
    QGroupBox *createDownloadDropZoneGroup();
    QWidget *createPasswordsPage();
    QWidget *createEditorPage();
    QWidget *createTextEditorPage();
    QWidget *createConfirmationsPage();
    QWidget *createPlacesPage();
    QWidget *createStatusBarPage();
    QWidget *createInformationPanelPage();
    QWidget *createColorSchemePage();
    /// Builds the app-local widget style chooser and native appearance handoffs.
    QWidget *createWidgetStylePage();
    QWidget *createCustomColorsPage();
    QWidget *createEffectsPage();
    QWidget *createLinesPage();
    QWidget *createHighlightsPage();
    QWidget *createFolderColorsPage();
    QWidget *createFontsPage();
    QWidget *createSpacingPage();
    QWidget *createBarStylePage();
    QWidget *createMotionPage();
    QWidget *createThemeProfilesPage();
    QWidget *createBrandingPresentationPage();
    QWidget *createStyleSheetPage();
    QWidget *createViewGeneralPage();
    QWidget *createDetailsPage();
    QWidget *createCompactPage();
    QWidget *createCardsPage();
    QWidget *createSelectionPage();
    QWidget *createFiltersPage();
    QWidget *createFolderFormatsPage();
    QWidget *createFolderTypeColumnsPage();
    QWidget *createYaziActivationPage();
    QWidget *createYaziColumnsPage();
    QWidget *createYaziKeyboardPage();
    /// Lists the keys and conflicts of the key preset chosen in the Keyboard tab.
    void updateYaziKeyPreview();
    /// The conflicts of key preset @p preset, as shown to the user: its own, then the window shortcuts it shadows.
    QStringList yaziKeyConflicts(int preset) const;
    /// The shortcuts of the window's actions and of its panes' toolbar actions that key bindings can shadow.
    QList<YaziMode::ActionShortcuts> windowActionShortcuts() const;
    /**
     * The conflicts of @p keymap, as shown to the user: those among its own
     * bindings, then the window shortcuts in @p shadowed that it takes over.
     */
    static QStringList keymapConflicts(const YaziMode::Keymap &keymap, const QList<YaziMode::ShadowedShortcut> &shadowed);
    /**
     * Asks before applying a key preset with conflicts; when that is
     * declined, chooses the applied preset again.
     * @returns whether the chosen preset may be applied
     */
    bool confirmYaziKeyPreset();
    QWidget *createYaziPreviewPage();
    QWidget *createYaziWorkspaceLayoutsPage();
    /// Describes, on the Workspace Layouts tab, whether new workspaces include the Yazi mode behavior as chosen under Workspaces › Behaviors.
    void updateYaziWorkspaceDefault();
    /// The Restore Yazi Mode Defaults button and its note, shown below the Yazi Mode tabs.
    QWidget *createYaziResetRow();
    /// The number of window shortcuts that key preset @p preset shadows while a Yazi mode column has the keyboard focus.
    int yaziShadowedShortcutCount(int preset) const;
    /// The Keyboard › Shortcuts tab.
    QWidget *createKeyboardShortcutsPage();
    /// The Keyboard › Navigation tab: the pane, tab, selection, filter, preview and terminal actions and their extra keys.
    QWidget *createKeyboardNavigationPage();
    /// The Keyboard › Vim Mode tab: Vim-style navigation in the file views of panes that aren't in Yazi mode, its keys and conflicts.
    QWidget *createKeyboardVimPage();
    /// The Keyboard › Hints tab: the shortcut hint popup's enablement and delay, the key sequence timeout and the on-demand shortcut reference.
    QWidget *createKeyboardHintsPage();
    /// The Keyboard › Command Palette tab: the palette's shortcut, whether it lists saved commands and its recently used actions.
    QWidget *createKeyboardCommandPalettePage();
    /// The Keyboard › Keyboard Hints tab: the label keys and what typing a file or folder label does.
    QWidget *createKeyboardLabelHintsPage();
    /// Shows the tab whose widget is named @p tabName and the sidebar page it is on.
    void showSettingsTab(const QString &tabName);
    /**
     * Shows the next (@p step 1) or previous (-1) tab, continuing on the next
     * or previous page and wrapping around. Focus moves to the tab bar unless
     * it is in the sidebar.
     */
    void showAdjacentTab(int step);
    /**
     * Shows @p values, by entry name, in the entries' widgets without saving
     * them. Entries without a widget are skipped.
     */
    void setEditorValues(const QVariantMap &values);
    QWidget *createIconsPage();
    QWidget *createContextMenuActionsPage();
    QWidget *createServiceMenusPage();
    /**
     * Lists the installed service menus again, after downloads, keeping
     * unsaved changes to those still installed.
     */
    void refreshServiceMenus();
    /// Summarizes what the download window installed, removed or failed to install.
    void reportServiceMenuChanges(const QList<KNSCore::Entry> &changed);
    HiddenItemsList *m_serviceMenuList = nullptr;
    QVBoxLayout *m_serviceMenuToggles = nullptr;
    QLabel *m_serviceMenuStatus = nullptr;
    QWidget *createPanelAppearancePage();
    QWidget *createTabAppearancePage();
    QWidget *createArchivesPage();
    QWidget *createFileRulesPage();
    QWidget *createFileMetadataPage();
    QWidget *createSelectionFiltersPage();
    QWidget *createTaggingPrivacyPage();
    QWidget *createTaggingLibrariesPage();
    QWidget *createTaggingTagsPage();
    QWidget *createTaggingSearchPage();
    QWidget *createTaggingFieldsPage();
    QWidget *createTaggingEmbeddedMetadataPage();
    /// Offers the fields of the registered libraries and of new libraries as embedded metadata targets.
    void reloadEmbeddedMetadataFields();
    /// Lists the registered libraries in the Fields tab, keeping the chosen one when it is still registered, and reloads its fields.
    void reloadFieldLibraries();
    /// Lists the registered tag libraries with their storage and state, selecting @p select when listed.
    void reloadLibraries(const QString &select = {});
    void updateLibraryButtons();
    QString selectedLibrary() const;
    void addLibrary();
    void removeLibrary();
    void moveLibraryDocument();
    QWidget *createWorkspaceManagementPage();
    QWidget *createWorkspaceStartupPage();
    QWidget *createWorkspaceSearchPage();
    QWidget *createWorkspaceLayoutsPage();
    QWidget *createWorkspaceSnapshotsPage();
    QWidget *createWorkspaceRecoveryPage();
    QWidget *createWorkspaceIndicatorsPage();
    QWidget *createWorkspaceLocationBarsPage();
    QWidget *createWorkspaceBehaviorsPage();
    QWidget *createWorkspacePortabilityPage();
    /// The KDE Plasma › File Manager tab: the default file manager and the system file chooser.
    QWidget *createFileManagerIntegrationPage();
    QGroupBox *createDefaultFileManagerGroup();
    QGroupBox *createFileChooserGroup();
    /// The KDE Plasma › Notifications tab: which operations report to Plasma.
    QWidget *createNotificationsIntegrationPage();
    /// The KDE Plasma › Shortcuts tab: the global shortcut that shows or hides Plasma Opus.
    QWidget *createShortcutsIntegrationPage();
    /// The main window's tray, which owns the global shortcut, if the dialog has one.
    DesktopTray *desktopTray() const;
    /**
     * The KDE Plasma › Activities tab: whether Activity associations are used
     * and offered, each Activity's association, and Activity usage reports.
     */
    QWidget *createActivitiesIntegrationPage();
    /// The KDE Plasma › KDE Connect tab: whether File › Send and Share › Send to Device… is offered and remembers the device used last.
    QWidget *createKdeConnectIntegrationPage();
    /**
     * The KDE Plasma › KRunner tab: whether the KRunner plugin offers
     * anything, and which saved workspaces and Favorites it offers.
     */
    QWidget *createKRunnerIntegrationPage();
    /// Lists the Favorites again in the KRunner tab after they change.
    void reloadRunnerFavorites();
    /**
     * The KDE Plasma › Online Accounts tab: whether Plasma Opus shows KDE
     * Online Accounts at all, and which of the accounts with file storage.
     */
    QWidget *createOnlineAccountsIntegrationPage();
    /**
     * The KDE Plasma › Mount Manager tab: which file systems the Mount Manager
     * and Go › Mount Points list, and whether Mount Points is on the toolbar.
     */
    QWidget *createMountManagerIntegrationPage();
    /**
     * The KDE Plasma › KWin tab: installs, updates, enables, disables or
     * removes the Plasma Opus KWin script on request, and chooses what it
     * does with Plasma Opus windows and which workspace each virtual desktop
     * applies.
     */
    QWidget *createKWinIntegrationPage();
    /// The Drop-Down Window group of the KWin tab: how the main window slides in from a screen edge.
    QGroupBox *createDropDownGroup();
    /// The main window's KWin integration, which manages the KWin script, if the dialog has one.
    KWinIntegration *kwinIntegration() const;
    /**
     * The KDE Plasma › Baloo tab: which indexed search extras the search
     * panel offers, with the state of KDE's shared index, and KDE's File
     * Search settings on request; and which file-type categories Places lists.
     */
    QWidget *createBalooIntegrationPage();
    QGroupBox *createBalooSearchGroup();
    /// The KDE Plasma › Baloo categories group: which file-type categories Places lists, and the large-file size.
    QGroupBox *createFileTypeCategoriesGroup();
    /// The Applications › Terminal tab.
    QWidget *createTerminalIntegrationPage();
    /// The Provider group of the Terminal tab: the terminals for Open Terminal Here and the embedded terminal.
    QGroupBox *createTerminalProviderGroup();
    /// The Atuin group of the Terminal tab: the history search action and the session it opens in.
    /// @p embedded is the embedded terminal choice, whose component the search needs.
    QGroupBox *createAtuinHistoryGroup(QComboBox *embedded);
    /// The Applications › Editor tab.
    QWidget *createEditorIntegrationPage();
    /// The Provider group of the Editor tab: the editor that Edit opens text files in, and where terminal editors run.
    QGroupBox *createEditorProviderGroup();
    /// The Markdown group of the Editor tab: the vault folder and how the built-in editor previews and links Markdown notes.
    QGroupBox *createEditorMarkdownGroup();
    /// The Workspace vault group of the Editor tab: each workspace's vault location and its own Markdown options.
    QGroupBox *createEditorWorkspaceVaultGroup();
    /// The Preview Editing group of the Editor tab: whether and how text previews offer editing.
    QGroupBox *createEditorPreviewGroup();
    /// The Applications › Office tab.
    QWidget *createOfficeIntegrationPage();
    /// The Editing group of the Office tab: the office application that Edit opens documents in.
    QGroupBox *createOfficeEditorGroup();
    /// The Previews group of the Office tab: whether the preview panel shows office documents, and the viewer parts it uses.
    QGroupBox *createOfficePreviewGroup();
    /// The Applications › Media tab.
    QWidget *createMediaIntegrationPage();
    /// The Playback group of the Media tab: the backend that plays audio and video in the preview panel and gallery.
    QGroupBox *createMediaBackendGroup();
    /// The Applications › Ebooks and Fonts tab.
    QWidget *createEbookFontIntegrationPage();
    /// The Document Previews group of the Ebooks and Fonts tab: which ebook, comic and help file formats the preview panel shows.
    QGroupBox *createEbookPreviewGroup();
    /// The Fonts group of the Ebooks and Fonts tab: whether the preview panel shows fonts, and their sample text.
    QGroupBox *createFontPreviewGroup();
    /// The Applications › Packages tab.
    QWidget *createPackagesIntegrationPage();
    /// The Actions group of the Packages tab: which package families Application Package offers actions for, and the tools they need.
    QGroupBox *createPackageActionsGroup();
    /// The AppImage Menu Entries group of the Packages tab: whether and how AppImages are added to the application menu.
    QGroupBox *createAppImageIntegrationGroup(QCheckBox *appImages);
    QGroupBox *createAppImageOpeningGroup(QCheckBox *appImages);
    QGroupBox *createApplicationsPlaceGroup();
    /// The Applications › Mail tab.
    QWidget *createMailIntegrationPage();
    /// The Client group of the Mail tab: the default mail client, and whether Send by Email is offered.
    QGroupBox *createMailClientGroup();
    /// The Remote Files group of the Mail tab: whether Send by Email asks before preparing local copies of remote files or skips them.
    QGroupBox *createMailRemoteFilesGroup();
    /// The Mail File Preview group of the Mail tab: whether the preview panel shows mail files as messages.
    QGroupBox *createMailPreviewGroup();
    /// The Remote and Cloud › Connections tab.
    QWidget *createRemoteConnectionsIntegrationPage();
    /// The Saved Connections group of the Connections tab: @p editor, which saves changes immediately.
    QGroupBox *createRemoteProfilesGroup(RemoteProfilesEditor *editor);
    /// The Defaults for New Connections group of the Connections tab, which @p editor's new connections start with.
    QGroupBox *createRemoteDefaultsGroup(RemoteProfilesEditor *editor);
    /// The Local Network group of the Connections tab, which shows or hides Go › Network.
    QGroupBox *createRemoteDiscoveryGroup();
    /**
     * The Remote and Cloud › rclone tab: whether Go › Cloud Storage offers
     * rclone's remotes, which of them, and whether it mounts or serves them.
     */
    QWidget *createRcloneIntegrationPage();
    /**
     * Creates the Remote and Cloud › Remote Drives tab, which chooses how saved
     * connections are mounted by default, where, and when they are mounted
     * and unmounted automatically.
     */
    QWidget *createRemoteDrivesIntegrationPage();
    /**
     * The Remote and Cloud › Sync tab: the cloud sync pairs, managed as in
     * Tools › Cloud Sync…, and when they synchronize in the background, and
     * the rsync backend of Tools › Compare › Compare and Synchronize Folders….
     */
    QWidget *createSyncIntegrationPage();
    /**
     * The Remote and Cloud › Nextcloud tab: the Nextcloud accounts, managed as
     * in Go › Nextcloud, and the choices of browsing, previews, metadata,
     * search, sharing and the desktop client.
     */
    QWidget *createNextcloudIntegrationPage();
    /**
     * The Remote and Cloud › Transfers and Cache tab: the limits of rclone
     * mounts and rclone sync pairs, also set in Tools › Cloud Activity…, and
     * whether the tray menu offers Cloud Activity….
     */
    QWidget *createTransfersIntegrationPage();
    /**
     * The Remote and Cloud › LAN Sharing tab: the choices that File › Send and
     * Share › Share on Local Network… starts with.
     */
    QWidget *createLanSharingIntegrationPage();
    /**
     * The Security › MCP tab: what the opus-file-manager-mcp server lets MCP
     * clients do, the folders they may use and its audit log.
     */
    QWidget *createMcpIntegrationPage();
    /**
     * The Security › Password-Gated Folders tab: the folders that Plasma Opus
     * shows only after their password is entered, managed immediately.
     */
    QWidget *createFolderGatesIntegrationPage();
    /**
     * The Security › Encryption tab: the vaults Go › Plasma Vaults lists and
     * whether it shows their state, and the file encryption actions.
     */
    QWidget *createEncryptionIntegrationPage();
    /// The Plasma Vault group of Security › Encryption.
    QGroupBox *createPlasmaVaultGroup();
    /// The Files group of Security › Encryption.
    QGroupBox *createFileEncryptionGroup();
    /// Shows the Editor › Editor tab, with the built-in editor's settings.
    void showBuiltInEditorSettings();
    /// The main window's Activity controller, which reads the Activities, if the dialog has one.
    ActivityController *activityController() const;
    void createSettingsBackup();
    void restoreSettingsBackup();
    void exportWorkspaceProfiles();
    void importWorkspaceProfiles();

    KFilePlacesModel *m_places = nullptr;
    PreviewSizeSpinBox *m_previewLimit = nullptr;
    RuleListEditor *m_selectionFilters = nullptr;
    QStringList m_savedSelectionFilters;
    qulonglong m_savedPreviewLimit = 0;
    /// Each sidebar page and its icon name, for switching to symbolic icons.
    QList<std::pair<KPageWidgetItem *, QString>> m_pageIcons;
    /// Each page's tab widget, for the help of the tab shown.
    QHash<KPageWidgetItem *, QTabWidget *> m_pageTabs;
    /// The search field above the sidebar.
    SettingsSearchField *m_search = nullptr;
    SettingsSidebar *m_sidebar = nullptr;
    KPageWidgetItem *m_toolbarPage = nullptr;
    QTabWidget *m_toolbarTabs = nullptr;
    KPageWidgetItem *m_workspacePage = nullptr;
    QTabWidget *m_workspaceTabs = nullptr;
    KPageWidgetItem *m_editorPage = nullptr;
    QTabWidget *m_editorTabs = nullptr;
    KPageWidgetItem *m_toolsPage = nullptr;
    QTabWidget *m_toolsTabs = nullptr;
    KPageWidgetItem *m_plasmaPage = nullptr;
    QTabWidget *m_plasmaTabs = nullptr;
    ActivityAssociationsEditor *m_activityAssociations = nullptr;
    HiddenItemsList *m_runnerWorkspaces = nullptr;
    HiddenItemsList *m_runnerFavorites = nullptr;
    DesktopWorkspacesEditor *m_desktopWorkspaces = nullptr;
    /// The virtual desktop workspaces when they were last loaded or saved, to tell whether the dialog changed them.
    QMap<QString, QString> m_savedDesktopWorkspaces;
    std::function<bool()> m_confirmKWinRemoval;
    WorkspaceCombo *m_dropDownWorkspace = nullptr;
    WorkspaceVaultSettings *m_workspaceVaultSettings = nullptr;
    KKeySequenceWidget *m_dropDownShortcut = nullptr;
    /// The drop-down window's global shortcut when it was last loaded or assigned, to tell whether the dialog changed it.
    QKeySequence m_savedDropDownShortcut;
    /// The drop-down window's key combination KDE last refused, to tell why it has none.
    QList<QKeySequence> m_refusedDropDownShortcut;
    /// Read and assign the drop-down window's global shortcut; empty without a main window.
    std::function<QKeySequence()> m_readDropDownShortcut;
    std::function<void(const QKeySequence &)> m_writeDropDownShortcut;
    /// Enables the drop-down shortcut and shows whether it can work.
    std::function<void()> m_refreshDropDownShortcut;
    /// The Activity associations when they were last loaded or saved, to tell whether the dialog changed them.
    QList<ActivityAssociations::Association> m_savedActivityAssociations;
    QLabel *m_yaziWorkspaceDefault = nullptr;
    QListWidget *m_workspaceSummary = nullptr;
    StartupWorkspaceCombo *m_startupWorkspace = nullptr;
    ColorSchemeCombo *m_colorScheme = nullptr;
    AccentColorChooser *m_accentColor = nullptr;
    QComboBox *m_cornerRadius = nullptr;
    std::function<bool(const QString &)> m_confirm;
    std::function<bool(const LibraryConfirmations::Confirmation &)> m_confirmLibrary;
    std::function<QString()> m_chooseLibraryFolder;
    std::function<QString()> m_chooseGateFolder;
    QTreeWidget *m_libraries = nullptr;
    QPushButton *m_removeLibrary = nullptr;
    QPushButton *m_moveLibraryDocument = nullptr;
    QComboBox *m_fieldLibrary = nullptr;
    QLabel *m_noFieldLibraries = nullptr;
    TagFieldManagerWidget *m_fieldManager = nullptr;
    FieldTemplateEditor *m_fieldTemplates = nullptr;
    EmbeddedMetadataMappingTable *m_metadataMappings = nullptr;
    YaziColumnRatiosEditor *m_yaziColumnRatios = nullptr;
    /// The YaziColumnRatios setting when it was last saved, to tell whether the dialog changed it.
    QList<int> m_savedYaziColumnRatios;
    QComboBox *m_yaziKeyPreset = nullptr;
    QTreeWidget *m_yaziKeyBindings = nullptr;
    QLabel *m_yaziKeyCounts = nullptr;
    QLabel *m_yaziKeyConflictSummary = nullptr;
    QListWidget *m_yaziKeyConflicts = nullptr;
    /// The YaziKeyPreset setting when it was last saved, to tell whether the dialog changed it.
    int m_savedYaziKeyPreset = 0;
    /// The preset whose conflicts were accepted, so that OK asks only once; -1 when none.
    int m_confirmedYaziKeyPreset = -1;
    std::function<bool(const QString &, const QStringList &)> m_confirmYaziKeys;
    std::function<bool(const QString &)> m_confirmYaziReset;
    std::function<bool(const QString &)> m_confirmShortcutReset;
    std::function<bool(KeymapImportDialog &)> m_reviewKeymapImport;
    std::function<bool(SettingsRestoreDialog &)> m_reviewSettingsRestore;
    std::function<bool()> m_quitAfterSettingsRestore;
    /// What the last keymap import or export did, on the Keyboard › Shortcuts tab.
    QLabel *m_keymapStatus = nullptr;
    /// Lists the customized shortcuts and conflicts on the Keyboard › Shortcuts tab again.
    std::function<void()> m_refreshKeyboardShortcuts;
    /// Lists the navigation actions and their extra keys on the Keyboard › Navigation tab again.
    std::function<void()> m_refreshKeyboardNavigation;
    /// Lists the Vim-style keys and the window shortcuts they shadow on the Keyboard › Vim Mode tab again.
    std::function<void()> m_refreshKeyboardVim;
    /// Shows the command palette's shortcut and recently used actions on the Keyboard › Command Palette tab again.
    std::function<void()> m_refreshCommandPalette;
    std::function<bool()> m_portalAvailable;
    std::function<QString()> m_restartPortal;
    std::function<bool(const QString &)> m_confirmPortalRestart;
    KKeySequenceWidget *m_globalShortcutKey = nullptr;
    /// Shows whether the applied global shortcut works.
    std::function<void()> m_refreshGlobalShortcut;
    /// The global shortcut's key combination KDE last refused, to tell why it has none.
    QList<QKeySequence> m_refusedGlobalShortcut;
    /// Whether Yazi mode defaults were restored since the settings were last applied or reloaded.
    bool m_yaziResetPending = false;
    bool m_updatingWidgets = false;
    /// A checkbox for a setting kept outside Settings, such as in config that
    /// KIO shares with Dolphin, or in Plasma Opus's own toolbar.
    struct SharedToggle {
        QCheckBox *check;
        std::function<bool()> read;
        std::function<void(bool)> write;
        bool defaultValue;
        /// Where the setting is saved when other applications share it; none when only Plasma Opus uses it.
        std::optional<SettingsImpact::Impact> shared;
    };
    /**
     * Creates a checkbox that the dialog loads, saves and resets through
     * @p read and @p write instead of Settings.
     * @param name the checkbox's object name
     * @param text the checkbox label
     * @param read returns the stored value
     * @param write stores a value
     * @param defaultValue the value Restore Defaults sets
     * @param shared where @p write saves the setting when other applications
     *        share it, which the checkbox's tooltip then explains; none when
     *        only Plasma Opus uses it
     * @returns the checkbox, owned by the caller's layout
     */
    QCheckBox *addSharedToggle(const QString &name,
                               const QString &text,
                               std::function<bool()> read,
                               std::function<void(bool)> write,
                               bool defaultValue,
                               std::optional<SettingsImpact::Impact> shared);
    QList<SharedToggle> m_sharedToggles;

    /// Runs once the slots of Apply or OK have saved, or after accept() alone.
    void scheduleFinishApplying();
    /**
     * Saves the files the dialog writes and reports a file that couldn't be
     * written, keeping the dialog open on OK. Loads settings that something
     * else changed in the file meanwhile and that weren't edited here, and
     * reports the edited ones, whose edits were kept.
     */
    void finishApplying();
    /// Saves the files again after a failure and reports the result.
    void retrySaving();
    /// Whether Preferences may close now, asking when changes aren't saved; may apply them instead.
    bool confirmDismissal();
    std::function<Dismissal(const QString &, bool)> m_confirmDismissal;
    /// Asks which settings Defaults restores, then restores them.
    void chooseDefaults();
    /// The tab shown, or the page when it has no tabs, and its name.
    std::pair<QWidget *, QString> shownTab() const;
    /// Shows the defaults of the settings that aren't bound to entries, inside @p scope or everywhere when it is null.
    void restoreOwnDefaults(const QWidget *scope);
    /// Whether Defaults would replace edits that aren't applied inside @p scope, or outside it when @p inside is false.
    bool defaultsReplaceEdits(const QWidget *scope, bool inside) const;
    std::function<DefaultsScope(const QString &, const QString &)> m_chooseDefaults;
    /**
     * Closes Preferences as Cancel does, asking about changes that aren't
     * applied, then calls @p next once it has closed. Nothing is called when
     * Preferences stays open.
     */
    void closeThen(std::function<void()> next);
    /// Called once Preferences closes, for closeThen().
    std::function<void()> m_afterClose;
    /// The files that couldn't be written the last time settings were saved.
    QStringList m_unsavedFiles;
    /// The page managers whose widgets Cancel showed the stored settings in; reject() does it now.
    QList<QPointer<KConfigDialogManager>> m_cancelManagers;
    /// The configuration files the dialog writes.
    QList<KSharedConfigPtr> savedConfigs() const;
    /// The labels of @p names, the Settings items, for messages.
    QStringList settingLabels(const QStringList &names) const;
    /// Shows @p text in the save message as @p type, with Try Again when @p retry; an empty text hides it.
    void showSaveMessage(const QString &text, int type, bool retry);
    /// The stored settings when the dialog opened or last saved them, to find changes made elsewhere.
    SettingsPersistence::Entries m_storedEntries;
    /// The settings this process held before Apply or OK, to tell which ones the dialog changed.
    SettingsPersistence::Entries m_heldBeforeApply;
    /// The settings something else changed in the file, found when Apply or OK was pressed.
    QStringList m_changedElsewhere;
    bool m_applying = false;
    bool m_closing = false;
    bool m_finishScheduled = false;
    KMessageWidget *m_saveMessage = nullptr;
    QAction *m_retrySave = nullptr;
    /// Beside the buttons while Apply is enabled or a field has an error.
    QLabel *m_pendingChanges = nullptr;
    /// Marks the page shown as a favourite and lists the favourites.
    QToolButton *m_favoritePages = nullptr;
    /// Adds the favourite pages to the button's menu, and the page shown's mark.
    void fillFavoritePagesMenu();
    /// Updates the button for whether the page shown is a favourite.
    void updateFavoritePageButton();
    /// Stores the titles of the favourite pages, so the main window can list them.
    void storeFavoritePageTitles();
    struct FieldCheck {
        QPointer<QWidget> field;
        QPointer<QLabel> message;
        std::function<SettingsValidation::Problem()> check;
        bool error = false;
    };
    QList<FieldCheck> m_fieldChecks;
    bool m_validating = false;
};
