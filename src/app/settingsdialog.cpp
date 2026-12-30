// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsdialog.h"

#include "activityassociationseditor.h"
#include "adaptivescrollarea.h"
#include "appearancedefaults.h"
#include "appearancestyle.h"
#include "ark.h"
#include "batchrenamedialog.h"
#include "colorschemes.h"
#include "confirmprompt.h"
#include "contextmenueditor.h"
#include "customcommanddialog.h"
#include "density.h"
#include "desktoptray.h"
#include "doubleshift.h"
#include "downloadsettings.h"
#include "effectiveappearance.h"
#include "embeddedmetadatasettings.h"
#include "folderpreview.h"
#include "helpviewer.h"
#include "indexbackend.h"
#include "interfacelanguage.h"
#include "keybindings.h"
#include "kwinscript.h"
#include "libraryarchive.h"
#include "libraryconfirmations.h"
#include "libraryregistry.h"
#include "listfilterfield.h"
#include "localizednumbers.h"
#include "pane.h"
#include "pathfilterpresetsdialog.h"
#include "searchhistory.h"
#include "searchstoredialog.h"
#include "servicemenus.h"
#include "settings.h"
#include "settingsaccessibility.h"
#include "settingsbackup.h"
#include "settingsdefaults.h"
#include "settingseffect.h"
#include "settingsrestoredialog.h"
#include "settingsscopenotes.h"
#include "settingssearchfield.h"
#include "settingssidebar.h"
#include "settingswidgets.h"
#include "shortcuttooltip.h"
#include "startuppresentation.h"
#include "startupprofile.h"
#include "symbolicicon.h"
#include "systemsettingsmodule.h"
#include "tagfieldmanagerwidget.h"
#include "taggingsettings.h"
#include "taglibrary.h"
#include "themeprofiles.h"
#include "thumbnailcachewidget.h"
#include "windoweffects.h"
#include "workspacecatalog.h"
#include "workspacevaultsettings.h"
#include "yazimode.h"

#include <KActionCollection>
#include <KColorButton>
#include <KColorScheme>
#include <KConfigDialogManager>
#include <KConfigGroup>
#include <KEditListWidget>
#include <KKeySequenceWidget>
#include <KLanguageName>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KNSCore/Entry>
#include <KNSWidgets/Button>
#include <KPageWidget>
#include <KSharedConfig>
#include <KStandardAction>
#include <KStandardGuiItem>
#include <KStandardShortcut>
#include <KTextEditor/Editor>
#include <KToolBar>
#include <KUrlRequester>
#include <KWindowSystem>
#include <KXMLGUIFactory>
#include <KXmlGuiWindow>

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMetaEnum>
#include <QMetaProperty>
#include <QPointer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScreen>
#include <QScrollArea>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <limits>
#include <utility>

namespace
{
/// Largest sidebar icon size, in pixels, that uses symbolic page icons.
constexpr int SymbolicIconMaxSize = 24;

using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;
using SettingsWidgets::folderRequester;
using SettingsWidgets::pixelSpinBox;

/// Adds a density choice and its custom space, enabled only for Custom.
void addDensityRows(QFormLayout *form, const QString &densityEntry, const QString &spaceEntry)
{
    QComboBox *density = comboBox(densityEntry,
                                  {i18nc("@item:inlistbox density", "Normal"),
                                   i18nc("@item:inlistbox density", "Compact"),
                                   i18nc("@item:inlistbox density", "Very compact"),
                                   i18nc("@item:inlistbox density", "Custom")});
    QSpinBox *space = pixelSpinBox(spaceEntry, 0, Density::MaxCustomItemSpace);
    const auto updateCustom = [density, space] {
        space->setEnabled(density->currentIndex() == static_cast<int>(Density::Items::Custom));
    };
    QObject::connect(density, &QComboBox::currentIndexChanged, space, updateCustom);
    explainUnavailable(space, i18nc("@info:tooltip", "Available when Density is Custom"));
    updateCustom();
    form->addRow(i18nc("@label:listbox", "Density:"), density);
    form->addRow(i18nc("@label:spinbox", "Space above and below items:"), space);
}

/// Explains which folders the remote-folder settings treat as remote (#748), as MountTable::isRemote() decides.
QLabel *remoteFoldersNote(const QString &name)
{
    auto *note = new QLabel(i18nc("@info",
                                  "Remote folders are network locations, such as sftp:/ and smb:/, and local folders on a network file "
                                  "system, such as NFS or CIFS, or on a FUSE mount without a disk, such as sshfs, rclone or gocryptfs. "
                                  "FUSE file systems on a disk, such as NTFS-3G, are local."));
    note->setObjectName(name);
    note->setWordWrap(true);
    return note;
}

KConfigGroup kioConfirmations()
{
    return KSharedConfig::openConfig(QStringLiteral("kiorc"), KConfig::NoGlobals)->group(QStringLiteral("Confirmations"));
}

KConfigGroup selectionFilters()
{
    return KSharedConfig::openConfig()->group(QStringLiteral("SelectionFilters"));
}

QString languageName(const QString &code)
{
    const QString name = KLanguageName::nameForCode(code);
    return name.isEmpty() ? code : name;
}

/// Describes which language Plasma Opus shows for an interface language
/// override, or for Plasma's languages when the override is empty.
QString interfaceLanguageStatus(const QString &override)
{
    QSet<QString> available = KLocalizedString::availableDomainTranslations(QByteArrayLiteral("opus-file-manager"));
    if (!override.isEmpty()) {
        if (InterfaceLanguage::effectiveLanguage({override}, available).isEmpty()) {
            return i18nc("@info", "No Plasma Opus translation is installed for %1, so the original English text is shown.", languageName(override));
        }
        return i18nc("@info", "Plasma Opus uses %1, regardless of Plasma's language settings.", languageName(override));
    }
    QStringList followed = InterfaceLanguage::followedLanguages(qEnvironmentVariable("LANGUAGE"), InterfaceLanguage::plasmaLanguages());
    if (followed.isEmpty()) {
        followed.append(QLocale::system().name());
    }
    QStringList names;
    for (const QString &code : std::as_const(followed)) {
        names.append(languageName(code));
    }
    const QString list = QLocale().createSeparatedList(names);
    const QString effective = InterfaceLanguage::effectiveLanguage(followed, available);
    if (effective.isEmpty()) {
        return i18nc("@info", "Following Plasma's languages: %1. None has a Plasma Opus translation, so the original English text is shown.", list);
    }
    return i18nc("@info", "Following Plasma's languages: %1. Plasma Opus is shown in %2.", list, languageName(effective));
}
}

