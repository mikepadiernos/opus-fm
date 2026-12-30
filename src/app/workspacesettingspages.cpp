// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Workspaces pages, workspace profile import and export, and settings backups.

#include "settingsdialog.h"

#include "activityassociationseditor.h"
#include "confirmprompt.h"
#include "effectiveappearance.h"
#include "settings.h"
#include "settingsbackup.h"
#include "settingseffect.h"
#include "settingsrestoredialog.h"
#include "settingsscopenotes.h"
#include "settingswidgets.h"
#include "workspacecatalog.h"
#include "workspacevaultsettings.h"

#include <KLocalizedString>
#include <KSharedConfig>

#include <QAbstractItemView>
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
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace
{
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;
}

QWidget *SettingsDialog::createSettingsBackupPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    const auto notice = [page, layout](const QString &name, const QString &text) {
        auto *label = new QLabel(text, page);
        label->setObjectName(name);
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        layout->addWidget(label);
        return label;
    };
    const auto bulleted = [](const QString &heading, const QStringList &items) {
        QStringList lines{heading};
        for (const QString &item : items) {
            lines.append(i18nc("@item bulleted list item", "• %1", item));
        }
        return lines.join(QLatin1Char('\n'));
    };
    notice(QStringLiteral("settingsBackupDescription"),
           i18nc("@info",
                 "A backup holds the Plasma Opus settings, including keyboard shortcuts, toolbars, workspaces, saved searches and presets, "
                 "and the window and panel layouts."));

    auto *create = new QPushButton(i18nc("@action:button", "Create Backup…"), page);
    create->setObjectName(QStringLiteral("createSettingsBackup"));
    SettingsEffect::mark(create, SettingsEffect::Kind::SavedOnly);
    connect(create, &QPushButton::clicked, this, &SettingsDialog::createSettingsBackup);
    layout->addWidget(create);

    auto *restore = new QPushButton(i18nc("@action:button", "Restore Backup…"), page);
    restore->setObjectName(QStringLiteral("restoreSettingsBackup"));
    restore->setToolTip(i18nc("@info:tooltip", "Choose a backup and see what it replaces before restoring it"));
    SettingsEffect::mark(restore,
                         SettingsEffect::Kind::Immediate,
                         {},
                         i18nc("@info:tooltip",
                               "Lists what the backup replaces in the saved settings before asking. Once you confirm, the restore waits "
                               "until Plasma Opus starts again, and Cancel in Preferences doesn't undo it."));
    connect(restore, &QPushButton::clicked, this, &SettingsDialog::restoreSettingsBackup);
    layout->addWidget(restore);

    notice(QStringLiteral("settingsBackupKept"),
           bulleted(i18nc("@info", "Left out of a backup, and kept as they are when restoring:"), SettingsBackup::keptData()));
    notice(QStringLiteral("settingsBackupShared"),
           bulleted(i18nc("@info", "Shared with KDE or other applications, so neither backed up nor restored:"), SettingsBackup::sharedData()));
    notice(QStringLiteral("settingsBackupResetNotice"),
           i18nc("@info",
                 "Defaults shows the default settings of a tab or of every page until you apply them; saved lists such as workspaces, "
                 "searches and commands stay as they are. Restore Default Toolbars… on Interface › Toolbars and Reset All Shortcuts… on "
                 "Keyboard › Shortcuts reset the toolbars and shortcuts."));
    notice(QStringLiteral("settingsBackupWorkspacesNotice"), i18nc("@info", "Export or import individual workspace profiles under Workspaces, Portability."));
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspacePortabilityPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("workspacePortabilityPage"));
    auto *layout = new QVBoxLayout(page);
    auto *description = new QLabel(i18nc("@info",
                                         "Export selected workspace profiles to a settings backup archive, or import selected profiles from one. "
                                         "Before importing, review which profiles share a name or identity with existing workspaces and choose "
                                         "whether to replace or keep them. Profiles exclude credentials and secrets in remote locations; "
                                         "importing changes workspace settings only and never runs commands or modifies managed files."),
                                   page);
    description->setWordWrap(true);
    layout->addWidget(description);
    auto *exportWorkspaces = new QPushButton(i18nc("@action:button", "Export Workspace Profiles…"), page);
    exportWorkspaces->setObjectName(QStringLiteral("exportWorkspaceProfiles"));
    connect(exportWorkspaces, &QPushButton::clicked, this, &SettingsDialog::exportWorkspaceProfiles);
    layout->addWidget(exportWorkspaces);

    auto *importWorkspaces = new QPushButton(i18nc("@action:button", "Import Workspace Profiles…"), page);
    importWorkspaces->setObjectName(QStringLiteral("importWorkspaceProfiles"));
    SettingsEffect::mark(importWorkspaces, SettingsEffect::Kind::Immediate);
    connect(importWorkspaces, &QPushButton::clicked, this, &SettingsDialog::importWorkspaceProfiles);
    layout->addWidget(importWorkspaces);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceManagementPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *description =
        new QLabel(i18nc("@info",
                         "Create, switch, rename, duplicate and delete workspaces, and manage their full names, short labels and assigned locations, in the "
                         "workspace manager. Each location belongs to at most one workspace; unassigned locations stay available in every workspace. "
                         "Duplicating a workspace copies its layout without reassigning locations. Deleting a workspace asks for confirmation and keeps "
                         "its files and locations."),
                   page);
    description->setWordWrap(true);
    layout->addWidget(description);
    auto *security = new QLabel(i18nc("@info",
                                      "Workspace configuration is stored locally in your Plasma Opus settings without credentials. Workspaces organize "
                                      "what is shown; they are not a security boundary and do not restrict access to files."),
                                page);
    security->setObjectName(QStringLiteral("workspaceSecurityNotice"));
    security->setWordWrap(true);
    layout->addWidget(security);
    m_workspaceSummary = new QListWidget(page);
    m_workspaceSummary->setObjectName(QStringLiteral("workspaceSummary"));
    m_workspaceSummary->setAccessibleName(i18nc("@label", "Workspaces"));
    m_workspaceSummary->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(m_workspaceSummary);
    auto *manage = new QPushButton(i18nc("@action:button", "Manage Workspaces…"), page);
    manage->setObjectName(QStringLiteral("manageWorkspaces"));
    SettingsEffect::mark(manage, SettingsEffect::Kind::Manager);
    connect(manage, &QPushButton::clicked, this, &SettingsDialog::manageWorkspacesRequested);
    layout->addWidget(manage, 0, Qt::AlignLeft);
    return page;
}

