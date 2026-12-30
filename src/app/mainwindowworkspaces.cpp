// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: workspaces, their layouts and appearance, and Activity associations.

#include "mainwindow.h"

#include "activitycontroller.h"
#include "combinedpanel.h"
#include "editorpanel.h"
#include "effectiveappearance.h"
#include "favoritesmodel.h"
#include "folderview.h"
#include "kwinintegration.h"
#include "layoutregions.h"
#include "mainwindowinternal.h"
#include "pane.h"
#include "previewpanel.h"
#include "searchwidget.h"
#include "session.h"
#include "settings.h"
#include "settingsdialog.h"
#include "terminalpanel.h"
#include "themeprofiles.h"
#include "toolbarcustomizer.h"
#include "windowfit.h"
#include "workspaceappearance.h"
#include "workspacedialog.h"
#include "workspacelocations.h"

#include <KActionCollection>
#include <KEditToolBar>
#include <KFilePlacesView>
#include <KLocalizedString>
#include <KProtocolInfo>
#include <KSelectAction>
#include <KSharedConfig>
#include <KToggleAction>

#include <QDir>
#include <QDockWidget>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QMessageBox>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>

using MainWindowInternal::AppearancePreview;
using MainWindowInternal::appearancePreview;
using MainWindowInternal::editorDocked;

void MainWindow::showWorkspaces()
{
    if (auto *existing = findChild<WorkspaceDialog *>(QStringLiteral("workspaceDialog"))) {
        existing->raise();
        existing->activateWindow();
        return;
    }
    reloadWorkspaceCatalog();
    auto *dialog = new WorkspaceDialog(
        m_workspaceConfig->group(QStringLiteral("Workspaces")),
        [this](WorkspaceCatalog::Layout &layout, QString &error) {
            return captureWorkspaceLayout(layout, error);
        },
        [this](const WorkspaceCatalog::Layout &layout, QString &error) {
            return applyWorkspaceLayout(layout, error);
        },
        m_currentWorkspaceId,
        this,
        m_workspaceLocations);
    connect(dialog, &WorkspaceDialog::catalogChanged, this, &MainWindow::reloadWorkspaceCatalog);
    dialog->setAvailabilityCheck([this](const WorkspaceCatalog::Layout &layout) {
        QStringList unavailable;
        QString error;
        workspaceLayoutAvailable(layout, unavailable, error);
        return unavailable;
    });
    connect(this, &MainWindow::workspaceCatalogChanged, dialog, &WorkspaceDialog::refreshCatalog);
    dialog->setAppearancePreview([this](const WorkspaceCatalog::Appearance *appearance) {
        previewWorkspaceAppearance(appearance);
    });
    connect(dialog, &WorkspaceDialog::currentWorkspaceChanged, this, [this](const QString &id) {
        if (!m_applyingActivity) {
            m_activityBehaviors.reset();
            m_activityBehaviorsWorkspaceId.clear();
        }
        m_currentWorkspaceId = id;
        refreshWorkspaceLocations();
        mountRemoteProfilesForWorkspace(id);
        const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [&id](const auto &entry) {
            return entry.id == id;
        });
        if (workspace != m_workspaceCatalog.workspaces.cend() && workspaceBehaviors(*workspace).applies(workspaceBehaviors(*workspace).layout)) {
            m_kwin->restoreWorkspace(id);
        }
    });
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModal(true);
    dialog->show();
}

void MainWindow::selectWorkspace(int index, bool confirmed, const std::optional<WorkspaceCatalog::BehaviorSelection> &behaviors)
{
    if (index < 0 || index >= m_workspaceCatalog.workspaces.size()) {
        return;
    }
    const QString id = m_workspaceCatalog.workspaces.at(index).id;
    showWorkspaces();
    auto *dialog = findChild<WorkspaceDialog *>(QStringLiteral("workspaceDialog"));
    if (!dialog) {
        return;
    }
    dialog->selectWorkspace(id);
    dialog->activateSelectedWorkspace(confirmed, behaviors);
    refreshWorkspaceSelector();
}