SettingsDialog::SettingsDialog(KFilePlacesModel *places, QWidget *parent)
    : KConfigDialog(parent, QLatin1String(Name), Settings::self())
    , m_places(places)
{
    StartupProfile::mark(QStringLiteral("settings/begin"));
    // Before any page is added, so applySidebarStyle() needn't rebuild the page view.
    setFaceType(Settings::sidebarTitlePosition() == Settings::EnumSidebarTitlePosition::Below ? KPageDialog::List : KPageDialog::FlatList);
    m_confirm = [this](const QString &question) {
        return QMessageBox::question(this, i18nc("@title:window", "Reset Appearance"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
            == QMessageBox::Yes;
    };
    m_confirmLibrary = [this](const LibraryConfirmations::Confirmation &confirmation) {
        return LibraryConfirmations::ask(this, confirmation);
    };
    m_chooseLibraryFolder = [this] {
        return QFileDialog::getExistingDirectory(this, i18nc("@title:window", "Choose a Library Folder"), QDir::homePath());
    };
    m_confirmYaziKeys = [this](const QString &question, const QStringList &conflicts) {
        return KMessageBox::warningContinueCancelList(this,
                                                      question,
                                                      conflicts,
                                                      i18nc("@title:window", "Apply Key Preset"),
                                                      KGuiItem(i18nc("@action:button", "Apply Preset"), QStringLiteral("dialog-ok-apply")),
                                                      KGuiItem(i18nc("@action:button", "Keep Current Keys"), QStringLiteral("dialog-cancel")))
            == KMessageBox::Continue;
    };
    m_confirmYaziReset = [this](const QString &question) {
        return KMessageBox::questionTwoActions(this,
                                               question,
                                               i18nc("@title:window", "Restore Yazi Mode Defaults"),
                                               KGuiItem(i18nc("@action:button", "Restore Defaults"), QStringLiteral("edit-reset")),
                                               KStandardGuiItem::cancel())
            == KMessageBox::PrimaryAction;
    };
    m_confirmShortcutReset = [this](const QString &question) {
        return KMessageBox::warningContinueCancel(this,
                                                  question,
                                                  i18nc("@title:window", "Reset Keyboard Shortcuts"),
                                                  KGuiItem(i18nc("@action:button", "Reset Shortcuts"), QStringLiteral("edit-reset")),
                                                  KStandardGuiItem::cancel(),
                                                  QString(),
                                                  KMessageBox::Notify | KMessageBox::Dangerous)
            == KMessageBox::Continue;
    };
    addTabbedPage({{createSettingsDialogPage(), i18nc("@title:tab", "Settings Dialog"), QStringLiteral("settings-dialog")}},
                  i18nc("@title:group", "General"),
                  QStringLiteral("configure"));
    addTabbedPage({{createLanguagePage(), i18nc("@title:tab", "Language and Layout"), QStringLiteral("language-and-layout")},
                   {createDateLanguagePage(), i18nc("@title:tab", "Dates"), QStringLiteral("dates")}},
                  i18nc("@title:group", "Translation"),
                  QStringLiteral("preferences-desktop-locale"));
    addTabbedPage({{createSettingsBackupPage(), i18nc("@title:tab", "Backup and Restore"), QStringLiteral("backup-and-restore")}},
                  i18nc("@title:group", "Backup"),
                  QStringLiteral("document-save"));
    m_toolbarPage = addTabbedPage({{createToolbarEntriesPage(), i18nc("@title:tab", "Toolbars"), QStringLiteral("toolbars")},
                                   {createFoldersAndTabsPage(), i18nc("@title:tab", "Folders and Tabs"), QStringLiteral("folders-and-tabs")},
                                   {createPreviewsPage(), i18nc("@title:tab", "Previews"), QStringLiteral("previews")},
                                   {createConfirmationsPage(), i18nc("@title:tab", "Confirmations"), QStringLiteral("confirmations")},
                                   {createPlacesPage(), i18nc("@title:tab", "Panels"), QStringLiteral("panels")},
                                   {createPanelAppearancePage(), i18nc("@title:tab", "Panel Appearance"), QStringLiteral("panel-appearance")},
                                   {createTabAppearancePage(), i18nc("@title:tab", "Tab Appearance"), QStringLiteral("tab-appearance")},
                                   {createStatusBarPage(), i18nc("@title:tab", "Status and Location Bars"), QStringLiteral("status-and-location-bars")},
                                   {createInformationPanelPage(), i18nc("@title:tab", "Information Panel"), QStringLiteral("information-panel")}},
                                  i18nc("@title:group", "Interface"),
                                  QStringLiteral("window"),
                                  &m_toolbarTabs);
    addTabbedPage({{createColorSchemePage(), i18nc("@title:tab", "Colour Scheme"), QStringLiteral("colour-scheme")},
                   {createWidgetStylePage(), i18nc("@title:tab", "Widget Style"), QStringLiteral("widget-style")},
                   {createCustomColorsPage(), i18nc("@title:tab", "Custom Colours"), QStringLiteral("custom-colours")},
                   {createEffectsPage(), i18nc("@title:tab", "Effects"), QStringLiteral("effects")},
                   {createLinesPage(), i18nc("@title:tab", "Lines"), QStringLiteral("lines")},
                   {createHighlightsPage(), i18nc("@title:tab", "Highlights"), QStringLiteral("highlights")},
                   {createFolderColorsPage(), i18nc("@title:tab", "Folder Colours"), QStringLiteral("folder-colours")},
                   {createFontsPage(), i18nc("@title:tab", "Fonts"), QStringLiteral("fonts")},
                   {createSpacingPage(), i18nc("@title:tab", "Spacing"), QStringLiteral("spacing")},
                   {createBarStylePage(), i18nc("@title:tab", "Tabs and Status Bars"), QStringLiteral("tabs-and-status-bars")},
                   {createMotionPage(), i18nc("@title:tab", "Motion and Accessibility"), QStringLiteral("motion-and-accessibility")},
                   {createStyleSheetPage(), i18nc("@title:tab", "Stylesheet"), QStringLiteral("stylesheet")},
                   {createThemeProfilesPage(), i18nc("@title:tab", "Profiles"), QStringLiteral("profiles")}},
                  i18nc("@title:group", "Themes"),
                  QStringLiteral("preferences-desktop-theme"));
    addTabbedPage({{createBrandingPresentationPage(), i18nc("@title:tab", "Presentation"), QStringLiteral("presentation")}},
                  i18nc("@title:group", "Branding"),
                  QStringLiteral("org.kde.opusfilemanager"));
    addTabbedPage({{createViewGeneralPage(), i18nc("@title:tab", "General"), QStringLiteral("general")},
                   {createDetailsPage(), i18nc("@title:tab", "Details"), QStringLiteral("details")},
                   {createIconsPage(), i18nc("@title:tab", "Icons"), QStringLiteral("icons")},
                   {createCompactPage(), i18nc("@title:tab", "Compact"), QStringLiteral("compact")},
                   {createCardsPage(), i18nc("@title:tab", "Cards"), QStringLiteral("cards")},
                   {createSelectionPage(), i18nc("@title:tab", "Selection"), QStringLiteral("selection")},
                   {createFiltersPage(), i18nc("@title:tab", "Filters"), QStringLiteral("filters")},
                   {createFolderFormatsPage(), i18nc("@title:tab", "Folder Formats"), QStringLiteral("folder-formats")},
                   {createFolderTypeColumnsPage(), i18nc("@title:tab", "Folder Type Columns"), QStringLiteral("folder-type-columns")}},
                  i18nc("@title:group", "View"),
                  QStringLiteral("view-list-icons"));
    addTabbedPage({{createYaziActivationPage(), i18nc("@title:tab", "Activation"), QStringLiteral("activation")},
                   {createYaziColumnsPage(), i18nc("@title:tab", "Columns"), QStringLiteral("columns")},
                   {createYaziKeyboardPage(), i18nc("@title:tab", "Keyboard"), QStringLiteral("keyboard")},
                   {createYaziPreviewPage(), i18nc("@title:tab", "Preview"), QStringLiteral("preview")},
                   {createYaziWorkspaceLayoutsPage(), i18nc("@title:tab", "Workspace Layouts"), QStringLiteral("workspace-layouts")}},
                  i18nc("@title:group", "Yazi Mode"),
                  QStringLiteral("view-file-columns"),
                  nullptr,
                  createYaziResetRow());
    addTabbedPage({{createKeyboardShortcutsPage(), i18nc("@title:tab", "Shortcuts"), QStringLiteral("shortcuts")},
                   {createKeyboardNavigationPage(), i18nc("@title:tab", "Navigation"), QStringLiteral("navigation")},
                   {createKeyboardVimPage(), i18nc("@title:tab", "Vim Mode"), QStringLiteral("vim-mode")},
                   {createKeyboardHintsPage(), i18nc("@title:tab", "Hints"), QStringLiteral("hints")},
                   {createKeyboardCommandPalettePage(), i18nc("@title:tab", "Command Palette"), QStringLiteral("command-palette")},
                   {createKeyboardLabelHintsPage(), i18nc("@title:tab", "Keyboard Hints"), QStringLiteral("keyboard-hints")}},
                  i18nc("@title:group", "Keyboard"),
                  QStringLiteral("input-keyboard"));
    addTabbedPage({{createContextMenuActionsPage(), i18nc("@title:tab", "Actions"), QStringLiteral("actions")},
                   {createServiceMenusPage(), i18nc("@title:tab", "Service Menus"), QStringLiteral("service-menus")}},
                  i18nc("@title:group", "Context Menu"),
                  QStringLiteral("application-menu"));
    addTabbedPage({{createArchivesPage(), i18nc("@title:tab", "Defaults"), QStringLiteral("defaults")}},
                  i18nc("@title:group", "Archives"),
                  QStringLiteral("package-x-generic"));
    addTabbedPage({{createFileRulesPage(), i18nc("@title:tab", "Rules"), QStringLiteral("rules")},
                   {createFileMetadataPage(), i18nc("@title:tab", "Metadata"), QStringLiteral("metadata")},
                   {createSelectionFiltersPage(), i18nc("@title:tab", "Selection Filters"), QStringLiteral("selection-filters")}},
                  i18nc("@title:group", "Files"),
                  QStringLiteral("folder"));
    addTabbedPage({{createTaggingPrivacyPage(), i18nc("@title:tab", "Privacy"), QStringLiteral("privacy")},
                   {createTaggingLibrariesPage(), i18nc("@title:tab", "Libraries"), QStringLiteral("libraries")},
                   {createTaggingTagsPage(), i18nc("@title:tab", "Tags"), QStringLiteral("tags")},
                   {createTaggingSearchPage(), i18nc("@title:tab", "Search"), QStringLiteral("search")},
                   {createTaggingFieldsPage(), i18nc("@title:tab", "Fields"), QStringLiteral("fields")},
                   {createTaggingEmbeddedMetadataPage(), i18nc("@title:tab", "Embedded Metadata"), QStringLiteral("embedded-metadata")}},
                  i18nc("@title:group", "Tagging"),
                  QStringLiteral("tag"));
    m_workspacePage = addTabbedPage({{createWorkspaceManagementPage(), i18nc("@title:tab", "Management"), QStringLiteral("management")},
                                     {createWorkspaceStartupPage(), i18nc("@title:tab", "Startup"), QStringLiteral("startup")},
                                     {createWorkspaceSearchPage(), i18nc("@title:tab", "Search"), QStringLiteral("search")},
                                     {createWorkspaceLayoutsPage(), i18nc("@title:tab", "Layouts"), QStringLiteral("layouts")},
                                     {createWorkspaceSnapshotsPage(), i18nc("@title:tab", "Snapshots"), QStringLiteral("snapshots")},
                                     {createWorkspaceRecoveryPage(), i18nc("@title:tab", "Recovery"), QStringLiteral("recovery")},
                                     {createWorkspaceIndicatorsPage(), i18nc("@title:tab", "Indicators"), QStringLiteral("indicators")},
                                     {createWorkspaceLocationBarsPage(), i18nc("@title:tab", "Location Bars"), QStringLiteral("location-bars")},
                                     {createWorkspaceBehaviorsPage(), i18nc("@title:tab", "Behaviors"), QStringLiteral("behaviors")},
                                     {createWorkspacePortabilityPage(), i18nc("@title:tab", "Portability"), QStringLiteral("portability")}},
                                    i18nc("@title:group", "Workspaces"),
                                    QStringLiteral("view-grid"),
                                    &m_workspaceTabs);
    reloadWorkspaces();
    // The Yazi Mode page describes the default chosen under Workspaces › Behaviors, as it is edited.
    connect(findChild<QComboBox *>(QStringLiteral("kcfg_WorkspaceDefaultBehaviorMode")),
            &QComboBox::currentIndexChanged,
            this,
            &SettingsDialog::updateYaziWorkspaceDefault);
    connect(findChild<QCheckBox *>(QStringLiteral("kcfg_WorkspaceDefaultYaziMode")), &QCheckBox::toggled, this, &SettingsDialog::updateYaziWorkspaceDefault);
    updateYaziWorkspaceDefault();
    addTabbedPage({{createOpeningPage(), i18nc("@title:tab", "Opening"), QStringLiteral("opening")},
                   {createGalleryInformationPage(), i18nc("@title:tab", "Information"), QStringLiteral("information")},
                   {createGalleryDisplayPage(), i18nc("@title:tab", "Display"), QStringLiteral("display")},
                   {createSlideshowPage(), i18nc("@title:tab", "Slideshow"), QStringLiteral("slideshow")},
                   {createImageConversionPage(), i18nc("@title:tab", "Image Conversion"), QStringLiteral("image-conversion")}},
                  i18nc("@title:group", "Gallery"),
                  QStringLiteral("view-preview"));
    m_editorPage = addTabbedPage({{createEditorPage(), i18nc("@title:tab", "Editor"), QStringLiteral("editor")},
                                  {createTextEditorPage(), i18nc("@title:tab", "KTextEditor"), QStringLiteral("ktexteditor")}},
                                 i18nc("@title:group", "Editor"),
                                 QStringLiteral("view-pim-notes"),
                                 &m_editorTabs);
    m_toolsPage = addTabbedPage({{createTerminalPage(), i18nc("@title:tab", "Embedded Terminal"), QStringLiteral("embedded-terminal")},
                                 {createSearchPage(), i18nc("@title:tab", "Search"), QStringLiteral("search")},
                                 {createDuplicateFinderPage(), i18nc("@title:tab", "Duplicate Finder"), QStringLiteral("duplicate-finder")},
                                 {createContentChartPage(), i18nc("@title:tab", "Content Chart"), QStringLiteral("content-chart")},
                                 {createLinkedPanesPage(), i18nc("@title:tab", "Linked Panes"), QStringLiteral("linked-panes")},
                                 {createFileDiffPage(), i18nc("@title:tab", "File Diff"), QStringLiteral("file-diff")},
                                 {createPaneComparisonPage(), i18nc("@title:tab", "Pane Comparison"), QStringLiteral("pane-comparison")},
                                 {createFolderSyncPage(), i18nc("@title:tab", "Folder Sync"), QStringLiteral("folder-sync")},
                                 {createBatchRenamePage(), i18nc("@title:tab", "Batch Rename"), QStringLiteral("batch-rename")},
                                 {createListingExportPage(), i18nc("@title:tab", "Listing Export"), QStringLiteral("listing-export")},
                                 {createAutomationPage(), i18nc("@title:tab", "Automation"), QStringLiteral("automation")},
                                 {createAssociationsPage(), i18nc("@title:tab", "Applications"), QStringLiteral("applications")},
                                 {createTransferQueuePage(), i18nc("@title:tab", "Transfer Queue"), QStringLiteral("transfer-queue")},
                                 {createFileToolDefaultsPage(), i18nc("@title:tab", "File Tools"), QStringLiteral("file-tools")},
                                 {createMetadataEditorPage(), i18nc("@title:tab", "Metadata Editor"), QStringLiteral("metadata-editor")},
                                 {createDownloadsPage(), i18nc("@title:tab", "Downloads"), QStringLiteral("downloads")},
                                 {createPasswordsPage(), i18nc("@title:tab", "Passwords"), QStringLiteral("passwords")}},
                                i18nc("@title:group", "Tools"),
                                QStringLiteral("utilities-terminal"),
                                &m_toolsTabs);
    m_plasmaPage = addTabbedPage({{createFileManagerIntegrationPage(), i18nc("@title:tab", "File Manager"), QStringLiteral("file-manager")},
                                  {createNotificationsIntegrationPage(), i18nc("@title:tab", "Notifications"), QStringLiteral("notifications")},
                                  {createSystemTrayPage(), i18nc("@title:tab", "System Tray"), QStringLiteral("system-tray")},
                                  {createShortcutsIntegrationPage(), i18nc("@title:tab", "Shortcuts"), QStringLiteral("shortcuts")},
                                  {createActivitiesIntegrationPage(), i18nc("@title:tab", "Activities"), QStringLiteral("activities")},
                                  {createKdeConnectIntegrationPage(), i18nc("@title:tab", "KDE Connect"), QStringLiteral("kde-connect")},
                                  {createKRunnerIntegrationPage(), i18nc("@title:tab", "KRunner"), QStringLiteral("krunner")},
                                  {createOnlineAccountsIntegrationPage(), i18nc("@title:tab", "Online Accounts"), QStringLiteral("online-accounts")},
                                  {createMountManagerIntegrationPage(), i18nc("@title:tab", "Mount Manager"), QStringLiteral("mount-manager")},
                                  {createKWinIntegrationPage(), i18nc("@title:tab", "KWin"), QStringLiteral("kwin")},
                                  {createBalooIntegrationPage(), i18nc("@title:tab", "Baloo"), QStringLiteral("baloo")}},
                                 i18nc("@title:group", "KDE Plasma"),
                                 QStringLiteral("plasma"),
                                 &m_plasmaTabs);
    addTabbedPage({{createTerminalIntegrationPage(), i18nc("@title:tab", "Terminal"), QStringLiteral("terminal")},
                   {createEditorIntegrationPage(), i18nc("@title:tab", "Editor"), QStringLiteral("editor")},
                   {createOfficeIntegrationPage(), i18nc("@title:tab", "Office"), QStringLiteral("office")},
                   {createMediaIntegrationPage(), i18nc("@title:tab", "Media"), QStringLiteral("media")},
                   {createEbookFontIntegrationPage(), i18nc("@title:tab", "Ebooks and Fonts"), QStringLiteral("ebooks-and-fonts")},
                   {createPackagesIntegrationPage(), i18nc("@title:tab", "Packages"), QStringLiteral("packages")},
                   {createMailIntegrationPage(), i18nc("@title:tab", "Mail"), QStringLiteral("mail")}},
                  i18nc("@title:group", "Applications"),
                  QStringLiteral("applications-other"));
    addTabbedPage({{createRemoteConnectionsIntegrationPage(), i18nc("@title:tab", "Connections"), QStringLiteral("connections")},
                   {createRcloneIntegrationPage(), i18nc("@title:tab", "rclone"), QStringLiteral("rclone")},
                   {createRemoteDrivesIntegrationPage(), i18nc("@title:tab", "Remote Drives"), QStringLiteral("remote-drives")},
                   {createSyncIntegrationPage(), i18nc("@title:tab", "Sync"), QStringLiteral("sync")},
                   {createNextcloudIntegrationPage(), i18nc("@title:tab", "Nextcloud"), QStringLiteral("nextcloud")},
                   {createTransfersIntegrationPage(), i18nc("@title:tab", "Transfers and Cache"), QStringLiteral("transfers-and-cache")},
                   {createLanSharingIntegrationPage(), i18nc("@title:tab", "LAN Sharing"), QStringLiteral("lan-sharing")}},
                  i18nc("@title:group", "Remote and Cloud"),
                  QStringLiteral("folder-cloud"));
    addTabbedPage({{createMcpIntegrationPage(), i18nc("@title:tab", "MCP"), QStringLiteral("mcp")},
                   {createFolderGatesIntegrationPage(), i18nc("@title:tab", "Password-Gated Folders"), QStringLiteral("password-gated-folders")},
                   {createEncryptionIntegrationPage(), i18nc("@title:tab", "Encryption"), QStringLiteral("encryption")},
                   {createAdministratorPage(), i18nc("@title:tab", "Administrator"), QStringLiteral("administrator")}},
                  i18nc("@title:group", "Security"),
                  QStringLiteral("security-high"));
    SettingsScopeNotes::explainHelp(this, Settings::self());
    SettingsScopeNotes::explain(this, Settings::self());
    SettingsScopeNotes::explainImpact(this, Settings::self());
    StartupProfile::mark(QStringLiteral("settings/notes"));
    // The Activities, KRunner and KWin tabs offer the workspaces too, and the active one can override settings.
    reloadWorkspaces();
    if (QPushButton *help = buttonBox()->button(QDialogButtonBox::Help)) {
        help->setToolTip(i18nc("@info:tooltip", "Open the help for the page and tab shown"));
        HelpViewer::useHelpShortcut(help);
    }
    applySidebarStyle();
    connect(this, &KConfigDialog::settingsChanged, this, [this] {
        applySidebarStyle();
    });
    updateWidgets();
    m_savedPreviewLimit = m_previewLimit->bytes();
    auto *size = findChild<QSpinBox *>(QStringLiteral("kcfg_SidebarIconSize"));
    auto *position = findChild<QComboBox *>(QStringLiteral("kcfg_SidebarTitlePosition"));
    const auto preview = [this, size, position] {
        applySidebarStyle(size->value(), position->currentIndex() == Settings::EnumSidebarTitlePosition::Below);
    };
    connect(size, &QSpinBox::valueChanged, this, preview);
    connect(position, &QComboBox::currentIndexChanged, this, preview);
    auto *numerals = findChild<QLineEdit *>(QStringLiteral("kcfg_CustomNumerals"));
    auto *style = findChild<QComboBox *>(QStringLiteral("kcfg_NumeralStyle"));
    const auto updateNumerals = [numerals, style] {
        numerals->setEnabled(style->currentIndex() == Settings::EnumNumeralStyle::CustomDigits);
    };
    connect(style, &QComboBox::currentIndexChanged, this, updateNumerals);
    updateNumerals();
    explainUnavailable(numerals, i18nc("@info:tooltip", "Available when Digit shapes is Custom"));
    addFieldCheck(
        numerals,
        [numerals] {
            return LocalizedNumbers::validCustomNumerals(numerals->text())
                ? SettingsValidation::Problem{}
                : SettingsValidation::error(i18nc("@info", "Enter ten distinct printable symbols, in order from zero to nine."));
        },
        findChild<QLabel *>(QStringLiteral("numeralValidationError")));
    addSettingsChecks();
    allowShrinking();
    StartupProfile::mark(QStringLiteral("settings/checks"));
    m_saveMessage = new KMessageWidget(this);
    m_saveMessage->setObjectName(QStringLiteral("settingsSaveMessage"));
    m_saveMessage->setWordWrap(true);
    m_saveMessage->setCloseButtonVisible(true);
    m_saveMessage->hide();
    m_retrySave = new QAction(QIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("@action:button", "Try Again"), m_saveMessage);
    m_retrySave->setObjectName(QStringLiteral("settingsSaveRetry"));
    connect(m_retrySave, &QAction::triggered, this, &SettingsDialog::retrySaving);
    // KPageDialog lays out its pages above its buttons.
    if (auto *box = qobject_cast<QBoxLayout *>(layout())) {
        box->insertWidget(box->indexOf(buttonBox()), m_saveMessage);
        // Shown beside the buttons, so pending changes are visible on every page.
        m_pendingChanges = new QLabel(i18nc("@info:status", "Changes not applied"), this);
        m_pendingChanges->setObjectName(QStringLiteral("settingsPendingChanges"));
        m_pendingChanges->setToolTip(
            i18nc("@info:tooltip", "Apply or OK applies and saves the changes on every page. Cancel asks whether to apply or discard them."));
        m_pendingChanges->hide();
        const int index = box->indexOf(buttonBox());
        box->removeWidget(buttonBox());
        auto *row = new QHBoxLayout;
        m_favoritePages = new QToolButton(this);
        m_favoritePages->setObjectName(QStringLiteral("favoritePagesButton"));
        m_favoritePages->setText(i18nc("@action:button", "Favorite Pages"));
        m_favoritePages->setAccessibleName(i18nc("@label accessible name", "Favorite pages"));
        m_favoritePages->setCheckable(true);
        m_favoritePages->setAutoRaise(true);
        m_favoritePages->setPopupMode(QToolButton::MenuButtonPopup);
        auto *favoritesMenu = new QMenu(m_favoritePages);
        favoritesMenu->setObjectName(QStringLiteral("favoritePagesMenu"));
        m_favoritePages->setMenu(favoritesMenu);
        // The button itself marks or unmarks the page shown; its menu lists the favourites.
        connect(m_favoritePages, &QToolButton::clicked, this, &SettingsDialog::toggleFavoritePage);
        connect(favoritesMenu, &QMenu::aboutToShow, this, &SettingsDialog::fillFavoritePagesMenu);
        row->addWidget(m_favoritePages);
        row->addWidget(m_pendingChanges);
        row->addWidget(buttonBox(), 1);
        box->insertLayout(index, row);
        if (QPushButton *apply = button(QDialogButtonBox::Apply)) {
            apply->installEventFilter(this);
        }
        connect(m_pendingChanges, &QLabel::linkActivated, this, &SettingsDialog::showInvalidInput);
    }
    // Input that can't be applied disables Apply and OK, but the changes are still pending.
    connect(this, &KConfigDialog::widgetModified, this, &SettingsDialog::validateFields);
    validateFields();
    // The buttons act on every page, not only the one shown.
    const auto explain = [this](QDialogButtonBox::StandardButton which, const QString &text) {
        if (QPushButton *pushButton = button(which)) {
            pushButton->setToolTip(text);
            pushButton->setWhatsThis(text);
        }
    };
    explain(QDialogButtonBox::Ok, i18nc("@info:tooltip", "Apply and save the changes on every page, then close Preferences"));
    explain(QDialogButtonBox::Apply, i18nc("@info:tooltip", "Apply and save the changes on every page, and keep Preferences open"));
    explain(QDialogButtonBox::Cancel,
            i18nc("@info:tooltip",
                  "Close Preferences without applying the changes, after asking while there are changes. Actions that take effect "
                  "immediately, such as adding a library, stay."));
    explain(QDialogButtonBox::RestoreDefaults,
            i18nc("@info:tooltip",
                  "Show the default settings of the tab shown or of every page, as you choose. Nothing changes until Apply or OK is "
                  "pressed."));
    m_storedEntries = SettingsPersistence::stored(*Settings::self());
    m_confirmDismissal = [this](const QString &question, bool failedSave) {
        const KGuiItem stay(i18nc("@action:button", "Keep Editing"), QStringLiteral("document-edit"));
        const int answer = failedSave ? KMessageBox::warningTwoActionsCancel(this,
                                                                             question,
                                                                             i18nc("@title:window", "Preferences Not Saved"),
                                                                             KGuiItem(i18nc("@action:button", "Try Again"), QStringLiteral("view-refresh")),
                                                                             KGuiItem(i18nc("@action:button", "Close Anyway"), QStringLiteral("dialog-close")),
                                                                             stay)
                                      : KMessageBox::warningTwoActionsCancel(this,
                                                                             question,
                                                                             i18nc("@title:window", "Changes Not Applied"),
                                                                             KStandardGuiItem::apply(),
                                                                             KStandardGuiItem::discard(),
                                                                             stay);
        return answer == KMessageBox::PrimaryAction ? Dismissal::Save : answer == KMessageBox::SecondaryAction ? Dismissal::Close : Dismissal::Stay;
    };
    // reject() shows the stored settings again once Preferences is sure to close, not when Cancel is pressed.
    if (QPushButton *cancel = buttonBox()->button(QDialogButtonBox::Cancel)) {
        disconnect(cancel, &QAbstractButton::clicked, this, nullptr);
        const auto managers = findChildren<KConfigDialogManager *>();
        for (KConfigDialogManager *manager : managers) {
            if (disconnect(cancel, &QAbstractButton::clicked, manager, nullptr)) {
                m_cancelManagers.append(manager);
            }
        }
    }
    m_chooseDefaults = [this](const QString &question, const QString &tab) {
        const int answer = KMessageBox::questionTwoActionsCancel(this,
                                                                 question,
                                                                 i18nc("@title:window", "Restore Defaults"),
                                                                 KGuiItem(i18nc("@action:button %1 is a page and tab", "Only %1", tab)),
                                                                 KGuiItem(i18nc("@action:button", "All Pages")));
        return answer == KMessageBox::PrimaryAction  ? DefaultsScope::Tab
            : answer == KMessageBox::SecondaryAction ? DefaultsScope::AllPages
                                                     : DefaultsScope::None;
    };
    // closeThen() continues once Preferences has closed.
    connect(this, &QDialog::finished, this, [this] {
        KConfigGroup pages = SettingsPages::stateGroup();
        SettingsPages::setLastPage(pages, currentPageRef());
        pages.syncNow();
        if (const auto next = std::exchange(m_afterClose, nullptr)) {
            next();
        }
    });
    // Defaults asks whether to restore the tab shown or every page, instead of restoring every page at once.
    if (QPushButton *defaults = buttonBox()->button(QDialogButtonBox::RestoreDefaults)) {
        disconnect(defaults, &QAbstractButton::clicked, this, nullptr);
        const auto managers = findChildren<KConfigDialogManager *>();
        for (KConfigDialogManager *manager : managers) {
            disconnect(defaults, &QAbstractButton::clicked, manager, nullptr);
        }
        connect(defaults, &QAbstractButton::clicked, this, &SettingsDialog::chooseDefaults);
    }
    // KDE's standard keys for the next and previous tab, and Ctrl+Page Down and Up, move through the tabs of every page.
    const auto tabShortcut = [this](KStandardShortcut::StandardShortcut which, const QKeySequence &fixed, int step) {
        QList<QKeySequence> keys = KStandardShortcut::shortcut(which);
        if (!keys.contains(fixed)) {
            keys.append(fixed);
        }
        for (const QKeySequence &key : std::as_const(keys)) {
            auto *shortcut = new QShortcut(key, this);
            connect(shortcut, &QShortcut::activated, this, [this, step] {
                showAdjacentTab(step);
            });
        }
    };
    tabShortcut(KStandardShortcut::TabNext, QKeySequence(Qt::CTRL | Qt::Key_PageDown), 1);
    tabShortcut(KStandardShortcut::TabPrev, QKeySequence(Qt::CTRL | Qt::Key_PageUp), -1);
    SettingsAccessibility::nameControls(this);
    QList<SettingsSearchField::Page> searchPages;
    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        searchPages.append({item, m_pageTabs.value(item)});
    }
    StartupProfile::mark(QStringLiteral("settings/accessibility"));
    m_search = new SettingsSearchField(pageWidget(), searchPages, this);
    StartupProfile::mark(QStringLiteral("settings/search"));
    // In a small dialog, the page list collapses to its icons rather than squeeze the page (#824).
    m_sidebar = new SettingsSidebar(pageWidget(), this);
    const QList<QKeySequence> findKeys = KStandardShortcut::find();
    for (const QKeySequence &key : findKeys) {
        connect(new QShortcut(key, this), &QShortcut::activated, m_search, &SettingsSearchField::focusField);
    }
    // KDE's standard Add Bookmark keys, Ctrl+B by default, mark the page shown as a favourite.
    const QList<QKeySequence> bookmarkKeys = KStandardShortcut::addBookmark();
    for (const QKeySequence &key : bookmarkKeys) {
        connect(new QShortcut(key, this), &QShortcut::activated, this, &SettingsDialog::toggleFavoritePage);
    }
    connect(this, &KPageDialog::currentPageChanged, this, &SettingsDialog::updateFavoritePageButton);
    for (QTabWidget *tabs : std::as_const(m_pageTabs)) {
        connect(tabs, &QTabWidget::currentChanged, this, &SettingsDialog::updateFavoritePageButton);
    }
    // Preferences opens where it was last closed; the main window may show another page next.
    if (const auto last = SettingsPages::lastPage(SettingsPages::stateGroup())) {
        showPageRef(*last);
    }
    storeFavoritePageTitles();
    updateFavoritePageButton();
    StartupProfile::mark(QStringLiteral("settings/end"));
}

KPageWidgetItem *SettingsDialog::addTabbedPage(const QList<Tab> &tabs, const QString &title, const QString &iconName, QTabWidget **tabsOut, QWidget *footer)
{
    auto *tabWidget = new QTabWidget;
    // Some styles prefer no scroll buttons, which would hold the dialog at
    // the width of every tab in a long translation.
    tabWidget->setUsesScrollButtons(true);
    if (tabsOut) {
        *tabsOut = tabWidget;
    }
    for (const Tab &tab : tabs) {
        tab.widget->setProperty("settingsTabKey", tab.key);
        tabWidget->addTab(tab.widget, tab.title);
    }
    QWidget *pageWidget = tabWidget;
    if (footer) {
        pageWidget = new QWidget;
        auto *layout = new QVBoxLayout(pageWidget);
        layout->setContentsMargins({});
        layout->addWidget(tabWidget, 1);
        layout->addWidget(footer);
    }
    auto *page = addPage(new AdaptiveScrollArea(pageWidget), title);
    m_pageIcons.append({page, iconName});
    m_pageTabs.insert(page, tabWidget);
    // The group's tabs are made just before this, so the mark follows them.
    StartupProfile::mark(QStringLiteral("settings/page:") + iconName);
    return page;
}

HelpTopics::Topic SettingsDialog::helpTopic() const
{
    const SettingsPages::PageRef ref = currentPageRef();
    return HelpTopics::forSettingsPage(ref.page, ref.tab);
}

QStringList SettingsDialog::pageIds() const
{
    QStringList ids;
    for (const auto &[item, iconName] : m_pageIcons) {
        ids.append(iconName);
    }
    return ids;
}

void SettingsDialog::showPage(const QString &pageId, int tab)
{
    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        if (iconName == pageId) {
            setCurrentPage(item);
            if (QTabWidget *tabs = m_pageTabs.value(item)) {
                tabs->setCurrentIndex(tab);
            }
            return;
        }
    }
}

SettingsPages::PageRef SettingsDialog::currentPageRef() const
{
    const KPageWidgetItem *current = currentPage();
    for (const auto &[item, iconName] : m_pageIcons) {
        if (item == current) {
            const QTabWidget *tabs = m_pageTabs.value(item);
            const QWidget *tab = tabs ? tabs->currentWidget() : nullptr;
            return {iconName, tab ? tab->property("settingsTabKey").toString() : QString()};
        }
    }
    return {};
}

QList<SettingsPages::PageRef> SettingsDialog::pageRefs() const
{
    QList<SettingsPages::PageRef> refs;
    for (const auto &[item, iconName] : m_pageIcons) {
        if (const QTabWidget *tabs = m_pageTabs.value(item)) {
            for (int index = 0; index < tabs->count(); ++index) {
                refs.append({iconName, tabs->widget(index)->property("settingsTabKey").toString()});
            }
        }
    }
    return refs;
}

namespace
{
/// The index of the tab of @p tabs whose key is @p key, or -1.
int tabIndex(const QTabWidget *tabs, const QString &key)
{
    for (int index = 0; tabs && index < tabs->count(); ++index) {
        if (tabs->widget(index)->property("settingsTabKey").toString() == key) {
            return index;
        }
    }
    return -1;
}
}

QString SettingsDialog::pageRefTitle(const SettingsPages::PageRef &ref) const
{
    for (const auto &[item, iconName] : m_pageIcons) {
        if (iconName != ref.page) {
            continue;
        }
        const QTabWidget *tabs = m_pageTabs.value(item);
        const int index = tabIndex(tabs, ref.tab);
        if (index < 0) {
            return QString();
        }
        return i18nc("@item %1 is a Preferences page, %2 one of its tabs",
                     "%1 › %2",
                     KLocalizedString::removeAcceleratorMarker(item->name()),
                     KLocalizedString::removeAcceleratorMarker(tabs->tabText(index)));
    }
    return QString();
}

