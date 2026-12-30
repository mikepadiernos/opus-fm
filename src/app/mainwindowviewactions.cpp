// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: View menu actions, including flat view, filters and panels.

#include "mainwindow.h"

#include "combinedpanel.h"
#include "fileoperations.h"
#include "folderview.h"
#include "linkednavigation.h"
#include "pane.h"
#include "previewpanel.h"
#include "searchpanel.h"
#include "searchtoolbaraction.h"
#include "settings.h"
#include "symbolicicon.h"
#include "terminalpanel.h"
#include "toolbarcustomizer.h"
#include "yazicolumns.h"

#include <KActionCollection>
#include <KGuiItem>
#include <KLocalizedString>
#include <KMessageBox>
#include <KSelectAction>
#include <KSharedConfig>
#include <KStandardAction>
#include <KTextEditor/Document>
#include <KToggleAction>

#include <QAbstractItemView>
#include <QApplication>
#include <QDockWidget>
#include <QMessageBox>
#include <QStatusBar>
#include <QToolButton>

void MainWindow::setupViewActions(KActionCollection *actions)
{
    m_dualLayoutAction = new KToggleAction(QIcon::fromTheme(QStringLiteral("view-split-left-right")), i18nc("@action", "Dual Pane"), this);
    m_dualLayoutAction->setChecked(true);
    actions->addAction(QStringLiteral("dual_layout"), m_dualLayoutAction);
    actions->setDefaultShortcut(m_dualLayoutAction, Qt::CTRL | Qt::SHIFT | Qt::Key_L);
    connect(m_dualLayoutAction, &KToggleAction::toggled, this, &MainWindow::toggleLayout);

    m_stackedLayoutAction = new KToggleAction(QIcon::fromTheme(QStringLiteral("view-split-top-bottom")), i18nc("@action", "Stacked Panes"), this);
    actions->addAction(QStringLiteral("stacked_layout"), m_stackedLayoutAction);
    connect(m_stackedLayoutAction, &KToggleAction::toggled, this, &MainWindow::setStackedLayout);

    auto *swapPanes = actions->addAction(QStringLiteral("swap_panes"), this, &MainWindow::swapPanesAccordingToPreference);
    swapPanes->setText(i18nc("@action", "Swap Panes"));
    auto *swapTabs = actions->addAction(QStringLiteral("swap_current_tabs"), this, &MainWindow::swapCurrentTabs);
    swapTabs->setText(i18nc("@action", "Swap Current Tabs"));
    auto *swapSides = actions->addAction(QStringLiteral("swap_pane_sides"), this, &MainWindow::swapPaneSides);
    swapSides->setText(i18nc("@action", "Swap Pane Sides"));
    auto *movePane = actions->addAction(QStringLiteral("move_second_pane"), this, &MainWindow::moveSecondPaneToPreferredDestination);
    movePane->setText(i18nc("@action", "Move Second Pane"));
    auto *movePaneToTab = actions->addAction(QStringLiteral("move_second_pane_to_tab"), this, &MainWindow::moveSecondPaneToTab);
    movePaneToTab->setText(i18nc("@action", "Move Second Pane to Tab"));
    auto *movePaneToWindow = actions->addAction(QStringLiteral("move_second_pane_to_window"), this, &MainWindow::popOutSecondPane);
    movePaneToWindow->setText(i18nc("@action", "Pop Out Second Pane"));
    auto *restorePane = actions->addAction(QStringLiteral("restore_second_pane"), this, &MainWindow::moveSecondPaneToDual);
    restorePane->setText(i18nc("@action", "Return Second Pane to Dual Layout"));
    restorePane->setEnabled(false);
    auto *saveSizes = actions->addAction(QStringLiteral("save_splitter_sizes"), this, &MainWindow::saveSplitterSizes);
    saveSizes->setText(i18nc("@action", "Save Pane and Panel Sizes"));
    auto *resetSizes = actions->addAction(QStringLiteral("reset_splitter_sizes"), this, &MainWindow::resetSplitterSizes);
    resetSizes->setText(i18nc("@action", "Reset Pane and Panel Sizes"));
    // Keyboard resizing works the same whether the divider is visible or hidden.
    auto *dividerBack = actions->addAction(QStringLiteral("move_pane_divider_back"), this, [this] {
        movePaneDivider(-1);
    });
    dividerBack->setText(i18nc("@action", "Move Pane Divider Left or Up"));
    actions->setDefaultShortcuts(dividerBack, {Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_Left, Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_Up});
    auto *dividerForward = actions->addAction(QStringLiteral("move_pane_divider_forward"), this, [this] {
        movePaneDivider(1);
    });
    dividerForward->setText(i18nc("@action", "Move Pane Divider Right or Down"));
    actions->setDefaultShortcuts(dividerForward, {Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_Right, Qt::CTRL | Qt::ALT | Qt::SHIFT | Qt::Key_Down});
    auto *customizeCombinedPanel = actions->addAction(QStringLiteral("customize_combined_panel"), m_combinedPanel, &CombinedPanel::configureSections);
    customizeCombinedPanel->setText(i18nc("@action", "Customize Combined Panel…"));
    auto *tabPosition = new KSelectAction(i18nc("@action", "Active Pane Tab Bar Position"), this);
    tabPosition->setItems({i18nc("@item:inmenu tab bar position", "Above"),
                           i18nc("@item:inmenu tab bar position", "Below"),
                           i18nc("@item:inmenu tab bar position", "Left"),
                           i18nc("@item:inmenu tab bar position", "Right")});
    actions->addAction(QStringLiteral("tab_bar_position"), tabPosition);
    auto *tabsTogether = new KToggleAction(i18nc("@action", "Keep Stacked Tab Bars Together"), this);
    tabsTogether->setChecked(Settings::stackedTabBarsTogether());
    actions->addAction(QStringLiteral("stacked_tab_bars_together"), tabsTogether);
    connect(tabsTogether, &KToggleAction::toggled, this, [this](bool together) {
        Settings::setStackedTabBarsTogether(together);
        Settings::self()->save();
        updateTabBarPlacement();
    });
    connect(tabPosition, &KSelectAction::indexTriggered, this, [this, tabsTogether](int position) {
        if (isStackedLayout()) {
            if (tabsTogether->isChecked()) {
                tabsTogether->setChecked(false);
            }
            if (activePane() == m_left) {
                Settings::setStackedFirstTabPosition(position);
            } else {
                Settings::setStackedSecondTabPosition(position);
            }
        } else if (activePane() == m_left) {
            Settings::setHorizontalFirstTabPosition(position);
        } else {
            Settings::setHorizontalSecondTabPosition(position);
        }
        Settings::self()->save();
        updateTabBarPlacement();
    });
    auto *showTabClose = new KToggleAction(i18nc("@action", "Show Tab Close Buttons"), this);
    showTabClose->setChecked(Settings::showTabCloseButtons());
    actions->addAction(QStringLiteral("show_tab_close_buttons"), showTabClose);
    connect(showTabClose, &KToggleAction::toggled, this, [this](bool shown) {
        Settings::setShowTabCloseButtons(shown);
        Settings::self()->save();
        m_left->reloadTabSettings();
        m_right->reloadTabSettings();
    });

    auto *dimInactive = new KToggleAction(i18nc("@action", "Dim Inactive Pane"), this);
    dimInactive->setChecked(Settings::dimInactivePane());
    actions->addAction(QStringLiteral("dim_inactive_pane"), dimInactive);
    connect(dimInactive, &QAction::triggered, this, [this](bool enabled) {
        Settings::setDimInactivePane(enabled);
        Settings::self()->save();
        m_left->setInactiveDimming(enabled, Settings::inactivePaneOpacity());
        m_right->setInactiveDimming(enabled, Settings::inactivePaneOpacity());
    });

    m_terminalPanelAction = new KToggleAction(i18nc("@action", "Embedded Terminal"), this);
    actions->addAction(QStringLiteral("show_embedded_terminal"), m_terminalPanelAction);
    connect(m_terminalPanel, &TerminalPanel::closeRequested, this, [this] {
        m_terminalPanelAction->setChecked(false);
    });
    connect(m_terminalPanelAction, &KToggleAction::toggled, this, [this](bool shown) {
        if (shown) {
            m_terminalPanel->start(activePane()->url());
        }
        updateTerminalPanelVisibility();
    });
    QAction *focusTerminalAction = actions->addAction(QStringLiteral("focus_terminal"), this, &MainWindow::focusTerminal);
    focusTerminalAction->setText(i18nc("@action", "Focus Embedded Terminal"));
    focusTerminalAction->setToolTip(
        i18nc("@info:tooltip", "Show the embedded terminal and type in it; if the terminal has the keyboard focus, go back to the active pane"));
    focusTerminalAction->setIcon(SymbolicIcon::fromTheme(QStringLiteral("utilities-terminal")));
    QAction *terminalHistory = actions->addAction(QStringLiteral("search_terminal_history"), this, [this] {
        const int sessions = m_terminalPanel->sessionCount();
        if (!m_terminalPanelAction->isChecked()) {
            m_terminalPanelAction->setChecked(true);
        }
        // Showing the panel may have opened a session for the search already.
        m_terminalPanel->searchHistory(activePane()->url(), m_terminalPanel->sessionCount() > sessions);
    });
    terminalHistory->setText(i18nc("@action", "Search Command History with Atuin"));
    terminalHistory->setToolTip(i18nc("@info:tooltip", "Open Atuin's command history search in the embedded terminal without running the chosen command"));
    terminalHistory->setIcon(QIcon::fromTheme(QStringLiteral("view-history")));

    m_searchPanelAction = new KToggleAction(i18nc("@action", "Search Panel"), this);
    m_searchPanelAction->setIcon(QIcon::fromTheme(QStringLiteral("edit-find")));
    actions->addAction(QStringLiteral("show_search_panel"), m_searchPanelAction);
    connect(m_searchPanel, &SearchPanel::closeRequested, this, [this] {
        m_searchPanelAction->setChecked(false);
    });
    connect(m_searchPanelAction, &KToggleAction::toggled, this, [this](bool shown) {
        SearchWidget *search = m_searchPanel->searchWidget();
        if (shown && search->folder().isEmpty()) {
            search->setFolder(activePane()->url());
        }
        const bool hadFocus = m_searchPanel->isAncestorOf(QApplication::focusWidget());
        m_searchPanel->setVisible(shown);
        toggleLayout(m_dualLayoutAction->isChecked());
        restoreSplitterSizes(false, true, true);
        const auto state = KSharedConfig::openStateConfig();
        state->group(QStringLiteral("SearchPanel")).writeEntry("Visible", shown);
        state->syncNow();
        if (shown && !m_restoringSearchPanel) {
            search->focusQuery();
        } else if (!shown && hadFocus) {
            activePane()->view()->currentView()->setFocus();
        }
    });

    auto *toolbarSearch = new SearchToolbarAction(this);
    actions->addAction(QStringLiteral("search_toolbar"), toolbarSearch);
    connect(toolbarSearch, &SearchToolbarAction::searchRequested, this, &MainWindow::searchFromToolbar);
    toolbarSearch->setSavedSearchProvider([this] {
        return m_searchPanel->searchWidget()->savedSearchNames();
    });
    toolbarSearch->setHistoryProvider([this] {
        return m_searchPanel->searchWidget()->history();
    });
    connect(toolbarSearch, &SearchToolbarAction::savedSearchRequested, this, [this](const QString &name) {
        if (!m_searchPanel->searchWidget()->isRunning() && m_yaziSearchPane) {
            m_yaziSearchPane->yaziColumns()->clearSearchStatus();
            m_yaziSearchPane = nullptr;
        }
        if (Settings::toolbarSearchOpensPanel()) {
            m_searchPanelAction->setChecked(true);
        }
        presentToolbarSearch(m_searchPanel->searchWidget()->runSavedSearch(name));
    });
    connect(toolbarSearch, &SearchToolbarAction::resultsRequested, this, [this] {
        SearchWidget *search = m_searchPanel->searchWidget();
        if (!m_searchPanelAction->isChecked()) {
            // Results found while the panel stayed hidden are one key away.
            if (!search->hasResults()) {
                return;
            }
            m_searchPanelAction->setChecked(true);
        }
        if (!search->focusResults()) {
            search->focusQuery();
        }
    });
    connect(toolbarSearch, &SearchToolbarAction::escapePressed, this, [this] {
        SearchWidget *search = m_searchPanel->searchWidget();
        if (search->isRunning()) {
            search->cancel();
        } else {
            activePane()->view()->currentView()->setFocus(Qt::OtherFocusReason);
        }
    });
    connect(m_searchPanel->searchWidget(), &SearchWidget::dismissRequested, this, [this] {
        activePane()->view()->currentView()->setFocus(Qt::OtherFocusReason);
    });
    connect(m_searchPanel->searchWidget(), &SearchWidget::finished, this, [this](const QString &status) {
        reportYaziSearch(status, false);
        if (std::exchange(m_reportToolbarSearch, false) && !m_searchPanelAction->isChecked()) {
            showStatusMessage(
                i18nc("@info:status %1 is the search outcome", "%1 Press Down in the search field or show the search panel to see the results.", status));
        }
    });
    connect(m_searchPanel->searchWidget(), &SearchWidget::started, this, [this] {
        reportYaziSearch(QString(), true);
    });
    connect(m_searchPanel->searchWidget(), &SearchWidget::progressChanged, this, [this](const QString &status) {
        reportYaziSearch(status, true);
    });
    connect(m_searchPanel->searchWidget(), &SearchWidget::startRejected, this, [this](const QString &message) {
        reportYaziSearch(message, false);
    });

    m_linkedPanesAction = new KToggleAction(i18nc("@action", "Link Pane Navigation"), this);
    actions->addAction(QStringLiteral("link_panes"), m_linkedPanesAction);
    connect(m_linkedPanesAction, &KToggleAction::toggled, this, [this](bool linked) {
        if (!linked) {
            return;
        }
        if (!isDualLayout() || m_left->isHidden() || m_right->isHidden()) {
            m_linkedPanesAction->setChecked(false);
            showStatusMessage(i18nc("@info:status", "Show both panes before linking their navigation."));
            return;
        }
        const auto result = LinkedNavigation::target(m_left->url(), m_right->url(), m_left->url());
        if (!result.error.isEmpty()) {
            m_linkedPanesAction->setChecked(false);
            showStatusMessage(result.error);
            return;
        }
        m_linkedLeftRoot = m_left->url();
        m_linkedRightRoot = m_right->url();
        showStatusMessage(i18nc("@info:status", "Pane navigation linked from the current folders."));
    });

    QAction *showPlaces = m_placesDock->toggleViewAction();
    showPlaces->setText(i18nc("@action", "Places Panel"));
    showPlaces->setIcon(QIcon::fromTheme(QStringLiteral("compass")));
    actions->addAction(QStringLiteral("show_places"), showPlaces);
    actions->setDefaultShortcut(showPlaces, Qt::Key_F9);
    connect(showPlaces, &QAction::triggered, this, &MainWindow::rememberPlacesShown);
    m_placesDock->installEventFilter(this);

    m_viewModeAction = actions->addAction(QStringLiteral("toggle_view_mode"), this, &MainWindow::toggleViewMode);
    m_viewModeAction->setText(i18nc("@action", "Icons View"));
    m_viewModeAction->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-list-icons")));
    actions->setDefaultShortcut(m_viewModeAction, Qt::CTRL | Qt::SHIFT | Qt::Key_V);
    QAction *compactView = actions->addAction(QStringLiteral("compact_view"), this, [this] {
        activePane()->view()->setViewMode(FolderView::ViewMode::Compact);
        updateActions();
    });
    compactView->setText(i18nc("@action", "Compact View"));
    compactView->setToolTip(i18nc("@info:tooltip", "Show the active pane's folder in the compact view"));
    compactView->setIcon(QIcon::fromTheme(QStringLiteral("view-list-tree")));
    QAction *cardView = actions->addAction(QStringLiteral("card_view"), this, [this] {
        activePane()->view()->setViewMode(FolderView::ViewMode::Cards);
        updateActions();
    });
    cardView->setText(i18nc("@action", "Card View"));
    cardView->setToolTip(i18nc("@info:tooltip", "Show the active pane's folder as cards"));
    cardView->setIcon(QIcon::fromTheme(QStringLiteral("view-grid"), QIcon::fromTheme(QStringLiteral("view-list-icons"))));

    m_yaziModeAction =
        new KToggleAction(SymbolicIcon::wrap(QIcon::fromTheme(QStringLiteral("view-file-columns"), QIcon::fromTheme(QStringLiteral("view-split-left-right")))),
                          i18nc("@action", "Yazi Mode"),
                          this);
    m_yaziModeAction->setToolTip(i18nc("@info:tooltip", "Show the active pane's folder in columns with its parent folder"));
    actions->addAction(QStringLiteral("toggle_yazi_mode"), m_yaziModeAction);
    connect(m_yaziModeAction, &KToggleAction::triggered, this, [this](bool enabled) {
        activePane()->setYaziMode(enabled);
    });
    m_yaziPreviewAction = new KToggleAction(SymbolicIcon::fromTheme(QStringLiteral("document-preview")), i18nc("@action", "Yazi Preview"), this);
    m_yaziPreviewAction->setToolTip(i18nc("@info:tooltip", "Show a preview of the focused item in the active pane's Yazi mode"));
    actions->addAction(QStringLiteral("toggle_yazi_preview"), m_yaziPreviewAction);
    connect(m_yaziPreviewAction, &KToggleAction::triggered, this, [this](bool visible) {
        activePane()->setYaziPreview(visible);
    });
    m_yaziPreviewInformationAction =
        new KToggleAction(SymbolicIcon::fromTheme(QStringLiteral("documentinfo")), i18nc("@action", "File Information in Yazi Preview"), this);
    m_yaziPreviewInformationAction->setToolTip(
        i18nc("@info:tooltip", "Show the focused item's file information instead of its preview in the active pane's Yazi mode"));
    actions->addAction(QStringLiteral("toggle_yazi_preview_information"), m_yaziPreviewInformationAction);
    connect(m_yaziPreviewInformationAction, &KToggleAction::triggered, this, [this](bool information) {
        activePane()->setYaziPreviewContent(information ? YaziMode::PreviewContent::Information : YaziMode::PreviewContent::Preview);
    });
    m_yaziParentColumnAction = new KToggleAction(SymbolicIcon::fromTheme(QStringLiteral("go-parent-folder")), i18nc("@action", "Yazi Parent Column"), this);
    m_yaziParentColumnAction->setToolTip(i18nc("@info:tooltip", "Show the parent folder before the current folder in the active pane's Yazi mode"));
    actions->addAction(QStringLiteral("toggle_yazi_parent_column"), m_yaziParentColumnAction);
    connect(m_yaziParentColumnAction, &KToggleAction::triggered, this, [this](bool visible) {
        activePane()->setYaziParentColumn(visible);
    });
    m_yaziModeStatusButton = new QToolButton(this);
    m_yaziModeStatusButton->setObjectName(QStringLiteral("yaziModeStatusButton"));
    m_yaziModeStatusButton->setAutoRaise(true);
    m_yaziModeStatusButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_yaziModeStatusButton->setDefaultAction(m_yaziModeAction);
    m_yaziModeStatusButton->setAccessibleName(i18nc("@action:button accessible name", "Yazi mode"));
    m_yaziModeStatusButton->setAccessibleDescription(i18nc("@info accessible description", "Turns Yazi mode on or off in the active pane"));
    statusBar()->addPermanentWidget(m_yaziModeStatusButton);
    m_yaziVimKeysAction = new KToggleAction(i18nc("@action", "Vim-Style Keys in Yazi Mode"), this);
    m_yaziVimKeysAction->setToolTip(
        i18nc("@info:tooltip", "Navigate Yazi mode's columns with Vim-style keys such as h, j, k, l and gg as well as the standard keys"));
    m_yaziVimKeysAction->setChecked(Settings::yaziKeyPreset() == Settings::EnumYaziKeyPreset::Vim);
    actions->addAction(QStringLiteral("toggle_yazi_vim_keys"), m_yaziVimKeysAction);
    connect(m_yaziVimKeysAction, &KToggleAction::triggered, this, [this](bool vim) {
        Settings::setYaziKeyPreset(vim ? Settings::EnumYaziKeyPreset::Vim : Settings::EnumYaziKeyPreset::Standard);
        Settings::self()->save();
        for (Pane *pane : {m_left, m_right}) {
            pane->reloadYaziKeySettings();
        }
    });
    m_vimNavigationAction = new KToggleAction(i18nc("@action", "Vim-Style Navigation"), this);
    m_vimNavigationAction->setToolTip(
        i18nc("@info:tooltip", "Move through the file views of panes that aren't in Yazi mode with Vim-style keys such as j, k, gg and /"));
    m_vimNavigationAction->setChecked(Settings::vimNavigation());
    actions->addAction(QStringLiteral("toggle_vim_navigation"), m_vimNavigationAction);
    connect(m_vimNavigationAction, &KToggleAction::triggered, this, [this](bool enabled) {
        Settings::setVimNavigation(enabled);
        Settings::self()->save();
        for (Pane *pane : {m_left, m_right}) {
            pane->reloadVimNavigationSetting();
        }
        showStatusMessage(enabled ? i18nc("@info:status", "Vim-style navigation on: j and k move, h opens the parent folder, l opens, / filters")
                                  : i18nc("@info:status", "Vim-style navigation off"));
    });
    const auto addYaziColumnAction = [this, actions](const QString &name, const QString &text, const QString &toolTip, YaziMode::Command command) {
        QAction *action = actions->addAction(name, this, [this, command] {
            activePane()->runYaziCommand(command);
        });
        action->setText(text);
        action->setToolTip(toolTip);
        m_yaziColumnActions.append(action);
    };
    addYaziColumnAction(QStringLiteral("yazi_focus_parent_column"),
                        i18nc("@action", "Focus Parent Column"),
                        i18nc("@info:tooltip", "Move the keyboard focus to the parent folder's column in the active pane's Yazi mode"),
                        YaziMode::Command::FocusParent);
    addYaziColumnAction(QStringLiteral("yazi_focus_current_column"),
                        i18nc("@action", "Focus Current Column"),
                        i18nc("@info:tooltip", "Move the keyboard focus to the current folder's column in the active pane's Yazi mode"),
                        YaziMode::Command::FocusCurrent);
    addYaziColumnAction(QStringLiteral("yazi_focus_preview"),
                        i18nc("@action", "Focus Preview Column"),
                        i18nc("@info:tooltip", "Move the keyboard focus to the preview column in the active pane's Yazi mode"),
                        YaziMode::Command::FocusPreview);
    addYaziColumnAction(QStringLiteral("yazi_toggle_selection"),
                        i18nc("@action", "Toggle Selection of Focused Item"),
                        i18nc("@info:tooltip",
                              "Select or deselect the focused item in the active pane's Yazi mode; the selection stays as the focus moves until it is cleared"),
                        YaziMode::Command::ToggleSelection);
    addYaziColumnAction(
        QStringLiteral("yazi_visual_selection"),
        i18nc("@action", "Range Selection"),
        i18nc("@info:tooltip", "Start or end selecting every item between the focused item and where the range started, in the active pane's Yazi mode"),
        YaziMode::Command::VisualSelection);

    QAction *formatSource = actions->addAction(QStringLiteral("folder_format_source"));
    formatSource->setEnabled(false);
    QAction *openFormatSource = actions->addAction(QStringLiteral("open_folder_format_source"), this, [this] {
        const QString source = activePane()->view()->formatRuleSource();
        if (!source.isEmpty()) {
            activePane()->setUrl(QUrl::fromLocalFile(source));
        }
    });
    openFormatSource->setText(i18nc("@action", "Go to Folder Format Source"));
    QAction *clearFormat = actions->addAction(QStringLiteral("clear_folder_format"), this, [this] {
        const QUrl folder = activePane()->url();
        if (KMessageBox::warningContinueCancel(this,
                                               i18nc("@info %1 is a folder name",
                                                     "Remove the saved format of “%1”? Its view then follows an inherited folder rule or the "
                                                     "default view. Other supported metadata is kept, but unsupported fields may be discarded.",
                                                     folder.fileName().isEmpty() ? folder.toDisplayString(QUrl::PreferLocalFile) : folder.fileName()),
                                               i18nc("@title:window", "Remove Folder Format"),
                                               KGuiItem(i18nc("@action:button", "Remove Format"), QStringLiteral("edit-delete")),
                                               KStandardGuiItem::cancel(),
                                               QString(),
                                               KMessageBox::Notify | KMessageBox::Dangerous)
            == KMessageBox::Continue) {
            activePane()->view()->clearLocalFolderFormat();
            updateActions();
        }
    });
    clearFormat->setText(i18nc("@action", "Remove This Folder's Format…"));
    QAction *formatLock = actions->addAction(QStringLiteral("lock_folder_format"));
    formatLock->setText(i18nc("@action", "Lock Current Pane Format"));
    formatLock->setCheckable(true);
    connect(formatLock, &QAction::triggered, this, [this](bool locked) {
        activePane()->view()->setFormatLocked(locked);
        updateActions();
    });
    QAction *formatDescendants = actions->addAction(QStringLiteral("inherit_folder_format"));
    formatDescendants->setText(i18nc("@action", "Apply Folder Format to Descendants"));
    formatDescendants->setCheckable(true);
    connect(formatDescendants, &QAction::triggered, this, [this](bool include) {
        activePane()->view()->setFormatIncludesDescendants(include);
        updateActions();
    });
    QAction *folderSizes = actions->addAction(QStringLiteral("calculate_folder_sizes"), this, [this] {
        activePane()->view()->calculateFolderSizes();
    });
    folderSizes->setText(i18nc("@action", "Calculate Folder Sizes"));
    QAction *automaticSizes = actions->addAction(QStringLiteral("automatic_folder_sizes"));
    automaticSizes->setText(i18nc("@action", "Automatically Calculate Folder Sizes for This Format"));
    automaticSizes->setCheckable(true);
    connect(automaticSizes, &QAction::triggered, this, [this](bool enabled) {
        activePane()->view()->setAutomaticFolderSizes(enabled);
        updateActions();
    });
    QAction *defaultSizePolicy = actions->addAction(QStringLiteral("default_folder_size_policy"), this, [this] {
        activePane()->view()->clearFolderSizePolicy();
        updateActions();
    });
    defaultSizePolicy->setText(i18nc("@action", "Use Location Default for This Format's Folder Sizes"));
    const auto addSizeDefault = [this, actions](const QString &name, const QString &text, bool local) {
        QAction *action = actions->addAction(name);
        action->setText(text);
        action->setCheckable(true);
        connect(action, &QAction::triggered, this, [this, local](bool enabled) {
            if (local) {
                Settings::setAutomaticLocalFolderSizes(enabled);
            } else {
                Settings::setAutomaticRemoteFolderSizes(enabled);
            }
            Settings::self()->save();
            m_automaticLocalSizeDefault = Settings::automaticLocalFolderSizes();
            m_automaticRemoteSizeDefault = Settings::automaticRemoteFolderSizes();
            m_left->view()->refreshFolderSizePolicy();
            m_right->view()->refreshFolderSizePolicy();
            updateActions();
        });
    };
    addSizeDefault(QStringLiteral("automatic_local_folder_sizes"), i18nc("@action", "Automatically Calculate Local Folder Sizes by Default"), true);
    addSizeDefault(QStringLiteral("automatic_remote_folder_sizes"), i18nc("@action", "Automatically Calculate Remote Folder Sizes by Default"), false);

    m_selectionModeAction = actions->addAction(QStringLiteral("selection_mode"));
    m_selectionModeAction->setText(i18nc("@action", "Selection Mode"));
    m_selectionModeAction->setCheckable(true);
    connect(m_selectionModeAction, &QAction::triggered, this, [this](bool enabled) {
        activePane()->view()->setSelectionMode(enabled);
    });
    m_selectionMarkersAction = actions->addAction(QStringLiteral("selection_markers"));
    m_selectionMarkersAction->setText(i18nc("@action", "Show Selection Markers"));
    m_selectionMarkersAction->setCheckable(true);
    connect(m_selectionMarkersAction, &QAction::triggered, this, [this](bool enabled) {
        activePane()->view()->setSelectionMarkersVisible(enabled);
    });

    m_hiddenFilesAction = new KToggleAction(QIcon::fromTheme(QStringLiteral("view-hidden")), i18nc("@action", "Show Hidden Files"), this);
    actions->addAction(QStringLiteral("show_hidden_files"), m_hiddenFilesAction);
    m_hiddenFilesAction->setToolTip(i18nc("@info:tooltip", "Show hidden files in the active pane"));
    actions->setDefaultShortcut(m_hiddenFilesAction, Qt::CTRL | Qt::Key_H);
    connect(m_hiddenFilesAction, &KToggleAction::toggled, this, &MainWindow::setShowHiddenFiles);

    m_previewsAction = new KToggleAction(QIcon::fromTheme(QStringLiteral("view-preview")), i18nc("@action", "Previews"), this);
    m_previewsAction->setToolTip(i18nc("@info:tooltip", "Show previews in the active pane"));
    m_previewsAction->setChecked(true);
    actions->addAction(QStringLiteral("show_previews"), m_previewsAction);
    connect(m_previewsAction, &KToggleAction::toggled, this, &MainWindow::setPreviewsEnabled);

    m_previewPanelAction = new KToggleAction(SymbolicIcon::fromTheme(QStringLiteral("document-preview")), i18nc("@action", "Preview Panel"), this);
    actions->addAction(QStringLiteral("show_preview_panel"), m_previewPanelAction);
    actions->setDefaultShortcut(m_previewPanelAction, Qt::Key_F3);
    connect(m_previewPanelAction, &KToggleAction::toggled, this, [this](bool shown) {
        if (!shown && !m_previewPanel->queryClose()) {
            // Keep the panel and its unsaved changes; re-checking restores a
            // dock that its close button already hid.
            m_previewPanelAction->setChecked(true);
            return;
        }
        toggleLayout(m_dualLayoutAction->isChecked());
        if (shown) {
            restorePanelDockSize(m_previewDock, QStringLiteral("PreviewDock"));
            updatePreviewPanel();
        } else {
            m_previewPanel->clear();
        }
    });
    connect(m_previewPanel, &PreviewPanel::closeRequested, m_previewPanelAction, &QAction::trigger);
    QAction *focusPreview = actions->addAction(QStringLiteral("focus_preview_panel"), this, &MainWindow::focusPreviewPanel);
    focusPreview->setText(i18nc("@action", "Focus Preview Panel"));
    focusPreview->setToolTip(
        i18nc("@info:tooltip", "Show the preview panel and move the keyboard focus into it; if the panel has the focus, go back to the active pane"));
    focusPreview->setIcon(SymbolicIcon::fromTheme(QStringLiteral("document-preview")));
    connect(m_previewPanel, &PreviewPanel::placementRequested, this, [this](PreviewPanel::Placement placement) {
        Settings::setPreviewPlacement(static_cast<Settings::EnumPreviewPlacement::type>(placement));
        Settings::self()->save();
        setPreviewPlacement(placement);
    });
    connect(m_previewDock, &QDockWidget::visibilityChanged, this, [this] {
        if (!m_movingPreview && m_previewDock->isHidden() && m_previewPlacement != PreviewPanel::Placement::Pane) {
            savePanelDockSize(m_previewDock, QStringLiteral("PreviewDock"));
            m_previewPanelAction->setChecked(false);
        }
    });
    connect(m_previewPanel, &PreviewPanel::galleryRequested, this, &MainWindow::openGallery);
    connect(m_previewPanel, &PreviewPanel::imageRequested, this, [this](const QUrl &url) {
        activePane()->view()->selectUrls({url});
    });
    connect(m_previewPanel, &PreviewPanel::openRequested, this, [this] {
        const KFileItemList items = activePane()->view()->selectedItems();
        if (items.size() == 1) {
            FileOperations::open(items.first(), this);
        }
    });
    connect(m_previewPanel, &PreviewPanel::viewerRequested, this, [this](const KFileItem &item, int page) {
        openInDocumentViewer({item}, page);
    });
    connect(m_previewPanel, &PreviewPanel::editorRequested, this, [this](const QUrl &url, const QString &text, bool modified) {
        if (m_editor && m_editor->document()->url() == url && m_editor->document()->isModified()) {
            KMessageBox::error(this, i18nc("@info", "The editor panel already has unsaved changes to this file. Save or close them first."));
            return;
        }
        // Free the editor panel first, so the user can still keep editing in
        // the preview, then close the preview's copy before the editor panel
        // opens the file, so their swap files don't collide.
        if (m_editor && m_editor->document()->url() != url && !m_editor->closeDocument()) {
            return;
        }
        m_previewPanel->endEditing();
        if (!showEditor(url)) {
            showEditor({});
            if (modified) {
                m_editor->document()->setText(text);
                KMessageBox::error(this,
                                   i18nc("@info", "Could not open %1 in the editor panel. Your changes are in an untitled document.", url.toDisplayString()));
            }
            return;
        }
        if (modified) {
            m_editor->document()->setText(text);
        }
    });
    QAction *informationAction = actions->addAction(QStringLiteral("show_information_panel"));
    informationAction->setText(i18nc("@action", "Information Panel"));
    informationAction->setCheckable(true);
    connect(informationAction, &QAction::triggered, this, [this] {
        m_informationDock->setVisible(!m_informationDock->isVisible());
    });
    connect(m_informationDock, &QDockWidget::visibilityChanged, informationAction, &QAction::setChecked);
    QAction *customizeToolbar = actions->addAction(QStringLiteral("customize_main_toolbar"));
    customizeToolbar->setText(i18nc("@action", "Customize Main Toolbar"));
    customizeToolbar->setCheckable(true);
    QAction *resetToolbarCustomization = actions->addAction(QStringLiteral("reset_toolbar_customization"), this, [this] {
        if (QMessageBox::question(this,
                                  i18nc("@title:dialog", "Restore Default Toolbars"),
                                  i18nc("@label:dialog", "Restore the main toolbar, pane toolbars and hamburger menu to their default contents and order?"),
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No)
            == QMessageBox::Yes) {
            m_toolbarCustomizer->resetToDefaults();
        }
    });
    resetToolbarCustomization->setText(i18nc("@action", "Restore Default Toolbars"));
    QAction *gallery = actions->addAction(QStringLiteral("open_gallery"), this, &MainWindow::openGallery);
    gallery->setText(i18nc("@action", "Open Gallery"));
    gallery->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-media-preview")));
    actions->setDefaultShortcut(gallery, Qt::Key_Space);

    QAction *reload = KStandardAction::redisplay(
        this,
        [this] {
            activePane()->reload();
        },
        actions);
    reload->setToolTip(i18nc("@info:tooltip", "Refresh the active pane"));
    // F5 is copy-to-other-pane here, so reload must not keep the F5 default.
    actions->setDefaultShortcut(reload, Qt::CTRL | Qt::Key_R);
}