WorkspaceCatalog::BehaviorSelection MainWindow::workspaceBehaviors(const WorkspaceCatalog::Workspace &workspace) const
{
    return m_activityBehaviors && m_activityBehaviorsWorkspaceId == workspace.id ? *m_activityBehaviors : workspace.behaviorSelection;
}

ActivityController *MainWindow::activityController() const
{
    return m_activityController;
}

void MainWindow::showActivityAssociations()
{
    showSettings();
    if (auto *dialog = qobject_cast<SettingsDialog *>(KConfigDialog::exists(QLatin1String(SettingsDialog::Name)))) {
        dialog->showActivitiesPage();
    }
}

void MainWindow::applyActivityPlan(const ActivityAssociations::Plan &plan)
{
    if (!plan.workspaceId.isEmpty()) {
        reloadWorkspaceCatalog();
        const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [&plan](const auto &entry) {
            return entry.id == plan.workspaceId;
        });
        if (workspace == m_workspaceCatalog.workspaces.cend()) {
            statusBar()->showMessage(i18nc("@info:status", "The associated workspace no longer exists."), 5000);
        } else {
            const auto previousBehaviors = m_activityBehaviors;
            const QString previousWorkspaceId = m_activityBehaviorsWorkspaceId;
            m_activityBehaviors = plan.behaviors;
            m_activityBehaviorsWorkspaceId = plan.workspaceId;
            m_applyingActivity = true;
            selectWorkspace(int(std::distance(m_workspaceCatalog.workspaces.cbegin(), workspace)), false, plan.behaviors);
            m_applyingActivity = false;
            if (m_currentWorkspaceId != plan.workspaceId) {
                // The switch was cancelled or failed; keep what applied before.
                m_activityBehaviors = previousBehaviors;
                m_activityBehaviorsWorkspaceId = previousWorkspaceId;
            }
            applyWorkspaceAppearance();
        }
    }
    if (plan.primaryFolder.isValid()) {
        m_left->openInNewTab(plan.primaryFolder, true);
    }
    if (plan.secondaryFolder.isValid()) {
        m_right->openInNewTab(plan.secondaryFolder, true);
    }
}

void MainWindow::openWorkspace(const QString &id)
{
    reloadWorkspaceCatalog();
    const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [&id](const auto &entry) {
        return entry.id == id;
    });
    if (workspace == m_workspaceCatalog.workspaces.cend()) {
        statusBar()->showMessage(i18nc("@info:status", "The requested workspace no longer exists."), 5000);
        return;
    }
    selectWorkspace(int(std::distance(m_workspaceCatalog.workspaces.cbegin(), workspace)));
}

void MainWindow::restoreActiveWorkspaceLayout()
{
    const auto it = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [this](const auto &workspace) {
        return workspace.id == m_currentWorkspaceId;
    });
    if (it == m_workspaceCatalog.workspaces.cend()) {
        return;
    }
    if (Settings::confirmWorkspaceLayoutRestore()
        && QMessageBox::question(this,
                                 i18nc("@title:window", "Restore Saved Workspace Layout"),
                                 i18nc("@info",
                                       "Return to the saved layout of %1? Changes to the layout, panes and tabs since it was saved will be "
                                       "replaced. Running file transfers continue.",
                                       it->name),
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No)
            != QMessageBox::Yes) {
        return;
    }
    selectWorkspace(int(std::distance(m_workspaceCatalog.workspaces.cbegin(), it)), true);
}

void MainWindow::applyWorkspaceSelectorPlacement()
{
    const auto placement = Settings::workspaceSelectorPlacement();
    m_workspaceSelectorAction->setVisible(placement != Settings::EnumWorkspaceSelectorPlacement::StatusBar);
    m_workspaceStatusButton->setVisible(placement != Settings::EnumWorkspaceSelectorPlacement::ViewMenu);
}