bool SettingsDialog::showPageRef(const SettingsPages::PageRef &ref)
{
    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        if (iconName != ref.page) {
            continue;
        }
        QTabWidget *tabs = m_pageTabs.value(item);
        const int index = tabIndex(tabs, ref.tab);
        if (index < 0 || !item->isEnabled() || !tabs->isTabEnabled(index) || !tabs->isTabVisible(index)) {
            return false;
        }
        // A search hides the pages and tabs without matches; the page asked for is shown whatever was searched for.
        if (m_search && m_search->lineEdit()) {
            m_search->lineEdit()->clear();
        }
        setCurrentPage(item);
        tabs->setCurrentIndex(index);
        return true;
    }
    return false;
}

void SettingsDialog::toggleFavoritePage()
{
    const SettingsPages::PageRef current = currentPageRef();
    if (!current.isValid()) {
        return;
    }
    KConfigGroup group = SettingsPages::stateGroup();
    SettingsPages::setFavorites(group, SettingsPages::toggled(SettingsPages::favorites(group), current));
    storeFavoritePageTitles();
    updateFavoritePageButton();
}

void SettingsDialog::storeFavoritePageTitles()
{
    // Only the favourites Preferences has a tab for keep a title, so the main window offers no others.
    KConfigGroup group = SettingsPages::stateGroup();
    QHash<QString, QString> titles;
    const QList<SettingsPages::PageRef> favorites = SettingsPages::favorites(group);
    for (const SettingsPages::PageRef &ref : favorites) {
        if (const QString title = pageRefTitle(ref); !title.isEmpty()) {
            titles.insert(ref.toString(), title);
        }
    }
    SettingsPages::setTitles(group, titles);
    group.syncNow();
}

void SettingsDialog::updateFavoritePageButton()
{
    if (!m_favoritePages) {
        return;
    }
    const SettingsPages::PageRef current = currentPageRef();
    const bool favorite = SettingsPages::favorites(SettingsPages::stateGroup()).contains(current);
    m_favoritePages->setChecked(favorite);
    m_favoritePages->setIcon(SymbolicIcon::fromTheme(favorite ? QStringLiteral("starred") : QStringLiteral("non-starred")));
    const QString text = favorite ? i18nc("@info:tooltip %1 is a page and tab", "Remove %1 from the favorite pages", pageRefTitle(current))
                                  : i18nc("@info:tooltip %1 is a page and tab", "Add %1 to the favorite pages", pageRefTitle(current));
    m_favoritePages->setToolTip(ShortcutToolTip::text(text, KStandardShortcut::addBookmark()));
    m_favoritePages->setAccessibleDescription(text);
}

void SettingsDialog::fillFavoritePagesMenu()
{
    QMenu *menu = m_favoritePages->menu();
    menu->clear();
    const SettingsPages::PageRef current = currentPageRef();
    const QList<SettingsPages::PageRef> favorites = SettingsPages::favorites(SettingsPages::stateGroup());
    QAction *toggle =
        menu->addAction(favorites.contains(current) ? i18nc("@action:inmenu", "Remove Page from Favorites") : i18nc("@action:inmenu", "Add Page to Favorites"),
                        this,
                        &SettingsDialog::toggleFavoritePage);
    toggle->setObjectName(QStringLiteral("toggleFavoritePage"));
    toggle->setShortcut(KStandardShortcut::addBookmark().value(0));
    // Shown for reference; the dialog's own shortcut acts on it.
    toggle->setShortcutContext(Qt::WidgetShortcut);
    toggle->setEnabled(current.isValid());
    menu->addSection(i18nc("@title:menu", "Favorite Pages"));
    const QList<SettingsPages::PageRef> shown = SettingsPages::available(favorites, pageRefs());
    for (const SettingsPages::PageRef &ref : shown) {
        QAction *open = menu->addAction(pageRefTitle(ref), this, [this, ref] {
            showPageRef(ref);
        });
        open->setObjectName(QStringLiteral("favoritePage:") + ref.toString());
        open->setCheckable(true);
        open->setChecked(ref == current);
    }
    if (shown.isEmpty()) {
        menu->addAction(i18nc("@item:inmenu", "No favorite pages"))->setEnabled(false);
    }
}

void SettingsDialog::showAdjacentTab(int step)
{
    // Every enabled tab of every page, in sidebar order.
    QList<std::pair<KPageWidgetItem *, int>> stops;
    int current = -1;
    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        if (!item->isEnabled()) {
            continue;
        }
        QTabWidget *tabs = m_pageTabs.value(item);
        const int count = tabs ? tabs->count() : 1;
        for (int index = 0; index < count; ++index) {
            if (tabs && (!tabs->isTabEnabled(index) || !tabs->isTabVisible(index))) {
                continue;
            }
            if (item == currentPage() && (!tabs || index == tabs->currentIndex())) {
                current = int(stops.size());
            }
            stops.append({item, index});
        }
    }
    if (stops.isEmpty()) {
        return;
    }
    const auto next = stops.at(((std::max(current, 0) + step) % stops.size() + stops.size()) % stops.size());
    QWidget *focus = QApplication::focusWidget();
    const bool inSidebar = focus && qobject_cast<QAbstractItemView *>(focus) && focus->parentWidget() == pageWidget();
    setCurrentPage(next.first);
    QTabWidget *tabs = m_pageTabs.value(next.first);
    if (tabs) {
        tabs->setCurrentIndex(next.second);
    }
    // Focus follows to the tab, so a screen reader reads its name, unless it was in the sidebar.
    if (!inSidebar && tabs && tabs->tabBar()->isVisible()) {
        tabs->tabBar()->setFocus(Qt::TabFocusReason);
    }
}

void SettingsDialog::showHelp()
{
    HelpViewer::open(this, helpTopic());
}

void SettingsDialog::allowShrinking()
{
    // The natural size fits every page without scrolling; open at it when the
    // screen allows.
    const QSize natural = minimumSizeHint();
    // A wrapped KMessageWidget keeps its text at the height its label prefers,
    // which cuts off the last lines in a column narrower than that; let the
    // label take the height its text needs at the width it is given.
    const auto messages = findChildren<KMessageWidget *>();
    for (KMessageWidget *message : messages) {
        if (!message->wordWrap()) {
            continue;
        }
        const auto labels = message->findChildren<QLabel *>(QString(), Qt::FindDirectChildrenOnly);
        for (QLabel *label : labels) {
            if (label->wordWrap() && label->sizePolicy().verticalPolicy() == QSizePolicy::Fixed) {
                QSizePolicy policy = label->sizePolicy();
                policy.setVerticalPolicy(QSizePolicy::Preferred);
                label->setSizePolicy(policy);
            }
        }
    }
    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        // KConfigDialog wraps each page in a scroll area of its own, which
        // keeps a small minimum size of its own and scrolls only vertically, so
        // the dialog could shrink below the AdaptiveScrollArea's floor and
        // scroll the page inside a scrolled page. The page takes its place.
        QWidget *frame = item->widget();
        auto *wrapper = frame->findChild<QScrollArea *>(QString(), Qt::FindDirectChildrenOnly);
        if (wrapper && qobject_cast<AdaptiveScrollArea *>(wrapper->widget()) && frame->layout()) {
            QWidget *page = wrapper->takeWidget();
            delete frame->layout()->replaceWidget(wrapper, page);
            delete wrapper;
        }
    }
    // KPageView recomputes the page stack's minimum, which only grows, from
    // the pages when the model's layout changes.
    QAbstractItemModel *model = pageWidget()->model();
    Q_EMIT model->layoutAboutToBeChanged();
    Q_EMIT model->layoutChanged();
    if (const QScreen *display = screen()) {
        resize(natural.boundedTo(display->availableGeometry().size()).expandedTo(minimumSizeHint()));
    }
}

void SettingsDialog::showToolbarPage()
{
    setCurrentPage(m_toolbarPage);
    m_toolbarTabs->setCurrentIndex(0);
}

void SettingsDialog::showActivitiesPage()
{
    setCurrentPage(m_plasmaPage);
    m_plasmaTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("workspaceActivitiesPage")));
}

void SettingsDialog::showKWinPage()
{
    setCurrentPage(m_plasmaPage);
    m_plasmaTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("kwinIntegrationPage")));
}

void SettingsDialog::showSettingsTab(const QString &tabName)
{
    QWidget *tab = findChild<QWidget *>(tabName);
    if (!tab) {
        return;
    }
    for (const auto &[page, iconName] : std::as_const(m_pageIcons)) {
        if (page->widget()->isAncestorOf(tab)) {
            setCurrentPage(page);
            break;
        }
    }
    for (QWidget *parent = tab->parentWidget(); parent; parent = parent->parentWidget()) {
        if (auto *tabs = qobject_cast<QTabWidget *>(parent)) {
            tabs->setCurrentWidget(tab);
            break;
        }
    }
}

void SettingsDialog::applySidebarStyle()
{
    applySidebarStyle(Settings::sidebarIconSize(), Settings::sidebarTitlePosition() == Settings::EnumSidebarTitlePosition::Below);
}

void SettingsDialog::applySidebarStyle(int size, bool below)
{
    // Changing the face type rebuilds the page view, so only a change does it.
    if (const FaceType face = below ? KPageDialog::List : KPageDialog::FlatList; int(pageWidget()->faceType()) != int(face)) {
        setFaceType(face);
    }

    for (const auto &[item, iconName] : std::as_const(m_pageIcons)) {
        item->setIcon(size <= SymbolicIconMaxSize ? QIcon::fromTheme(iconName + QStringLiteral("-symbolic"), QIcon::fromTheme(iconName))
                                                  : QIcon::fromTheme(iconName));
    }
    const auto views = pageWidget()->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
    for (QAbstractItemView *view : views) {
        view->setIconSize(QSize(size, size));
        // The face type replaces the view.
        view->setAccessibleName(i18nc("@label accessible name", "Preferences pages"));
    }
    if (m_search) {
        m_search->refresh();
    }
    if (m_sidebar) {
        m_sidebar->update();
    }
}

QWidget *SettingsDialog::createSettingsDialogPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Page titles:"),
                 comboBox(QStringLiteral("SidebarTitlePosition"),
                          {i18nc("@item:inlistbox", "Beside the sidebar icons"), i18nc("@item:inlistbox", "Below the sidebar icons")}));
    form->addRow(i18nc("@label:spinbox", "Sidebar icon size:"), pixelSpinBox(QStringLiteral("SidebarIconSize"), 16, 64));
    return page;
}

QWidget *SettingsDialog::createSystemTrayPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("systemTrayPage"));
    auto *layout = new QVBoxLayout(page);
    auto *show = checkBox(QStringLiteral("ShowTrayIcon"), i18nc("@option:check", "Show an icon in the system tray"));
    auto *minimize = checkBox(QStringLiteral("MinimizeToTray"), i18nc("@option:check", "Hide the window in the system tray when it is minimized"));
    auto *close = checkBox(QStringLiteral("CloseToTray"), i18nc("@option:check", "Hide the window in the system tray when it is closed"));
    auto *startHidden = checkBox(QStringLiteral("StartHiddenInTray"), i18nc("@option:check", "Start with the window hidden in the system tray"));
    startHidden->setToolTip(i18nc("@info:tooltip", "Applies when Plasma Opus starts without folders or a workspace to open"));
    layout->addWidget(show);
    layout->addWidget(minimize);
    layout->addWidget(close);
    layout->addWidget(startHidden);
    auto *note = new QLabel(i18nc("@info",
                                  "The window hides only while a system tray can show the icon that brings it back; otherwise it stays "
                                  "open. Starting Plasma Opus again, or with folders or a workspace to open, shows the window. File › "
                                  "Quit and the tray icon's Quit still quit. Turn on or change the global shortcut that shows or hides the "
                                  "window in the Shortcuts tab."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *waylandNote = new QLabel(i18nc("@info",
                                         "On Wayland, KWin does not tell applications when they are minimized, so the window hides in the "
                                         "tray only when it is closed, not when it is minimized."),
                                   page);
    waylandNote->setObjectName(QStringLiteral("trayWaylandNote"));
    waylandNote->setWordWrap(true);
    waylandNote->setVisible(KWindowSystem::isPlatformWayland());
    layout->addWidget(waylandNote);
    layout->addStretch();
    const auto update = [show, minimize, close, startHidden] {
        minimize->setEnabled(show->isChecked());
        close->setEnabled(show->isChecked());
        startHidden->setEnabled(show->isChecked());
    };
    connect(show, &QCheckBox::toggled, page, update);
    explainUnavailable(minimize, i18nc("@info:tooltip", "Available when Show an icon in the system tray is on"));
    explainUnavailable(close, i18nc("@info:tooltip", "Available when Show an icon in the system tray is on"));
    explainUnavailable(startHidden, i18nc("@info:tooltip", "Available when Show an icon in the system tray is on"));
    update();
    return page;
}

QWidget *SettingsDialog::createLanguagePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *languageCombo = bound(new InterfaceLanguageCombo, QStringLiteral("InterfaceLanguage"), "language");
    form->addRow(i18nc("@label:listbox", "Interface language:"), languageCombo);
    auto *languageStatus = new QLabel(page);
    languageStatus->setObjectName(QStringLiteral("interfaceLanguageStatus"));
    languageStatus->setWordWrap(true);
    languageStatus->setTextFormat(Qt::PlainText);
    form->addRow(QString(), languageStatus);
    const auto updateLanguageStatus = [languageCombo, languageStatus] {
        languageStatus->setText(interfaceLanguageStatus(languageCombo->language()));
    };
    connect(languageCombo, &InterfaceLanguageCombo::languageChanged, page, updateLanguageStatus);
    updateLanguageStatus();
    form->addRow(i18nc("@label:listbox", "Regional formats:"), bound(new RegionalLocaleCombo, QStringLiteral("RegionalLocale"), "localeName"));
    form->addRow(i18nc("@label:listbox", "Layout direction:"),
                 comboBox(QStringLiteral("TranslationDirection"),
                          {i18nc("@item:inlistbox direction", "Follow interface language"),
                           i18nc("@item:inlistbox direction", "Left to right"),
                           i18nc("@item:inlistbox direction", "Right to left")}));
    form->addRow(i18nc("@label:listbox", "Digit shapes:"),
                 comboBox(QStringLiteral("NumeralStyle"),
                          {i18nc("@item:inlistbox digits", "Follow regional locale"),
                           i18nc("@item:inlistbox digits", "Western"),
                           i18nc("@item:inlistbox digits", "Eastern Arabic-Indic"),
                           i18nc("@item:inlistbox digits", "Custom")}));
    auto *numerals = new QLineEdit;
    numerals->setObjectName(QStringLiteral("kcfg_CustomNumerals"));
    form->addRow(i18nc("@label:textbox", "Custom digits (zero to nine):"), numerals);
    layout->addLayout(form);
    auto *numeralError = new QLabel(i18nc("@info", "Enter ten distinct printable symbols, in order from zero to nine."), page);
    numeralError->setObjectName(QStringLiteral("numeralValidationError"));
    numeralError->setWordWrap(true);
    layout->addWidget(numeralError);
    auto *notice = new QLabel(i18nc("@info",
                                    "Restart Plasma Opus to fully apply translation settings. Missing translations fall back to the original text. "
                                    "Custom digit shapes apply to Plasma Opus file dates, sizes and selected numeric displays; other numbers, "
                                    "including KDE components and editable controls, may use regional or desktop settings."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *plasmaSettings = new QPushButton(i18nc("@action:button", "Open Plasma Language Settings"), page);
    plasmaSettings->setObjectName(QStringLiteral("openPlasmaLanguageSettings"));
    SettingsEffect::mark(plasmaSettings, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    plasmaSettings->setToolTip(i18nc("@info:tooltip", "Plasma's Region & Language settings apply to all applications"));
    layout->addWidget(plasmaSettings, 0, Qt::AlignLeading);
    auto *plasmaStatus = new QLabel(page);
    plasmaStatus->setObjectName(QStringLiteral("plasmaLanguageSettingsStatus"));
    plasmaStatus->setWordWrap(true);
    plasmaStatus->setTextFormat(Qt::PlainText);
    layout->addWidget(plasmaStatus);
    connect(plasmaSettings, &QPushButton::clicked, page, [plasmaStatus] {
        const QString module = QStringLiteral("kcm_regionandlang");
        if (!SystemSettingsModule::isInstalled(module)) {
            plasmaStatus->setText(i18nc("@info", "Plasma's Region & Language settings are not installed."));
            return;
        }
        const auto launchFailed = [plasmaStatus](const QString &) {
            plasmaStatus->setText(i18nc("@info", "Could not launch Plasma's Region & Language settings."));
        };
        if (const QString error = SystemSettingsModule::open(module, {}, plasmaStatus, launchFailed); !error.isEmpty()) {
            launchFailed(error);
            return;
        }
        plasmaStatus->setText(
            i18nc("@info", "Requested Plasma's Region & Language settings. Changes there affect all applications and apply after you log in again."));
    });
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createDateLanguagePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Calendar:"),
                 comboBox(QStringLiteral("CalendarOverride"),
                          {i18nc("@item:inlistbox calendar", "Follow regional locale"),
                           i18nc("@item:inlistbox calendar", "Gregorian"),
                           i18nc("@item:inlistbox calendar", "Jalali")}));
    auto *date = new QLineEdit;
    date->setObjectName(QStringLiteral("kcfg_CustomDateFormat"));
    date->setPlaceholderText(i18nc("@info:placeholder", "Use listing default"));
    form->addRow(i18nc("@label:textbox", "Date format:"), date);
    auto *time = new QLineEdit;
    time->setObjectName(QStringLiteral("kcfg_CustomTimeFormat"));
    time->setPlaceholderText(i18nc("@info:placeholder", "Use listing default"));
    form->addRow(i18nc("@label:textbox", "Time format:"), time);
    layout->addLayout(form);
    auto *notice = new QLabel(i18nc("@info",
                                    "Custom formats override the listing date and time defaults. Use Qt date and time format symbols, "
                                    "for example yyyy-MM-dd and HH:mm:ss. A calendar override also takes precedence over the ISO listing default. "
                                    "KDE components may use the desktop's formats."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createToolbarEntriesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *description = new QLabel(
        i18nc("@info",
              "Configure the appearance, entries and order of the main toolbar, pane toolbars and hamburger menu. "
              "The existing editors open after this settings window closes. In the toolbar editor, right-click an entry to choose its icon and button style."),
        page);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *appearance = new QFormLayout;
    appearance->addRow(QString(), checkBox(QStringLiteral("LockToolbars"), i18nc("@option:check", "Lock toolbar positions and editing")));
    appearance->addRow(i18nc("@label:listbox", "Default button style:"),
                       comboBox(QStringLiteral("ToolbarButtonStyle"),
                                {i18nc("@item:inlistbox", "Icon only"),
                                 i18nc("@item:inlistbox", "Text only"),
                                 i18nc("@item:inlistbox", "Text beside icon"),
                                 i18nc("@item:inlistbox", "Text under icon")}));
    auto *iconSize = pixelSpinBox(QStringLiteral("ToolbarIconSize"), 0, 64);
    iconSize->setSpecialValueText(i18nc("@item:valuesuffix", "Default"));
    appearance->addRow(i18nc("@label:spinbox", "Icon size:"), iconSize);
    layout->addLayout(appearance);

    QWidget *window = parentWidget();
    const auto addEditorButton = [this, layout, page, window](const QString &name, const QString &text, QAction *action) {
        auto *button = new QPushButton(text, page);
        button->setObjectName(name);
        button->setEnabled(action && action->isEnabled());
        if (action) {
            const QPointer<QAction> target(action);
            const QPointer<QWidget> parent(window);
            connect(action, &QAction::changed, button, [button, target] {
                button->setEnabled(target && target->isEnabled());
            });
            connect(button, &QPushButton::clicked, this, [this, target, parent] {
                closeThen([target, parent] {
                    if (!target || !parent) {
                        return;
                    }
                    QTimer::singleShot(0, parent, [target] {
                        if (target && (!target->isCheckable() || !target->isChecked())) {
                            target->trigger();
                        }
                    });
                });
            });
        }
        layout->addWidget(button);
        return button;
    };

    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(window);
    QAction *mainToolbar = mainWindow ? mainWindow->actionCollection()->action(QStringLiteral("customize_main_toolbar")) : nullptr;
    SettingsEffect::mark(
        addEditorButton(QStringLiteral("configureMainToolbarEntries"), i18nc("@action:button", "Main Toolbar and Hamburger Menu…"), mainToolbar),
        SettingsEffect::Kind::AfterClose);
    QAction *resetToolbars = mainWindow ? mainWindow->actionCollection()->action(QStringLiteral("reset_toolbar_customization")) : nullptr;
    SettingsEffect::mark(
        addEditorButton(QStringLiteral("resetToolbarCustomization"), i18nc("@action:button", "Restore Default Toolbars…"), resetToolbars),
        SettingsEffect::Kind::AfterClose,
        {},
        i18nc("@info:tooltip", "Closes Preferences first, asking about changes that aren't applied, then asks before restoring the toolbars."));
    QList<Pane *> panes = window ? window->findChildren<Pane *>() : QList<Pane *>{};
    std::sort(panes.begin(), panes.end(), [](const Pane *left, const Pane *right) {
        return left->toolbarConfigId() < right->toolbarConfigId();
    });
    for (Pane *pane : panes) {
        const bool first = pane->toolbarConfigId() == QLatin1String("Left");
        const QString label = first ? i18nc("@action:button", "First Pane Toolbar…") : i18nc("@action:button", "Second Pane Toolbar…");
        const QList<QAction *> toolbarActions = pane->toolBar()->actions();
        QAction *configure = toolbarActions.isEmpty() ? nullptr : toolbarActions.last();
        SettingsEffect::mark(
            addEditorButton(first ? QStringLiteral("configureFirstPaneToolbarEntries") : QStringLiteral("configureSecondPaneToolbarEntries"), label, configure),
            SettingsEffect::Kind::AfterClose);
    }
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createOpeningPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *destination = comboBox(QStringLiteral("FileActivationDestination"),
                                 {i18nc("@item:inlistbox", "Default application"),
                                  i18nc("@item:inlistbox", "Gallery for images and videos"),
                                  i18nc("@item:inlistbox", "Preview panel")});
    destination->setToolTip(i18nc("@info:tooltip", "Other files open in their default application when Gallery is selected."));
    form->addRow(i18nc("@label:listbox", "Open files from panes in:"), destination);
    return page;
}

QWidget *SettingsDialog::createTerminalPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("terminalSettingsPage"));
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Terminal placement:"),
                 comboBox(QStringLiteral("TerminalPlacement"),
                          {i18nc("@item:inlistbox", "Automatic (right for stacked panes)"),
                           i18nc("@item:inlistbox", "Below both panes"),
                           i18nc("@item:inlistbox", "Right of both panes")}));
    form->addRow(checkBox(QStringLiteral("TerminalFollowActiveFolder"), i18nc("@option:check", "Follow the active pane's local folder")));
    auto *notice = new QLabel(i18nc("@info",
                                    "Following switches to a terminal session in each folder, creating one when needed. "
                                    "Existing sessions and their running commands remain open in tabs until you close them."),
                              page);
    notice->setWordWrap(true);
    form->addRow(notice);
    return page;
}

QWidget *SettingsDialog::createSearchPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("searchSettingsPage"));
    auto *layout = new QVBoxLayout(page);
    auto *defaultsLabel = new QLabel(i18nc("@info",
                                           "The toolbar search field and the search panel start with these criteria. Criteria changed in an "
                                           "open search panel are kept when these defaults change."),
                                     page);
    defaultsLabel->setWordWrap(true);
    layout->addWidget(defaultsLabel);
    auto *defaults = new QFormLayout;
    defaults->addRow(i18nc("@label:listbox", "Default scope:"),
                     comboBox(QStringLiteral("DefaultSearchScope"),
                              {i18nc("@item:inlistbox", "Current folder (live)"),
                               i18nc("@item:inlistbox", "Indexed locations (Baloo)"),
                               i18nc("@item:inlistbox", "Search folders (live)")}));
    defaults->addRow(i18nc("@label:listbox", "Default search in:"),
                     comboBox(QStringLiteral("DefaultSearchField"),
                              {i18nc("@item:inlistbox", "File name"), i18nc("@item:inlistbox", "File contents"), i18nc("@item:inlistbox", "Advanced query")}));
    auto *defaultFilter = bound(new SavedPathFilterCombo(page), QStringLiteral("DefaultSearchPathFilter"), "filterName");
    defaults->addRow(i18nc("@label:listbox", "Default path filter:"), defaultFilter);
    layout->addLayout(defaults);
    auto *panel = new QFormLayout;
    panel->addRow(i18nc("@label:listbox", "Search panel placement:"),
                  comboBox(QStringLiteral("SearchPanelPlacement"),
                           {i18nc("@item:inlistbox", "With the embedded terminal"),
                            i18nc("@item:inlistbox", "Below the panes"),
                            i18nc("@item:inlistbox", "Right of the panes")}));
    panel->addRow(checkBox(QStringLiteral("RestoreSearchPanel"), i18nc("@option:check", "Show the search panel at startup if it was open when last used")));
    panel->addRow(
        i18nc("@label:listbox", "Default result presentation:"),
        comboBox(QStringLiteral("DefaultSearchResultPresentation"), {i18nc("@item:inlistbox", "Full paths"), i18nc("@item:inlistbox", "Names and folders")}));
    auto *historyRow = new QHBoxLayout;
    historyRow->addWidget(checkBox(QStringLiteral("RetainSearchHistory"), i18nc("@option:check", "Remember recent search queries")));
    historyRow->addStretch(1);
    auto *clearHistory = new QPushButton(i18nc("@action:button", "Clear Search History"), page);
    clearHistory->setObjectName(QStringLiteral("clearSearchHistory"));
    SettingsEffect::mark(clearHistory, SettingsEffect::Kind::Immediate);
    clearHistory->setToolTip(i18nc("@info:tooltip", "Forget recent search queries now, in every Plasma Opus window"));
    historyRow->addWidget(clearHistory);
    panel->addRow(historyRow);
    const auto history = [] {
        return KSharedConfig::openStateConfig()->group(QStringLiteral("SearchHistory"));
    };
    clearHistory->setEnabled(!SearchHistory::load(history()).isEmpty());
    connect(clearHistory, &QPushButton::clicked, this, [clearHistory, history] {
        KConfigGroup group = history();
        SearchHistory::save(group, {});
        group.syncNow();
        clearHistory->setEnabled(false);
    });
    layout->addLayout(panel);
    auto *toolbar = new QFormLayout;
    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(parentWidget());
    QPointer<QAction> fieldAction = mainWindow ? mainWindow->actionCollection()->action(QStringLiteral("search_toolbar")) : nullptr;
    const QPointer<KXmlGuiWindow> window(mainWindow);
    QCheckBox *showField = addSharedToggle(
        QStringLiteral("searchToolbarField"),
        i18nc("@option:check", "Show the search field on the main toolbar"),
        [window, fieldAction]() -> bool {
            return window && fieldAction && window->toolBar()->actions().contains(fieldAction.data());
        },
        [window, fieldAction](bool shown) {
            if (!window || !fieldAction) {
                return;
            }
            QToolBar *bar = window->toolBar();
            const QList<QAction *> entries = bar->actions();
            if (entries.contains(fieldAction.data()) == shown) {
                return;
            }
            if (!shown) {
                bar->removeAction(fieldAction);
                return;
            }
            // Place the field next to the Search button, or before the hamburger menu.
            QAction *before = nullptr;
            for (const QString &name : {QStringLiteral("search_folder"), QStringLiteral("hamburger_menu")}) {
                QAction *candidate = window->actionCollection()->action(name);
                if (candidate && entries.contains(candidate)) {
                    before = candidate;
                    break;
                }
            }
            bar->insertAction(before, fieldAction);
        },
        false,
        std::nullopt);
    showField->setEnabled(!fieldAction.isNull());
    showField->setToolTip(i18nc("@info:tooltip", "Adds or removes the Search Field entry, like the main toolbar editor on the Toolbars page"));
    toolbar->addRow(i18nc("@title:group", "Toolbar search field:"), showField);
    toolbar->addRow(QString(),
                    checkBox(QStringLiteral("ToolbarSearchOpensPanel"), i18nc("@option:check", "Show the search panel when a search starts from the field")));
    layout->addLayout(toolbar);
    auto *foldersLabel = new QLabel(i18nc("@label", "Search folders, searched together by the \"Search folders\" scope:"), page);
    foldersLabel->setWordWrap(true);
    layout->addWidget(foldersLabel);
    auto *folders = bound(new FolderListEditor(i18nc("@title:window", "Choose a Search Folder"), page), QStringLiteral("SearchFolders"), "folders");
    foldersLabel->setBuddy(folders);
    layout->addWidget(folders);
    auto *exclusionsLabel = new QLabel(i18nc("@label", "Excluded folders, skipped by every Plasma Opus search:"), page);
    exclusionsLabel->setWordWrap(true);
    layout->addWidget(exclusionsLabel);
    auto *exclusions = bound(new FolderListEditor(i18nc("@title:window", "Choose a Folder to Exclude"), page), QStringLiteral("SearchExclusions"), "folders");
    exclusionsLabel->setBuddy(exclusions);
    layout->addWidget(exclusions);
    layout->addWidget(checkBox(QStringLiteral("DoubleShiftSearch"), i18nc("@option:check", "Open search by pressing Shift twice")));
    auto *doubleShiftStatus = new QLabel(page);
    doubleShiftStatus->setObjectName(QStringLiteral("doubleShiftStatus"));
    doubleShiftStatus->setWordWrap(true);
    doubleShiftStatus->setTextFormat(Qt::PlainText);
    const QString unavailable = DoubleShiftDetector::unavailableReason();
    doubleShiftStatus->setText(unavailable.isEmpty() ? i18nc("@info",
                                                             "Press Shift twice quickly in a Plasma Opus window to search the active folder. Change the "
                                                             "Search shortcut under Configure Keyboard Shortcuts.")
                                                     : i18nc("@info", "Pressing Shift twice is unavailable: %1", unavailable));
    layout->addWidget(doubleShiftStatus);
    auto *manageFilters = new QPushButton(i18nc("@action:button", "Manage Shared Path Filters…"), page);
    manageFilters->setObjectName(QStringLiteral("managePathFilters"));
    SettingsEffect::mark(manageFilters, SettingsEffect::Kind::Manager);
    layout->addWidget(manageFilters);
    connect(manageFilters, &QPushButton::clicked, this, [this, defaultFilter] {
        PathFilterPresetsDialog dialog(this);
        dialog.exec();
        defaultFilter->reload();
    });
    auto *manageSearches = new QPushButton(i18nc("@action:button", "Manage Saved Searches and Collections…"), page);
    manageSearches->setObjectName(QStringLiteral("manageSavedSearches"));
    SettingsEffect::mark(manageSearches, SettingsEffect::Kind::Manager);
    layout->addWidget(manageSearches);
    connect(manageSearches, &QPushButton::clicked, this, [this] {
        SearchStoreDialog dialog(this, {}, m_places);
        dialog.exec();
    });
    auto *description =
        new QLabel(i18nc("@info", "KDE File Search controls indexed folders and exclusions for all applications. Changes there affect the shared Baloo index."),
                   page);
    description->setWordWrap(true);
    layout->addWidget(description);
    auto *open = new QPushButton(i18nc("@action:button", "Open KDE File Search Settings"), page);
    open->setObjectName(QStringLiteral("openFileSearchSettings"));
    SettingsEffect::mark(open, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    layout->addWidget(open);
    auto *status = new QLabel(page);
    status->setObjectName(QStringLiteral("fileSearchSettingsStatus"));
    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    layout->addWidget(status);
    layout->addStretch();
    connect(open, &QPushButton::clicked, page, [status] {
        QString error;
        status->setText(
            SystemIndexBackend::launchSettings(&error) ? i18nc("@info", "Requested KDE File Search settings. Changes affect the shared Baloo index.") : error);
    });
    return page;
}