QWidget *SettingsDialog::createWorkspaceStartupPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    m_startupWorkspace = bound(new StartupWorkspaceCombo, QStringLiteral("StartupWorkspace"), "workspace");
    form->addRow(i18nc("@label:listbox", "Startup workspace:"), m_startupWorkspace);
    layout->addLayout(form);
    auto *notice = new QLabel(i18nc("@info",
                                    "The startup workspace becomes active when Plasma Opus starts. Its saved layout is not applied, so the startup "
                                    "folder and session choices under Interface still decide which folders and tabs open. Switch workspaces to "
                                    "restore a saved layout."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceSearchPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(checkBox(QStringLiteral("WorkspaceSearchByDefault"), i18nc("@option:check", "Limit new searches to the active workspace's locations")));
    auto *notice = new QLabel(i18nc("@info",
                                    "Applies when the active workspace includes search scope in its behaviors. Clear the option in the search "
                                    "window at any time to search the current folder or indexed locations outside the workspace. Other search "
                                    "defaults are under Tools, Search."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceLayoutsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *restore = new QGroupBox(i18nc("@title:group", "Restore When Switching Workspaces"), page);
    auto *restoreLayout = new QVBoxLayout(restore);
    restoreLayout->addWidget(checkBox(QStringLiteral("WorkspaceRestorePaneArrangement"),
                                      i18nc("@option:check", "Pane arrangement: single or dual panes, stacking, sizes and second-pane placement")));
    auto *views = checkBox(QStringLiteral("WorkspaceRestoreViews"), i18nc("@option:check", "Each pane's view mode"));
    views->setToolTip(i18nc("@info:tooltip",
                            "Doesn't include Yazi mode: each pane's Yazi mode and columns have their own workspace behavior, and Yazi Mode › "
                            "Workspace Layouts chooses which of them it restores. Workspaces saved before that behavior existed restore them "
                            "with the view mode, as Yazi Mode › Workspace Layouts allows."));
    restoreLayout->addWidget(views);
    restoreLayout->addWidget(checkBox(QStringLiteral("WorkspaceRestoreToolbars"), i18nc("@option:check", "Main and pane toolbar entries")));
    restoreLayout->addWidget(checkBox(QStringLiteral("WorkspaceRestorePanels"),
                                      i18nc("@option:check", "Panels: dock and toolbar positions, and the preview, editor and terminal panels")));
    layout->addWidget(restore);
    auto *notice = new QLabel(i18nc("@info",
                                    "These options apply to workspaces whose behaviors include layouts. Parts that are not restored keep their "
                                    "current state. Panels are restored only when their integrations are available."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addWidget(checkBox(QStringLiteral("ConfirmWorkspaceLayoutOverwrite"), i18nc("@option:check", "Ask before replacing a workspace's saved layout")));
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceSnapshotsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *restore = new QGroupBox(i18nc("@title:group", "Restore When Switching Workspaces"), page);
    auto *restoreLayout = new QVBoxLayout(restore);
    restoreLayout->addWidget(checkBox(QStringLiteral("WorkspaceRestoreTabs"), i18nc("@option:check", "Each pane's tabs, with their pins, locks and names")));
    restoreLayout->addWidget(
        checkBox(QStringLiteral("WorkspaceRestoreActiveTabs"), i18nc("@option:check", "The current tab of each pane and the active pane")));
    restoreLayout->addWidget(checkBox(QStringLiteral("WorkspaceRestoreFilters"), i18nc("@option:check", "Each pane's name filter")));
    layout->addWidget(restore);
    auto *notice = new QLabel(i18nc("@info",
                                    "These options apply to workspaces whose behaviors include pane and tab restoration. Snapshots are restored "
                                    "only when you switch workspaces; the startup folder and session choices under Interface still decide what "
                                    "opens at startup. Running file transfers continue when you switch."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Ask before switching:"),
                 comboBox(QStringLiteral("ConfirmWorkspaceSwitch"),
                          {i18nc("@item:inlistbox ask before switching workspaces", "Always"),
                           i18nc("@item:inlistbox ask before switching workspaces", "When the current state is not saved in a workspace"),
                           i18nc("@item:inlistbox ask before switching workspaces", "Never")}));
    layout->addLayout(form);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceRecoveryPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(
        checkBox(QStringLiteral("WorkspaceRecoveryPrompt"), i18nc("@option:check", "Offer to retry when locations, providers or panels are unavailable")));
    auto *notice = new QLabel(i18nc("@info",
                                    "When switching workspaces, Plasma Opus lists the folders, remote location providers and panels that cannot be "
                                    "restored, so you can mount a drive or start a service and retry. When the option is cleared, the workspace "
                                    "opens without them and the workspace manager lists them. Workspaces keep their saved references until you save "
                                    "a new layout."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceIndicatorsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Show the workspace selector in:"),
                 comboBox(QStringLiteral("WorkspaceSelectorPlacement"),
                          {i18nc("@item:inlistbox workspace selector placement", "View menu"),
                           i18nc("@item:inlistbox workspace selector placement", "Status bar"),
                           i18nc("@item:inlistbox workspace selector placement", "View menu and status bar")}));
    layout->addLayout(form);
    layout->addWidget(checkBox(QStringLiteral("ShowWorkspaceUnsavedIndicator"),
                               i18nc("@option:check", "Mark the active workspace with * when the window differs from its saved layout")));
    layout->addWidget(checkBox(QStringLiteral("ConfirmWorkspaceLayoutRestore"), i18nc("@option:check", "Ask before returning to the saved workspace layout")));
    auto *notice =
        new QLabel(i18nc("@info",
                         "The selector shows the active workspace. View › Workspaces › Manage Workspaces… always stays available, so workspaces can be "
                         "managed and switched wherever the selector is placed."),
                   page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceLocationBarsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    const QStringList choices{i18nc("@item:inlistbox location bar", "Full breadcrumbs"),
                              i18nc("@item:inlistbox location bar", "Abbreviated breadcrumbs"),
                              i18nc("@item:inlistbox location bar", "Editable full path")};
    form->addRow(i18nc("@label:listbox", "Left or top pane:"), comboBox(QStringLiteral("LeftLocationPresentation"), choices));
    form->addRow(i18nc("@label:listbox", "Right or bottom pane:"), comboBox(QStringLiteral("RightLocationPresentation"), choices));
    layout->addLayout(form);
    auto *notice = new QLabel(i18nc("@info",
                                    "Click the empty area of abbreviated breadcrumbs to edit the full path. "
                                    "Changing a choice applies it to that pane now. The Path button in each pane changes its location bar until "
                                    "the next change, and the session and workspace layouts remember it. Switching to a workspace that includes "
                                    "location presentation in its behaviors restores the location bars saved with its layout."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWorkspaceBehaviorsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("workspaceBehaviorsPage"));
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *mode = comboBox(QStringLiteral("WorkspaceDefaultBehaviorMode"),
                          {i18nc("@item:inlistbox workspace behaviors", "All"),
                           i18nc("@item:inlistbox workspace behaviors", "Selected"),
                           i18nc("@item:inlistbox workspace behaviors", "None")});
    form->addRow(i18nc("@label:listbox", "New workspaces apply:"), mode);
    layout->addLayout(form);
    auto *selected = new QGroupBox(i18nc("@title:group", "Selected Behaviors"), page);
    auto *selectedLayout = new QVBoxLayout(selected);
    selectedLayout->addWidget(checkBox(QStringLiteral("WorkspaceDefaultLocationPresentation"), i18nc("@option:check", "Location presentation")));
    selectedLayout->addWidget(checkBox(QStringLiteral("WorkspaceDefaultSearchScope"), i18nc("@option:check", "Search scope")));
    selectedLayout->addWidget(checkBox(QStringLiteral("WorkspaceDefaultLayout"), i18nc("@option:check", "Window and panel layout")));
    selectedLayout->addWidget(checkBox(QStringLiteral("WorkspaceDefaultPaneTabRestoration"), i18nc("@option:check", "Pane and tab restoration")));
    selectedLayout->addWidget(checkBox(QStringLiteral("WorkspaceDefaultAppearance"), i18nc("@option:check", "Theme profile and appearance")));
    auto *yazi = checkBox(QStringLiteral("WorkspaceDefaultYaziMode"), i18nc("@option:check", "Yazi mode"));
    yazi->setToolTip(i18nc("@info:tooltip",
                           "Restore each pane's Yazi mode and columns when switching. Yazi Mode › Workspace Layouts chooses which of "
                           "them are restored."));
    selectedLayout->addWidget(yazi);
    layout->addWidget(selected);
    const auto updateSelected = [mode, selected] {
        selected->setEnabled(mode->currentIndex() == Settings::EnumWorkspaceDefaultBehaviorMode::Selected);
    };
    connect(mode, &QComboBox::currentIndexChanged, selected, updateSelected);
    explainUnavailable(selected, i18nc("@info:tooltip", "Available when New workspaces apply is Selected"));
    updateSelected();
    auto *notice = new QLabel(i18nc("@info",
                                    "New workspaces start with these behaviors. Duplicated workspaces keep the behaviors of the workspace they "
                                    "copy, and existing workspaces keep their own; change them in the workspace manager. Behaviors that are not "
                                    "applied leave the current state unchanged when switching, and the options under Search, Layouts, Snapshots "
                                    "and Location Bars, and under Yazi Mode › Workspace Layouts, still decide what each applied behavior "
                                    "restores."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

void SettingsDialog::reloadWorkspaces()
{
    if (m_workspaceVaultSettings) {
        m_workspaceVaultSettings->reload();
    }
    if (!m_workspaceSummary || !m_startupWorkspace) {
        return;
    }
    m_workspaceSummary->clear();
    const auto shared = KSharedConfig::openConfig();
    const KConfig config(shared->name(), shared->openFlags(), shared->locationType());
    WorkspaceCatalog::Catalog catalog;
    QString error;
    if (!WorkspaceCatalog::load(config.group(QStringLiteral("Workspaces")), catalog, error)) {
        m_workspaceSummary->addItem(error);
        SettingsScopeNotes::showActive(this, EffectiveAppearance::layer(), QString());
        return;
    }
    if (catalog.workspaces.isEmpty()) {
        m_workspaceSummary->addItem(i18nc("@item:inlistbox", "No workspaces"));
    }
    QString activeName;
    QList<std::pair<QString, QString>> names;
    QMap<QString, int> assigned;
    for (const QString &workspaceId : std::as_const(catalog.locationAssignments)) {
        ++assigned[workspaceId];
    }
    for (const auto &workspace : std::as_const(catalog.workspaces)) {
        QString text = i18ncp("@item:inlistbox workspace name, short label and assigned location count",
                              "%2 (%3): %1 assigned location",
                              "%2 (%3): %1 assigned locations",
                              assigned.value(workspace.id),
                              workspace.name,
                              workspace.shortLabel);
        if (workspace.id == catalog.activeId) {
            text = i18nc("@item:inlistbox active workspace", "%1 — active", text);
            activeName = workspace.name;
        }
        auto *item = new QListWidgetItem(text, m_workspaceSummary);
        item->setData(Qt::UserRole, workspace.id);
        names.append({workspace.id, i18nc("@item:inlistbox workspace name and short label", "%1 (%2)", workspace.name, workspace.shortLabel)});
    }
    m_startupWorkspace->setWorkspaces(names);
    SettingsScopeNotes::showActive(this, EffectiveAppearance::layer(), activeName);
    if (m_activityAssociations) {
        m_activityAssociations->setCatalog(catalog);
    }
    if (m_runnerWorkspaces) {
        m_runnerWorkspaces->setItems(names);
    }
    if (m_desktopWorkspaces) {
        m_desktopWorkspaces->setWorkspaces(names);
    }
    if (m_dropDownWorkspace) {
        m_dropDownWorkspace->setWorkspaces(names);
    }
}

void SettingsDialog::createSettingsBackup()
{
    const QString defaultPath = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(QStringLiteral("opus-settings.tar.gz"));
    QString path = QFileDialog::getSaveFileName(this,
                                                i18nc("@title:window", "Create Settings Backup"),
                                                defaultPath,
                                                i18nc("@item:inlistbox", "Plasma Opus settings backup (*.tar.gz)"));
    if (path.isEmpty()) {
        return;
    }
    if (!ConfirmPrompt::completeSavePath(this, path, QStringLiteral(".tar.gz"))) {
        return;
    }
    const QString error = SettingsBackup::create(path, KSharedConfig::openConfig(), KSharedConfig::openStateConfig());
    if (!error.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Could Not Create Backup"), error);
        return;
    }
    QMessageBox::information(this,
                             i18nc("@title:window", "Backup Created"),
                             i18nc("@info", "The Plasma Opus settings backup was saved to %1.", QDir::toNativeSeparators(path)));
}

void SettingsDialog::restoreSettingsBackup()
{
    const QString path = QFileDialog::getOpenFileName(this,
                                                      i18nc("@title:window", "Restore Settings Backup"),
                                                      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                      i18nc("@item:inlistbox", "Plasma Opus settings backup (*.tar.gz)"));
    if (path.isEmpty()) {
        return;
    }
    previewSettingsRestore(path);
}

void SettingsDialog::setSettingsRestoreHooks(std::function<bool(SettingsRestoreDialog &)> review, std::function<bool()> quit)
{
    m_reviewSettingsRestore = std::move(review);
    m_quitAfterSettingsRestore = std::move(quit);
}

void SettingsDialog::previewSettingsRestore(const QString &path)
{
    SettingsBackup::Preview preview;
    const QString inspectionError = SettingsBackup::inspect(path, &preview, KSharedConfig::openConfig(), KSharedConfig::openStateConfig());
    if (!inspectionError.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Invalid Settings Backup"), inspectionError);
        return;
    }

    SettingsRestoreDialog review(QFileInfo(path).fileName(), preview, changesPending(), this);
    const bool confirmed = m_reviewSettingsRestore ? m_reviewSettingsRestore(review) : review.exec() == QDialog::Accepted;
    if (!confirmed) {
        return;
    }
    const QString error = SettingsBackup::stageRestore(path, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    if (!error.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Could Not Stage Restore"), error);
        return;
    }

    bool quit = false;
    if (m_quitAfterSettingsRestore) {
        quit = m_quitAfterSettingsRestore();
    } else {
        QMessageBox prompt(this);
        prompt.setIcon(QMessageBox::Information);
        prompt.setWindowTitle(i18nc("@title:window", "Restore Staged"));
        prompt.setText(i18nc("@info", "The backup will be applied when Plasma Opus starts again."));
        auto *quitButton = prompt.addButton(i18nc("@action:button", "Quit and Apply on Next Launch"), QMessageBox::AcceptRole);
        prompt.addButton(i18nc("@action:button", "Later"), QMessageBox::RejectRole);
        prompt.exec();
        quit = prompt.clickedButton() == quitButton;
    }
    if (quit) {
        QCoreApplication::quit();
    }
}

void SettingsDialog::exportWorkspaceProfiles()
{
    const auto config = KSharedConfig::openConfig();
    WorkspaceCatalog::Catalog catalog;
    QString error;
    if (!WorkspaceCatalog::load(config->group(QStringLiteral("Workspaces")), catalog, error)) {
        QMessageBox::critical(this, i18nc("@title:window", "Could Not Read Workspaces"), error);
        return;
    }
    if (catalog.workspaces.isEmpty()) {
        QMessageBox::information(this, i18nc("@title:window", "No Workspaces"), i18nc("@info", "Create a workspace before exporting profiles."));
        return;
    }

    QDialog select(this);
    select.setWindowTitle(i18nc("@title:window", "Select Workspace Profiles"));
    auto *layout = new QVBoxLayout(&select);
    auto *profiles = new QListWidget(&select);
    profiles->setSelectionMode(QAbstractItemView::MultiSelection);
    profiles->setAccessibleName(i18nc("@label", "Workspace profiles to export"));
    for (const auto &workspace : catalog.workspaces) {
        auto *item = new QListWidgetItem(i18nc("@item:inlistbox workspace profile", "%1 (%2)", workspace.name, workspace.shortLabel), profiles);
        item->setData(Qt::UserRole, workspace.id);
    }
    layout->addWidget(profiles);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &select);
    connect(buttons, &QDialogButtonBox::accepted, &select, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &select, &QDialog::reject);
    layout->addWidget(buttons);
    if (select.exec() != QDialog::Accepted || profiles->selectedItems().isEmpty()) {
        return;
    }

    QStringList ids;
    for (const QListWidgetItem *item : profiles->selectedItems()) {
        ids.append(item->data(Qt::UserRole).toString());
    }
    const QString defaultPath = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(QStringLiteral("opus-workspaces.tar.gz"));
    QString path = QFileDialog::getSaveFileName(this,
                                                i18nc("@title:window", "Export Workspace Profiles"),
                                                defaultPath,
                                                i18nc("@item:inlistbox", "Plasma Opus settings backup (*.tar.gz)"));
    if (path.isEmpty()) {
        return;
    }
    if (!ConfirmPrompt::completeSavePath(this, path, QStringLiteral(".tar.gz"))) {
        return;
    }
    error = SettingsBackup::createWorkspaceProfiles(path, config, KSharedConfig::openStateConfig(), ids);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Could Not Export Workspace Profiles"), error);
        return;
    }
    QMessageBox::information(this,
                             i18nc("@title:window", "Workspace Profiles Exported"),
                             i18nc("@info", "The selected workspace profiles were saved to %1.", QDir::toNativeSeparators(path)));
}

void SettingsDialog::importWorkspaceProfiles()
{
    const QString path = QFileDialog::getOpenFileName(this,
                                                      i18nc("@title:window", "Import Workspace Profiles"),
                                                      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                      i18nc("@item:inlistbox", "Plasma Opus settings backup (*.tar.gz)"));
    if (path.isEmpty()) {
        return;
    }
    const auto config = KSharedConfig::openConfig();
    SettingsBackup::WorkspaceProfilesPreview preview;
    QString error = SettingsBackup::inspectWorkspaceProfiles(path, config, &preview);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Invalid Workspace Export"), error);
        return;
    }
    if (preview.profiles.isEmpty()) {
        QMessageBox::information(this, i18nc("@title:window", "No Workspace Profiles"), i18nc("@info", "The backup contains no workspace profiles."));
        return;
    }
    QDialog select(this);
    select.setObjectName(QStringLiteral("workspaceImportSelection"));
    select.setWindowTitle(i18nc("@title:window", "Preview Workspace Import"));
    auto *layout = new QVBoxLayout(&select);
    auto *intro = new QLabel(i18nc("@info",
                                   "Choose the workspace profiles to import. Profiles marked as conflicts share a name or identity with an "
                                   "existing workspace. Replacing keeps the current workspace identity when possible; keeping existing "
                                   "workspaces skips conflicting profiles. Import changes workspace settings only; it does not run commands "
                                   "or modify managed files."),
                             &select);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    auto *profiles = new QListWidget(&select);
    profiles->setObjectName(QStringLiteral("workspaceImportProfiles"));
    profiles->setAccessibleName(i18nc("@label", "Workspace profiles to import"));
    for (int i = 0; i < preview.profiles.size(); ++i) {
        const bool conflict = preview.conflictIds.contains(preview.ids.at(i));
        auto *item =
            new QListWidgetItem(conflict ? i18nc("@item:inlistbox workspace profile", "%1 (conflict)", preview.profiles.at(i)) : preview.profiles.at(i),
                                profiles);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
        item->setData(Qt::UserRole, preview.ids.at(i));
    }
    layout->addWidget(profiles);
    auto *buttons = new QDialogButtonBox(&select);
    auto *replace = buttons->addButton(i18nc("@action:button", "Replace Conflicts"), QDialogButtonBox::AcceptRole);
    auto *keep = buttons->addButton(i18nc("@action:button", "Keep Existing"), QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    replace->setObjectName(QStringLiteral("workspaceImportReplace"));
    keep->setObjectName(QStringLiteral("workspaceImportKeep"));
    QAbstractButton *chosen = nullptr;
    connect(buttons, &QDialogButtonBox::clicked, &select, [&chosen, &select, buttons](QAbstractButton *button) {
        if (buttons->buttonRole(button) == QDialogButtonBox::AcceptRole) {
            chosen = button;
            select.accept();
        } else {
            select.reject();
        }
    });
    const auto updateButtons = [profiles, replace, keep] {
        bool any = false;
        for (int i = 0; i < profiles->count(); ++i) {
            any = any || profiles->item(i)->checkState() == Qt::Checked;
        }
        replace->setEnabled(any);
        keep->setEnabled(any);
    };
    connect(profiles, &QListWidget::itemChanged, &select, updateButtons);
    layout->addWidget(buttons);
    if (select.exec() != QDialog::Accepted || !chosen) {
        return;
    }
    QStringList ids;
    for (int i = 0; i < profiles->count(); ++i) {
        if (profiles->item(i)->checkState() == Qt::Checked) {
            ids.append(profiles->item(i)->data(Qt::UserRole).toString());
        }
    }
    QStringList imported;
    error = SettingsBackup::importWorkspaceProfiles(path, config, chosen == replace, &imported, &ids);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, i18nc("@title:window", "Could Not Import Workspace Profiles"), error);
        return;
    }
    QMessageBox::information(this,
                             i18nc("@title:window", "Workspace Profiles Imported"),
                             imported.isEmpty() ? i18nc("@info", "No profiles were imported because existing profiles were kept.")
                                                : i18nc("@info", "Imported profiles:\n%1", imported.join(QLatin1Char('\n'))));
}