void MainWindow::applyLocationPresentationDefaults()
{
    m_left->setDefaultLocationPresentation(static_cast<Pane::LocationPresentation>(Settings::leftLocationPresentation()));
    m_right->setDefaultLocationPresentation(static_cast<Pane::LocationPresentation>(Settings::rightLocationPresentation()));
}

void MainWindow::refreshWorkspaceSelector()
{
    if (!m_workspaceSelectorAction) {
        return;
    }
    QStringList items;
    int currentIndex = -1;
    const WorkspaceCatalog::Workspace *current = nullptr;
    for (int i = 0; i < m_workspaceCatalog.workspaces.size(); ++i) {
        const auto &workspace = m_workspaceCatalog.workspaces.at(i);
        items.append(i18nc("@item:inmenu workspace name and short label", "%1 (%2)", workspace.name, workspace.shortLabel));
        if (workspace.id == m_currentWorkspaceId) {
            currentIndex = i;
            current = &workspace;
        }
    }
    m_workspaceSelectorAction->setItems(items);
    m_workspaceSelectorAction->setEnabled(!items.isEmpty());
    bool modified = current && !current->layout;
    if (current && current->layout && Settings::showWorkspaceUnsavedIndicator()) {
        WorkspaceCatalog::Layout layout;
        QString error;
        modified = !captureWorkspaceLayout(layout, error) || layout != *current->layout;
    }
    modified = modified && Settings::showWorkspaceUnsavedIndicator();
    if (current) {
        m_workspaceSelectorAction->setText(i18nc("@action active workspace", "Workspace: %1%2", current->name, modified ? QStringLiteral(" *") : QString()));
        m_workspaceSelectorAction->setCurrentItem(currentIndex);
    } else {
        m_workspaceSelectorAction->setText(i18nc("@action no active workspace", "Workspace: None"));
    }
    if (m_workspaceStatusButton) {
        m_workspaceStatusButton->setText(m_workspaceSelectorAction->text());
        m_workspaceStatusButton->setToolTip(modified ? i18nc("@info:tooltip", "The current layout, panes or tabs differ from the workspace's saved layout.")
                                                     : QString());
    }
    if (QAction *restore = actionCollection()->action(QStringLiteral("restore_workspace_layout"))) {
        restore->setEnabled(current && current->layout.has_value());
    }
}

void MainWindow::scheduleWorkspaceSelectorRefresh()
{
    if (m_workspaceIndicatorTimer) {
        m_workspaceIndicatorTimer->start();
    }
}

void MainWindow::reloadWorkspaceCatalog()
{
    if (m_workspaceConfig->isDirty()) {
        statusBar()->showMessage(i18nc("@info", "Workspace changes cannot be refreshed while configuration changes are pending."));
        return;
    }
    m_workspaceConfig->reparseConfiguration();
    WorkspaceCatalog::Catalog catalog;
    QString error;
    if (!WorkspaceCatalog::load(m_workspaceConfig->group(QStringLiteral("Workspaces")), catalog, error)) {
        statusBar()->showMessage(error);
        return;
    }
    m_workspaceCatalog = catalog;
    m_currentWorkspaceId = catalog.activeId;
    refreshWorkspaceLocations();
    Q_EMIT workspaceCatalogChanged();
}