QWidget *SettingsDialog::createDuplicateFinderPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *description = new QLabel(i18nc("@info", "Duplicate files are always compared by size and SHA-256 contents."), page);
    description->setWordWrap(true);
    form->addRow(description);
    form->addRow(checkBox(QStringLiteral("DuplicateRequireSameFileName"), i18nc("@option:check", "Also require identical file names")));
    form->addRow(
        i18nc("@label:listbox", "Default candidate selection:"),
        comboBox(QStringLiteral("DuplicateSelectionPolicy"),
                 {i18nc("@item:inlistbox", "Keep newest"), i18nc("@item:inlistbox", "Keep oldest"), i18nc("@item:inlistbox", "Select files in folder")}));
    auto *notice =
        new QLabel(i18nc("@info", "Select Candidates must be invoked explicitly and always leaves at least one file in each group unchecked."), page);
    notice->setWordWrap(true);
    form->addRow(notice);
    return page;
}

QWidget *SettingsDialog::createContentChartPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(checkBox(QStringLiteral("ContentChartShowTreemap"), i18nc("@option:check", "Show the treemap initially")));
    form->addRow(
        i18nc("@label:listbox", "Default table sort:"),
        comboBox(
            QStringLiteral("ContentChartSort"),
            {i18nc("@item:inlistbox", "As listed"), i18nc("@item:inlistbox", "Name"), i18nc("@item:inlistbox", "Size"), i18nc("@item:inlistbox", "Share")}));
    form->addRow(checkBox(QStringLiteral("ContentChartSortDescending"), i18nc("@option:check", "Sort descending")));
    return page;
}

QWidget *SettingsDialog::createLinkedPanesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(checkBox(QStringLiteral("LinkPanesAtStartup"), i18nc("@option:check", "Link the initial pane folders at startup")));
    auto *notice = new QLabel(i18nc("@info", "Both panes must be visible and their initial folders must be existing local folders."), page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createFileDiffPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(checkBox(QStringLiteral("FileDiffWrapLines"), i18nc("@option:check", "Wrap comparison output lines by default")));
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createPaneComparisonPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel(i18nc("@info", "Initially show:"), page));
    layout->addWidget(checkBox(QStringLiteral("PaneComparisonShowLeftOnly"), i18nc("@option:check", "Items only in the first pane")));
    layout->addWidget(checkBox(QStringLiteral("PaneComparisonShowRightOnly"), i18nc("@option:check", "Items only in the second pane")));
    layout->addWidget(checkBox(QStringLiteral("PaneComparisonShowDifferent"), i18nc("@option:check", "Different items")));
    layout->addWidget(checkBox(QStringLiteral("PaneComparisonShowMatching"), i18nc("@option:check", "Matching items")));
    auto *notice = new QLabel(i18nc("@info", "Incomplete comparisons are always shown. Selecting differences in the panes requires an explicit action."), page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createFileToolDefaultsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *suffix = new QLineEdit(page);
    suffix->setObjectName(QStringLiteral("kcfg_SymlinkSuffix"));
    suffix->setPlaceholderText(i18nc("@info:placeholder", "Leave empty for the translated default"));
    form->addRow(i18nc("@label:textbox", "Symbolic link name suffix:"), suffix);
    auto *manifest = new QLineEdit(page);
    manifest->setObjectName(QStringLiteral("kcfg_ChecksumFileName"));
    form->addRow(i18nc("@label:textbox", "Checksum file name:"), manifest);
    auto *partSize = new QSpinBox(page);
    partSize->setObjectName(QStringLiteral("kcfg_SplitPartSizeMiB"));
    partSize->setRange(1, std::numeric_limits<int>::max());
    partSize->setSuffix(i18nc("@item:valuesuffix", " MiB"));
    form->addRow(i18nc("@label:spinbox", "Split part size:"), partSize);
    return page;
}

QWidget *SettingsDialog::createMetadataEditorPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *placement = new QFormLayout;
    placement->addRow(i18nc("@label:listbox", "Open metadata editor in:"),
                      comboBox(QStringLiteral("MetadataPlacement"),
                               {i18nc("@item:inlistbox", "Separate window"),
                                i18nc("@item:inlistbox", "Below panes"),
                                i18nc("@item:inlistbox", "Right of panes"),
                                i18nc("@item:inlistbox", "Left of panes")}));
    layout->addLayout(placement);
    layout->addWidget(new QLabel(i18nc("@label", "Initially displayed audio fields:"), page));
    layout->addWidget(checkBox(QStringLiteral("MetadataAudioTitle"), i18nc("@option:check", "Title")));
    layout->addWidget(checkBox(QStringLiteral("MetadataAudioArtist"), i18nc("@option:check", "Artist")));
    layout->addWidget(checkBox(QStringLiteral("MetadataAudioAlbum"), i18nc("@option:check", "Album")));
    layout->addWidget(new QLabel(i18nc("@label", "Initially displayed image fields:"), page));
    layout->addWidget(checkBox(QStringLiteral("MetadataImageDescription"), i18nc("@option:check", "Description")));
    layout->addWidget(checkBox(QStringLiteral("MetadataImageArtist"), i18nc("@option:check", "Artist")));
    layout->addWidget(checkBox(QStringLiteral("MetadataImageCopyright"), i18nc("@option:check", "Copyright")));
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createFolderSyncPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(checkBox(QStringLiteral("FolderSyncRecursive"), i18nc("@option:check", "Compare subfolders by default")));
    layout->addWidget(checkBox(QStringLiteral("FolderSyncCompareContents"), i18nc("@option:check", "Compare file contents by default")));
    layout->addWidget(checkBox(QStringLiteral("FolderSyncCompareLinks"), i18nc("@option:check", "Compare symbolic link targets by default")));
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Default copy policy:"),
                 comboBox(QStringLiteral("FolderSyncCopyPolicy"),
                          {i18nc("@item:inlistbox", "Copy all eligible files"),
                           i18nc("@item:inlistbox", "Skip existing files"),
                           i18nc("@item:inlistbox", "Only replace older files")}));
    auto *speed = new QSpinBox(page);
    speed->setObjectName(QStringLiteral("kcfg_FolderSyncSpeedLimitKiB"));
    speed->setRange(0, 1048576);
    speed->setSpecialValueText(i18nc("@item:inlistbox", "Unlimited"));
    speed->setSuffix(i18nc("@item:valuesuffix", " KiB/s"));
    form->addRow(i18nc("@label:spinbox", "Copy speed limit:"), speed);
    layout->addLayout(form);
    auto *notice = new QLabel(i18nc("@info", "Save, load and delete comparison profiles in the folder synchronization dialog."), page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createBatchRenamePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *notice = new QLabel(i18nc("@info",
                                    "Manage named rename rules and choose a default. Changes are saved immediately, even if Preferences is canceled. "
                                    "Renaming always requires a preview."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *manage = new QPushButton(i18nc("@action:button", "Manage Rename Presets…"), page);
    manage->setObjectName(QStringLiteral("manageBatchRenamePresets"));
    SettingsEffect::mark(manage, SettingsEffect::Kind::Manager);
    layout->addWidget(manage);
    connect(manage, &QPushButton::clicked, this, [this] {
        BatchRenameDialog dialog({}, this, {}, true);
        dialog.exec();
    });
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createListingExportPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Default format:"),
                 comboBox(QStringLiteral("ListingExportFormat"), {i18nc("@item:inlistbox", "CSV"), i18nc("@item:inlistbox", "PDF")}));
    auto *custom = checkBox(QStringLiteral("ListingExportCustomColumns"), i18nc("@option:check", "Use export-specific columns"));
    form->addRow(custom);
    auto *columns = new QWidget(page);
    auto *columnLayout = new QVBoxLayout(columns);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->addWidget(new QLabel(i18nc("@info", "Name is always exported. Other columns follow the current listing order."), columns));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportType"), i18nc("@option:check", "Type")));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportSize"), i18nc("@option:check", "Size")));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportModified"), i18nc("@option:check", "Modified")));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportPermissions"), i18nc("@option:check", "Permissions")));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportOwner"), i18nc("@option:check", "Owner")));
    columnLayout->addWidget(checkBox(QStringLiteral("ListingExportGroup"), i18nc("@option:check", "Group or rating, as shown in the listing")));
    columns->setEnabled(custom->isChecked());
    connect(custom, &QCheckBox::toggled, columns, &QWidget::setEnabled);
    explainUnavailable(columns, i18nc("@info:tooltip", "Available when Use export-specific columns is on"));
    form->addRow(columns);
    auto *notice = new QLabel(i18nc("@info", "Without export-specific columns, the current listing columns are exported."), page);
    notice->setWordWrap(true);
    form->addRow(notice);
    return page;
}