void MainWindow::setupPaneActions(KActionCollection *actions)
{
    m_flatAction = new KToggleAction(QIcon::fromTheme(QStringLiteral("view-list-text")), i18nc("@action", "Show Flat (No Folders)"), this);
    actions->addAction(QStringLiteral("show_flat"), m_flatAction);
    actions->setDefaultShortcut(m_flatAction, Qt::CTRL | Qt::SHIFT | Qt::Key_F);
    connect(m_flatAction, &KToggleAction::triggered, this, &MainWindow::setFlat);

    QAction *filter = actions->addAction(QStringLiteral("show_filter_bar"), this, [this] {
        activePane()->showFilterBar();
    });
    filter->setText(i18nc("@action", "Filter…"));
    filter->setToolTip(i18nc("@info:tooltip", "Filter the active pane"));
    filter->setIcon(QIcon::fromTheme(QStringLiteral("view-filter")));
    actions->setDefaultShortcut(filter, Qt::CTRL | Qt::Key_F);
    QAction *clearFilter = actions->addAction(QStringLiteral("clear_filter"), this, [this] {
        if (!activePane()->clearFilter()) {
            showStatusMessage(i18nc("@info:status", "This pane has no filter to clear."));
        }
    });
    clearFilter->setText(i18nc("@action", "Clear Filter"));
    clearFilter->setToolTip(i18nc("@info:tooltip", "Show every item of the active pane again and close its filter bar"));
    clearFilter->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-clear")));

    QAction *addFavorite = actions->addAction(QStringLiteral("add_to_favorites"), this, &MainWindow::addToFavorites);
    addFavorite->setText(i18nc("@action", "Add to Favorites"));
    addFavorite->setIcon(QIcon::fromTheme(QStringLiteral("bookmark-new")));
    actions->setDefaultShortcut(addFavorite, Qt::CTRL | Qt::Key_D);

    QAction *addPlace = actions->addAction(QStringLiteral("add_to_places"), this, &MainWindow::addToPlaces);
    addPlace->setText(i18nc("@action", "Add to Places"));
    addPlace->setIcon(QIcon::fromTheme(QStringLiteral("bookmark-new")));

    m_panelLayoutAction = new KSelectAction(QIcon::fromTheme(QStringLiteral("sidebar-show")), i18nc("@action", "Panels"), this);
    m_panelLayoutAction->setItems({i18nc("@item:inmenu panel layout", "Combined Panel"), i18nc("@item:inmenu panel layout", "Separate Places and Folders")});
    actions->addAction(QStringLiteral("panel_layout"), m_panelLayoutAction);
    connect(m_panelLayoutAction, &KSelectAction::indexTriggered, this, [this](int index) {
        setPanelLayout(index == 0 ? PanelLayout::Combined : PanelLayout::Separate);
    });
}