void MainWindow::updateWorkspaceAppearanceLayer()
{
    const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [this](const auto &entry) {
        return entry.id == m_currentWorkspaceId;
    });
    const WorkspaceCatalog::Workspace *current = workspace != m_workspaceCatalog.workspaces.cend() ? &*workspace : nullptr;
    m_appearanceWorkspaceId = m_currentWorkspaceId;
    m_workspaceAppearance = current ? current->appearance : WorkspaceCatalog::Appearance{};
    std::optional<WorkspaceCatalog::Workspace> effective;
    if (current) {
        effective = *current;
        effective->behaviorSelection = workspaceBehaviors(*current);
    }
    m_workspaceAppearanceApplies = effective && effective->behaviorSelection.applies(effective->behaviorSelection.appearance);
    const QList<ThemeProfiles::Profile> profiles =
        ThemeProfiles::load(Settings::self(), KSharedConfig::openConfig()->group(QLatin1String(ThemeProfiles::Group)));
    const WorkspaceAppearance::Resolved resolved = WorkspaceAppearance::resolve(Settings::self(), effective ? &*effective : nullptr, profiles);
    AppearancePreview &preview = appearancePreview();
    if (preview.appearance && !preview.owner) {
        preview.appearance.reset();
    }
    // A preview stays in every window, also when settings are applied, until it is reverted.
    EffectiveAppearance::setLayer(preview.appearance ? WorkspaceAppearance::resolve(Settings::self(), *preview.appearance, profiles).values : resolved.values);
    if (resolved.problems != m_workspaceAppearanceProblems) {
        m_workspaceAppearanceProblems = resolved.problems;
        if (current && !resolved.problems.isEmpty()) {
            statusBar()->showMessage(i18nc("@info:status %1 is a workspace name, %2 a list of themes, fonts or options",
                                           "Some appearance attached to %1 is unavailable and was skipped: %2. It applies again once available.",
                                           current->name,
                                           resolved.problems.join(i18nc("@item list separator", ", "))));
        }
    }
}

void MainWindow::applyWorkspaceAppearance()
{
    const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [this](const auto &entry) {
        return entry.id == m_currentWorkspaceId;
    });
    const bool found = workspace != m_workspaceCatalog.workspaces.cend();
    const bool switched = m_appearanceWorkspaceId != m_currentWorkspaceId;
    if (!switched && (found ? workspace->appearance : WorkspaceCatalog::Appearance{}) == m_workspaceAppearance
        && (found && workspaceBehaviors(*workspace).applies(workspaceBehaviors(*workspace).appearance)) == m_workspaceAppearanceApplies) {
        return;
    }
    updateWorkspaceAppearanceLayer();
    applyAppearanceLayer();
    const QVariantMap &layer = EffectiveAppearance::layer();
    // The workspace's view mode, such as Card view, replaces the restored one when switching to it.
    if (switched && layer.contains(QStringLiteral("DefaultViewMode"))) {
        const auto mode = static_cast<FolderView::ViewMode>(qBound(0, int(EffectiveAppearance::defaultViewMode()), int(FolderView::ViewMode::Cards)));
        for (Pane *pane : {m_left, m_right}) {
            pane->view()->setViewMode(mode);
        }
    }
}

void MainWindow::applyAppearanceLayer()
{
    const QVariantMap layer = EffectiveAppearance::layer();
    if (layer == m_appliedAppearanceLayer) {
        return;
    }
    m_appliedAppearanceLayer = layer;
    applyAppearance();
    applyPaneBackgrounds();
    for (Pane *pane : {m_left, m_right}) {
        pane->reloadTabSettings();
        pane->view()->reloadListingSettings();
    }
    applyBarMargins();
}

void MainWindow::previewWorkspaceAppearance(const WorkspaceCatalog::Appearance *appearance)
{
    AppearancePreview &preview = appearancePreview();
    if (appearance) {
        preview.appearance = *appearance;
        preview.owner = this;
    } else if (preview.owner == this || !preview.owner) {
        preview.appearance.reset();
        preview.owner.clear();
    }
    // The appearance layer is shared, so every window shows the preview (#687).
    const QList<KMainWindow *> windows = KMainWindow::memberList();
    for (KMainWindow *member : windows) {
        if (auto *window = qobject_cast<MainWindow *>(member)) {
            window->updateWorkspaceAppearanceLayer();
            window->applyAppearanceLayer();
        }
    }
    if (!windows.contains(this)) {
        updateWorkspaceAppearanceLayer();
        applyAppearanceLayer();
    }
}