QWidget *SettingsDialog::createAutomationPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *notice = new QLabel(i18nc("@info",
                                    "Manage scripts and custom command presets. Add saved commands using Configure Toolbars, or give them "
                                    "shortcuts in Configure Keyboard Shortcuts, where they are listed as Saved Command. "
                                    "Changes are saved immediately, even if Preferences is canceled. "
                                    "Commands run with your permissions and require a preview and confirmation."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *manage = new QPushButton(i18nc("@action:button", "Manage Commands…"), page);
    manage->setObjectName(QStringLiteral("manageCommands"));
    SettingsEffect::mark(manage, SettingsEffect::Kind::Manager);
    layout->addWidget(manage);
    connect(manage, &QPushButton::clicked, this, [this] {
        CustomCommandDialog dialog({}, {}, this, {}, true);
        connect(&dialog, &CustomCommandDialog::presetsChanged, this, &SettingsDialog::customCommandsChanged);
        dialog.exec();
    });
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createAssociationsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *notice = new QLabel(i18nc("@info",
                                    "KDE File Associations manages file name patterns and default applications for the desktop. "
                                    "Changes affect other applications and are not reverted when Preferences is canceled."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *open = new QPushButton(i18nc("@action:button", "Open KDE File Associations…"), page);
    open->setObjectName(QStringLiteral("openFileAssociations"));
    SettingsEffect::mark(open, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    layout->addWidget(open);
    auto *status = new QLabel(page);
    status->setObjectName(QStringLiteral("fileAssociationsStatus"));
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);
    layout->addStretch();
    connect(open, &QPushButton::clicked, page, [status] {
        const QString module = QStringLiteral("kcm_filetypes");
        if (!SystemSettingsModule::isInstalled(module)) {
            status->setText(i18nc("@info", "KDE File Associations settings are not installed."));
            return;
        }
        const auto launchFailed = [status](const QString &) {
            status->setText(i18nc("@info", "Could not launch KDE File Associations settings."));
        };
        if (const QString error = SystemSettingsModule::open(module, {}, status, launchFailed); !error.isEmpty()) {
            launchFailed(error);
            return;
        }
        status->setText(i18nc("@info", "Requested KDE File Associations. Changes affect shared desktop defaults."));
    });
    return page;
}

QWidget *SettingsDialog::createTransferQueuePage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *queue = checkBox(QStringLiteral("TransferQueueEnabled"), i18nc("@option:check", "Limit concurrent copy and move transfers"));
    form->addRow(queue);
    auto *concurrency = new QSpinBox(page);
    concurrency->setObjectName(QStringLiteral("kcfg_TransferQueueConcurrency"));
    concurrency->setRange(1, 16);
    concurrency->setEnabled(queue->isChecked());
    connect(queue, &QCheckBox::toggled, concurrency, &QWidget::setEnabled);
    explainUnavailable(concurrency, i18nc("@info:tooltip", "Available when Limit concurrent copy and move transfers is on"));
    form->addRow(i18nc("@label:spinbox", "Maximum concurrent transfers:"), concurrency);
    form->addRow(i18nc("@label:listbox", "Existing destination:"),
                 comboBox(QStringLiteral("TransferConflictPolicy"),
                          {i18nc("@item:inlistbox", "Ask"),
                           i18nc("@item:inlistbox", "Skip"),
                           i18nc("@item:inlistbox", "Rename automatically"),
                           i18nc("@item:inlistbox", "Overwrite automatically")}));
    auto *notice = new QLabel(i18nc("@info",
                                    "Automatic overwrite replaces existing files and merges folders without asking. "
                                    "These defaults apply to new copy and move transfers; paste and drag-and-drop are not queued. "
                                    "Concurrency changes take effect when the queue is next opened or a transfer is added."),
                              page);
    notice->setWordWrap(true);
    form->addRow(notice);
    return page;
}

QWidget *SettingsDialog::createDownloadsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("downloadsSettingsPage"));
    auto *column = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    column->addLayout(form);
    auto *concurrency = new QSpinBox(page);
    concurrency->setObjectName(QStringLiteral("kcfg_DownloadConcurrency"));
    concurrency->setRange(1, DownloadSettings::maximumConcurrency);
    form->addRow(i18nc("@label:spinbox", "Simultaneous downloads:"), concurrency);
    KUrlRequester *folder = folderRequester(QStringLiteral("DownloadFolder"));
    // Downloads can be saved in remote folders, which aren't checked until a download starts.
    folder->setMode(KFile::Directory);
    folder->setPlaceholderText(DownloadSettings::defaultFolder().toDisplayString(QUrl::PreferLocalFile));
    form->addRow(i18nc("@label:chooser", "Save downloads in:"), folder);
    form->addRow(QString(), checkBox(QStringLiteral("DownloadCategoryFolders"), i18nc("@option:check", "Sort downloads into category folders")));
    auto *notice = new QLabel(i18nc("@info",
                                    "Leave the folder empty to use your Downloads folder. Tools › Add Download… saves in the active folder instead; "
                                    "this folder applies to the Downloads window, links dropped on it and opus-fm --downloads. Category folders "
                                    "apply to local folders. The number of simultaneous downloads applies to the download list at once."),
                              page);
    notice->setObjectName(QStringLiteral("downloadsSettingsNotice"));
    notice->setWordWrap(true);
    form->addRow(notice);
    column->addWidget(createBrowserCaptureGroup());
    column->addWidget(createClipboardCaptureGroup());
    column->addStretch();
    return page;
}

QWidget *SettingsDialog::createEditorPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("editorSettingsPage"));
    auto *form = new QFormLayout(page);
    auto *opening = comboBox(QStringLiteral("EditorOpening"),
                             {i18nc("@item:inlistbox", "Side panel"),
                              i18nc("@item:inlistbox", "Separate embedded area"),
                              i18nc("@item:inlistbox", "Maximized window"),
                              i18nc("@item:inlistbox", "Separate window")});
    auto *placement =
        comboBox(QStringLiteral("EditorEmbeddedPlacement"),
                 {i18nc("@item:inlistbox", "Below panes"), i18nc("@item:inlistbox", "Right of panes"), i18nc("@item:inlistbox", "Left of panes")});
    connect(opening, &QComboBox::currentIndexChanged, placement, [placement](int index) {
        placement->setEnabled(index == Settings::EnumEditorOpening::Embedded);
    });
    form->addRow(i18nc("@label:listbox", "Open editor in:"), opening);
    form->addRow(i18nc("@label:listbox", "Embedded placement:"), placement);
    auto *font = new QSpinBox;
    font->setObjectName(QStringLiteral("kcfg_EditorFontSize"));
    font->setRange(6, 72);
    font->setSuffix(i18nc("@item:valuesuffix points", " pt"));
    form->addRow(i18nc("@label:spinbox", "Font size:"), font);
    form->addRow(QString(), checkBox(QStringLiteral("EditorWordWrap"), i18nc("@option:check", "Wrap long lines")));
    auto *labels = checkBox(QStringLiteral("EditorShowButtonLabels"), i18nc("@option:check", "Show labels on editor buttons"));
    labels->setToolTip(i18nc("@info:tooltip", "Show text beside icons in the editor's top button row."));
    form->addRow(QString(), labels);
    form->addRow(i18nc("@label:listbox", "Default Markdown mode:"),
                 comboBox(QStringLiteral("EditorMarkdownMode"), {i18nc("@item:inlistbox", "Source"), i18nc("@item:inlistbox", "Visual")}));
    form->addRow(QString(), checkBox(QStringLiteral("EditorDraftsEnabled"), i18nc("@option:check", "Save drafts automatically")));
    auto *interval = new QSpinBox;
    interval->setObjectName(QStringLiteral("kcfg_EditorDraftIntervalMs"));
    interval->setRange(100, 600000);
    interval->setSuffix(i18nc("@item:valuesuffix milliseconds", " ms"));
    form->addRow(i18nc("@label:spinbox", "Draft autosave delay:"), interval);
    auto *retention = new QSpinBox;
    retention->setObjectName(QStringLiteral("kcfg_EditorDraftRetentionDays"));
    retention->setRange(0, 3650);
    retention->setSpecialValueText(i18nc("@item:inlistbox", "Keep indefinitely"));
    retention->setSuffix(i18nc("@item:valuesuffix days", " days"));
    retention->setToolTip(i18nc("@info:tooltip", "Expired drafts are deleted when the editor opens. Drafts in use and legacy drafts are kept."));
    form->addRow(i18nc("@label:spinbox", "Keep drafts for:"), retention);
    form->addRow(
        i18nc("@label:listbox", "PDF page size:"),
        comboBox(QStringLiteral("EditorPdfPageSize"), {i18nc("@item:inlistbox", "A4"), i18nc("@item:inlistbox", "Letter"), i18nc("@item:inlistbox", "Legal")}));
    const auto margin = [](const QString &entry) {
        auto *spin = new QSpinBox;
        spin->setObjectName(QStringLiteral("kcfg_") + entry);
        spin->setRange(0, 50);
        spin->setSuffix(i18nc("@item:valuesuffix millimetres", " mm"));
        return spin;
    };
    form->addRow(i18nc("@label:spinbox", "PDF left margin:"), margin(QStringLiteral("EditorPdfMarginLeft")));
    form->addRow(i18nc("@label:spinbox", "PDF top margin:"), margin(QStringLiteral("EditorPdfMarginTop")));
    form->addRow(i18nc("@label:spinbox", "PDF right margin:"), margin(QStringLiteral("EditorPdfMarginRight")));
    form->addRow(i18nc("@label:spinbox", "PDF bottom margin:"), margin(QStringLiteral("EditorPdfMarginBottom")));
    placement->setEnabled(opening->currentIndex() == Settings::EnumEditorOpening::Embedded);
    explainUnavailable(placement, i18nc("@info:tooltip", "Available when Open editor in is Separate embedded area"));
    return page;
}

QWidget *SettingsDialog::createTextEditorPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *description = new QLabel(i18nc("@info",
                                         "KTextEditor settings are applied and saved in its own configuration dialog. "
                                         "Plasma Opus font size and word wrap settings take precedence in Plasma Opus editor views."),
                                   page);
    description->setWordWrap(true);
    layout->addWidget(description);
    auto *configure = new QPushButton(i18nc("@action:button", "Configure KTextEditor…"), page);
    configure->setObjectName(QStringLiteral("configureTextEditor"));
    SettingsEffect::mark(configure, SettingsEffect::Kind::External, i18nc("@info:tooltip", "KTextEditor's settings window"));
    connect(configure, &QPushButton::clicked, this, [this] {
        KTextEditor::Editor::instance()->configDialog(this);
    });
    layout->addWidget(configure);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createGalleryInformationPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(checkBox(QStringLiteral("GalleryShowInformation"), i18nc("@option:check", "Show image information in new gallery windows")));
    return page;
}

QWidget *SettingsDialog::createGalleryDisplayPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Initial image zoom:"),
                 comboBox(QStringLiteral("GalleryInitialZoom"), {i18nc("@item:inlistbox", "Fit"), i18nc("@item:inlistbox", "Actual size")}));
    form->addRow(i18nc("@label:listbox", "Preview and gallery image background:"),
                 comboBox(QStringLiteral("ImageBackground"),
                          {i18nc("@item:inlistbox", "Follow theme"),
                           i18nc("@item:inlistbox", "Light"),
                           i18nc("@item:inlistbox", "Dark"),
                           i18nc("@item:inlistbox", "Checkerboard")}));
    form->addRow(checkBox(QStringLiteral("GalleryShowThumbnails"), i18nc("@option:check", "Show thumbnails in new galleries")));
    return page;
}

QWidget *SettingsDialog::createSlideshowPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *interval = new QSpinBox;
    interval->setObjectName(QStringLiteral("kcfg_GallerySlideshowInterval"));
    interval->setRange(1, 3600);
    interval->setSuffix(i18nc("@item:valuesuffix seconds", " s"));
    form->addRow(i18nc("@label:spinbox", "Interval in new galleries:"), interval);
    form->addRow(checkBox(QStringLiteral("GallerySlideshowLoop"), i18nc("@option:check", "Loop slideshow")));
    return page;
}

QWidget *SettingsDialog::createImageConversionPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(
        i18nc("@label:listbox", "Default copy format:"),
        comboBox(QStringLiteral("GalleryCopyFormat"), {i18nc("@item:inlistbox", "PNG"), i18nc("@item:inlistbox", "JPEG"), i18nc("@item:inlistbox", "WebP")}));
    auto *quality = new QSpinBox;
    quality->setObjectName(QStringLiteral("kcfg_GalleryCopyQuality"));
    quality->setRange(0, 100);
    form->addRow(i18nc("@label:spinbox", "Default JPEG and WebP quality:"), quality);
    form->addRow(checkBox(QStringLiteral("GalleryBatchResize"), i18nc("@option:check", "Resize batch conversions by default")));
    auto *width = new QSpinBox;
    width->setObjectName(QStringLiteral("kcfg_GalleryBatchWidth"));
    width->setRange(1, 20000);
    auto *height = new QSpinBox;
    height->setObjectName(QStringLiteral("kcfg_GalleryBatchHeight"));
    height->setRange(1, 20000);
    form->addRow(i18nc("@label:spinbox", "Batch maximum width:"), width);
    form->addRow(i18nc("@label:spinbox", "Batch maximum height:"), height);
    form->addRow(
        i18nc("@label:listbox", "Default batch format:"),
        comboBox(QStringLiteral("GalleryBatchFormat"), {i18nc("@item:inlistbox", "PNG"), i18nc("@item:inlistbox", "JPEG"), i18nc("@item:inlistbox", "WebP")}));
    auto *batchQuality = new QSpinBox;
    batchQuality->setObjectName(QStringLiteral("kcfg_GalleryBatchQuality"));
    batchQuality->setRange(0, 100);
    form->addRow(i18nc("@label:spinbox", "Default batch JPEG and WebP quality:"), batchQuality);
    auto *batchDestination = new QLineEdit;
    batchDestination->setObjectName(QStringLiteral("kcfg_GalleryBatchDestination"));
    batchDestination->setPlaceholderText(i18nc("@info:placeholder", "Source folder"));
    auto *browse = new QPushButton(i18nc("@action:button", "Browse…"), page);
    connect(browse, &QPushButton::clicked, page, [page, batchDestination] {
        const QString path = QFileDialog::getExistingDirectory(page, i18nc("@title:window", "Choose Default Batch Destination"), batchDestination->text());
        if (!path.isEmpty()) {
            batchDestination->setText(path);
        }
    });
    auto *destination = new QHBoxLayout;
    destination->addWidget(batchDestination, 1);
    destination->addWidget(browse);
    form->addRow(i18nc("@label:textbox", "Default batch destination:"), destination);
    return page;
}

QWidget *SettingsDialog::createFoldersAndTabsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);

    QComboBox *mode = comboBox(QStringLiteral("StartupMode"),
                               {i18nc("@item:inlistbox", "Restore the last session"),
                                i18nc("@item:inlistbox", "Open the home folder"),
                                i18nc("@item:inlistbox", "Open fixed folders")});
    KUrlRequester *left = folderRequester(QStringLiteral("LeftStartUrl"));
    KUrlRequester *right = folderRequester(QStringLiteral("RightStartUrl"));
    const auto updateFixed = [mode, left, right] {
        const bool fixed = mode->currentIndex() == Settings::EnumStartupMode::FixedFolders;
        left->setEnabled(fixed);
        right->setEnabled(fixed);
    };
    connect(mode, &QComboBox::currentIndexChanged, page, updateFixed);
    explainUnavailable(left, i18nc("@info:tooltip", "Available when On startup is Open fixed folders"));
    explainUnavailable(right, i18nc("@info:tooltip", "Available when On startup is Open fixed folders"));
    updateFixed();

    form->addRow(i18nc("@label:listbox", "On startup:"), mode);
    form->addRow(i18nc("@label:chooser", "First pane:"), left);
    form->addRow(i18nc("@label:chooser", "Second pane:"), right);
    form->addRow(i18nc("@label:chooser", "Home folder:"), folderRequester(QStringLiteral("HomeUrl")));
    form->addRow(i18nc("@label:listbox", "Start with two panes:"),
                 comboBox(QStringLiteral("DualPaneAtStartup"),
                          {i18nc("@item:inlistbox", "As last used"), i18nc("@item:inlistbox", "Always"), i18nc("@item:inlistbox", "Never")}));
    form->addRow(i18nc("@title:group", "Tabs:"), checkBox(QStringLiteral("AlwaysShowTabBar"), i18nc("@option:check", "Always show the tab bars")));
    form->addRow(QString(), checkBox(QStringLiteral("NewTabsAfterCurrent"), i18nc("@option:check", "Open new tabs next to the current tab")));
    form->addRow(i18nc("@title:group", "Panes:"), checkBox(QStringLiteral("TabSwitchesPanes"), i18nc("@option:check", "Tab key switches between the panes")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowNavigationBar"), i18nc("@option:check", "Show the navigation bar of each pane")));
    auto *dimInactive = checkBox(QStringLiteral("DimInactivePane"), i18nc("@option:check", "Dim the inactive pane"));
    auto *inactiveOpacity = new QSpinBox;
    inactiveOpacity->setObjectName(QStringLiteral("kcfg_InactivePaneOpacity"));
    inactiveOpacity->setRange(20, 100);
    inactiveOpacity->setSuffix(i18nc("@item:valuesuffix percent", "%"));
    connect(dimInactive, &QCheckBox::toggled, inactiveOpacity, &QWidget::setEnabled);
    inactiveOpacity->setEnabled(dimInactive->isChecked());
    explainUnavailable(inactiveOpacity, i18nc("@info:tooltip", "Available when Dim the inactive pane is on"));
    form->addRow(QString(), dimInactive);
    form->addRow(i18nc("@label:spinbox", "Inactive pane opacity:"), inactiveOpacity);
    form->addRow(i18nc("@label:listbox", "Default second-pane destination:"),
                 comboBox(QStringLiteral("PaneMoveDestination"), {i18nc("@item:inlistbox", "Tab"), i18nc("@item:inlistbox", "Separate window")}));
    form->addRow(
        i18nc("@label:listbox", "Display style when moving:"),
        comboBox(QStringLiteral("PaneMoveDisplayStyle"), {i18nc("@item:inlistbox", "Keep current view"), i18nc("@item:inlistbox", "Reset to default view")}));
    form->addRow(i18nc("@label:listbox", "Default pane swap:"),
                 comboBox(QStringLiteral("PaneSwapMode"), {i18nc("@item:inlistbox", "Swap current tabs"), i18nc("@item:inlistbox", "Swap whole pane sides")}));
    form->addRow(i18nc("@title:group", "Navigation:"),
                 checkBox(QStringLiteral("FollowSymlinks"), i18nc("@option:check", "Always follow symbolic links to their target")));
    form->addRow(i18nc("@title:group", "History:"),
                 checkBox(QStringLiteral("RestoreHistorySelection"), i18nc("@option:check", "Restore selection when navigating back or forward")));
    form->addRow({}, checkBox(QStringLiteral("RestoreHistoryScroll"), i18nc("@option:check", "Restore scroll position when navigating back or forward")));
    return page;
}

void SettingsDialog::setConfirmation(std::function<bool(const QString &)> confirm)
{
    m_confirm = std::move(confirm);
}

void SettingsDialog::setLibraryConfirmation(std::function<bool(const LibraryConfirmations::Confirmation &)> confirm)
{
    m_confirmLibrary = std::move(confirm);
}

void SettingsDialog::setLibraryFolderChooser(std::function<QString()> choose)
{
    m_chooseLibraryFolder = std::move(choose);
}

void SettingsDialog::setYaziKeyConfirmation(std::function<bool(const QString &, const QStringList &)> confirm)
{
    m_confirmYaziKeys = std::move(confirm);
}

void SettingsDialog::setEditorValues(const QVariantMap &values)
{
    for (auto it = values.constBegin(); it != values.constEnd(); ++it) {
        auto *editor = findChild<QWidget *>(QStringLiteral("kcfg_") + it.key());
        if (!editor) {
            continue;
        }
        if (const QByteArray property = editor->property("kcfg_property").toByteArray(); !property.isEmpty()) {
            editor->setProperty(property.constData(), it.value());
        } else if (auto *combo = qobject_cast<QComboBox *>(editor)) {
            combo->setCurrentIndex(it.value().toInt());
        } else if (const QMetaProperty user = editor->metaObject()->userProperty(); user.isValid()) {
            user.write(editor, it.value());
        }
    }
    updateButtons();
}

QWidget *SettingsDialog::createViewGeneralPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(
        i18nc("@label:listbox", "View mode in new windows:"),
        comboBox(
            QStringLiteral("DefaultViewMode"),
            {i18nc("@item:inlistbox", "Details"), i18nc("@item:inlistbox", "Icons"), i18nc("@item:inlistbox", "Compact"), i18nc("@item:inlistbox", "Cards")}));
    form->addRow(i18nc("@label:listbox", "Sort by in new windows:"),
                 comboBox(QStringLiteral("SortColumn"),
                          {i18nc("@item:inlistbox", "Name"),
                           i18nc("@item:inlistbox", "Size"),
                           i18nc("@item:inlistbox", "Modified"),
                           i18nc("@item:inlistbox", "Permissions"),
                           i18nc("@item:inlistbox", "Owner"),
                           i18nc("@item:inlistbox", "Group"),
                           i18nc("@item:inlistbox", "Type")}));
    form->addRow(QString(), checkBox(QStringLiteral("SortDescending"), i18nc("@option:check", "Descending")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowHiddenFiles"), i18nc("@option:check", "Show hidden files in new windows")));
    form->addRow(i18nc("@title:group", "Sorting:"), checkBox(QStringLiteral("FoldersFirst"), i18nc("@option:check", "Folders before files")));
    form->addRow(QString(), checkBox(QStringLiteral("HiddenLast"), i18nc("@option:check", "Hidden files and folders after visible ones")));
    auto *showMinimap = checkBox(QStringLiteral("ShowFileListMinimap"), i18nc("@option:check", "Show a minimap in each pane"));
    auto *minimapWidth = pixelSpinBox(QStringLiteral("FileListMinimapWidth"), 8, 64);
    connect(showMinimap, &QCheckBox::toggled, minimapWidth, &QWidget::setEnabled);
    minimapWidth->setEnabled(showMinimap->isChecked());
    explainUnavailable(minimapWidth, i18nc("@info:tooltip", "Available when Show a minimap in each pane is on"));
    form->addRow(i18nc("@title:group", "File list:"), showMinimap);
    form->addRow(i18nc("@label:spinbox", "Minimap width:"), minimapWidth);
    form->addRow(i18nc("@title:group", "Tooltips:"), checkBox(QStringLiteral("ShowToolTips"), i18nc("@option:check", "Show the full name of shortened items")));
    form->addRow(i18nc("@label:listbox", "Default grouping:"),
                 comboBox(QStringLiteral("GroupBy"),
                          {i18nc("@item:inlistbox", "No Grouping"),
                           i18nc("@item:inlistbox", "Name"),
                           i18nc("@item:inlistbox", "Type"),
                           i18nc("@item:inlistbox", "Size"),
                           i18nc("@item:inlistbox", "Date"),
                           i18nc("@item:inlistbox", "Extension")}));
    form->addRow(i18nc("@label:listbox", "Size format:"),
                 comboBox(QStringLiteral("SizeFormat"), {i18nc("@item:inlistbox", "Human readable"), i18nc("@item:inlistbox", "Bytes")}));
    auto *sizeRefresh = new QSpinBox;
    sizeRefresh->setObjectName(QStringLiteral("kcfg_FolderSizeRefreshInterval"));
    sizeRefresh->setRange(0, 86400);
    sizeRefresh->setSpecialValueText(i18nc("@item:inrange", "Off"));
    sizeRefresh->setSuffix(i18nc("@item:valuesuffix seconds", " s"));
    sizeRefresh->setToolTip(i18nc("@info:tooltip", "Periodically recalculate displayed folder sizes. This may be expensive, especially for remote folders."));
    form->addRow(i18nc("@label:spinbox", "Refresh calculated folder sizes:"), sizeRefresh);
    form->addRow(i18nc("@label:listbox", "Date format:"),
                 comboBox(QStringLiteral("DateFormat"), {i18nc("@item:inlistbox", "Locale"), i18nc("@item:inlistbox", "ISO 8601")}));
    form->addRow({}, checkBox(QStringLiteral("ShowSeconds"), i18nc("@option:check", "Show seconds")));
    return page;
}

QWidget *SettingsDialog::createDetailsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("InlineFolderExpansion"), i18nc("@option:check", "Expand folders inline")));
    form->addRow(i18nc("@label:listbox", "Default column widths:"),
                 comboBox(QStringLiteral("DetailsColumnWidth"),
                          {i18nc("@item:inlistbox", "Stretch name"), i18nc("@item:inlistbox", "Automatic"), i18nc("@item:inlistbox", "Manual")}));
    form->addRow(i18nc("@label:spinbox", "Icon size:"), pixelSpinBox(QStringLiteral("DetailsIconSize"), 16, 64));
    form->addRow(i18nc("@title:group", "Columns:"), checkBox(QStringLiteral("ShowSizeColumn"), i18nc("@option:check", "Size")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowModifiedColumn"), i18nc("@option:check", "Modified")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowTypeColumn"), i18nc("@option:check", "Type")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowPermissionsColumn"), i18nc("@option:check", "Permissions")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowOwnerColumn"), i18nc("@option:check", "Owner")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowGroupColumn"), i18nc("@option:check", "Group")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowRatingColumn"), i18nc("@option:check", "Rating (replaces Group)")));
    addDensityRows(form, QStringLiteral("DetailsDensity"), QStringLiteral("DetailsCustomSpace"));
    form->addRow(i18nc("@title:group", "Opening:"),
                 checkBox(QStringLiteral("OpenFromAnywhere"), i18nc("@option:check", "Open files and folders from anywhere in their row")));
    form->addRow(i18nc("@title:group", "Dragging:"),
                 checkBox(QStringLiteral("DragFromAnywhere"), i18nc("@option:check", "Drag files and folders from anywhere in their row")));
    return page;
}

