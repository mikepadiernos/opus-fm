// SPDX-License-Identifier: GPL-3.0-or-later

#include "chooserbrowser.h"

#include "folderview.h"
#include "settings.h"
#include "symbolicicon.h"
#include "uiconventions.h"
#include "yazicolumns.h"

#include <KDirModel>
#include <KIO/Global>
#include <KLocalizedString>
#include <KNewFileMenu>
#include <KPropertiesDialog>
#include <KProtocolManager>
#include <KUrlNavigator>

#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QHBoxLayout>
#include <QMenu>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

ChooserBrowser::ChooserBrowser(KUrlNavigator *navigator, bool multiple, QWidget *parent)
    : QWidget(parent)
    , m_navigator(navigator)
    , m_view(new FolderView(this))
    , m_layout(new QVBoxLayout(this))
    , m_multiple(multiple)
{
    setObjectName(QStringLiteral("fileChooserBrowser"));
    m_view->reloadSettings();
    m_view->setFormatLocked(true);
    m_view->setViewMode(FolderView::ViewMode::Details);
    for (QAbstractItemView *items : m_view->findChildren<QAbstractItemView *>()) {
        items->setSelectionMode(m_multiple ? QAbstractItemView::ExtendedSelection : QAbstractItemView::SingleSelection);
    }
    createViewActions();
    createContextMenu();
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->addWidget(createControls());
    m_layout->addWidget(m_view, 1);
    setFocusProxy(m_view);
    connectView();
    updateActions();
}

QAction *ChooserBrowser::action(const QString &name, const QString &text, const QString &icon, const QKeySequence &shortcut)
{
    auto *created = new QAction(SymbolicIcon::fromTheme(icon), text, this);
    created->setObjectName(name);
    created->setShortcut(shortcut);
    addAction(created);
    return created;
}

void ChooserBrowser::createViewActions()
{
    m_viewActions = new QActionGroup(this);
    const auto addMode = [this](const QString &name, const QString &text, const QString &icon, ViewMode mode) {
        QAction *created = action(name, text, icon);
        created->setCheckable(true);
        created->setData(int(mode));
        m_viewActions->addAction(created);
    };
    addMode(QStringLiteral("fileChooserDetails"), i18nc("@action", "Details"), QStringLiteral("view-list-details"), ViewMode::Details);
    addMode(QStringLiteral("fileChooserGrid"), i18nc("@action", "Grid"), QStringLiteral("view-list-icons"), ViewMode::Grid);
    addMode(QStringLiteral("fileChooserYazi"), i18nc("@action", "Yazi"), QStringLiteral("view-file-columns"), ViewMode::Yazi);
    m_viewActions->actions().constFirst()->setChecked(true);
    connect(m_viewActions, &QActionGroup::triggered, this, [this](QAction *chosen) {
        setViewMode(static_cast<ViewMode>(chosen->data().toInt()));
    });
}

void ChooserBrowser::createContextMenu()
{
    m_menu = new QMenu(this);
    m_menu->setObjectName(QStringLiteral("fileChooserContextMenu"));
    m_back = action(QStringLiteral("fileChooserBack"), i18nc("@action", "Back"), QStringLiteral("go-previous"), QKeySequence::Back);
    m_forward = action(QStringLiteral("fileChooserForward"), i18nc("@action", "Forward"), QStringLiteral("go-next"), QKeySequence::Forward);
    m_up = action(QStringLiteral("fileChooserParent"), i18nc("@action", "Up"), QStringLiteral("go-up"), QKeySequence(Qt::ALT | Qt::Key_Up));
    QAction *home = action(QStringLiteral("fileChooserHome"), i18nc("@action", "Home"), QStringLiteral("go-home"), QKeySequence(Qt::ALT | Qt::Key_Home));
    QAction *refresh = action(QStringLiteral("fileChooserRefresh"), i18nc("@action", "Refresh"), QStringLiteral("view-refresh"), QKeySequence::Refresh);
    connect(m_back, &QAction::triggered, m_navigator, &KUrlNavigator::goBack);
    connect(m_forward, &QAction::triggered, m_navigator, &KUrlNavigator::goForward);
    connect(m_up, &QAction::triggered, m_navigator, &KUrlNavigator::goUp);
    connect(home, &QAction::triggered, m_navigator, &KUrlNavigator::goHome);
    connect(refresh, &QAction::triggered, m_view, &FolderView::reload);
    m_menu->addActions({m_back, m_forward, m_up, home, refresh});
    m_menu->addSeparator();
    m_menu->addMenu(i18nc("@title:menu", "View"))->addActions(m_viewActions->actions());
    addSortingMenu(m_menu);
    m_hidden = action(QStringLiteral("fileChooserShowHidden"), i18nc("@action", "Show Hidden Files"), QStringLiteral("view-hidden"));
    m_hidden->setCheckable(true);
    m_hidden->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_H), QKeySequence(Qt::ALT | Qt::Key_Period)});
    connect(m_hidden, &QAction::toggled, m_view, &FolderView::setShowHiddenFiles);
    m_menu->addAction(m_hidden);
    m_menu->addSeparator();
    addNewFolderAction();
    addSelectionActions();
    m_commandActions.insert(YaziMode::Command::Back, m_back);
    m_commandActions.insert(YaziMode::Command::Forward, m_forward);
    m_commandActions.insert(YaziMode::Command::Home, home);
    m_commandActions.insert(YaziMode::Command::ToggleHidden, m_hidden);
}