void MainWindow::refreshWorkspaceLocations()
{
    applyWorkspaceAppearance();
    m_combinedPanel->setWorkspaceState(m_workspaceCatalog, m_currentWorkspaceId);
    const auto dialogs = findChildren<SearchWidget *>();
    for (SearchWidget *dialog : dialogs) {
        dialog->refreshWorkspaceScope();
    }
    for (int row = 0; row < m_placesModel->rowCount(); ++row) {
        const QModelIndex index = m_placesModel->index(row, 0);
        if (!m_workspaceLocations->isSavedPlace(index)) {
            continue;
        }
        const bool nativeVisible = m_placesView->allPlacesShown() || !m_placesModel->isHidden(index);
        const bool workspaceVisible = m_workspaceLocations->isVisible(m_placesModel->url(index), m_workspaceCatalog, m_currentWorkspaceId);
        m_placesView->setRowHidden(row, !nativeVisible || !workspaceVisible);
    }
    EditorPanel::setWorkspaceVaultState(workspaceVault());
    scheduleWorkspaceSelectorRefresh();
}

EditorPanel::WorkspaceVault MainWindow::workspaceVault() const
{
    const auto workspace = std::find_if(m_workspaceCatalog.workspaces.cbegin(), m_workspaceCatalog.workspaces.cend(), [this](const auto &entry) {
        return entry.id == m_currentWorkspaceId;
    });
    if (workspace == m_workspaceCatalog.workspaces.cend() || workspace->vaultLocationId.isEmpty() || !workspace->vaultEnabled) {
        return {};
    }
    EditorPanel::WorkspaceVault vault;
    vault.root = m_workspaceLocations->vaultFolder(workspace->vaultLocationId, &vault.unavailable);
    vault.options = workspace->vaultOptions;
    return vault;
}

void MainWindow::watchWorkspaceCatalog()
{
    m_workspaceConfigPath = m_workspaceConfig->name();
    if (QDir::isRelativePath(m_workspaceConfigPath)) {
        m_workspaceConfigPath = QDir(QStandardPaths::writableLocation(m_workspaceConfig->locationType())).filePath(m_workspaceConfigPath);
    }
    const QString directory = QFileInfo(m_workspaceConfigPath).absolutePath();
    m_workspaceWatcher = new QFileSystemWatcher(this);
    if (!QDir().mkpath(directory) || !m_workspaceWatcher->addPath(directory)) {
        statusBar()->showMessage(i18nc("@info", "The workspace configuration directory cannot be monitored for external changes."));
        return;
    }
    if (QFileInfo::exists(m_workspaceConfigPath)) {
        m_workspaceWatcher->addPath(m_workspaceConfigPath);
    }
    m_workspaceConfigModified = QFileInfo(m_workspaceConfigPath).lastModified().toMSecsSinceEpoch();
    const auto changed = [this] {
        QTimer::singleShot(0, this, [this] {
            if (QFileInfo::exists(m_workspaceConfigPath) && !m_workspaceWatcher->files().contains(m_workspaceConfigPath)) {
                if (!m_workspaceWatcher->addPath(m_workspaceConfigPath)) {
                    statusBar()->showMessage(i18nc("@info", "The workspace configuration cannot be monitored for external changes."));
                }
            }
            const QFileInfo configFile(m_workspaceConfigPath);
            if (!configFile.exists() || configFile.lastModified().toMSecsSinceEpoch() == m_workspaceConfigModified) {
                return;
            }
            m_workspaceConfigModified = configFile.lastModified().toMSecsSinceEpoch();
            QString error;
            if (!m_favorites->reload(error)) {
                statusBar()->showMessage(error);
            }
            reloadWorkspaceCatalog();
        });
    };
    connect(m_workspaceWatcher, &QFileSystemWatcher::fileChanged, this, changed);
    connect(m_workspaceWatcher, &QFileSystemWatcher::directoryChanged, this, changed);
}