QWidget *SettingsDialog::createIconsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:spinbox", "Icon and preview size:"), pixelSpinBox(QStringLiteral("IconsIconSize"), 32, 256));
    addDensityRows(form, QStringLiteral("IconsDensity"), QStringLiteral("IconsCustomSpace"));
    auto *lines = new QSpinBox;
    lines->setObjectName(QStringLiteral("kcfg_IconNameLines"));
    lines->setRange(1, 5);
    form->addRow(i18nc("@label:spinbox", "Name lines:"), lines);
    form->addRow(i18nc("@label", "Metadata shown:"), bound(new IconInformationList, QStringLiteral("IconInformation"), "information"));
    return page;
}

QWidget *SettingsDialog::createSelectionPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("DefaultSelectionMarkers"), i18nc("@option:check", "Show selection markers by default")));
    form->addRow({}, checkBox(QStringLiteral("DefaultSelectionMode"), i18nc("@option:check", "Start panes in selection mode")));
    return page;
}

QWidget *SettingsDialog::createCompactPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:spinbox", "Icon size:"), pixelSpinBox(QStringLiteral("CompactIconSize"), 16, 64));
    form->addRow(i18nc("@label:spinbox", "Space between items:"), pixelSpinBox(QStringLiteral("CompactItemSpacing"), 0, 20));
    form->addRow(i18nc("@label", "Additional information:"), bound(new IconInformationList, QStringLiteral("CompactInformation"), "information"));
    return page;
}

QWidget *SettingsDialog::createCardsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:spinbox", "Preview size:"), pixelSpinBox(QStringLiteral("CardPreviewSize"), 48, 256));
    auto *columns = new QSpinBox;
    columns->setObjectName(QStringLiteral("kcfg_CardColumns"));
    columns->setRange(0, 12);
    columns->setSpecialValueText(i18nc("@item:inrange card columns", "Automatic"));
    columns->setToolTip(i18nc("@info:tooltip", "Automatic fits as many cards as the pane is wide."));
    form->addRow(i18nc("@label:spinbox", "Columns:"), columns);
    form->addRow({}, checkBox(QStringLiteral("CardSelectionMarkers"), i18nc("@option:check", "Show selection markers in Cards view")));
    addDensityRows(form, QStringLiteral("CardsDensity"), QStringLiteral("CardsCustomSpace"));
    form->addRow(i18nc("@label", "Metadata shown:"), bound(new IconInformationList(nullptr, true), QStringLiteral("CardInformation"), "information"));
    return page;
}

QWidget *SettingsDialog::createFiltersPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Default filter scope:"),
                 comboBox(QStringLiteral("DefaultFilterScope"),
                          {i18nc("@item:inlistbox", "Files"), i18nc("@item:inlistbox", "Folders"), i18nc("@item:inlistbox", "Files and folders")}));
    form->addRow({}, checkBox(QStringLiteral("FilterTypeAhead"), i18nc("@option:check", "Open the filter when typing in a listing")));
    form->addRow({}, checkBox(QStringLiteral("RetainFilterOnNavigation"), i18nc("@option:check", "Keep filters when changing folders")));
    form->addRow({}, checkBox(QStringLiteral("HighlightFilterMatches"), i18nc("@option:check", "Highlight matching file names")));
    return page;
}

QWidget *SettingsDialog::createFolderFormatsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("AutomaticLocalFolderSizes"), i18nc("@option:check", "Automatically calculate local folder sizes")));
    form->addRow({}, checkBox(QStringLiteral("AutomaticRemoteFolderSizes"), i18nc("@option:check", "Automatically calculate remote folder sizes")));
    form->addRow({}, remoteFoldersNote(QStringLiteral("remoteFolderSizesNote")));
    auto *description = new QLabel(i18nc("@info", "Manage the current folder's format and inheritance in View › Folder Format."), page);
    description->setWordWrap(true);
    form->addRow(description);
    return page;
}

QWidget *SettingsDialog::createFolderTypeColumnsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    auto *mediaNote =
        new QLabel(i18nc("@info", "For folders with at least 80% audio, video, or image files, add these columns unless a folder format is set."), page);
    mediaNote->setWordWrap(true);
    form->addRow(mediaNote);
    form->addRow(i18nc("@label", "Audio folders:"), bound(new IconInformationList(nullptr, false, true), QStringLiteral("AudioFolderColumns"), "information"));
    form->addRow(i18nc("@label", "Video folders:"), bound(new IconInformationList(nullptr, false, true), QStringLiteral("VideoFolderColumns"), "information"));
    form->addRow(i18nc("@label", "Image folders:"), bound(new IconInformationList(nullptr, false, true), QStringLiteral("ImageFolderColumns"), "information"));
    return page;
}

void SettingsDialog::accept()
{
    // Declining keeps Preferences open, showing the preset that stays applied.
    if (confirmYaziKeyPreset()) {
        // OK's slots save the settings after this, so the dialog closes once they are saved.
        m_closing = true;
        scheduleFinishApplying();
    }
}

void SettingsDialog::scheduleFinishApplying()
{
    if (m_finishScheduled) {
        return;
    }
    m_finishScheduled = true;
    QMetaObject::invokeMethod(this, &SettingsDialog::finishApplying, Qt::QueuedConnection);
}

QList<KSharedConfigPtr> SettingsDialog::savedConfigs() const
{
    QList<KSharedConfigPtr> configs{Settings::self()->sharedConfig()};
    for (const KSharedConfigPtr &config : {KSharedConfig::openConfig(), KSharedConfig::openConfig(QStringLiteral("kiorc"), KConfig::NoGlobals)}) {
        if (!configs.contains(config)) {
            configs.append(config);
        }
    }
    return configs;
}

QStringList SettingsDialog::settingLabels(const QStringList &names) const
{
    QStringList labels;
    for (const QString &name : names) {
        const KConfigSkeletonItem *item = Settings::self()->findItem(name);
        QString label = item ? item->label() : QString();
        if (label.isEmpty()) {
            label = name;
        }
        if (label.endsWith(QLatin1Char(':'))) {
            label.chop(1);
        }
        labels.append(label);
    }
    return labels;
}

void SettingsDialog::showSaveMessage(const QString &text, int type, bool retry)
{
    if (text.isEmpty()) {
        m_saveMessage->hide();
        return;
    }
    m_saveMessage->setMessageType(static_cast<KMessageWidget::MessageType>(type));
    m_saveMessage->setText(text);
    if (retry) {
        m_saveMessage->addAction(m_retrySave);
    } else {
        m_saveMessage->removeAction(m_retrySave);
    }
    m_saveMessage->show();
    SettingsAccessibility::announce(m_saveMessage, text, type == KMessageWidget::Error || type == KMessageWidget::Warning);
}

void SettingsDialog::finishApplying()
{
    m_finishScheduled = false;
    const bool closing = std::exchange(m_closing, false);
    QStringList kept;
    QStringList loaded;
    QStringList failed;
    if (std::exchange(m_applying, false)) {
        failed = SettingsPersistence::sync(savedConfigs());
        const SettingsPersistence::Entries held = SettingsPersistence::held(*Settings::self());
        for (const QString &name : std::as_const(m_changedElsewhere)) {
            (held.value(name) != m_heldBeforeApply.value(name) ? kept : loaded).append(name);
        }
        m_changedElsewhere.clear();
        m_heldBeforeApply.clear();
        if (failed.isEmpty()) {
            if (!loaded.isEmpty()) {
                // Everything is saved, so reading the file again loses nothing and brings in the other changes.
                Settings::self()->config()->reparseConfiguration();
                Settings::self()->load();
                const auto managers = findChildren<KConfigDialogManager *>();
                for (KConfigDialogManager *manager : managers) {
                    manager->updateWidgets();
                }
                settingsChangedSlot();
            }
            m_storedEntries = SettingsPersistence::stored(*Settings::self());
        }
    }
    if (!failed.isEmpty()) {
        m_unsavedFiles = failed;
        showSaveMessage(xi18nc("@info",
                               "Your preferences couldn't be saved to <filename>%1</filename>. They stay in effect until Plasma Opus quits. Check "
                               "that the folder can be written to and has free space, then try again.",
                               failed.join(i18nc("@info list separator", ", "))),
                        KMessageWidget::Error,
                        true);
        m_afterClose = nullptr;
        return;
    }
    m_unsavedFiles.clear();
    QStringList report;
    if (!kept.isEmpty()) {
        report.append(i18nc("@info",
                            "While Preferences was open, these were also changed outside Plasma Opus, and your changes replaced theirs: %1.",
                            settingLabels(kept).join(i18nc("@info list separator", ", "))));
    }
    if (!loaded.isEmpty()) {
        report.append(i18nc("@info",
                            "These were changed outside Plasma Opus while Preferences was open, and their new values are now shown: %1.",
                            settingLabels(loaded).join(i18nc("@info list separator", ", "))));
    }
    if (report.isEmpty()) {
        if (m_saveMessage->messageType() == KMessageWidget::Error) {
            m_saveMessage->hide();
        }
    } else {
        showSaveMessage(report.join(QLatin1Char(' ')), kept.isEmpty() ? KMessageWidget::Information : KMessageWidget::Warning, false);
    }
    // Preferences stays open to show which edits replaced changes made elsewhere.
    if (closing && kept.isEmpty()) {
        KConfigDialog::accept();
    } else {
        m_afterClose = nullptr;
    }
}

void SettingsDialog::retrySaving()
{
    if (const QStringList failed = SettingsPersistence::sync(savedConfigs()); !failed.isEmpty()) {
        m_unsavedFiles = failed;
        showSaveMessage(xi18nc("@info",
                               "Your preferences still couldn't be saved to <filename>%1</filename>. They stay in effect until Plasma Opus quits.",
                               failed.join(i18nc("@info list separator", ", "))),
                        KMessageWidget::Error,
                        true);
        return;
    }
    m_unsavedFiles.clear();
    m_storedEntries = SettingsPersistence::stored(*Settings::self());
    showSaveMessage(i18nc("@info", "Your preferences are saved."), KMessageWidget::Positive, false);
}

void SettingsDialog::setDismissalConfirmation(std::function<Dismissal(const QString &, bool)> confirm)
{
    m_confirmDismissal = std::move(confirm);
}

void SettingsDialog::setDefaultsChoice(std::function<DefaultsScope(const QString &, const QString &)> choose)
{
    m_chooseDefaults = std::move(choose);
}

std::pair<QWidget *, QString> SettingsDialog::shownTab() const
{
    KPageWidgetItem *page = currentPage();
    if (!page) {
        return {nullptr, QString()};
    }
    if (QTabWidget *tabs = m_pageTabs.value(page); tabs && tabs->currentWidget()) {
        // The tab of a page with several tabs is named with its page, as in Translation › Dates.
        const QString tab = KLocalizedString::removeAcceleratorMarker(tabs->tabText(tabs->currentIndex()));
        return {tabs->currentWidget(), tabs->count() > 1 ? i18nc("@item page and tab", "%1 › %2", page->name(), tab) : page->name()};
    }
    return {page->widget(), page->name()};
}

void SettingsDialog::chooseDefaults()
{
    const auto [tab, name] = shownTab();
    if (!tab) {
        restoreDefaults(DefaultsScope::AllPages);
        return;
    }
    QString question = i18nc("@info %1 is a page and tab, such as Translation › Dates",
                             "Show the default settings of %1 only, or of every page? Nothing is saved until you press Apply or OK.",
                             name);
    if (defaultsReplaceEdits(tab, true)) {
        question += QLatin1Char(' ') + i18nc("@info", "Changes you haven't applied on %1 are replaced either way.", name);
    }
    if (defaultsReplaceEdits(tab, false)) {
        question += QLatin1Char(' ') + i18nc("@info", "All Pages also replaces the changes you haven't applied on other pages.");
    }
    // Only settings that other applications read; toolbar toggles and Plasma Opus's own shortcuts aren't shared.
    const QHash<QString, SettingsImpact::Impact> impacts = SettingsImpact::impacts(Settings::self());
    const auto shares = [this, &impacts](const QWidget *scope, bool inside) {
        const auto shared = [scope, inside](const QWidget *widget, SettingsImpact::Impact impact) {
            return widget && SettingsImpact::sharedWithOtherApplications(impact) && scope->isAncestorOf(widget) == inside;
        };
        if (std::any_of(m_sharedToggles.cbegin(), m_sharedToggles.cend(), [&shared](const SharedToggle &toggle) {
                return toggle.shared && shared(toggle.check, *toggle.shared);
            })) {
            return true;
        }
        for (auto it = impacts.cbegin(); it != impacts.cend(); ++it) {
            if (shared(findChild<QWidget *>(QStringLiteral("kcfg_") + it.key()), it.value())) {
                return true;
            }
        }
        return false;
    };
    if (shares(tab, true)) {
        question += QLatin1Char(' ')
            + i18nc("@info", "Some settings on %1 are shared with other KDE applications, so their defaults apply there too once saved.", name);
    } else if (shares(tab, false)) {
        question += QLatin1Char(' ')
            + i18nc("@info",
                    "All Pages also restores settings shared with other KDE applications, such as confirmations and Places sections, "
                    "for them too once saved.");
    }
    question += QLatin1Char(' ') + i18nc("@info", "Saved lists such as workspaces, searches and commands stay as they are.");
    restoreDefaults(m_chooseDefaults ? m_chooseDefaults(question, name) : DefaultsScope::None);
}

void SettingsDialog::restoreDefaults(DefaultsScope scope)
{
    if (scope == DefaultsScope::None) {
        return;
    }
    if (scope == DefaultsScope::AllPages) {
        // As KConfigDialog does: the dialog's own settings, then every manager's.
        updateWidgetsDefault();
        const auto managers = findChildren<KConfigDialogManager *>();
        for (KConfigDialogManager *manager : managers) {
            manager->updateWidgetsDefault();
        }
    } else if (QWidget *tab = shownTab().first) {
        const SettingsWidgetValues values(Settings::self());
        const auto widgets = values.bound(tab);
        for (QWidget *widget : widgets) {
            values.showDefault(widget);
        }
        restoreOwnDefaults(tab);
    }
    updateButtons();
}

bool SettingsDialog::defaultsReplaceEdits(const QWidget *scope, bool inside) const
{
    const auto within = [scope, inside](const QWidget *widget) {
        return widget && (scope->isAncestorOf(widget) == inside);
    };
    const SettingsWidgetValues values(Settings::self());
    const auto widgets = values.bound(this);
    if (std::any_of(widgets.cbegin(), widgets.cend(), [&](QWidget *widget) {
            return within(widget) && values.isEdited(widget);
        })) {
        return true;
    }
    // The settings restoreOwnDefaults() shows the defaults of.
    const DesktopTray *tray = desktopTray();
    return (within(m_selectionFilters) && m_selectionFilters->rules() != m_savedSelectionFilters)
        || (tray && within(m_globalShortcutKey) && m_globalShortcutKey->keySequence() != tray->globalShortcut())
        || (m_writeDropDownShortcut && within(m_dropDownShortcut) && m_dropDownShortcut->keySequence() != m_savedDropDownShortcut)
        || std::any_of(m_sharedToggles.cbegin(), m_sharedToggles.cend(), [&](const SharedToggle &toggle) {
               return within(toggle.check) && toggle.check->isChecked() != toggle.read();
           });
}

bool SettingsDialog::confirmDismissal()
{
    if (!isVisible()) {
        return true;
    }
    if (!m_unsavedFiles.isEmpty()) {
        const QString question = xi18nc("@info",
                                        "Your preferences couldn't be saved to <filename>%1</filename>, so changes applied since they were last "
                                        "saved are lost when Plasma Opus quits. Try saving them again before closing?",
                                        m_unsavedFiles.join(i18nc("@info list separator", ", ")));
        switch (m_confirmDismissal(question, true)) {
        case Dismissal::Save:
            retrySaving();
            if (!m_unsavedFiles.isEmpty()) {
                return false;
            }
            // Saved; edits made since still need their own answer.
            break;
        case Dismissal::Close:
            return true;
        case Dismissal::Stay:
            return false;
        }
    }
    const QPushButton *apply = buttonBox()->button(QDialogButtonBox::Apply);
    if (!apply || !changesPending()) {
        return true;
    }
    const QString question = i18nc("@info",
                                   "Preferences has changes that aren't applied. Apply them before closing, or discard them? Changes that take "
                                   "effect immediately, such as adding a library, stay either way.");
    switch (m_confirmDismissal(question, false)) {
    case Dismissal::Save:
        // As OK does, so a failure to save keeps Preferences open. Input that can't be
        // applied disables OK, so show it instead.
        if (!showInvalidInput()) {
            buttonBox()->button(QDialogButtonBox::Ok)->click();
        }
        return false;
    case Dismissal::Close:
        return true;
    case Dismissal::Stay:
        return false;
    }
    return false;
}

bool SettingsDialog::changesPending()
{
    const QPushButton *apply = button(QDialogButtonBox::Apply);
    if (apply && apply->isEnabled()) {
        return true;
    }
    // Input that can't be applied disables Apply and OK. Comparing the widgets with the
    // stored settings is only reliable then: a setting changed outside Preferences,
    // such as Lock Toolbars, would otherwise count as pending.
    const QPushButton *ok = button(QDialogButtonBox::Ok);
    if (!ok || ok->isEnabled()) {
        return false;
    }
    const auto managers = findChildren<KConfigDialogManager *>();
    return hasChanged() || std::any_of(managers.cbegin(), managers.cend(), [](KConfigDialogManager *manager) {
               return manager->hasChanged();
           });
}

void SettingsDialog::updatePendingChanges()
{
    if (!m_pendingChanges) {
        return;
    }
    const bool invalid = std::any_of(m_fieldChecks.cbegin(), m_fieldChecks.cend(), [](const FieldCheck &check) {
        return check.error;
    });
    if (invalid) {
        m_pendingChanges->setText(i18nc("@info:status", "A setting needs correcting. <a href=\"#invalid\">Show</a>"));
        m_pendingChanges->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    } else {
        m_pendingChanges->setText(i18nc("@info:status", "Changes not applied"));
        m_pendingChanges->setTextInteractionFlags(Qt::NoTextInteraction);
    }
    m_pendingChanges->setVisible(invalid || changesPending());
}

bool SettingsDialog::showInvalidInput()
{
    for (const FieldCheck &check : std::as_const(m_fieldChecks)) {
        if (check.error && check.field) {
            revealWidget(check.field);
            check.field->setFocus(Qt::OtherFocusReason);
            return true;
        }
    }
    return false;
}

void SettingsDialog::revealWidget(QWidget *widget)
{
    for (const auto &[page, iconName] : std::as_const(m_pageIcons)) {
        if (page->widget()->isAncestorOf(widget)) {
            setCurrentPage(page);
            break;
        }
    }
    // Select the tab holding the widget in each enclosing tab widget.
    for (QWidget *child = widget; child->parentWidget(); child = child->parentWidget()) {
        for (QWidget *parent = child->parentWidget(); parent; parent = parent->parentWidget()) {
            if (auto *tabs = qobject_cast<QTabWidget *>(parent)) {
                if (tabs->indexOf(child) >= 0) {
                    tabs->setCurrentWidget(child);
                }
                break;
            }
        }
    }
}