void ChooserBrowser::addNewFolderAction()
{
    m_newFolder = action(QStringLiteral("fileChooserNewFolder"),
                         i18nc("@action", "New Folder…"),
                         QStringLiteral("folder-new"),
                         QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    m_newFileMenu = new KNewFileMenu(this);
    m_newFileMenu->setParentWidget(this);
    m_newFileMenu->setNewFolderShortcutAction(m_newFolder);
    connect(m_newFolder, &QAction::triggered, this, [this] {
        m_newFileMenu->setWorkingDirectory(m_view->url());
        m_newFileMenu->createDirectory();
    });
    m_menu->addAction(m_newFolder);
    m_commandActions.insert(YaziMode::Command::Create, m_newFolder);
}

void ChooserBrowser::addSelectionActions()
{
    QAction *selectAll =
        action(QStringLiteral("fileChooserSelectAll"), i18nc("@action", "Select All"), QStringLiteral("edit-select-all"), QKeySequence::SelectAll);
    selectAll->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    selectAll->setEnabled(m_multiple);
    connect(selectAll, &QAction::triggered, m_view, &FolderView::selectAll);
    m_menu->addAction(selectAll);
    m_properties = action(QStringLiteral("fileChooserProperties"),
                          i18nc("@action", "Properties"),
                          QStringLiteral("document-properties"),
                          QKeySequence(Qt::ALT | Qt::Key_Return));
    connect(m_properties, &QAction::triggered, this, [this] {
        KPropertiesDialog::showDialog(m_view->selectedItemsOrRoot(), this, false);
    });
    connect(m_view, &FolderView::propertiesRequested, this, [this](const KFileItem &item) {
        KPropertiesDialog::showDialog(KFileItemList{item}, this, false);
    });
    m_menu->addAction(m_properties);
}

void ChooserBrowser::addSortingMenu(QMenu *menu)
{
    QMenu *sorting = menu->addMenu(i18nc("@title:menu", "Sort By"));
    m_sortActions = new QActionGroup(this);
    const auto addSort = [this, sorting](const QString &name, const QString &text, int column, YaziMode::Command command) {
        QAction *created = action(name, text, QStringLiteral("view-sort-ascending"));
        created->setCheckable(true);
        created->setData(column);
        m_sortActions->addAction(created);
        sorting->addAction(created);
        m_commandActions.insert(command, created);
    };
    addSort(QStringLiteral("fileChooserSortName"), i18nc("@action", "Name"), KDirModel::Name, YaziMode::Command::SortByName);
    addSort(QStringLiteral("fileChooserSortSize"), i18nc("@action", "Size"), KDirModel::Size, YaziMode::Command::SortBySize);
    addSort(QStringLiteral("fileChooserSortModified"), i18nc("@action", "Date Modified"), KDirModel::ModifiedTime, YaziMode::Command::SortByModified);
    addSort(QStringLiteral("fileChooserSortType"), i18nc("@action", "Type"), KDirModel::Type, YaziMode::Command::SortByType);
    connect(m_sortActions, &QActionGroup::triggered, this, [this](QAction *chosen) {
        m_view->setSorting(chosen->data().toInt(), m_view->sortOrder());
    });
    sorting->addSeparator();
    m_reverse = action(QStringLiteral("fileChooserReverseSort"), i18nc("@action", "Descending"), QStringLiteral("view-sort-descending"));
    m_reverse->setCheckable(true);
    connect(m_reverse, &QAction::toggled, this, [this](bool descending) {
        m_view->setSorting(m_view->sortColumn(), descending ? Qt::DescendingOrder : Qt::AscendingOrder);
    });
    sorting->addAction(m_reverse);
    m_commandActions.insert(YaziMode::Command::ReverseSort, m_reverse);
    m_foldersFirst = action(QStringLiteral("fileChooserFoldersFirst"), i18nc("@action", "Folders First"), QStringLiteral("folder"));
    m_foldersFirst->setCheckable(true);
    m_foldersFirst->setChecked(Settings::foldersFirst());
    connect(m_foldersFirst, &QAction::toggled, m_view, &FolderView::setSortFoldersFirst);
    sorting->addAction(m_foldersFirst);
}

QWidget *ChooserBrowser::createControls()
{
    auto *controls = new QWidget(this);
    auto *row = new QHBoxLayout(controls);
    row->setContentsMargins(0, 0, 0, 0);
    for (QAction *mode : m_viewActions->actions()) {
        auto *button = new QToolButton(controls);
        button->setAutoRaise(true);
        button->setDefaultAction(mode);
        button->setAccessibleName(mode->text());
        row->addWidget(button);
    }
    row->addStretch(1);
    auto *options = new QToolButton(controls);
    UiConventions::setupPanelOptionsButton(options, i18nc("@info:tooltip", "File chooser options"));
    options->setMenu(m_menu);
    row->addWidget(options);
    return controls;
}

void ChooserBrowser::connectView()
{
    connect(m_view, &FolderView::contextMenuRequested, this, [this](const QPoint &position) {
        m_menu->popup(position);
    });
    connect(m_menu, &QMenu::aboutToShow, this, &ChooserBrowser::updateActions);
    connect(m_navigator, &KUrlNavigator::historyChanged, this, &ChooserBrowser::updateActions);
    connect(m_view, &FolderView::selectedItemsChanged, this, &ChooserBrowser::updateActions);
    connect(m_view, &FolderView::loadingChanged, this, &ChooserBrowser::updateActions);
    connect(m_view, &FolderView::sortingChanged, this, &ChooserBrowser::updateActions);
    connect(m_view, &FolderView::listingReady, this, &ChooserBrowser::applyPendingSelection);
    connect(m_view, &FolderView::hiddenFilesChanged, this, [this](bool show) {
        m_navigator->setShowHiddenFolders(show);
        if (m_columns) {
            m_columns->setShowHiddenFiles(show);
        }
        updateActions();
    });
    connect(m_view, &FolderView::urlChanged, this, [this](const QUrl &url) {
        if (!url.matches(m_pendingFolder, QUrl::StripTrailingSlash)) {
            m_pendingItem.clear();
        }
        m_view->setSortFoldersFirst(m_foldersFirst->isChecked());
        if (m_columns && m_mode == ViewMode::Yazi) {
            m_columns->setUrl(url);
        }
        updateActions();
    });
    m_navigator->setShowHiddenFolders(m_view->showHiddenFiles());
}

void ChooserBrowser::updateActions()
{
    m_back->setEnabled(m_navigator->historyIndex() + 1 < m_navigator->historySize());
    m_forward->setEnabled(m_navigator->historyIndex() > 0);
    m_up->setEnabled(m_view->url().isValid() && !KIO::upUrl(m_view->url()).matches(m_view->url(), QUrl::StripTrailingSlash));
    const QSignalBlocker hiddenBlock(m_hidden);
    m_hidden->setChecked(m_view->showHiddenFiles());
    const QSignalBlocker reverseBlock(m_reverse);
    m_reverse->setChecked(m_view->sortOrder() == Qt::DescendingOrder);
    for (QAction *sort : m_sortActions->actions()) {
        sort->setChecked(sort->data().toInt() == m_view->sortColumn());
    }
    const KFileItem root = m_view->rootItem();
    m_newFolder->setEnabled(!root.isNull() && root.isWritable() && KProtocolManager::supportsMakeDir(m_view->url()));
    m_properties->setEnabled(!m_view->selectedItemsOrRoot().isEmpty());
}

FolderView *ChooserBrowser::view() const
{
    return m_view;
}