bool MainWindow::captureWorkspaceLayout(WorkspaceCatalog::Layout &layout, QString &error) const
{
    if (actionCollection()->action(QStringLiteral("customize_main_toolbar"))->isChecked() || findChild<KEditToolBar *>()) {
        error = i18nc("@info", "Finish customizing the toolbar before saving or switching workspace layouts.");
        return false;
    }
    if (m_terminalPanelAction->isChecked() && !m_terminalPanel->hasSessions()) {
        error = i18nc("@info", "The terminal has no available session. Hide it or start a session before saving or switching workspace layouts.");
        return false;
    }
    for (const auto &dock : m_metadataDocks) {
        if (dock) {
            error = i18nc("@info", "Close the metadata editors before saving or switching workspace layouts.");
            return false;
        }
    }
    WorkspaceCatalog::Presentation presentation;
    presentation.panePlacement = m_rightWindow ? WorkspaceCatalog::PanePlacement::Window
        : m_secondPaneInTab                    ? WorkspaceCatalog::PanePlacement::Tab
                                               : WorkspaceCatalog::PanePlacement::Split;
    presentation.panelLayout = m_panelLayout == PanelLayout::Combined ? WorkspaceCatalog::PanelLayout::Combined : WorkspaceCatalog::PanelLayout::Separate;
    presentation.previewPlacement = static_cast<WorkspaceCatalog::PreviewPlacement>(m_previewPlacement);
    presentation.editorPlacement = static_cast<WorkspaceCatalog::EditorPlacement>(m_editorPlacement);
    presentation.terminalPlacement =
        m_workspaceSplitter->orientation() == Qt::Horizontal ? WorkspaceCatalog::TerminalPlacement::Right : WorkspaceCatalog::TerminalPlacement::Below;
    if (m_rightWindow) {
        presentation.detachedPaneGeometry = WindowFit::geometryToSave(m_rightWindowRequestedGeometry, m_rightWindowAppliedGeometry, m_rightWindow->geometry());
    }
    presentation.toolbarActions = m_toolbarCustomizer->toolbarConfiguration();
    presentation.paneToolbars.insert(QStringLiteral("Left"), {m_left->toolbarActions(), m_left->visibleToolbarActions(), m_left->hiddenToolbarActions()});
    presentation.paneToolbars.insert(QStringLiteral("Right"), {m_right->toolbarActions(), m_right->visibleToolbarActions(), m_right->hiddenToolbarActions()});
    presentation.previewVisible = m_previewPanelAction->isChecked();
    presentation.terminalVisible = m_terminalPanelAction->isChecked();
    presentation.editorPresent = m_editor;
    if (m_editor) {
        presentation.editorVisible = m_editorPlacement == EditorPanel::Placement::Panel ? !m_editor->isHidden()
            : editorDocked(m_editorPlacement)                                           ? !m_editorDock->isHidden()
                                                                                        : !m_editorWindow->isHidden();
    }
    const auto recordNames = [&presentation](const auto &widgets) {
        for (const auto *widget : widgets) {
            const QString name = widget->objectName();
            if (name.isEmpty() || presentation.windowObjects.contains(name)) {
                return false;
            }
            presentation.windowObjects.append(name);
        }
        return true;
    };
    if (!recordNames(findChildren<QDockWidget *>(QString(), Qt::FindDirectChildrenOnly))
        || !recordNames(findChildren<QToolBar *>(QString(), Qt::FindDirectChildrenOnly))) {
        error = i18nc("@info", "The window contains unnamed or duplicate layout components and cannot be saved.");
        return false;
    }
    WindowSession session;
    session.left = m_left->saveState();
    session.right = m_right->saveState();
    session.activePane = activePane() == m_right ? 1 : 0;
    session.dual = m_dualLayoutAction->isChecked();
    session.stacked = isStackedLayout();
    layout = {saveState(), m_splitter->sizes(), m_workspaceSplitter->sizes(), session.dual, session.stacked, presentation, session};
    error.clear();
    return true;
}