namespace
{
/// The index of the item holding @p target directly in @p layout, or -1.
int directIndex(QLayout *layout, const QObject *target)
{
    for (int i = 0; i < layout->count(); ++i) {
        QLayoutItem *item = layout->itemAt(i);
        if (item->widget() == target || item->layout() == target) {
            return i;
        }
    }
    return -1;
}

/// Adds @p message below the form row or vertical layout item that holds
/// @p field, climbing out of horizontal rows such as a field and its button.
void placeBelow(QWidget *field, QLabel *message)
{
    QObject *target = field;
    for (QWidget *container = field->parentWidget(); container; target = container, container = container->parentWidget()) {
        QList<QLayout *> layouts = container->findChildren<QLayout *>();
        if (container->layout()) {
            layouts.prepend(container->layout());
        }
        QLayout *layout = nullptr;
        int index = -1;
        for (QLayout *candidate : std::as_const(layouts)) {
            index = directIndex(candidate, target);
            if (index >= 0) {
                layout = candidate;
                break;
            }
        }
        while (layout) {
            if (auto *form = qobject_cast<QFormLayout *>(layout)) {
                int row = -1;
                QFormLayout::ItemRole role;
                form->getItemPosition(index, &row, &role);
                form->insertRow(row + 1, QString(), message);
                return;
            }
            auto *box = qobject_cast<QBoxLayout *>(layout);
            if (box && (box->direction() == QBoxLayout::TopToBottom || box->direction() == QBoxLayout::BottomToTop)) {
                box->insertWidget(index + 1, message);
                return;
            }
            auto *parent = qobject_cast<QLayout *>(layout->parent());
            index = parent ? directIndex(parent, layout) : -1;
            layout = index >= 0 ? parent : nullptr;
        }
    }
}
}

void SettingsDialog::addFieldCheck(QWidget *field, std::function<SettingsValidation::Problem()> check, QLabel *message)
{
    if (!field) {
        return;
    }
    if (!message) {
        message = new QLabel(field->parentWidget());
        message->setObjectName(field->objectName() + QStringLiteral("Problem"));
        message->setWordWrap(true);
        message->setTextFormat(Qt::PlainText);
        message->hide();
        placeBelow(field, message);
    }
    if (auto *edit = qobject_cast<QLineEdit *>(field)) {
        connect(edit, &QLineEdit::textChanged, this, &SettingsDialog::validateFields);
    } else if (auto *requester = qobject_cast<KUrlRequester *>(field)) {
        connect(requester, &KUrlRequester::textChanged, this, &SettingsDialog::validateFields);
    }
    // A field that becomes unavailable isn't checked.
    field->installEventFilter(this);
    m_fieldChecks.append({field, message, std::move(check)});
}

void SettingsDialog::addSettingsChecks()
{
    const auto text = [this](const QString &entry, SettingsValidation::Problem (*check)(const QString &)) {
        if (auto *edit = findChild<QLineEdit *>(QStringLiteral("kcfg_") + entry)) {
            addFieldCheck(edit, [edit, check] {
                return check(edit->text());
            });
        }
    };
    text(QStringLiteral("CustomDateFormat"), SettingsValidation::dateFormat);
    text(QStringLiteral("CustomTimeFormat"), SettingsValidation::timeFormat);
    text(QStringLiteral("SymlinkSuffix"), SettingsValidation::fileNameSuffix);
    text(QStringLiteral("ChecksumFileName"), SettingsValidation::fileName);
    if (auto *destination = findChild<QLineEdit *>(QStringLiteral("kcfg_GalleryBatchDestination"))) {
        addFieldCheck(destination, [destination] {
            return SettingsValidation::folderPath(destination->text().trimmed(), {.emptyAllowed = true});
        });
    }
    const auto folder = [this](const QString &entry, SettingsValidation::FolderRules rules) {
        auto *requester = findChild<KUrlRequester *>(QStringLiteral("kcfg_") + entry);
        if (!requester) {
            return;
        }
        addFieldCheck(requester, [requester, rules] {
            const QString typed = requester->text().trimmed();
            // KUrlRequester resolves ~ and addresses; a relative path would be resolved
            // against an unpredictable folder, so it's reported instead.
            if (!typed.isEmpty() && !typed.startsWith(QLatin1Char('/')) && !typed.startsWith(QLatin1Char('~')) && !typed.contains(QLatin1Char(':'))) {
                return SettingsValidation::folderPath(typed, rules);
            }
            return SettingsValidation::folder(typed.isEmpty() ? QUrl() : requester->url(), rules);
        });
    };
    folder(QStringLiteral("HomeUrl"), {});
    folder(QStringLiteral("LeftStartUrl"), {});
    folder(QStringLiteral("RightStartUrl"), {});
    folder(QStringLiteral("LibraryBackupFolder"), {.emptyAllowed = true, .createdWhenNeeded = true});
    folder(QStringLiteral("DownloadFolder"), {.emptyAllowed = true, .createdWhenNeeded = true});
    folder(QStringLiteral("AppImageFolder"), {.emptyAllowed = true, .createdWhenNeeded = true});
    folder(QStringLiteral("PasswordStoreFolder"), {.emptyAllowed = true, .createdWhenNeeded = true});
}

void SettingsDialog::validateFields()
{
    if (m_validating) {
        return;
    }
    m_validating = true;
    bool invalid = false;
    for (FieldCheck &check : m_fieldChecks) {
        if (!check.field || !check.message) {
            continue;
        }
        const SettingsValidation::Problem problem = check.field->isEnabled() ? check.check() : SettingsValidation::Problem{};
        check.error = problem.isError();
        invalid = invalid || check.error;
        const bool newMessage = problem && problem.message != check.message->text();
        check.message->setText(problem.message);
        check.message->setVisible(bool(problem));
        QPalette palette = check.message->palette();
        if (problem) {
            KColorScheme::adjustForeground(palette,
                                           problem.isError() ? KColorScheme::NegativeText : KColorScheme::NeutralText,
                                           check.message->foregroundRole(),
                                           KColorScheme::Window);
        }
        check.message->setPalette(problem ? palette : QPalette());
        if (check.field->isEnabled()) {
            // Read with the field, and when it first appears, since the message below it isn't focused.
            SettingsAccessibility::setDescription(check.field, problem.message);
            if (newMessage) {
                SettingsAccessibility::announce(check.field, problem.message);
            }
        }
    }
    if (QPushButton *ok = button(QDialogButtonBox::Ok)) {
        ok->setEnabled(!invalid);
    }
    if (QPushButton *apply = button(QDialogButtonBox::Apply); apply && invalid) {
        apply->setEnabled(false);
    }
    m_validating = false;
    updatePendingChanges();
}

bool SettingsDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::EnabledChange) {
        if (m_pendingChanges && watched == button(QDialogButtonBox::Apply)) {
            updatePendingChanges();
        }
        if (auto *widget = qobject_cast<QWidget *>(watched)) {
            if (std::any_of(m_fieldChecks.cbegin(), m_fieldChecks.cend(), [widget](const FieldCheck &check) {
                    return check.field == widget;
                })) {
                // Queued, so an unavailable field's own description is shown first.
                QMetaObject::invokeMethod(this, &SettingsDialog::validateFields, Qt::QueuedConnection);
            }
        }
    }
    return KConfigDialog::eventFilter(watched, event);
}

void SettingsDialog::reject()
{
    // Cancel, Escape and the window's close button all come here.
    if (!confirmDismissal()) {
        return;
    }
    for (const QPointer<KConfigDialogManager> &manager : std::as_const(m_cancelManagers)) {
        if (manager) {
            manager->updateWidgets();
        }
    }
    updateWidgets();
    KConfigDialog::reject();
}

void SettingsDialog::closeThen(std::function<void()> next)
{
    m_afterClose = std::move(next);
    reject();
    // Keep Editing keeps Preferences open; Apply leaves it closing once the changes are saved.
    if (isVisible() && !m_closing) {
        m_afterClose = nullptr;
    }
}

QWidget *SettingsDialog::createPreviewsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("previewsPage"));
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Preview panel placement:"),
                 comboBox(QStringLiteral("PreviewPlacement"),
                          {i18nc("@item:inlistbox", "Pane"),
                           i18nc("@item:inlistbox", "Below panes"),
                           i18nc("@item:inlistbox", "Right of panes"),
                           i18nc("@item:inlistbox", "Left of panes")}));
    form->addRow(QString(), checkBox(QStringLiteral("ShowPreviews"), i18nc("@option:check", "Show previews in new windows")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowRemotePreviews"), i18nc("@option:check", "Show previews in remote folders")));
    form->addRow(QString(), remoteFoldersNote(QStringLiteral("remotePreviewsNote")));
    form->addRow(QString(), checkBox(QStringLiteral("PreviewMediaAutoplay"), i18nc("@option:check", "Automatically play audio and video previews")));
    form->addRow(QString(), checkBox(QStringLiteral("PreviewFormatted"), i18nc("@option:check", "Show formatted HTML and Markdown by default")));
    form->addRow(QString(), checkBox(QStringLiteral("PreviewLineNumbers"), i18nc("@option:check", "Show line numbers in text previews")));
    form->addRow(QString(), checkBox(QStringLiteral("PreviewSyntaxHighlighting"), i18nc("@option:check", "Highlight syntax in text previews")));
    m_previewLimit = bound(new PreviewSizeSpinBox, QStringLiteral("MaximumPreviewSize"), "bytes");
    form->addRow(i18nc("@label:spinbox", "Skip files larger than:"), m_previewLimit);
    form->addRow(i18nc("@label", "Show previews for:"), bound(new PreviewPluginList, QStringLiteral("PreviewPlugins"), "plugins"));
    auto *textLimit = new QSpinBox;
    textLimit->setObjectName(QStringLiteral("kcfg_TextPreviewLimitKiB"));
    textLimit->setRange(1, 16384);
    textLimit->setSuffix(i18nc("@item:valuesuffix kibibytes", " KiB"));
    form->addRow(i18nc("@label:spinbox", "Maximum text in preview panel:"), textLimit);
    // The shared thumbnail cache isn't a setting: clearing it happens at once and Cancel doesn't undo it (#749).
    auto *thumbnailCache = new ThumbnailCacheWidget(page);
    thumbnailCache->setObjectName(QStringLiteral("thumbnailCache"));
    form->addRow(i18nc("@label", "Thumbnail cache:"), thumbnailCache);
    return page;
}

QWidget *SettingsDialog::createPlacesPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(QString(), checkBox(QStringLiteral("ShowPlaces"), i18nc("@option:check", "Show the Places panel")));

    const QList<std::pair<KFilePlacesModel::GroupType, QString>> groups{
        {KFilePlacesModel::PlacesType, i18nc("@option:check places section", "Places")},
        {KFilePlacesModel::RemoteType, i18nc("@option:check places section", "Remote")},
        {KFilePlacesModel::RecentlySavedType, i18nc("@option:check places section", "Recent")},
        {KFilePlacesModel::SearchForType, i18nc("@option:check places section", "Search For")},
        {KFilePlacesModel::DevicesType, i18nc("@option:check places section", "Devices")},
        {KFilePlacesModel::RemovableDevicesType, i18nc("@option:check places section", "Removable Devices")},
        {KFilePlacesModel::TagsType, i18nc("@option:check places section", "Tags")},
    };
    const QMetaEnum groupType = QMetaEnum::fromType<KFilePlacesModel::GroupType>();
    QString label = i18nc("@title:group", "Sections (shared with Dolphin):");
    for (const auto &[type, text] : groups) {
        QCheckBox *check = addSharedToggle(
            QStringLiteral("placesGroup_") + QLatin1String(groupType.valueToKey(type)),
            text,
            [this, type] {
                return !m_places->isGroupHidden(type);
            },
            [this, type](bool shown) {
                m_places->setGroupHidden(type, !shown);
            },
            true,
            SettingsImpact::Impact::Places);
        form->addRow(label, check);
        label.clear();
    }
    return page;
}

QWidget *SettingsDialog::createPanelAppearancePage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("PanelsVisible"), i18nc("@option:check", "Show panels")));
    form->addRow(i18nc("@label:listbox", "Position:"),
                 comboBox(QStringLiteral("PanelPosition"), {i18nc("@item:inlistbox", "Left"), i18nc("@item:inlistbox", "Right")}));
    form->addRow({}, checkBox(QStringLiteral("PanelAutoFocus"), i18nc("@option:check", "Follow the active folder in the tree")));
    form->addRow({},
                 checkBox(QStringLiteral("AutoFocusPaneAfterPanelNavigation"), i18nc("@option:check", "Focus the active pane after navigating from a panel")));
    form->addRow({}, checkBox(QStringLiteral("PanelTitlesVisible"), i18nc("@option:check", "Show navigation panel title bars")));
    auto *embeddedTitles = checkBox(QStringLiteral("EmbeddedPanelTitlesVisible"), i18nc("@option:check", "Show embedded panel titles"));
    embeddedTitles->setToolTip(i18nc("@info:tooltip",
                                     "Show titles for the terminal, preview, editor, metadata editor and information panels. "
                                     "Controls and document information remain available when titles are hidden."));
    form->addRow({}, embeddedTitles);
    form->addRow(i18nc("@title:group", "Combined panel sections:"), checkBox(QStringLiteral("FavoritesVisible"), i18nc("@option:check", "Favorites")));
    form->addRow({}, checkBox(QStringLiteral("PlacesVisible"), i18nc("@option:check", "Places")));
    form->addRow({}, checkBox(QStringLiteral("FoldersVisible"), i18nc("@option:check", "Folder tree")));
    auto *configure = new QPushButton(i18nc("@action:button", "Configure Section Order and Titles…"), page);
    configure->setObjectName(QStringLiteral("configureCombinedPanelSections"));
    QWidget *window = parentWidget();
    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(window);
    QAction *action = mainWindow ? mainWindow->actionCollection()->action(QStringLiteral("customize_combined_panel")) : nullptr;
    configure->setEnabled(action && action->isEnabled());
    if (action) {
        const QPointer<QAction> target(action);
        const QPointer<QWidget> parent(window);
        connect(action, &QAction::changed, configure, [configure, target] {
            configure->setEnabled(target && target->isEnabled());
        });
        connect(configure, &QPushButton::clicked, this, [this, target, parent] {
            closeThen([target, parent] {
                if (!target || !parent) {
                    return;
                }
                QTimer::singleShot(0, parent, [target] {
                    if (target) {
                        target->trigger();
                    }
                });
            });
        });
    }
    SettingsEffect::mark(configure, SettingsEffect::Kind::AfterClose);
    form->addRow(i18nc("@title:group", "Section order and titles:"), configure);
    return page;
}

QWidget *SettingsDialog::createTabAppearancePage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("TabIcons"), i18nc("@option:check", "Show folder icons on tabs")));
    form->addRow({}, checkBox(QStringLiteral("ExpandTabs"), i18nc("@option:check", "Expand tabs to fill the available width equally")));
    form->addRow({}, checkBox(QStringLiteral("ShowTabColors"), i18nc("@option:check", "Show folder-based tab colours")));
    form->addRow({}, checkBox(QStringLiteral("ShowTabCloseButtons"), i18nc("@option:check", "Show tab close buttons")));
    form->addRow({}, checkBox(QStringLiteral("StackedTabBarsTogether"), i18nc("@option:check", "Keep stacked pane tab bars together")));
    const QStringList positions{i18nc("@item:inlistbox tab bar position", "Above"),
                                i18nc("@item:inlistbox tab bar position", "Below"),
                                i18nc("@item:inlistbox tab bar position", "Left"),
                                i18nc("@item:inlistbox tab bar position", "Right")};
    form->addRow(i18nc("@label:listbox", "Left pane tabs:"), comboBox(QStringLiteral("HorizontalFirstTabPosition"), positions));
    form->addRow(i18nc("@label:listbox", "Right pane tabs:"), comboBox(QStringLiteral("HorizontalSecondTabPosition"), positions));
    form->addRow(i18nc("@label:listbox", "Upper pane tabs:"), comboBox(QStringLiteral("StackedFirstTabPosition"), positions));
    form->addRow(i18nc("@label:listbox", "Lower pane tabs:"), comboBox(QStringLiteral("StackedSecondTabPosition"), positions));
    return page;
}

QWidget *SettingsDialog::createArchivesPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("archivesPage"));
    auto *layout = new QVBoxLayout(page);
    auto *creation = new QGroupBox(i18nc("@title:group", "Creation"));
    creation->setObjectName(QStringLiteral("archiveCreationGroup"));
    auto *form = new QFormLayout(creation);
    form->addRow(i18nc("@label:listbox", "Default format:"),
                 comboBox(QStringLiteral("DefaultArchiveFormat"),
                          {i18nc("@item:inlistbox", "ZIP"),
                           i18nc("@item:inlistbox", "Uncompressed ZIP"),
                           i18nc("@item:inlistbox", "tar.gz"),
                           i18nc("@item:inlistbox", "tar.xz"),
                           i18nc("@item:inlistbox", "tar.zst"),
                           i18nc("@item:inlistbox", "7z")}));
    form->addRow({}, checkBox(QStringLiteral("ArchiveOtherPaneByDefault"), i18nc("@option:check", "Create archives in the other pane by default")));
    auto *split = checkBox(QStringLiteral("ArchiveSplitByDefault"), i18nc("@option:check", "Split into volumes of"));
    auto *volumeSize = new QSpinBox;
    volumeSize->setObjectName(QStringLiteral("kcfg_ArchiveVolumeSizeMiB"));
    volumeSize->setRange(1, 1048576);
    volumeSize->setSuffix(i18nc("@item:valuesuffix mebibytes", " MiB"));
    volumeSize->setToolTip(i18nc("@info:tooltip", "The volume size Compress offers, which you can change for each archive"));
    volumeSize->setEnabled(Settings::archiveSplitByDefault());
    connect(split, &QCheckBox::toggled, volumeSize, &QWidget::setEnabled);
    explainUnavailable(volumeSize, i18nc("@info:tooltip", "Available when Split into volumes is on"));
    auto *splitRow = new QHBoxLayout;
    splitRow->addWidget(split);
    splitRow->addWidget(volumeSize, 1);
    form->addRow({}, splitRow);
    auto *password = checkBox(QStringLiteral("ArchivePromptForPassword"), i18nc("@option:check", "Offer a password for ZIP archives"));
    password->setToolTip(i18nc("@info:tooltip", "Shows the password fields in Compress; without them, ZIP archives are written unencrypted"));
    form->addRow({}, password);

    auto *status = new QLabel;
    status->setObjectName(QStringLiteral("archiveCreationStatus"));
    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    const Ark::FormatSupport sevenZip = Ark::Backends::installed().support(QStringLiteral("application/x-7z-compressed"));
    if (!Ark::isInstalled()) {
        status->setText(i18nc("@info",
                              "Compress writes 7z archives without a password. Ark isn't installed, so More Options in Ark… isn't available "
                              "for encrypted 7z archives or other formats."));
    } else if (sevenZip.write && sevenZip.encryption) {
        status->setText(i18nc("@info",
                              "Compress writes 7z archives without a password. Use More Options in Ark… for encrypted 7z archives, "
                              "compression levels and other formats."));
    } else {
        status->setText(i18nc("@info",
                              "Compress writes 7z archives without a password. Ark is installed, but can't write encrypted 7z archives; "
                              "install 7-Zip for them."));
    }
    form->addRow(status);
    layout->addWidget(creation);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createFileRulesPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label", "Ignored names:"), bound(new RuleListEditor(RuleListEditor::Kind::Ignore), QStringLiteral("IgnoreList"), "rules"));
    form->addRow(i18nc("@label", "File colours by extension:"),
                 bound(new RuleListEditor(RuleListEditor::Kind::Color), QStringLiteral("ExtensionColors"), "rules"));
    return page;
}

QWidget *SettingsDialog::createFileMetadataPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow({}, checkBox(QStringLiteral("ShowFileLabels"), i18nc("@option:check", "Show label colours")));
    form->addRow({}, checkBox(QStringLiteral("ShowFileColors"), i18nc("@option:check", "Show custom file colours")));
    form->addRow({}, checkBox(QStringLiteral("ShowFileRatings"), i18nc("@option:check", "Show ratings in the rating column")));
    form->addRow({}, checkBox(QStringLiteral("ShowFilePins"), i18nc("@option:check", "Show pin indicators")));
    form->addRow({}, checkBox(QStringLiteral("PinnedItemsFirst"), i18nc("@option:check", "Sort pinned items first")));
    return page;
}

QWidget *SettingsDialog::createSelectionFiltersPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    m_selectionFilters = new RuleListEditor(RuleListEditor::Kind::SelectionFilter, page);
    m_selectionFilters->setObjectName(QStringLiteral("selectionFilterRules"));
    connect(m_selectionFilters, &RuleListEditor::rulesChanged, this, [this] {
        updateButtons();
    });
    form->addRow(i18nc("@label", "Saved selection patterns:"), m_selectionFilters);
    return page;
}