bool MainWindow::applyWorkspaceLayout(const WorkspaceCatalog::Layout &layout, QString &error)
{
    WorkspaceCatalog::Layout previous;
    if (!captureWorkspaceLayout(previous, error)) {
        return false;
    }
    bool changed = false;
    if (restoreWorkspaceLayout(layout, error, changed)) {
        return true;
    }
    if (!changed) {
        return false;
    }
    QString rollbackError;
    if (!restoreWorkspaceLayout(previous, rollbackError, changed) || !rollbackError.isEmpty()) {
        error = i18nc("@info", "%1 The previous layout could not be restored: %2", error, rollbackError);
    }
    return false;
}

bool MainWindow::workspaceLayoutAvailable(const WorkspaceCatalog::Layout &layout, QStringList &unavailable, QString &error) const
{
    if (!layout.presentation || !layout.session || layout.windowState.isEmpty()) {
        error = i18nc("@info", "This workspace has an older or incomplete layout. Save a new layout before switching to it.");
        return false;
    }
    const auto &p = *layout.presentation;
    for (const PaneSession *pane : {&layout.session->left, &layout.session->right}) {
        for (const QUrl &url : pane->tabs) {
            if (url.isLocalFile() && !QFileInfo::exists(url.toLocalFile())) {
                unavailable.append(url.toDisplayString(QUrl::PreferLocalFile));
            } else if (!url.isLocalFile() && !KProtocolInfo::isKnownProtocol(url)) {
                unavailable.append(
                    i18nc("@item unavailable location provider and location", "%1 (no %2 provider)", url.toDisplayString(QUrl::RemovePassword), url.scheme()));
            }
        }
    }
    const bool editorEmbedded =
        p.editorVisible && p.editorPlacement != WorkspaceCatalog::EditorPlacement::Maximized && p.editorPlacement != WorkspaceCatalog::EditorPlacement::Window;
    if (m_linkedPanesAction->isChecked()
        && (!layout.dual || p.panePlacement != WorkspaceCatalog::PanePlacement::Split
            || (p.previewVisible && p.previewPlacement == WorkspaceCatalog::PreviewPlacement::Pane && !editorEmbedded && !p.terminalVisible))) {
        error = i18nc("@info", "Unlink pane navigation before applying this workspace layout.");
        return false;
    }
    if (p.terminalVisible && !m_terminalPanel->hasSessions()) {
        error = i18nc("@info", "This workspace requires a terminal session. Open the terminal and try again.");
        return false;
    }
    for (const QString &name : p.windowObjects) {
        if (name == QLatin1String("editorDock") && p.editorPresent) {
            continue;
        }
        if (!findChild<QDockWidget *>(name, Qt::FindDirectChildrenOnly) && !findChild<QToolBar *>(name, Qt::FindDirectChildrenOnly)) {
            unavailable.append(name);
        }
    }
    return true;
}

void MainWindow::restoreWorkspacePanePlacement(WorkspaceCatalog::PanePlacement placement)
{
    if (placement == WorkspaceCatalog::PanePlacement::Tab) {
        moveSecondPaneToTab();
    } else if (placement == WorkspaceCatalog::PanePlacement::Window) {
        popOutSecondPane();
    } else {
        moveSecondPaneToDual();
    }
}

void MainWindow::restoreWorkspaceEditor(const WorkspaceCatalog::Presentation &presentation)
{
    if (presentation.editorPresent && !m_editor) {
        setupEditor();
    }
    if (!m_editor) {
        return;
    }
    setEditorPlacement(presentation.editorPresent ? static_cast<EditorPanel::Placement>(presentation.editorPlacement) : EditorPanel::Placement::Below);
    if (!presentation.editorVisible) {
        m_editor->hide();
        m_editorDock->hide();
        m_editorWindow->hide();
    }
}

bool MainWindow::restoreWorkspaceLayout(const WorkspaceCatalog::Layout &layout, QString &error, bool &changed)
{
    changed = false;
    QStringList unavailable;
    if (!workspaceLayoutAvailable(layout, unavailable, error)) {
        return false;
    }
    const auto &p = *layout.presentation;
    Pane *const active = activePane();
    const auto rightViewMode = m_right->view()->viewMode();
    const QScopedValueRollback<bool> movingPreview(m_movingPreview, true);
    const QScopedValueRollback<bool> movingEditor(m_movingEditor, true);
    const QSignalBlocker terminalSignals(m_terminalPanelAction);
    const QSignalBlocker linkedSignals(m_linkedPanesAction);
    const bool linked = m_linkedPanesAction->isChecked();
    const auto restoreLinked = qScopeGuard([this, linked] {
        m_linkedPanesAction->setChecked(linked);
    });
    changed = true;
    m_linkedPanesAction->setChecked(false);
    m_terminalPanelAction->setChecked(false);
    restoreWorkspacePanePlacement(p.panePlacement);
    m_right->view()->setViewMode(rightViewMode);
    setActivePane(active);
    setStackedLayout(layout.stacked);
    m_workspaceSplitter->setOrientation(p.terminalPlacement == WorkspaceCatalog::TerminalPlacement::Right ? Qt::Horizontal : Qt::Vertical);
    updateSearchPlacement();
    setPanelLayout(p.panelLayout == WorkspaceCatalog::PanelLayout::Combined ? PanelLayout::Combined : PanelLayout::Separate);
    setPreviewPlacement(static_cast<PreviewPanel::Placement>(p.previewPlacement));
    restoreWorkspaceEditor(p);
    if (!restoreState(layout.windowState)) {
        error = i18nc("@info", "The saved workspace window layout could not be restored.");
        return false;
    }
    if (p.panePlacement == WorkspaceCatalog::PanePlacement::Window && m_rightWindow && !p.detachedPaneGeometry.isEmpty()) {
        restoreDetachedPaneGeometry(p.detachedPaneGeometry);
    }
    if (p.toolbarActions) {
        m_toolbarCustomizer->setToolbarConfiguration(*p.toolbarActions);
    }
    if (const auto it = p.paneToolbars.constFind(QStringLiteral("Left")); it != p.paneToolbars.cend()) {
        m_left->setToolbarConfiguration(it->actions, it->visible, it->hidden);
    }
    if (const auto it = p.paneToolbars.constFind(QStringLiteral("Right")); it != p.paneToolbars.cend()) {
        m_right->setToolbarConfiguration(it->actions, it->visible, it->hidden);
    }
    m_previewPanelAction->setChecked(p.previewVisible);
    m_terminalPanelAction->setChecked(p.terminalVisible);
    m_terminalPanel->setVisible(p.terminalVisible);
    m_dualLayoutAction->setChecked(layout.dual);
    toggleLayout(layout.dual);
    QList<int> workspaceSizes = layout.workspaceSizes;
    if (workspaceSizes.size() == m_workspaceSplitter->count() - 1) {
        // Layouts saved before the search panel existed, or while it was placed apart from the terminal, lack its size; keep the current one.
        workspaceSizes.append(m_workspaceSplitter->sizes().constLast());
    } else if (workspaceSizes.size() == m_workspaceSplitter->count() + 1) {
        // The search panel was saved beside the terminal but is now placed apart from it.
        workspaceSizes.removeLast();
    }
    if (m_splitter->count() != layout.paneSizes.size() || m_workspaceSplitter->count() != workspaceSizes.size()) {
        error = i18nc("@info", "The saved workspace splitter arrangement is unavailable.");
        return false;
    }
    m_splitter->setSizes(layout.paneSizes);
    m_workspaceSplitter->setSizes(workspaceSizes);
    m_left->replaceState(layout.session->left);
    m_right->replaceState(layout.session->right);
    setActivePane(layout.session->activePane == 1 ? m_right : m_left);
    error = unavailable.isEmpty()
        ? QString()
        : i18nc("@info",
                "The following workspace components or locations could not be restored: %1. Make them available and switch again to retry.",
                unavailable.join(QStringLiteral(", ")));
    return true;
}