QWidget *SettingsDialog::createStatusBarPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@label:listbox", "Status indicators:"),
                 comboBox(QStringLiteral("StatusBarLayout"), {i18nc("@item:inlistbox", "Shared"), i18nc("@item:inlistbox", "One per pane")}));
    form->addRow(i18nc("@label:listbox", "Indicator order:"),
                 comboBox(QStringLiteral("StatusBarIndicatorOrder"),
                          {i18nc("@item:inlistbox", "Item counts, then free space"), i18nc("@item:inlistbox", "Free space, then item counts")}));
    form->addRow(QString(), checkBox(QStringLiteral("ShowItemCounts"), i18nc("@option:check", "Number of items and selected items")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowSelectionSize"), i18nc("@option:check", "Size of the selected files")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowFreeSpace"), i18nc("@option:check", "Free space")));
    auto *density = comboBox(QStringLiteral("BarDensity"),
                             {i18nc("@item:inlistbox density", "Normal"),
                              i18nc("@item:inlistbox density", "Compact"),
                              i18nc("@item:inlistbox density", "Very compact"),
                              i18nc("@item:inlistbox density", "Custom")});
    auto *spacing = pixelSpinBox(QStringLiteral("BarCustomSpacing"), 0, 32);
    connect(density, &QComboBox::currentIndexChanged, page, [density, spacing] {
        spacing->setEnabled(density->currentIndex() == Settings::EnumBarDensity::Custom);
    });
    spacing->setEnabled(density->currentIndex() == Settings::EnumBarDensity::Custom);
    explainUnavailable(spacing, i18nc("@info:tooltip", "Available when Bar density is Custom"));
    form->addRow(i18nc("@label:listbox", "Bar density:"), density);
    form->addRow(i18nc("@label:spinbox", "Custom bar spacing:"), spacing);
    return page;
}

QWidget *SettingsDialog::createInformationPanelPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(QString(), checkBox(QStringLiteral("InformationHover"), i18nc("@option:check", "Show information for the item under the pointer")));
    auto *fields = new IconInformationList;
    fields->setMinimumHeight(240);
    form->addRow(i18nc("@label", "Metadata fields, in display order:"), bound(fields, QStringLiteral("InformationFields"), "information"));
    return page;
}

QWidget *SettingsDialog::createContextMenuActionsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->addRow(i18nc("@title:group", "Show in the context menu:"), checkBox(QStringLiteral("ShowOpenInNewTab"), i18nc("@option:check", "Open in New Tab")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowOpenInOtherPane"), i18nc("@option:check", "Open in Other Pane")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowCopyToOtherPane"), i18nc("@option:check", "Copy to Other Pane")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowMoveToOtherPane"), i18nc("@option:check", "Move to Other Pane")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowCopyMoveToMenus"), i18nc("@option:check", "Additional KDE Copy To and Move To submenus")));
    form->addRow(QString(), checkBox(QStringLiteral("CopyToSubmenu"), i18nc("@option:check", "Replace Copy to Other Pane with a Copy To menu")));
    form->addRow(QString(), checkBox(QStringLiteral("MoveToSubmenu"), i18nc("@option:check", "Replace Move to Other Pane with a Move To menu")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowDelete"), i18nc("@option:check", "Delete Permanently")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowOpenTerminal"), i18nc("@option:check", "Open Terminal Here")));
    form->addRow(QString(), checkBox(QStringLiteral("ShowCopyPath"), i18nc("@option:check", "Copy Path")));
    auto *editor = new ContextMenuEditor;
    editor->setObjectName(QStringLiteral("contextMenuEditor"));
    bound(editor->list(), QStringLiteral("HiddenContextActions"), "hiddenItems");
    bound(editor->orderField(), QStringLiteral("ContextMenuOrder"), "order");
    auto *hint = new QLabel(i18nc("@info",
                                  "Check the entries to show and drag them, or use Move Up and Move Down, to change their order. Each menu "
                                  "shows the entries that apply to it, separated by group. The options above still apply."));
    hint->setWordWrap(true);
    form->addRow(i18nc("@label", "Entries, in menu order:"), editor);
    form->addRow(QString(), hint);
    return page;
}

QWidget *SettingsDialog::createServiceMenusPage()
{
    auto *list = new QWidget;
    auto *column = new QVBoxLayout(list);
    auto *note = new QLabel(i18nc("@info",
                                  "Downloaded service menus can run commands on the selected files. They are shared with Dolphin and other KDE "
                                  "applications, which may show them too. Only install service menus from authors you trust."));
    note->setWordWrap(true);
    column->addWidget(note);
    auto *downloadRow = new QHBoxLayout;
    auto *download = new KNSWidgets::Button(i18nc("@action:button", "Download New Services…"), QLatin1String(ServiceMenus::DownloadConfig), list);
    download->setObjectName(QStringLiteral("serviceMenuDownload"));
    SettingsEffect::mark(download, SettingsEffect::Kind::Manager);
    downloadRow->addWidget(download);
    downloadRow->addStretch();
    column->addLayout(downloadRow);
    m_serviceMenuStatus = new QLabel;
    m_serviceMenuStatus->setObjectName(QStringLiteral("serviceMenuStatus"));
    m_serviceMenuStatus->setWordWrap(true);
    column->addWidget(m_serviceMenuStatus);
    if (ServiceMenus::downloadConfigPath().isEmpty()) {
        download->setEnabled(false);
        m_serviceMenuStatus->setText(i18nc("@info",
                                           "Downloading needs Dolphin's service menu provider, which is not installed. Install Dolphin to "
                                           "browse, install, update and remove service menus here."));
    } else {
        m_serviceMenuStatus->hide();
    }
    connect(download, &KNSWidgets::Button::dialogFinished, this, [this](const QList<KNSCore::Entry> &changed) {
        reportServiceMenuChanges(changed);
        refreshServiceMenus();
        updateButtons();
    });

    m_serviceMenuList = new HiddenItemsList;
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label", "Show in Plasma Opus:"), bound(m_serviceMenuList, QStringLiteral("HiddenServiceActions"), "hiddenItems"));
    column->addLayout(form);
    m_serviceMenuToggles = new QVBoxLayout;
    column->addLayout(m_serviceMenuToggles);
    column->addStretch();
    refreshServiceMenus();

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(list);
    return scroll;
}

void SettingsDialog::refreshServiceMenus()
{
    const QList<ServiceMenuEntry> entries = ServiceMenus::installed();
    QList<std::pair<QString, QString>> items;
    for (const ServiceMenuEntry &entry : entries) {
        items.append({entry.key, entry.submenu.isEmpty() ? entry.text : i18nc("@item:inlistbox", "%1: %2", entry.submenu, entry.text)});
    }
    m_serviceMenuList->setItems(items);

    // Keep the checkboxes of service menus that are still installed, so
    // their unsaved changes survive, and drop those of removed ones.
    const QString prefix = QStringLiteral("serviceMenu_");
    QHash<QString, QCheckBox *> existing;
    for (auto it = m_sharedToggles.begin(); it != m_sharedToggles.end();) {
        const QString name = it->check->objectName();
        if (!name.startsWith(prefix)) {
            ++it;
            continue;
        }
        m_serviceMenuToggles->removeWidget(it->check);
        const QString key = name.mid(prefix.size());
        if (std::any_of(entries.cbegin(), entries.cend(), [&key](const ServiceMenuEntry &entry) {
                return entry.key == key;
            })) {
            existing.insert(key, it->check);
            ++it;
        } else {
            it->check->deleteLater();
            it = m_sharedToggles.erase(it);
        }
    }
    for (const ServiceMenuEntry &entry : entries) {
        const QString key = entry.key;
        QCheckBox *check = existing.value(key);
        if (!check) {
            const bool shownByDefault = entry.shownByDefault;
            const QString text = entry.submenu.isEmpty() ? entry.text : i18nc("@option:check submenu: action", "%1: %2", entry.submenu, entry.text);
            const auto read = [key, shownByDefault] {
                return KConfig(QLatin1String(ServiceMenus::ConfigFile), KConfig::NoGlobals)
                    .group(QLatin1String(ServiceMenus::ShowGroup))
                    .readEntry(key, shownByDefault);
            };
            check = addSharedToggle(
                prefix + key,
                text,
                read,
                [key](bool shown) {
                    KConfig config(QLatin1String(ServiceMenus::ConfigFile), KConfig::NoGlobals);
                    config.group(QLatin1String(ServiceMenus::ShowGroup)).writeEntry(key, shown);
                    config.syncNow();
                },
                shownByDefault,
                SettingsImpact::Impact::ServiceMenus);
            check->setIcon(QIcon::fromTheme(entry.iconName));
            const QSignalBlocker blocker(check);
            check->setChecked(read());
        }
        m_serviceMenuToggles->addWidget(check);
    }
}

void SettingsDialog::reportServiceMenuChanges(const QList<KNSCore::Entry> &changed)
{
    int installed = 0;
    int removed = 0;
    QStringList failed;
    for (const KNSCore::Entry &entry : changed) {
        switch (entry.status()) {
        case KNSCore::Entry::Installed:
            ++installed;
            break;
        case KNSCore::Entry::Deleted:
            ++removed;
            break;
        // A failed installation or update leaves the entry as it was offered.
        case KNSCore::Entry::Downloadable:
        case KNSCore::Entry::Invalid:
            failed.append(entry.name());
            break;
        default:
            break;
        }
    }
    QStringList parts;
    if (installed > 0) {
        parts.append(i18ncp("@info", "Installed or updated %1 service menu.", "Installed or updated %1 service menus.", installed));
    }
    if (removed > 0) {
        parts.append(i18ncp("@info", "Removed %1 service menu.", "Removed %1 service menus.", removed));
    }
    if (!failed.isEmpty()) {
        parts.append(
            i18nc("@info", "These could not be installed: %1. The download window shows the reason.", failed.join(i18nc("@info list separator", ", "))));
    }
    m_serviceMenuStatus->setText(parts.join(QLatin1Char(' ')));
    m_serviceMenuStatus->setVisible(!parts.isEmpty());
}

QWidget *SettingsDialog::createConfirmationsPage()
{
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    const auto kioConfirmation = [this](const QString &name, const QString &text, const char *key, bool defaultValue) {
        return addSharedToggle(
            name,
            text,
            [key, defaultValue] {
                return kioConfirmations().readEntry(key, defaultValue);
            },
            [key](bool confirm) {
                KConfigGroup group = kioConfirmations();
                group.writeEntry(key, confirm);
                group.syncNow();
            },
            defaultValue,
            SettingsImpact::Impact::KioSettings);
    };
    form->addRow(i18nc("@title:group", "Ask for confirmation (shared with Dolphin):"),
                 kioConfirmation(QStringLiteral("kioConfirmTrash"), i18nc("@option:check", "When moving to the trash"), "ConfirmTrash", false));
    form->addRow(QString(), kioConfirmation(QStringLiteral("kioConfirmDelete"), i18nc("@option:check", "When deleting permanently"), "ConfirmDelete", true));
    form->addRow(i18nc("@title:group", "Ask for confirmation:"),
                 checkBox(QStringLiteral("ConfirmClosingMultipleTabs"), i18nc("@option:check", "When closing a window with several tabs")));
    form->addRow(i18nc("@label:listbox", "Opening an executable file:"),
                 comboBox(QStringLiteral("ExecutableAction"),
                          {i18nc("@item:inlistbox", "Always ask"),
                           i18nc("@item:inlistbox", "Open it in its application"),
                           i18nc("@item:inlistbox", "Run it"),
                           i18nc("@item:inlistbox", "Run it in a terminal that closes when it ends"),
                           i18nc("@item:inlistbox", "Run it in a terminal that stays open")}));
    form->addRow(i18nc("@label:listbox", "Dropping files without a modifier key:"),
                 comboBox(QStringLiteral("DropAction"),
                          {i18nc("@item:inlistbox", "Ask what to do"), i18nc("@item:inlistbox", "Copy"), i18nc("@item:inlistbox", "Move")}));
    return page;
}

QCheckBox *SettingsDialog::addSharedToggle(const QString &name,
                                           const QString &text,
                                           std::function<bool()> read,
                                           std::function<void(bool)> write,
                                           bool defaultValue,
                                           std::optional<SettingsImpact::Impact> shared)
{
    auto *check = new QCheckBox(text);
    check->setObjectName(name);
    if (shared) {
        SettingsScopeNotes::noteImpact(check, *shared);
    }
    connect(check, &QCheckBox::toggled, this, &SettingsDialog::editorChanged);
    m_sharedToggles.append({check, std::move(read), std::move(write), defaultValue, shared});
    return check;
}

void SettingsDialog::updateSettings()
{
    // Before KConfigDialog saves the pages, which happens after this.
    m_applying = true;
    m_heldBeforeApply = SettingsPersistence::held(*Settings::self());
    m_changedElsewhere = SettingsPersistence::changedElsewhere(m_storedEntries, SettingsPersistence::stored(*Settings::self()), m_heldBeforeApply);
    scheduleFinishApplying();
    confirmYaziKeyPreset();
    if (m_yaziResetPending) {
        m_yaziResetPending = false;
        Q_EMIT yaziDefaultsRestored();
    }
    if (m_selectionFilters->rules() != m_savedSelectionFilters) {
        KConfigGroup group = selectionFilters();
        const QStringList edited = m_selectionFilters->rules();
        QStringList patterns = group.readEntry("Patterns", QStringList());
        if (patterns == m_savedSelectionFilters) {
            patterns = edited;
        } else {
            for (const QString &previous : std::as_const(m_savedSelectionFilters)) {
                if (!edited.contains(previous)) {
                    patterns.removeAll(previous);
                }
            }
            for (const QString &pattern : edited) {
                if (!m_savedSelectionFilters.contains(pattern) && !patterns.contains(pattern)) {
                    patterns.append(pattern);
                }
            }
        }
        group.writeEntry("Patterns", patterns);
        group.syncNow();
        const QSignalBlocker blocker(m_selectionFilters);
        m_selectionFilters->setRules(patterns);
        m_savedSelectionFilters = m_selectionFilters->rules();
    }
    const qulonglong previewLimit = m_previewLimit->bytes();
    if (previewLimit != m_savedPreviewLimit) {
        KConfigGroup previews = KSharedConfig::openConfig(QStringLiteral("kiorc"), KConfig::NoGlobals)->group(QStringLiteral("PreviewSettings"));
        previews.writeEntry("MaximumSize", previewLimit);
        previews.syncNow();
        m_savedPreviewLimit = previewLimit;
    }
    for (const SharedToggle &toggle : std::as_const(m_sharedToggles)) {
        toggle.write(toggle.check->isChecked());
    }
    if (const auto associations = m_activityAssociations->associations(); associations != m_savedActivityAssociations) {
        const KSharedConfigPtr config = KSharedConfig::openConfig();
        ActivityAssociations::save(config->group(QLatin1String(ActivityAssociations::Group)), associations);
        config->syncNow();
        m_savedActivityAssociations = associations;
    }
    if (const auto assignments = m_desktopWorkspaces->assignments(); assignments != m_savedDesktopWorkspaces) {
        const KSharedConfigPtr config = KSharedConfig::openConfig();
        KConfigGroup group = config->group(QStringLiteral("KWinVirtualDesktops"));
        KWinScript::writeDesktopWorkspaces(group, assignments);
        config->syncNow();
        m_savedDesktopWorkspaces = assignments;
    }
    // The workspace vaults are stored with their workspaces; a failure is reported in their group.
    if (m_workspaceVaultSettings->hasChanges() && m_workspaceVaultSettings->save()) {
        // KConfigDialog announces only changes to kcfg_ widgets, and the main window applies the vaults when it hears.
        settingsChangedSlot();
    }
    QList<QKeySequence> requestedGlobalShortcut;
    if (DesktopTray *tray = desktopTray(); tray && m_globalShortcutKey->keySequence() != tray->globalShortcut()) {
        // Before the main window applies the settings, so a shortcut turned on
        // at the same time gets the chosen key.
        tray->setGlobalShortcut(m_globalShortcutKey->keySequence());
        requestedGlobalShortcut = {m_globalShortcutKey->keySequence()};
        m_refusedGlobalShortcut.clear();
    }
    if (m_writeDropDownShortcut && m_dropDownShortcut->keySequence() != m_savedDropDownShortcut) {
        const QKeySequence requested = m_dropDownShortcut->keySequence();
        m_writeDropDownShortcut(requested);
        // Show the key KDE accepted, which is none when it is already taken.
        m_savedDropDownShortcut = m_readDropDownShortcut();
        m_refusedDropDownShortcut = KeyBindings::refusedKeys({requested}, {m_savedDropDownShortcut});
        m_dropDownShortcut->setKeySequence(m_savedDropDownShortcut);
        m_refreshDropDownShortcut();
    }
    // Once the main window has registered or removed the global shortcut,
    // show the key KDE accepted, which is none when it is already taken.
    QMetaObject::invokeMethod(
        this,
        [this, requestedGlobalShortcut] {
            if (const DesktopTray *tray = desktopTray()) {
                if (tray->globalShortcutRegistered() && !requestedGlobalShortcut.isEmpty()) {
                    m_refusedGlobalShortcut = KeyBindings::refusedKeys(requestedGlobalShortcut, {tray->globalShortcut()});
                }
                m_globalShortcutKey->setKeySequence(tray->globalShortcut());
            }
            m_refreshGlobalShortcut();
        },
        Qt::QueuedConnection);
}

void SettingsDialog::updateWidgets()
{
    {
        // Each editor reports its change, and every report would check every page's settings.
        const QScopedValueRollback updating(m_updatingWidgets, true);
        reloadOwnWidgets();
    }
    updateButtons();
}

void SettingsDialog::editorChanged()
{
    if (!m_updatingWidgets) {
        updateButtons();
    }
}

void SettingsDialog::reloadOwnWidgets()
{
    const QSignalBlocker blocker(m_selectionFilters);
    m_selectionFilters->setRules(selectionFilters().readEntry("Patterns", QStringList()));
    m_savedSelectionFilters = m_selectionFilters->rules();
    for (const SharedToggle &toggle : std::as_const(m_sharedToggles)) {
        toggle.check->setChecked(toggle.read());
    }
    if (const DesktopTray *tray = desktopTray()) {
        m_globalShortcutKey->setKeySequence(tray->globalShortcut());
    }
    if (m_readDropDownShortcut) {
        m_savedDropDownShortcut = m_readDropDownShortcut();
        m_dropDownShortcut->setKeySequence(m_savedDropDownShortcut);
        m_refreshDropDownShortcut();
    }
    // Activity associations are user data like workspaces, so Restore Defaults leaves them alone.
    {
        const KSharedConfigPtr config = KSharedConfig::openConfig();
        m_activityAssociations->setAssociations(ActivityAssociations::load(config->group(QLatin1String(ActivityAssociations::Group))));
        m_savedActivityAssociations = m_activityAssociations->associations();
        // Likewise the workspaces assigned to virtual desktops.
        m_desktopWorkspaces->setAssignments(KWinScript::readDesktopWorkspaces(config->group(QStringLiteral("KWinVirtualDesktops"))));
        m_savedDesktopWorkspaces = m_desktopWorkspaces->assignments();
    }
    // Workspace vaults are user data too.
    m_workspaceVaultSettings->discard();
    // Libraries may have been added or removed from the Tags menu since the dialog was shown.
    reloadLibraries();
    // Window shortcuts may have changed since the dialog was shown.
    m_savedYaziKeyPreset = Settings::yaziKeyPreset();
    updateYaziKeyPreview();
    m_yaziResetPending = false;
}

void SettingsDialog::updateWidgetsDefault()
{
    restoreOwnDefaults(nullptr);
}

void SettingsDialog::restoreOwnDefaults(const QWidget *scope)
{
    const auto within = [scope](const QWidget *widget) {
        return widget && (!scope || scope->isAncestorOf(widget));
    };
    if (within(m_selectionFilters)) {
        m_selectionFilters->setRules({});
    }
    for (const SharedToggle &toggle : std::as_const(m_sharedToggles)) {
        if (within(toggle.check)) {
            toggle.check->setChecked(toggle.defaultValue);
        }
    }
    if (desktopTray() && within(m_globalShortcutKey)) {
        m_globalShortcutKey->setKeySequence(DesktopTray::defaultGlobalShortcut());
    }
    if (m_writeDropDownShortcut && within(m_dropDownShortcut)) {
        // The drop-down window has no shortcut until the user chooses one.
        m_dropDownShortcut->clearKeySequence();
    }
    QMetaObject::invokeMethod(
        this,
        [this] {
            updateButtons();
        },
        Qt::QueuedConnection);
}

bool SettingsDialog::hasChanged()
{
    const DesktopTray *tray = desktopTray();
    return m_yaziResetPending || m_selectionFilters->rules() != m_savedSelectionFilters
        || (tray && m_globalShortcutKey->keySequence() != tray->globalShortcut()) || m_activityAssociations->associations() != m_savedActivityAssociations
        || m_desktopWorkspaces->assignments() != m_savedDesktopWorkspaces || m_workspaceVaultSettings->hasChanges()
        || (m_writeDropDownShortcut && m_dropDownShortcut->keySequence() != m_savedDropDownShortcut)
        || std::any_of(m_sharedToggles.cbegin(), m_sharedToggles.cend(), [](const SharedToggle &toggle) {
               return toggle.check->isChecked() != toggle.read();
           });
}

bool SettingsDialog::isDefault()
{
    return m_selectionFilters->rules().isEmpty() && (!desktopTray() || m_globalShortcutKey->keySequence() == DesktopTray::defaultGlobalShortcut())
        && (!m_writeDropDownShortcut || m_dropDownShortcut->keySequence().isEmpty())
        && std::all_of(m_sharedToggles.cbegin(), m_sharedToggles.cend(), [](const SharedToggle &toggle) {
               return toggle.check->isChecked() == toggle.defaultValue;
           });
}
