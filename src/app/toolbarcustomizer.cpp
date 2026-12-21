// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbarcustomizer.h"
#include "customtoolbaritem.h"
#include "pane.h"
#include "searchtoolbaraction.h"
#include "settings.h"
#include "toolbaritems.h"
#include "toolbaritemseditor.h"
#include "toolbarreference.h"
#include "uiconventions.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KToolBar>

#include <QActionEvent>
#include <QActionGroup>
#include <QApplication>
#include <QContextMenuEvent>
#include <QDebug>
#include <QDialog>
#include <QDockWidget>
#include <QDomDocument>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QTimer>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>
#include <QWidgetAction>

#include <algorithm>
#include <functional>
#include <tuple>

namespace
{
constexpr auto ToolbarMimeType = "application/x-opus-toolbar-item";
constexpr auto ToolbarGroup = "ToolbarCustomization";
constexpr auto EntriesGroup = "Entries";
constexpr auto PaneToolbarsGroup = "PaneToolbars";
constexpr auto CustomizeToolbarAction = "paneCustomizeToolbar";
constexpr auto KnownActionsKey = "KnownActions";

// Menus and the remembered labels of saved commands belong to no single toolbar.
QStringList mainToolbarExcludedGroups()
{
    return {QStringLiteral("Menus"), QStringLiteral("Labels")};
}

QByteArray mimePayload(const QString &source, const QString &kind, const QString &name)
{
    return (source + QLatin1Char('\n') + kind + QLatin1Char('\n') + name).toUtf8();
}

bool parsePayload(const QMimeData *mimeData, QStringList *parts)
{
    if (!mimeData->hasFormat(QLatin1String(ToolbarMimeType))) {
        return false;
    }
    *parts = QString::fromUtf8(mimeData->data(QLatin1String(ToolbarMimeType))).split(QLatin1Char('\n'));
    return parts->size() == 3;
}
}

ToolbarCustomizer::ToolbarCustomizer(KToolBar *toolbar, KActionCollection *actions, QMainWindow *window, const QList<Pane *> &panes)
    : QObject(window)
    , m_toolbar(toolbar)
    , m_actions(actions)
    , m_window(window)
    , m_menuBar(window->menuBar())
    , m_dock(new QDockWidget(i18nc("@title:window", "Toolbar Actions"), window))
    , m_filter(new QLineEdit(m_dock))
    , m_actionList(new QListWidget(m_dock))
    , m_panes(panes)
{
    m_dock->setObjectName(QStringLiteral("toolbarActionsDock"));
    m_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetFloatable);
    auto *contents = new QWidget(m_dock);
    auto *layout = new QVBoxLayout(contents);
    layout->setContentsMargins(UiConventions::panelMargins());
    auto *instructions = new QLabel(i18nc("@info",
                                          "Drag actions onto a toolbar, or select one and choose Add to Toolbar. Drag toolbar entries away to remove "
                                          "them. Right-click a toolbar entry to change its appearance, or use Items on This Toolbar below to move, "
                                          "remove or change entries from the keyboard."),
                                    contents);
    instructions->setWordWrap(true);
    layout->addWidget(instructions);
    m_filter->setPlaceholderText(i18nc("@placeholder", "Search by name, menu or shortcut"));
    m_filter->setObjectName(QStringLiteral("toolbarActionFilter"));
    m_filter->setClearButtonEnabled(true);
    layout->addWidget(m_filter);
    m_newActionsNote = new QLabel(contents);
    m_newActionsNote->setObjectName(QStringLiteral("toolbarNewActionsNote"));
    m_newActionsNote->setWordWrap(true);
    m_newActionsNote->hide();
    layout->addWidget(m_newActionsNote);
    m_actionList->setObjectName(QStringLiteral("toolbarActionList"));
    m_actionList->setAccessibleName(i18nc("@info:whatsthis", "Toolbar actions"));
    m_actionList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_actionList->setDragDropMode(QAbstractItemView::NoDragDrop);
    m_actionList->setContextMenuPolicy(Qt::CustomContextMenu);
    m_actionList->viewport()->setAcceptDrops(false);
    m_actionList->viewport()->installEventFilter(this);
    layout->addWidget(m_actionList);
    m_addButton = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add")), i18nc("@action:button", "Add to Toolbar"), contents);
    m_addButton->setObjectName(QStringLiteral("toolbarAddButton"));
    auto *addMenu = new QMenu(m_addButton);
    addMenu->setObjectName(QStringLiteral("toolbarAddMenu"));
    connect(addMenu, &QMenu::aboutToShow, this, [this, addMenu] {
        populateAddMenu(addMenu, false);
    });
    m_addButton->setMenu(addMenu);
    auto *addButtons = new QHBoxLayout;
    addButtons->addWidget(m_addButton);
    addButtons->addStretch();
    layout->addLayout(addButtons);
    m_itemsEditor = new ToolbarItemsEditor(contents);
    m_itemsEditor->setObjectName(QStringLiteral("toolbarItemsEditor"));
    layout->addWidget(m_itemsEditor);
    connect(m_itemsEditor, &ToolbarItemsEditor::toolbarChanged, this, &ToolbarCustomizer::populateToolbarItems);
    connect(m_itemsEditor, &ToolbarItemsEditor::moveRequested, this, &ToolbarCustomizer::moveToolbarItem);
    connect(m_itemsEditor, &ToolbarItemsEditor::removeRequested, this, &ToolbarCustomizer::removeFromToolbar);
    connect(m_itemsEditor, &ToolbarItemsEditor::optionsRequested, this, [this](QAction *action, const QPoint &globalPosition) {
        if (m_editing) {
            showActionMenu(action, globalPosition);
            populateToolbarItems();
        }
    });
    connect(m_actionList, &QListWidget::currentItemChanged, this, &ToolbarCustomizer::updateAddButton);
    connect(m_actionList, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        addItem(item, m_toolbar);
    });
    connect(m_actionList, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        QListWidgetItem *item = m_actionList->itemAt(position);
        if (!m_editing || !item) {
            return;
        }
        m_actionList->setCurrentItem(item);
        QMenu menu(m_actionList);
        menu.setObjectName(QStringLiteral("toolbarActionListMenu"));
        populateAddMenu(&menu, true);
        menu.exec(m_actionList->viewport()->mapToGlobal(position));
    });
    auto *savedNote = new QLabel(i18nc("@info",
                                       "Changes are saved as you make them. Revert Changes restores a toolbar as it was when you began customizing; "
                                       "Reset Toolbar restores its default items and appearance. Other toolbars and menus stay as they are."),
                                 contents);
    savedNote->setObjectName(QStringLiteral("toolbarSavedNote"));
    savedNote->setWordWrap(true);
    layout->addWidget(savedNote);
    auto *sessionButtons = new QHBoxLayout;
    for (const bool reset : {false, true}) {
        auto *button = new QPushButton(reset ? i18nc("@action:button", "Reset Toolbar") : i18nc("@action:button", "Revert Changes"), contents);
        button->setObjectName(reset ? QStringLiteral("toolbarResetButton") : QStringLiteral("toolbarRevertButton"));
        auto *menu = new QMenu(button);
        menu->setObjectName(reset ? QStringLiteral("toolbarResetMenu") : QStringLiteral("toolbarRevertMenu"));
        connect(menu, &QMenu::aboutToShow, this, [this, menu, reset] {
            populateSessionMenu(menu, reset);
        });
        button->setMenu(menu);
        sessionButtons->addWidget(button);
    }
    sessionButtons->addStretch();
    layout->addLayout(sessionButtons);
    m_dock->setWidget(contents);
    window->addDockWidget(Qt::RightDockWidgetArea, m_dock);
    m_dock->hide();

    for (QAction *action : m_toolbar->actions()) {
        m_defaultToolbarActions.append({action, kindForAction(action)});
    }
    for (QMenu *menu : menus()) {
        m_defaultMenus.append({menu, menu->actions()});
    }

    for (Pane *pane : std::as_const(m_panes)) {
        for (QAction *action : pane->toolBar()->actions()) {
            if (action->objectName() != QLatin1String("paneCustomizeToolbar")) {
                action->setProperty("toolbarTransferId", QStringLiteral("pane:%1:%2").arg(pane->toolbarConfigId(), action->objectName()));
            }
        }
        pane->setCustomItemResolver([collection = QPointer<KActionCollection>(m_actions)](const QString &name) -> QAction * {
            return collection ? collection->action(name) : nullptr;
        });
        auto *search = qobject_cast<SearchToolbarAction *>(pane->toolbarAction(QStringLiteral("search_toolbar")));
        if (!search) {
            if (auto *source = qobject_cast<SearchToolbarAction *>(m_actions->action(QStringLiteral("search_toolbar")))) {
                search = source->createCopy(pane);
                search->setProperty("toolbarTransferId", QStringLiteral("pane:%1:search_toolbar").arg(pane->toolbarConfigId()));
            }
        }
        if (search && pane->toolbarActions().contains(QLatin1String("search_toolbar"))) {
            pane->restoreToolbarConfiguration();
        }
    }
    for (QToolBar *candidate : toolbars()) {
        candidate->setAcceptDrops(false);
        candidate->installEventFilter(this);
    }
    for (QMenu *menu : menus()) {
        menu->setAcceptDrops(false);
        menu->installEventFilter(this);
    }
    connect(m_filter, &QLineEdit::textChanged, this, &ToolbarCustomizer::filterActions);
    connect(m_dock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (!visible && m_editing) {
            setEditing(false);
        }
    });

    restoreMenuCustomizations();
    restoreToolbar();
    applyToolbarLayout();
    populateActions();
    populateToolbarItems();
    // Remember the actions of a first run once the window has added them, so a later update's actions can be marked new.
    QTimer::singleShot(0, this, [this] {
        if (!KSharedConfig::openStateConfig()->group(QLatin1String(ToolbarGroup)).hasKey(KnownActionsKey)) {
            rememberReferenceNames();
        }
    });
}

void ToolbarCustomizer::setEditing(bool editing)
{
    if (editing && Settings::lockToolbars()) {
        if (QAction *action = m_actions->action(QStringLiteral("customize_main_toolbar"))) {
            action->setChecked(false);
        }
        return;
    }
    if (m_editing == editing) {
        return;
    }
    m_editing = editing;
    m_sessionSnapshots.clear();
    if (editing) {
        for (QToolBar *toolbar : toolbars()) {
            m_sessionSnapshots.insert(toolbarKey(toolbar), captureToolbar(toolbar));
        }
        const KConfigGroup state = KSharedConfig::openStateConfig()->group(QLatin1String(ToolbarGroup));
        m_newActions = ToolbarReference::newNames(state.readEntry(KnownActionsKey, QStringList()), referenceNames());
        populateActions();
    } else {
        // Actions shown during this session are no longer new.
        rememberReferenceNames();
        m_newActions.clear();
    }
    updateAddButton();
    m_actionList->viewport()->setAcceptDrops(editing);
    for (QToolBar *toolbar : toolbars()) {
        toolbar->setAcceptDrops(editing);
    }
    for (QMenu *menu : menus()) {
        menu->setAcceptDrops(editing);
    }
    if (editing) {
        installButtonFilter(nullptr);
    }
    // After the buttons show their chosen labels, which the list repeats.
    populateToolbarItems();
    if (editing) {
        m_dock->show();
        m_dock->raise();
    } else {
        m_dock->hide();
    }
    Q_EMIT editingChanged(editing);
}

void ToolbarCustomizer::applyAppearanceSettings()
{
    Qt::ToolButtonStyle style = Qt::ToolButtonIconOnly;
    switch (Settings::toolbarButtonStyle()) {
    case Settings::EnumToolbarButtonStyle::TextOnly:
        style = Qt::ToolButtonTextOnly;
        break;
    case Settings::EnumToolbarButtonStyle::TextBesideIcon:
        style = Qt::ToolButtonTextBesideIcon;
        break;
    case Settings::EnumToolbarButtonStyle::TextUnderIcon:
        style = Qt::ToolButtonTextUnderIcon;
        break;
    case Settings::EnumToolbarButtonStyle::IconOnly:
        break;
    default:
        break;
    }

    const int iconSize = Settings::toolbarIconSize();
    for (QToolBar *toolbar : toolbars()) {
        const int chosen = toolbar == m_toolbar ? toolbarGroup(toolbar).readEntry("ToolbarButtonStyle", -1) : -1;
        const Qt::ToolButtonStyle toolbarStyle =
            chosen == Qt::ToolButtonIconOnly || chosen == Qt::ToolButtonTextBesideIcon ? static_cast<Qt::ToolButtonStyle>(chosen) : style;
        toolbar->setToolButtonStyle(toolbarStyle);
        if (iconSize > 0) {
            toolbar->setIconSize(QSize(iconSize, iconSize));
        } else {
            toolbar->setIconSize(toolbar == m_toolbar ? QSize() : QSize(16, 16));
        }
        for (QAction *action : toolbar->actions()) {
            applyAppearance(action);
        }
    }
}

bool ToolbarCustomizer::prepareKdeToolbarEditor(QDomDocument &document)
{
    const QDomNodeList toolbars = document.elementsByTagName(QStringLiteral("ToolBar"));
    QDomElement element;
    for (int i = 0; i < toolbars.size(); ++i) {
        const QDomElement candidate = toolbars.at(i).toElement();
        if (candidate.attribute(QStringLiteral("name")) == m_toolbar->objectName()) {
            element = candidate;
            break;
        }
    }
    if (element.isNull()) {
        return false;
    }
    QList<QDomElement> entries;
    for (QAction *action : m_toolbar->actions()) {
        const QString kind = kindForAction(action);
        QDomElement entry = document.createElement(kind == QLatin1String("separator")    ? QStringLiteral("Separator")
                                                       : kind == QLatin1String("spacer") ? QStringLiteral("Spacer")
                                                                                         : QStringLiteral("Action"));
        if (kind == QLatin1String("action")) {
            QString name = persistenceName(action);
            if (name.isEmpty()) {
                finishKdeToolbarEditor();
                return false;
            }
            if (m_actions->action(name) != action) {
                const KConfigGroup settings =
                    KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QLatin1String(EntriesGroup)).group(action->objectName());
                QIcon icon = action->icon();
                if (auto *button = qobject_cast<QToolButton *>(m_toolbar->widgetForAction(action))) {
                    icon = button->icon();
                }
                auto *alias = new QAction(icon, action->text(), this);
                const QString label = ToolbarItems::appearance(settings, settings).label;
                alias->setIconText(label.isEmpty() ? action->iconText() : label);
                name = QStringLiteral("opus_toolbar_editor_") + QString::fromLatin1(name.toUtf8().toHex());
                if (m_actions->action(name)) {
                    delete alias;
                    finishKdeToolbarEditor();
                    return false;
                }
                m_actions->addAction(name, alias);
                m_editorAliases.append({alias, action, alias->icon().name(), alias->iconText()});
            }
            entry.setAttribute(QStringLiteral("name"), name);
        }
        entries.append(entry);
    }
    for (QDomNode child = element.firstChild(); !child.isNull();) {
        const QDomNode next = child.nextSibling();
        const QString tag = child.toElement().tagName();
        if (tag == QLatin1String("Action") || tag == QLatin1String("Separator") || tag == QLatin1String("Spacer")) {
            element.removeChild(child);
        }
        child = next;
    }
    for (const QDomElement &entry : std::as_const(entries)) {
        element.appendChild(entry);
    }
    return true;
}

void ToolbarCustomizer::finishKdeToolbarEditor()
{
    for (const EditorAlias &alias : std::as_const(m_editorAliases)) {
        m_actions->removeAction(alias.action);
    }
    m_editorAliases.clear();
}

void ToolbarCustomizer::prepareGuiRebuild()
{
    if (!m_toolbar) {
        return;
    }
    for (const EditorAlias &alias : std::as_const(m_editorAliases)) {
        auto *widgetAction = qobject_cast<QWidgetAction *>(alias.original.data());
        if (!widgetAction || !m_toolbar->actions().contains(widgetAction)) {
            continue;
        }
        QWidget *owner = m_window;
        const QStringList parts = persistenceName(widgetAction).split(QLatin1Char(':'));
        if (parts.size() == 3 && parts.first() == QLatin1String("pane")) {
            for (Pane *pane : m_panes) {
                if (pane->toolbarConfigId() == parts.at(1)) {
                    owner = pane;
                    break;
                }
            }
        }
        m_toolbar->removeAction(widgetAction);
        widgetAction->setParent(owner);
        if (QWidget *widget = widgetAction->defaultWidget()) {
            widget->setParent(owner);
        }
    }
}

void ToolbarCustomizer::toolbarRebuilt(KToolBar *toolbar)
{
    ++m_saveGeneration;
    m_saveScheduled = false;
    m_restoring = true;
    m_toolbar = toolbar;
    m_toolbar->setAcceptDrops(m_editing);
    m_toolbar->installEventFilter(this);
    for (EditorAlias &alias : m_editorAliases) {
        if (alias.original && m_toolbar->actions().contains(alias.action)) {
            KConfigGroup settings =
                KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QLatin1String(EntriesGroup)).group(alias.original->objectName());
            const QString iconName = alias.action->icon().name();
            if (iconName != alias.iconName) {
                if (iconName.isEmpty()) {
                    qWarning() << "Cannot persist an unnamed toolbar icon for" << alias.original->objectName();
                } else {
                    settings.writeEntry("IconName", iconName);
                }
            }
            const QString iconText = alias.action->iconText();
            if (iconText != alias.iconText) {
                if (iconText == alias.original->iconText()) {
                    settings.deleteEntry("ButtonText");
                } else {
                    settings.writeEntry("ButtonText", iconText);
                }
            }
            alias.iconName = iconName;
            alias.iconText = iconText;
            m_toolbar->insertAction(alias.action, alias.original);
            m_toolbar->removeAction(alias.action);
            alias.original->setVisible(true);
        }
    }
    m_defaultMenus.clear();
    for (QMenu *menu : menus()) {
        m_defaultMenus.append({menu, menu->actions()});
        menu->setAcceptDrops(m_editing);
        menu->installEventFilter(this);
    }
    restoreMenuCustomizations();
    applyToolbarLayout();
    installButtonFilter(nullptr);
    m_restoring = false;
    saveToolbar();
    applyAppearanceSettings();
    populateActions();
}

void ToolbarCustomizer::resetToDefaults()
{
    setEditing(false);
    ++m_saveGeneration;
    m_saveScheduled = false;
    m_restoring = true;

    KSharedConfig::Ptr config = KSharedConfig::openConfig();
    config->group(QLatin1String(ToolbarGroup)).deleteGroup();
    for (Pane *pane : std::as_const(m_panes)) {
        pane->resetToolbarConfiguration();
    }

    rebuildDefaultToolbar();
    m_window->addToolBar(Qt::TopToolBarArea, m_toolbar);

    for (const MenuSnapshot &snapshot : std::as_const(m_defaultMenus)) {
        if (snapshot.menu) {
            for (QAction *action : snapshot.menu->actions()) {
                snapshot.menu->removeAction(action);
            }
        }
    }
    for (const MenuSnapshot &snapshot : std::as_const(m_defaultMenus)) {
        if (snapshot.menu) {
            for (QAction *action : snapshot.actions) {
                snapshot.menu->addAction(action);
            }
        }
    }

    m_restoring = false;
    config->syncNow();
    installButtonFilter(nullptr);
    applyAppearanceSettings();
    populateActions();
}

void ToolbarCustomizer::rebuildDefaultToolbar()
{
    const QScopedValueRollback<bool> restoring(m_restoring, true);
    const QList<QAction *> currentActions = m_toolbar->actions();
    m_toolbar->clear();
    for (QAction *action : currentActions) {
        if (action->property("toolbarCustomizerOwned").toBool()) {
            action->deleteLater();
        }
    }
    for (const ToolbarSnapshot &snapshot : std::as_const(m_defaultToolbarActions)) {
        if (snapshot.action) {
            m_toolbar->addAction(snapshot.action);
        } else if (snapshot.kind == QLatin1String("separator")) {
            QAction *action = m_toolbar->addSeparator();
            action->setProperty("toolbarCustomizerOwned", true);
        } else if (snapshot.kind == QLatin1String("spacer")) {
            auto *widget = new QWidget;
            widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            widget->setMinimumWidth(16);
            QAction *action = m_toolbar->addWidget(widget);
            action->setProperty("toolbarSpacer", true);
            action->setProperty("toolbarCustomizerOwned", true);
        }
    }
}

QString ToolbarCustomizer::toolbarKey(QToolBar *toolbar) const
{
    const Pane *pane = paneFor(toolbar);
    return pane ? QStringLiteral("pane:") + pane->toolbarConfigId() : QStringLiteral("main");
}

QString ToolbarCustomizer::toolbarTitle(QToolBar *toolbar) const
{
    const Pane *pane = paneFor(toolbar);
    if (!pane) {
        return i18nc("@title", "Main Toolbar");
    }
    return pane->toolbarConfigId() == QLatin1String("Left") ? i18nc("@title", "First Pane Toolbar") : i18nc("@title", "Second Pane Toolbar");
}

KConfigGroup ToolbarCustomizer::toolbarGroup(QToolBar *toolbar) const
{
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    if (const Pane *pane = paneFor(toolbar)) {
        return config->group(QLatin1String(PaneToolbarsGroup)).group(pane->toolbarConfigId());
    }
    return config->group(QLatin1String(ToolbarGroup));
}

ToolbarItems::Snapshot ToolbarCustomizer::captureToolbar(QToolBar *toolbar) const
{
    return ToolbarItems::Snapshot::capture(toolbarGroup(toolbar), paneFor(toolbar) ? QStringList() : mainToolbarExcludedGroups());
}

Pane *ToolbarCustomizer::paneOwning(QAction *action) const
{
    const QStringList parts = action ? action->property("toolbarTransferId").toString().split(QLatin1Char(':')) : QStringList();
    if (parts.size() != 3 || parts.first() != QLatin1String("pane")) {
        return nullptr;
    }
    for (Pane *pane : m_panes) {
        if (pane->toolbarConfigId() == parts.at(1) && pane->toolbarAction(parts.at(2)) == action) {
            return pane;
        }
    }
    return nullptr;
}

bool ToolbarCustomizer::hasSessionChanges(QToolBar *toolbar) const
{
    const auto it = m_sessionSnapshots.constFind(toolbarKey(toolbar));
    return toolbar && it != m_sessionSnapshots.cend() && !(captureToolbar(toolbar) == *it);
}

void ToolbarCustomizer::revertToolbar(QToolBar *toolbar)
{
    if (!toolbar || !hasSessionChanges(toolbar)) {
        return;
    }
    const ToolbarItems::Snapshot snapshot = m_sessionSnapshots.value(toolbarKey(toolbar));
    if (Pane *pane = paneFor(toolbar)) {
        restorePaneToolbar(pane, &snapshot);
    } else if (toolbar == m_toolbar) {
        restoreMainToolbar(&snapshot);
    }
}

void ToolbarCustomizer::resetToolbar(QToolBar *toolbar)
{
    if (Pane *pane = paneFor(toolbar)) {
        restorePaneToolbar(pane, nullptr);
    } else if (toolbar && toolbar == m_toolbar) {
        restoreMainToolbar(nullptr);
    }
}

void ToolbarCustomizer::confirmResetToolbar(QToolBar *toolbar)
{
    const QPointer<QToolBar> guarded(toolbar);
    QMessageBox question(QMessageBox::Question,
                         i18nc("@title:window", "Reset Toolbar"),
                         i18nc("@info %1 is a toolbar name",
                               "Reset the %1 to its default items, labels, icons and button styles? "
                               "Other toolbars, menus and saved commands are not changed.",
                               toolbarTitle(toolbar)),
                         QMessageBox::Yes | QMessageBox::No,
                         m_window);
    question.setObjectName(QStringLiteral("toolbarResetConfirmation"));
    question.setDefaultButton(QMessageBox::No);
    question.button(QMessageBox::Yes)->setText(i18nc("@action:button", "Reset Toolbar"));
    if (question.exec() == QMessageBox::Yes && guarded) {
        resetToolbar(guarded);
    }
}

void ToolbarCustomizer::populateSessionMenu(QMenu *menu, bool reset)
{
    menu->clear();
    for (QToolBar *toolbar : toolbars()) {
        const QString title = toolbarTitle(toolbar);
        QAction *entry = menu->addAction(reset ? i18nc("@action:inmenu %1 is a toolbar name", "%1…", title) : title);
        const QString key = toolbarKey(toolbar);
        entry->setObjectName((reset ? QStringLiteral("reset:") : QStringLiteral("revert:")) + key);
        entry->setEnabled(reset ? !Settings::lockToolbars() : hasSessionChanges(toolbar));
        connect(entry, &QAction::triggered, this, [this, key, reset] {
            for (QToolBar *candidate : toolbars()) {
                if (toolbarKey(candidate) == key) {
                    reset ? confirmResetToolbar(candidate) : revertToolbar(candidate);
                    return;
                }
            }
        });
    }
}

void ToolbarCustomizer::restoreMainToolbar(const ToolbarItems::Snapshot *snapshot)
{
    ++m_saveGeneration;
    m_saveScheduled = false;
    const QScopedValueRollback<bool> restoring(m_restoring, true);
    KConfigGroup group = toolbarGroup(m_toolbar);
    const KConfigGroup entries = group.group(QLatin1String(EntriesGroup));
    // Pane toolbar items that use the main toolbar's choices keep their appearance.
    for (Pane *pane : std::as_const(m_panes)) {
        for (QAction *action : pane->toolBar()->actions()) {
            const QString name = action->objectName();
            if (!name.isEmpty() && name != QLatin1String(CustomizeToolbarAction)) {
                const KConfigGroup own = entryGroups(action, pane->toolBar()).first;
                ToolbarItems::keepSharedAppearance(own,
                                                   entries.group(name),
                                                   snapshot ? snapshot->entries({QLatin1String(EntriesGroup), name}) : QMap<QString, QString>());
            }
        }
    }
    QList<QPair<Pane *, QAction *>> paneButtons;
    for (QAction *action : m_toolbar->actions()) {
        if (Pane *pane = paneOwning(action)) {
            paneButtons.append({pane, action});
        }
    }
    (snapshot ? *snapshot : ToolbarItems::Snapshot()).restore(group, mainToolbarExcludedGroups());
    if (group.hasKey("Actions")) {
        // Pane buttons that are on their pane toolbars now stay there.
        QStringList items = group.readEntry("Actions", QStringList());
        items.removeIf([this](const QString &item) {
            QAction *action = item.startsWith(QLatin1String("action:pane:")) ? actionForPersistenceName(item.mid(7)) : nullptr;
            const Pane *pane = paneOwning(action);
            return pane && pane->toolBar()->actions().contains(action) && action->isVisible();
        });
        group.writeEntry("Actions", items);
        group.syncNow();
        restoreToolbar();
    } else {
        rebuildDefaultToolbar();
    }
    if (group.hasKey("ToolbarArea")) {
        applyToolbarLayout();
    } else {
        m_window->addToolBar(Qt::TopToolBarArea, m_toolbar);
    }
    // Pane buttons that leave the main toolbar go back to their pane toolbars.
    for (const auto &[pane, action] : std::as_const(paneButtons)) {
        if (!m_toolbar->actions().contains(action)) {
            pane->returnToolbarAction(action);
        }
    }
    installButtonFilter(nullptr);
    applyAppearanceSettings();
    populateActions();
}

void ToolbarCustomizer::restorePaneToolbar(Pane *pane, const ToolbarItems::Snapshot *snapshot)
{
    ++m_saveGeneration;
    m_saveScheduled = false;
    const QScopedValueRollback<bool> restoring(m_restoring, true);
    QList<QAction *> onMainToolbar;
    for (QAction *action : m_toolbar->actions()) {
        if (paneOwning(action) == pane) {
            onMainToolbar.append(action);
        }
    }
    pane->resetToolbarConfiguration();
    KConfigGroup group = toolbarGroup(pane->toolBar());
    if (snapshot) {
        snapshot->restore(group);
        pane->restoreToolbarConfiguration();
    } else {
        // A reset item looks as its action does, even where the main toolbar has its own choices.
        const KConfigGroup shared = toolbarGroup(m_toolbar).group(QLatin1String(EntriesGroup));
        for (QAction *action : pane->toolBar()->actions()) {
            const QString name = action->objectName();
            if (!name.isEmpty() && name != QLatin1String(CustomizeToolbarAction) && shared.group(name).exists()) {
                ToolbarItems::resetAppearance(group.group(QLatin1String(EntriesGroup)).group(name), shared.group(name));
            }
        }
    }
    // The main toolbar keeps the pane's buttons that are on it.
    for (QAction *action : std::as_const(onMainToolbar)) {
        pane->removeToolbarAction(action);
        action->setVisible(true);
    }
    pane->resolveCustomToolbarItems();
    installButtonFilter(nullptr);
    applyAppearanceSettings();
    populateActions();
}

bool ToolbarCustomizer::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::FocusIn) {
        for (Pane *pane : m_panes) {
            QAction *search = pane->toolbarAction(QStringLiteral("search_toolbar"));
            if (search && pane->toolBar()->widgetForAction(search) == watched) {
                Q_EMIT pane->activated();
                break;
            }
        }
    }
    if (auto *menu = qobject_cast<QMenu *>(watched)) {
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts)) {
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts)) {
                handleMenuDrop(menu, drop->mimeData(), drop->position().toPoint());
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonPress && m_editing) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            m_pressedMenu = menu;
            m_pressedAction = menu->actionAt(mouse->position().toPoint());
            m_pressPosition = mouse->position().toPoint();
        } else if (event->type() == QEvent::MouseMove && m_editing && m_pressedMenu == menu && m_pressedAction) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if ((mouse->buttons() & Qt::LeftButton) && (mouse->position().toPoint() - m_pressPosition).manhattanLength() >= QApplication::startDragDistance()) {
                const QString menuName = menu->objectName();
                if (!menuName.isEmpty() && !m_pressedAction->objectName().isEmpty()) {
                    auto *mimeData = new QMimeData;
                    const QString name = QStringLiteral("menu:%1:%2").arg(menuName, m_pressedAction->objectName());
                    mimeData->setData(QLatin1String(ToolbarMimeType), mimePayload(QStringLiteral("menu"), QStringLiteral("action"), name));
                    QDrag drag(menu);
                    drag.setMimeData(mimeData);
                    drag.exec(Qt::MoveAction);
                    m_pressedAction = nullptr;
                    m_pressedMenu = nullptr;
                    return true;
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_pressedAction = nullptr;
            m_pressedMenu = nullptr;
        }
    }
    auto *targetToolbar = qobject_cast<QToolBar *>(watched);
    if (targetToolbar && toolbars().contains(targetToolbar)) {
        if (targetToolbar == m_toolbar && !m_restoring && event->type() == QEvent::Move && m_window->isVisible()) {
            QTimer::singleShot(0, this, [this] {
                if (!m_toolbar || m_restoring || m_toolbar->isFloating()) {
                    return;
                }
                const Qt::ToolBarArea area = m_window->toolBarArea(m_toolbar);
                if (area != Qt::NoToolBarArea) {
                    KConfigGroup group = toolbarGroup(m_toolbar);
                    group.writeEntry("ToolbarArea", int(area));
                    group.syncNow();
                }
            });
        }
        if (event->type() == QEvent::ContextMenu) {
            if (m_forwardingNativeMenu) {
                m_forwardingNativeMenu = false;
            } else {
                showToolbarMenu(targetToolbar, static_cast<QContextMenuEvent *>(event)->globalPos());
                return true;
            }
        }
        if (event->type() == QEvent::ActionAdded || event->type() == QEvent::ActionRemoved || event->type() == QEvent::ActionChanged) {
            scheduleToolbarItems();
        }
        if (targetToolbar != m_toolbar && event->type() == QEvent::ActionAdded) {
            // Pane toolbars gain custom items when a saved layout is applied, outside this customizer.
            const QPointer<QAction> added = static_cast<QActionEvent *>(event)->action();
            QTimer::singleShot(0, this, [this, added] {
                if (added) {
                    installButtonFilter(added);
                }
            });
        }
        if (targetToolbar == m_toolbar && !m_restoring && !m_saveScheduled
            && (event->type() == QEvent::ActionAdded || event->type() == QEvent::ActionRemoved)) {
            m_saveScheduled = true;
            const quint64 generation = m_saveGeneration;
            QTimer::singleShot(0, this, [this, generation] {
                if (generation != m_saveGeneration) {
                    return;
                }
                m_saveScheduled = false;
                if (!m_restoring) {
                    installButtonFilter(nullptr);
                    saveToolbar();
                    populateActions();
                }
            });
        }
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts)) {
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts)) {
                handleToolbarDrop(drop->mimeData(), drop->position().toPoint(), targetToolbar);
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        }
    } else if (watched == m_actionList->viewport()) {
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts) && (parts.at(0) == QLatin1String("toolbar") || parts.at(0) == QLatin1String("pane"))) {
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent *>(event);
            QStringList parts;
            if (m_editing && parsePayload(drop->mimeData(), &parts) && (parts.at(0) == QLatin1String("toolbar") || parts.at(0) == QLatin1String("pane"))) {
                if (parts.at(0) == QLatin1String("toolbar")) {
                    removeToolbarItem(parts.at(1), parts.at(2));
                } else if (QAction *action = actionForPersistenceName(parts.at(2))) {
                    for (Pane *pane : m_panes) {
                        if (pane->toolBar()->actions().contains(action)) {
                            pane->removeToolbarAction(action);
                        }
                    }
                }
                drop->setDropAction(Qt::MoveAction);
                drop->accept();
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            m_palettePressPosition = static_cast<QMouseEvent *>(event)->position().toPoint();
        } else if (event->type() == QEvent::MouseMove && m_editing) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if ((mouse->buttons() & Qt::LeftButton)
                && (mouse->position().toPoint() - m_palettePressPosition).manhattanLength() >= QApplication::startDragDistance()) {
                startPaletteDrag(m_palettePressPosition);
                return true;
            }
        }
    } else if (qobject_cast<QWidget *>(watched)
               && (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonRelease
                   || event->type() == QEvent::ContextMenu)) {
        QAction *action = actionForButton(watched);
        if (event->type() == QEvent::MouseButtonPress && m_editing) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() == Qt::LeftButton) {
                m_pressedAction = action;
                m_pressPosition = mouse->position().toPoint();
            }
        } else if (event->type() == QEvent::MouseMove && m_editing && m_pressedAction) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            if ((mouse->buttons() & Qt::LeftButton) && (mouse->position().toPoint() - m_pressPosition).manhattanLength() >= QApplication::startDragDistance()) {
                for (QToolBar *toolbar : toolbars()) {
                    if (toolbar->widgetForAction(m_pressedAction) == watched) {
                        startActionDrag(m_pressedAction, toolbar);
                        break;
                    }
                }
                m_pressedAction = nullptr;
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            m_pressedAction = nullptr;
        } else if (event->type() == QEvent::ContextMenu && m_editing && action) {
            for (QToolBar *toolbar : toolbars()) {
                if (toolbar->widgetForAction(action) == watched) {
                    showActionMenu(action, static_cast<QContextMenuEvent *>(event)->globalPos());
                    return true;
                }
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void ToolbarCustomizer::addToolbarLayoutMenu(QMenu *menu)
{
    QMenu *position = menu->addMenu(i18nc("@title:menu", "Toolbar Position"));
    position->setEnabled(!Settings::lockToolbars());
    for (const auto &[name, label, area] : {std::tuple{QStringLiteral("toolbarPositionTop"), i18nc("@action:inmenu", "Top"), Qt::TopToolBarArea},
                                            std::tuple{QStringLiteral("toolbarPositionBottom"), i18nc("@action:inmenu", "Bottom"), Qt::BottomToolBarArea},
                                            std::tuple{QStringLiteral("toolbarPositionLeft"), i18nc("@action:inmenu", "Left Edge"), Qt::LeftToolBarArea},
                                            std::tuple{QStringLiteral("toolbarPositionRight"), i18nc("@action:inmenu", "Right Edge"), Qt::RightToolBarArea}}) {
        QAction *choice = position->addAction(label);
        choice->setObjectName(name);
        choice->setCheckable(true);
        choice->setChecked(m_window->toolBarArea(m_toolbar) == area);
        connect(choice, &QAction::triggered, this, [this, area] {
            KConfigGroup group = toolbarGroup(m_toolbar);
            group.writeEntry("ToolbarArea", int(area));
            group.syncNow();
            m_window->addToolBar(area, m_toolbar);
        });
    }
    QMenu *labels = menu->addMenu(i18nc("@title:menu", "Toolbar Labels"));
    const int chosen = toolbarGroup(m_toolbar).readEntry("ToolbarButtonStyle", -1);
    for (const auto &[name, label, style] :
         {std::tuple{QStringLiteral("toolbarStyleDefault"), i18nc("@action:inmenu", "Use Global Setting"), -1},
          std::tuple{QStringLiteral("toolbarStyleIcons"), i18nc("@action:inmenu", "Icons Only"), int(Qt::ToolButtonIconOnly)},
          std::tuple{QStringLiteral("toolbarStyleTextBeside"), i18nc("@action:inmenu", "Labels Beside Icons"), int(Qt::ToolButtonTextBesideIcon)}}) {
        QAction *choice = labels->addAction(label);
        choice->setObjectName(name);
        choice->setCheckable(true);
        choice->setChecked(chosen == style);
        connect(choice, &QAction::triggered, this, [this, style] {
            KConfigGroup group = toolbarGroup(m_toolbar);
            if (style < 0) {
                group.deleteEntry("ToolbarButtonStyle");
            } else {
                group.writeEntry("ToolbarButtonStyle", style);
            }
            group.syncNow();
            applyAppearanceSettings();
        });
    }
}

void ToolbarCustomizer::applyToolbarLayout()
{
    const int area = toolbarGroup(m_toolbar).readEntry("ToolbarArea", 0);
    if (area == Qt::LeftToolBarArea || area == Qt::RightToolBarArea || area == Qt::TopToolBarArea || area == Qt::BottomToolBarArea) {
        m_window->addToolBar(static_cast<Qt::ToolBarArea>(area), m_toolbar);
    }
}

void ToolbarCustomizer::showToolbarMenu(QToolBar *toolbar, const QPoint &globalPosition)
{
    QMenu menu(m_window);
    menu.setObjectName(QStringLiteral("toolbarContextMenu"));
    QAction *nativeMenu = nullptr;
    if (toolbar == m_toolbar) {
        if (QAction *customize = m_actions->action(QStringLiteral("customize_main_toolbar"))) {
            menu.addAction(customize);
        }
        if (QAction *configure = m_actions->action(QStringLiteral("options_configure_toolbars"))) {
            menu.addAction(configure);
        }
        nativeMenu = menu.addAction(i18nc("@action:inmenu", "KDE Toolbar Options…"));
        nativeMenu->setObjectName(QStringLiteral("nativeToolbarOptions"));
        addToolbarLayoutMenu(&menu);
    } else {
        for (Pane *pane : m_panes) {
            if (pane->toolBar() == toolbar) {
                if (QAction *configure = pane->toolbarAction(QStringLiteral("paneCustomizeToolbar"))) {
                    menu.addAction(configure);
                }
                break;
            }
        }
    }
    menu.addSeparator();
    QAction *revert = nullptr;
    if (m_editing) {
        revert = menu.addAction(i18nc("@action:inmenu", "Revert Changes to This Toolbar"));
        revert->setObjectName(QStringLiteral("toolbarRevertChanges"));
        revert->setEnabled(hasSessionChanges(toolbar));
    }
    QAction *reset = menu.addAction(i18nc("@action:inmenu", "Reset This Toolbar…"));
    reset->setObjectName(QStringLiteral("toolbarResetToolbar"));
    reset->setEnabled(!Settings::lockToolbars());
    menu.addSeparator();
    QAction *settings = menu.addAction(i18nc("@action:inmenu", "Toolbar Settings…"));
    settings->setObjectName(QStringLiteral("toolbarSettings"));
    connect(settings, &QAction::triggered, this, &ToolbarCustomizer::toolbarSettingsRequested);
    QPointer<QToolBar> guardedToolbar(toolbar);
    QAction *chosen = menu.exec(globalPosition);
    if (!guardedToolbar || !chosen) {
        return;
    }
    if (chosen == revert) {
        revertToolbar(guardedToolbar);
    } else if (chosen == reset) {
        confirmResetToolbar(guardedToolbar);
    } else if (chosen == nativeMenu && nativeMenu) {
        m_forwardingNativeMenu = true;
        QContextMenuEvent event(QContextMenuEvent::Mouse, guardedToolbar->mapFromGlobal(globalPosition), globalPosition);
        QApplication::sendEvent(guardedToolbar, &event);
    }
}

void ToolbarCustomizer::populateActions()
{
    m_actionList->clear();
    m_referenceEntries.clear();
    const QList<QToolBar *> availableToolbars = toolbars();
    const QHash<QAction *, QString> locations = menuLocations();
    QList<ToolbarReference::Entry> entries;
    QHash<QString, QAction *> actionsByName;
    for (QAction *action : m_actions->actions()) {
        const QString name = action->objectName();
        if (name.isEmpty() || action->text().isEmpty() || action->isSeparator() || name == QLatin1String("customize_main_toolbar")
            || (name != QLatin1String("search_toolbar") && !ToolbarItems::isCustomItem(name)
                && std::any_of(availableToolbars.cbegin(), availableToolbars.cend(), [action](QToolBar *toolbar) {
                       return toolbar->actions().contains(action);
                   }))) {
            continue;
        }
        ToolbarReference::Entry entry;
        entry.name = name;
        entry.label = KLocalizedString::removeAcceleratorMarker(action->text());
        entry.location = locations.value(action);
        entry.shortcut = action->shortcut().toString(QKeySequence::NativeText);
        const QString toolTip = KLocalizedString::removeAcceleratorMarker(action->toolTip());
        entry.description = toolTip != entry.label ? toolTip : action->statusTip();
        entry.isNew = m_newActions.contains(name);
        entries.append(entry);
        actionsByName.insert(name, action);
    }
    for (Pane *pane : m_panes) {
        QAction *location = pane->toolbarAction(QStringLiteral("paneLocation"));
        if (!location) {
            continue;
        }
        ToolbarReference::Entry entry;
        entry.name = persistenceName(location);
        entry.label = i18nc("@item:inlistbox %1 is a pane name", "%1 Location Bar", pane->displayName());
        entries.append(entry);
        actionsByName.insert(entry.name, location);
    }
    ToolbarReference::sort(entries);
    int newCount = 0;
    for (const ToolbarReference::Entry &entry : std::as_const(entries)) {
        QStringList details;
        if (entry.isNew) {
            details.append(i18nc("@item:inlistbox marks an action added since the toolbars were last customized", "New"));
            ++newCount;
        }
        if (!entry.location.isEmpty()) {
            details.append(entry.location);
        }
        if (!entry.shortcut.isEmpty()) {
            details.append(entry.shortcut);
        }
        const QString text =
            details.isEmpty() ? entry.label : entry.label + QLatin1Char('\n') + details.join(i18nc("@item:inlistbox separator between action details", " · "));
        auto *item = new QListWidgetItem(actionsByName.value(entry.name)->icon(), text, m_actionList);
        item->setData(Qt::UserRole, QStringLiteral("action"));
        item->setData(Qt::UserRole + 1, entry.name);
        item->setData(Qt::UserRole + 2, entry.isNew);
        QStringList toolTip{entry.label};
        if (!entry.location.isEmpty()) {
            toolTip.append(i18nc("@info:tooltip %1 is a menu path", "Menu: %1", entry.location));
        }
        if (!entry.shortcut.isEmpty()) {
            toolTip.append(i18nc("@info:tooltip %1 is a keyboard shortcut", "Shortcut: %1", entry.shortcut));
        }
        if (!entry.description.isEmpty()) {
            toolTip.append(entry.description);
        }
        item->setToolTip(toolTip.join(QLatin1Char('\n')));
        if (entry.isNew) {
            QFont font = item->font();
            font.setBold(true);
            item->setFont(font);
        }
        m_referenceEntries.insert(entry.name, entry);
    }
    for (const auto &[kind, label] : {qMakePair(QStringLiteral("separator"), i18nc("@item:inlistbox", "Separator")),
                                      qMakePair(QStringLiteral("spacer"), i18nc("@item:inlistbox", "Expanding Spacer"))}) {
        auto *item = new QListWidgetItem(label, m_actionList);
        item->setData(Qt::UserRole, kind);
    }
    m_newActionsNote->setText(i18ncp("@info",
                                     "One action is new since you last customized the toolbars; it is listed first.",
                                     "%1 actions are new since you last customized the toolbars; they are listed first.",
                                     newCount));
    m_newActionsNote->setVisible(newCount > 0);
    filterActions(m_filter->text());
    updateAddButton();
}

QStringList ToolbarCustomizer::referenceNames() const
{
    QStringList names;
    for (QAction *action : m_actions->actions()) {
        const QString name = action->objectName();
        // Saved commands are the user's own, so they are never new.
        if (!name.isEmpty() && !action->text().isEmpty() && !action->isSeparator() && name != QLatin1String("customize_main_toolbar")
            && !ToolbarItems::isCustomItem(name)) {
            names.append(name);
        }
    }
    return names;
}

void ToolbarCustomizer::rememberReferenceNames()
{
    KConfigGroup state = KSharedConfig::openStateConfig()->group(QLatin1String(ToolbarGroup));
    state.writeEntry(KnownActionsKey, ToolbarReference::knownNames(state.readEntry(KnownActionsKey, QStringList()), referenceNames()));
    state.syncNow();
}

QHash<QAction *, QString> ToolbarCustomizer::menuLocations() const
{
    QHash<QAction *, QString> result;
    if (!m_menuBar) {
        return result;
    }
    const std::function<void(const QList<QAction *> &, const QString &, int)> walk = [&](const QList<QAction *> &actions, const QString &path, int depth) {
        for (QAction *action : actions) {
            if (QMenu *menu = action->menu()) {
                const QString title = KLocalizedString::removeAcceleratorMarker(menu->title());
                if (depth < 8 && !title.isEmpty()) {
                    walk(menu->actions(), path.isEmpty() ? title : i18nc("@item:inlistbox %1 is a menu, %2 its submenu", "%1 › %2", path, title), depth + 1);
                }
            } else if (!path.isEmpty() && !result.contains(action)) {
                result.insert(action, path);
            }
        }
    };
    walk(m_menuBar->actions(), QString(), 0);
    return result;
}

bool ToolbarCustomizer::canAddItem(QListWidgetItem *item, QToolBar *toolbar) const
{
    if (!item || !toolbar) {
        return false;
    }
    const QString kind = item->data(Qt::UserRole).toString();
    const QString name = item->data(Qt::UserRole + 1).toString();
    Pane *pane = paneFor(toolbar);
    if (name.startsWith(QLatin1String("pane:")) && name.endsWith(QLatin1String(":paneLocation"))) {
        QAction *location = actionForPersistenceName(name);
        if (!location || (pane && pane != paneOwning(location))) {
            return false;
        }
        return !toolbar->actions().contains(location);
    }
    if (!pane) {
        return toolbar == m_toolbar && (kind != QLatin1String("action") || !toolbar->actions().contains(m_actions->action(name)));
    }
    if (kind != QLatin1String("action")) {
        // Pane toolbars have no separators or expanding spaces.
        return false;
    }
    if (name == QLatin1String("search_toolbar")) {
        return !toolbar->actions().contains(pane->toolbarAction(name));
    }
    if (ToolbarItems::isCustomItem(name)) {
        QAction *existing = pane->toolbarAction(name);
        return !existing || !pane->toolBar()->actions().contains(existing);
    }
    // A pane toolbar takes only the pane's own counterparts of window actions.
    QAction *counterpart = pane->toolbarActionForSharedAction(name);
    const QList<QToolBar *> availableToolbars = toolbars();
    return counterpart && std::none_of(availableToolbars.cbegin(), availableToolbars.cend(), [counterpart](QToolBar *candidate) {
               return candidate->actions().contains(counterpart);
           });
}

void ToolbarCustomizer::addItem(QListWidgetItem *item, QToolBar *toolbar)
{
    if (!m_editing || !canAddItem(item, toolbar)) {
        return;
    }
    const int row = m_actionList->row(item);
    QMimeData mimeData;
    mimeData.setData(QLatin1String(ToolbarMimeType),
                     mimePayload(QStringLiteral("palette"), item->data(Qt::UserRole).toString(), item->data(Qt::UserRole + 1).toString()));
    handleToolbarDrop(&mimeData, QPoint(), toolbar, true);
    // Keep the keyboard's place in the list, which was rebuilt without the added action.
    for (int candidate = qMin(row, m_actionList->count() - 1); candidate >= 0; --candidate) {
        if (!m_actionList->item(candidate)->isHidden()) {
            m_actionList->setCurrentRow(candidate);
            break;
        }
    }
}

void ToolbarCustomizer::populateAddMenu(QMenu *menu, bool prefixed)
{
    menu->clear();
    for (QToolBar *toolbar : toolbars()) {
        const QString title = toolbarTitle(toolbar);
        QAction *entry = menu->addAction(prefixed ? i18nc("@action:inmenu %1 is a toolbar name", "Add to %1", title) : title);
        const QString key = toolbarKey(toolbar);
        entry->setObjectName(QStringLiteral("add:") + key);
        QListWidgetItem *item = m_actionList->currentItem();
        entry->setEnabled(m_editing && item && !item->isHidden() && canAddItem(item, toolbar));
        connect(entry, &QAction::triggered, this, [this, key] {
            for (QToolBar *candidate : toolbars()) {
                if (toolbarKey(candidate) == key) {
                    addItem(m_actionList->currentItem(), candidate);
                    return;
                }
            }
        });
    }
}

void ToolbarCustomizer::updateAddButton()
{
    QListWidgetItem *item = m_actionList->currentItem();
    m_addButton->setEnabled(m_editing && item && !item->isHidden());
}

QList<QAction *> ToolbarCustomizer::listedToolbarItems(QToolBar *toolbar) const
{
    QList<QAction *> listed;
    if (!toolbar) {
        return listed;
    }
    for (QAction *action : toolbar->actions()) {
        // Hidden entries and a pane's own Customize Toolbar button are not toolbar items to arrange.
        if (action->isVisible() && action->objectName() != QLatin1String(CustomizeToolbarAction)) {
            listed.append(action);
        }
    }
    return listed;
}

QToolBar *ToolbarCustomizer::toolbarForKey(const QString &key) const
{
    for (QToolBar *toolbar : toolbars()) {
        if (toolbar && toolbarKey(toolbar) == key) {
            return toolbar;
        }
    }
    return nullptr;
}

void ToolbarCustomizer::populateToolbarItems()
{
    m_itemsScheduled = false;
    QList<QPair<QString, QString>> titles;
    for (QToolBar *toolbar : toolbars()) {
        if (toolbar) {
            titles.append({toolbarKey(toolbar), toolbarTitle(toolbar)});
        }
    }
    m_itemsEditor->setToolbars(titles);
    QToolBar *toolbar = toolbarForKey(m_itemsEditor->currentToolbar());
    QList<ToolbarItemsEditor::Item> items;
    for (QAction *action : listedToolbarItems(toolbar)) {
        ToolbarItemsEditor::Item item;
        item.action = action;
        const QString kind = kindForAction(action);
        if (kind == QLatin1String("separator")) {
            item.label = i18nc("@item:inlistbox", "Separator");
            item.hasOptions = false;
        } else if (kind == QLatin1String("spacer")) {
            item.label = i18nc("@item:inlistbox", "Expanding Spacer");
            item.hasOptions = false;
        } else {
            // The button shows any label chosen for this toolbar.
            const auto *button = qobject_cast<QToolButton *>(toolbar->widgetForAction(action));
            const QString text = button && !button->text().isEmpty() ? button->text() : action->iconText();
            item.label = KLocalizedString::removeAcceleratorMarker(text.isEmpty() ? action->text() : text);
            item.icon = button ? button->icon() : action->icon();
            item.toolTip = KLocalizedString::removeAcceleratorMarker(action->toolTip());
        }
        items.append(item);
    }
    m_itemsEditor->setItems(items);
    m_itemsEditor->setEnabled(m_editing);
}

void ToolbarCustomizer::scheduleToolbarItems()
{
    if (m_itemsScheduled || !m_editing) {
        return;
    }
    m_itemsScheduled = true;
    QTimer::singleShot(0, this, &ToolbarCustomizer::populateToolbarItems);
}

void ToolbarCustomizer::moveToolbarItem(QAction *action, int offset)
{
    QToolBar *toolbar = toolbarForKey(m_itemsEditor->currentToolbar());
    if (!toolbar || !toolbar->actions().contains(action)) {
        toolbar = toolbarFor(action);
    }
    if (!m_editing || !toolbar || (offset != -1 && offset != 1)) {
        return;
    }
    const QList<QAction *> listed = listedToolbarItems(toolbar);
    const int index = listed.indexOf(action);
    if (index < 0 || index + offset < 0 || index + offset >= listed.size()) {
        return;
    }
    // Earlier goes before the previous entry; later goes before the entry after the next one, or to the end.
    QAction *before = offset < 0 ? listed.at(index - 1) : (index + 2 < listed.size() ? listed.at(index + 2) : nullptr);
    if (Pane *pane = paneFor(toolbar)) {
        pane->moveToolbarAction(action, before);
    } else {
        const QScopedValueRollback<bool> restoring(m_restoring, true);
        if (!before) {
            // After the last listed entry, which may be followed by hidden ones.
            const QList<QAction *> all = toolbar->actions();
            const int last = all.indexOf(listed.last());
            before = last + 1 < all.size() ? all.at(last + 1) : nullptr;
        }
        toolbar->removeAction(action);
        toolbar->insertAction(before, action);
        saveToolbar();
    }
    // The moved entry has a new button, which needs the customizer's handling and appearance again.
    installButtonFilter(action);
    populateToolbarItems();
    m_itemsEditor->setCurrentAction(action);
}

void ToolbarCustomizer::removeFromToolbar(QAction *action)
{
    QToolBar *toolbar = toolbarForKey(m_itemsEditor->currentToolbar());
    if (!toolbar || !toolbar->actions().contains(action)) {
        toolbar = toolbarFor(action);
    }
    if (!m_editing || !toolbar) {
        return;
    }
    // Removing an entry never deletes the saved command or action it shows (#493).
    if (Pane *pane = paneFor(toolbar)) {
        pane->removeToolbarAction(action);
        populateActions();
    } else {
        const QString kind = kindForAction(action);
        removeToolbarItem(kind, kind == QLatin1String("action") ? persistenceName(action) : action->objectName());
    }
    populateToolbarItems();
}

QList<QMenu *> ToolbarCustomizer::menus() const
{
    return m_menuBar ? m_menuBar->findChildren<QMenu *>() : QList<QMenu *>{};
}

QList<QToolBar *> ToolbarCustomizer::toolbars() const
{
    QList<QToolBar *> result{m_toolbar};
    for (Pane *pane : m_panes) {
        result.append(pane->toolBar());
    }
    return result;
}

void ToolbarCustomizer::filterActions(const QString &text)
{
    for (int row = 0; row < m_actionList->count(); ++row) {
        QListWidgetItem *item = m_actionList->item(row);
        ToolbarReference::Entry entry = m_referenceEntries.value(item->data(Qt::UserRole + 1).toString());
        if (item->data(Qt::UserRole).toString() != QLatin1String("action")) {
            entry.label = item->text();
        }
        item->setHidden(!ToolbarReference::matches(entry, text));
    }
    updateAddButton();
}

void ToolbarCustomizer::installButtonFilter(QAction *action)
{
    QList<QPair<QToolBar *, QAction *>> candidates;
    for (QToolBar *toolbar : toolbars()) {
        const QList<QAction *> actions = action ? QList<QAction *>{action} : toolbar->actions();
        for (QAction *candidate : actions) {
            if (toolbar->actions().contains(candidate)) {
                candidates.append({toolbar, candidate});
            }
        }
    }
    for (const auto &[toolbar, candidate] : candidates) {
        if (toolbar == m_toolbar && qobject_cast<QWidgetAction *>(candidate)) {
            const QStringList parts = persistenceName(candidate).split(QLatin1Char(':'));
            if (parts.size() == 3 && parts.first() == QLatin1String("pane")) {
                for (Pane *pane : m_panes) {
                    if (pane->toolbarConfigId() == parts.at(1)) {
                        candidate->setParent(pane);
                        break;
                    }
                }
            }
        }
        if (kindForAction(candidate) == QLatin1String("spacer")) {
            candidate->setProperty("toolbarSpacer", true);
        }
        if ((candidate->isSeparator() || kindForAction(candidate) == QLatin1String("spacer")) && candidate->objectName().isEmpty()) {
            const QString prefix = candidate->isSeparator() ? QStringLiteral("opus_toolbar_separator_") : QStringLiteral("opus_toolbar_spacer_");
            candidate->setObjectName(prefix + QUuid::createUuid().toString(QUuid::WithoutBraces));
        }
        QWidget *widget = toolbar->widgetForAction(candidate);
        if (widget && !widget->property("toolbarCustomizerInstalled").toBool()) {
            widget->setProperty("toolbarCustomizerInstalled", true);
            widget->installEventFilter(this);
        }
        if (widget && !candidate->property("toolbarCustomizerAppearanceConnected").toBool()) {
            candidate->setProperty("toolbarCustomizerAppearanceConnected", true);
            connect(candidate, &QAction::changed, this, [this, candidate] {
                applyAppearance(candidate);
            });
        }
        applyAppearance(candidate);
    }
}

QAction *ToolbarCustomizer::actionForButton(QObject *button) const
{
    for (QToolBar *toolbar : toolbars()) {
        for (QAction *action : toolbar->actions()) {
            if (toolbar->widgetForAction(action) == button) {
                return action->objectName() == QLatin1String("paneCustomizeToolbar") ? nullptr : action;
            }
        }
    }
    return nullptr;
}

QAction *ToolbarCustomizer::actionForPersistenceName(const QString &name) const
{
    if (name.startsWith(QLatin1String("pane:"))) {
        const QStringList parts = name.split(QLatin1Char(':'));
        if (parts.size() == 3) {
            for (Pane *pane : m_panes) {
                if (pane->toolbarConfigId() == parts.at(1)) {
                    return pane->toolbarAction(parts.at(2));
                }
            }
        }
        return nullptr;
    }
    return m_actions->action(name);
}

QAction *ToolbarCustomizer::toolbarItem(const QString &name) const
{
    if (QAction *action = actionForPersistenceName(name)) {
        return action;
    }
    // An unavailable custom item has no window action, only its place on the main toolbar.
    for (QAction *action : m_toolbar->actions()) {
        if (qobject_cast<CustomToolbarItem *>(action) && action->objectName() == name) {
            return action;
        }
    }
    return nullptr;
}

QAction *ToolbarCustomizer::mainToolbarCustomItem(const QString &name)
{
    if (QAction *action = toolbarItem(name)) {
        return action;
    }
    const KConfigGroup customization = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    auto *item = new CustomToolbarItem(name, ToolbarItems::rememberedLabel(customization, name), this);
    item->setProperty("toolbarCustomizerOwned", true);
    return item;
}

void ToolbarCustomizer::keepCustomItem(QAction *action)
{
    if (!action || !m_toolbar || !m_toolbar->actions().contains(action) || !ToolbarItems::isCustomItem(action->objectName())) {
        return;
    }
    KConfigGroup customization = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    ToolbarItems::rememberLabel(customization, action->objectName(), action->iconText());
    auto *item = new CustomToolbarItem(action->objectName(), action->iconText(), this);
    item->setProperty("toolbarCustomizerOwned", true);
    // The swap keeps the saved name in place, so the toolbar isn't saved again.
    const QScopedValueRollback<bool> restoring(m_restoring, true);
    m_toolbar->insertAction(action, item);
    m_toolbar->removeAction(action);
    installButtonFilter(item);
}

void ToolbarCustomizer::refreshCustomItems()
{
    if (m_toolbar) {
        const QScopedValueRollback<bool> restoring(m_restoring, true);
        for (QAction *action : m_toolbar->actions()) {
            if (!qobject_cast<CustomToolbarItem *>(action)) {
                continue;
            }
            if (QAction *source = m_actions->action(action->objectName())) {
                if (!m_toolbar->actions().contains(source)) {
                    m_toolbar->insertAction(action, source);
                }
                m_toolbar->removeAction(action);
                action->deleteLater();
            }
        }
    }
    for (Pane *pane : std::as_const(m_panes)) {
        pane->resolveCustomToolbarItems();
    }
    installButtonFilter(nullptr);
    populateActions();
}

QString ToolbarCustomizer::persistenceName(QAction *action) const
{
    const QString transferId = action->property("toolbarTransferId").toString();
    return transferId.isEmpty() ? action->objectName() : transferId;
}

QString ToolbarCustomizer::kindForAction(QAction *action) const
{
    if (action->isSeparator()) {
        return QStringLiteral("separator");
    }
    if (action->property("toolbarSpacer").toBool() || action->objectName() == QLatin1String("spacer")
        || action->objectName().startsWith(QLatin1String("spacer_"))) {
        return QStringLiteral("spacer");
    }
    if (action->objectName().isEmpty() && m_toolbar->actions().contains(action)) {
        if (auto *widgetAction = qobject_cast<QWidgetAction *>(action)) {
            QWidget *widget = widgetAction->defaultWidget();
            if (widget && (widget->sizePolicy().expandingDirections() & m_toolbar->orientation())) {
                return QStringLiteral("spacer");
            }
        }
    }
    return QStringLiteral("action");
}

void ToolbarCustomizer::startActionDrag(QAction *action, QToolBar *toolbar)
{
    if (!action) {
        return;
    }
    const QString kind = kindForAction(action);
    auto *mimeData = new QMimeData;
    const QString source = toolbar == m_toolbar ? QStringLiteral("toolbar") : QStringLiteral("pane");
    mimeData->setData(QLatin1String(ToolbarMimeType), mimePayload(source, kind, persistenceName(action)));
    QDrag drag(toolbar);
    drag.setMimeData(mimeData);
    if (!action->icon().isNull()) {
        drag.setPixmap(action->icon().pixmap(24, 24));
    }
    const Qt::DropAction result = drag.exec(Qt::MoveAction);
    if (result != Qt::MoveAction && toolbar->actions().contains(action)) {
        if (toolbar == m_toolbar) {
            removeToolbarItem(kind, persistenceName(action));
        } else {
            for (Pane *pane : m_panes) {
                if (pane->toolBar() == toolbar) {
                    pane->removeToolbarAction(action);
                }
            }
        }
    }
}

void ToolbarCustomizer::startPaletteDrag(const QPoint &position)
{
    QListWidgetItem *item = m_actionList->itemAt(position);
    if (!item) {
        return;
    }
    const QString kind = item->data(Qt::UserRole).toString();
    const QString name = item->data(Qt::UserRole + 1).toString();
    auto *mimeData = new QMimeData;
    mimeData->setData(QLatin1String(ToolbarMimeType), mimePayload(QStringLiteral("palette"), kind, name));
    QDrag drag(m_actionList);
    drag.setMimeData(mimeData);
    if (!item->icon().isNull()) {
        drag.setPixmap(item->icon().pixmap(24, 24));
    }
    drag.exec(Qt::MoveAction);
}

void ToolbarCustomizer::showActionMenu(QAction *action, const QPoint &globalPosition)
{
    if (action->isSeparator() || kindForAction(action) == QLatin1String("spacer")) {
        return;
    }
    QToolBar *toolbar = toolbarFor(action);
    if (!toolbar) {
        return;
    }
    // Each toolbar keeps its own choices; a pane toolbar falls back to the shared ones.
    const QPointer<QAction> guarded(action);
    const auto appearance = [this, guarded, toolbar] {
        const auto [own, shared] = entryGroups(guarded, toolbar);
        return ToolbarItems::appearance(own, shared);
    };
    const auto ownEntry = [this, guarded, toolbar] {
        return entryGroups(guarded, toolbar).first;
    };
    QMenu menu(m_window);
    menu.setObjectName(QStringLiteral("toolbarActionMenu"));
    QAction *remove = menu.addAction(i18nc("@action:inmenu", "Remove from Toolbar"));
    remove->setObjectName(QStringLiteral("toolbarRemoveItem"));
    menu.addSeparator();
    QAction *chooseIcon = menu.addAction(i18nc("@action:inmenu", "Choose Icon…"));
    QAction *resetIcon = menu.addAction(i18nc("@action:inmenu", "Use Default Icon"));
    QAction *changeLabel = menu.addAction(i18nc("@action:inmenu", "Change Label…"));
    changeLabel->setObjectName(QStringLiteral("toolbarChangeLabel"));
    QAction *resetLabel = menu.addAction(i18nc("@action:inmenu", "Use Default Label"));
    resetLabel->setObjectName(QStringLiteral("toolbarDefaultLabel"));
    resetLabel->setEnabled(!appearance().label.isEmpty());
    QMenu *styleMenu = menu.addMenu(i18nc("@menu", "Button Style"));
    styleMenu->setObjectName(QStringLiteral("toolbarButtonStyleMenu"));
    auto *styleGroup = new QActionGroup(styleMenu);
    styleGroup->setExclusive(true);
    const QList<QPair<Qt::ToolButtonStyle, QString>> styles{
        {Qt::ToolButtonIconOnly, i18nc("@item:inmenu", "Icon Only")},
        {Qt::ToolButtonTextOnly, i18nc("@item:inmenu", "Text Only")},
        {Qt::ToolButtonTextBesideIcon, i18nc("@item:inmenu", "Text Beside Icon")},
        {Qt::ToolButtonTextUnderIcon, i18nc("@item:inmenu", "Text Under Icon")},
    };
    const int currentStyle = appearance().buttonStyle;
    for (const auto &[style, label] : styles) {
        QAction *styleAction = styleMenu->addAction(label);
        styleAction->setCheckable(true);
        styleAction->setChecked(currentStyle == style);
        styleGroup->addAction(styleAction);
        connect(styleAction, &QAction::triggered, this, [this, guarded, ownEntry, style] {
            if (guarded) {
                ToolbarItems::setButtonStyle(ownEntry(), static_cast<int>(style));
                applyAppearance(guarded);
            }
        });
    }
    connect(changeLabel, &QAction::triggered, this, [this, guarded, appearance, ownEntry] {
        if (!guarded) {
            return;
        }
        const auto *custom = qobject_cast<CustomToolbarItem *>(guarded.data());
        const QString defaultLabel = custom ? custom->label() : guarded->iconText();
        const QString current = appearance().label;
        QInputDialog dialog(m_window);
        dialog.setObjectName(QStringLiteral("toolbarLabelDialog"));
        dialog.setWindowTitle(i18nc("@title:window", "Change Toolbar Label"));
        dialog.setLabelText(i18nc("@label:textbox", "Label:"));
        dialog.setTextValue(current.isEmpty() ? defaultLabel : current);
        if (dialog.exec() != QDialog::Accepted || !guarded) {
            return;
        }
        const QString label = dialog.textValue().trimmed();
        // An empty label or the default one returns to the action's own label as it changes.
        ToolbarItems::setLabel(ownEntry(), label == defaultLabel ? QString() : label);
        applyAppearance(guarded);
    });
    connect(resetLabel, &QAction::triggered, this, [this, guarded, ownEntry] {
        if (guarded) {
            ToolbarItems::setLabel(ownEntry(), QString());
            applyAppearance(guarded);
        }
    });
    QAction *chosen = menu.exec(globalPosition);
    if (!guarded) {
        return;
    }
    if (chosen == remove) {
        removeFromToolbar(action);
    } else if (chosen == chooseIcon) {
        QStringList iconNames;
        for (QAction *candidate : m_actions->actions()) {
            const QString iconName = candidate->icon().name();
            if (!iconName.isEmpty() && !iconNames.contains(iconName)) {
                iconNames.append(iconName);
            }
        }
        std::sort(iconNames.begin(), iconNames.end());
        QInputDialog dialog(m_window);
        dialog.setWindowTitle(i18nc("@title:window", "Choose Toolbar Icon"));
        dialog.setLabelText(i18nc("@label", "Icon theme name:"));
        dialog.setComboBoxItems(iconNames);
        dialog.setComboBoxEditable(true);
        const QString currentIcon = appearance().iconName;
        dialog.setTextValue(currentIcon.isEmpty() ? action->icon().name() : currentIcon);
        if (dialog.exec() == QDialog::Accepted && guarded && !dialog.textValue().trimmed().isEmpty()) {
            const QString iconName = dialog.textValue().trimmed();
            if (!QIcon::hasThemeIcon(iconName)) {
                QMessageBox::warning(m_window,
                                     i18nc("@title:window", "Icon Not Found"),
                                     i18nc("@info", "The current icon theme does not provide “%1”.", iconName));
            } else {
                ToolbarItems::setIconName(ownEntry(), iconName);
                applyAppearance(action);
            }
        }
    } else if (chosen == resetIcon) {
        ToolbarItems::setIconName(ownEntry(), QString());
        applyAppearance(action);
    }
}

void ToolbarCustomizer::applyAppearance(QAction *action)
{
    QToolBar *toolbar = toolbarFor(action);
    auto *button = toolbar ? qobject_cast<QToolButton *>(toolbar->widgetForAction(action)) : nullptr;
    if (!button) {
        return;
    }
    const auto [own, shared] = entryGroups(action, toolbar);
    const ToolbarItems::Appearance appearance = ToolbarItems::appearance(own, shared);
    const auto *custom = qobject_cast<CustomToolbarItem *>(action);
    const bool unavailable = custom && !custom->isAvailable();
    QIcon icon = action->icon();
    // An unavailable item keeps its warning icon so the problem stays visible.
    if (!appearance.iconName.isEmpty() && !unavailable) {
        const QIcon themed = QIcon::fromTheme(appearance.iconName);
        if (themed.isNull()) {
            qWarning() << "Configured toolbar icon is unavailable in the current theme:" << appearance.iconName;
        } else {
            icon = themed;
        }
    }
    button->setIcon(icon);
    if (appearance.label.isEmpty()) {
        button->setText(action->iconText());
    } else {
        button->setText(unavailable ? CustomToolbarItem::unavailableLabel(appearance.label) : appearance.label);
    }
    if (appearance.buttonStyle != -1) {
        button->setToolButtonStyle(static_cast<Qt::ToolButtonStyle>(appearance.buttonStyle));
    } else {
        // A button whose own style was reset follows its toolbar again.
        button->setToolButtonStyle(toolbar->toolButtonStyle());
    }
}

QToolBar *ToolbarCustomizer::toolbarFor(QAction *action) const
{
    if (!action) {
        return nullptr;
    }
    for (QToolBar *toolbar : toolbars()) {
        if (toolbar && toolbar->actions().contains(action)) {
            return toolbar;
        }
    }
    return nullptr;
}

Pane *ToolbarCustomizer::paneFor(QToolBar *toolbar) const
{
    for (Pane *pane : m_panes) {
        if (pane->toolBar() == toolbar) {
            return pane;
        }
    }
    return nullptr;
}

QPair<KConfigGroup, KConfigGroup> ToolbarCustomizer::entryGroups(QAction *action, QToolBar *toolbar) const
{
    const QString name = action ? action->objectName() : QString();
    const KSharedConfig::Ptr config = KSharedConfig::openConfig();
    const KConfigGroup shared = config->group(QLatin1String(ToolbarGroup)).group(QLatin1String(EntriesGroup)).group(name);
    if (const Pane *pane = paneFor(toolbar)) {
        return {config->group(QStringLiteral("PaneToolbars")).group(pane->toolbarConfigId()).group(QLatin1String(EntriesGroup)).group(name), shared};
    }
    return {shared, shared};
}

void ToolbarCustomizer::saveToolbar()
{
    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    QStringList items;
    for (QAction *action : m_toolbar->actions()) {
        const QString kind = kindForAction(action);
        if (kind == QLatin1String("action")) {
            const QString name = persistenceName(action);
            if (!name.isEmpty()) {
                items.append(QStringLiteral("action:") + name);
            }
            if (ToolbarItems::isCustomItem(name)) {
                // Names the item if its command goes missing later.
                const auto *custom = qobject_cast<CustomToolbarItem *>(action);
                ToolbarItems::rememberLabel(group, name, custom ? custom->label() : action->iconText());
            }
        } else {
            items.append(kind);
        }
    }
    group.writeEntry("Actions", items);
    group.syncNow();
}

void ToolbarCustomizer::restoreToolbar()
{
    const QScopedValueRollback<bool> restoring(m_restoring, true);
    const KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    if (!group.hasKey("Actions")) {
        installButtonFilter(nullptr);
        return;
    }
    const QStringList items = group.readEntry("Actions", QStringList());
    const QList<QAction *> defaultActions = m_toolbar->actions();
    m_toolbar->clear();
    bool restoredAny = false;
    for (const QString &item : items) {
        if (item == QLatin1String("separator")) {
            auto *separator = new QAction(this);
            separator->setSeparator(true);
            separator->setProperty("toolbarCustomizerOwned", true);
            m_toolbar->addAction(separator);
            restoredAny = true;
        } else if (item == QLatin1String("spacer")) {
            auto *spacer = new QWidgetAction(this);
            spacer->setProperty("toolbarSpacer", true);
            spacer->setProperty("toolbarCustomizerOwned", true);
            auto *widget = new QWidget;
            widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            widget->setMinimumWidth(16);
            spacer->setDefaultWidget(widget);
            m_toolbar->addAction(spacer);
            restoredAny = true;
        } else if (item.startsWith(QLatin1String("action:"))) {
            if (QAction *action = actionForPersistenceName(item.mid(7))) {
                if (item.mid(7).startsWith(QLatin1String("pane:"))) {
                    for (Pane *pane : m_panes) {
                        if (pane->toolbarAction(action->objectName()) == action) {
                            pane->removeToolbarAction(action);
                            break;
                        }
                    }
                    action->setVisible(true);
                }
                m_toolbar->addAction(action);
                restoredAny = true;
            } else if (ToolbarItems::isCustomItem(item.mid(7))) {
                // A saved command that is missing keeps its place instead of being dropped by the next save.
                m_toolbar->addAction(mainToolbarCustomItem(item.mid(7)));
                restoredAny = true;
            }
        }
    }
    if (!items.isEmpty() && !restoredAny) {
        for (QAction *action : defaultActions) {
            m_toolbar->addAction(action);
        }
    }
    for (QAction *action : defaultActions) {
        if ((qobject_cast<CustomToolbarItem *>(action) || action->property("toolbarCustomizerOwned").toBool()) && !m_toolbar->actions().contains(action)) {
            action->deleteLater();
        }
    }
    installButtonFilter(nullptr);
}

void ToolbarCustomizer::handleToolbarDrop(const QMimeData *mimeData, const QPoint &position, QToolBar *target, bool append)
{
    QStringList parts;
    if (!parsePayload(mimeData, &parts)) {
        return;
    }
    const QString source = parts.at(0);
    const QString kind = parts.at(1);
    const QString name = parts.at(2);
    if (source != QLatin1String("palette") && source != QLatin1String("toolbar") && source != QLatin1String("pane") && source != QLatin1String("menu")) {
        return;
    }
    Pane *targetPane = nullptr;
    for (Pane *pane : m_panes) {
        if (pane->toolBar() == target) {
            targetPane = pane;
            break;
        }
    }
    Pane *sourcePane = nullptr;
    QMenu *sourceMenu = nullptr;
    QToolBar *paletteLocationSource = nullptr;
    QAction *sourceAction = nullptr;
    QAction *action = nullptr;
    if (kind == QLatin1String("action")) {
        QString transferActionName = name;
        if (source == QLatin1String("menu")) {
            const QStringList menuParts = name.split(QLatin1Char(':'));
            if (menuParts.size() != 3 || menuParts.at(0) != QLatin1String("menu")) {
                return;
            }
            transferActionName = menuParts.at(2);
            for (QMenu *menu : menus()) {
                if (menu->objectName() == menuParts.at(1)) {
                    sourceMenu = menu;
                    break;
                }
            }
            if (!sourceMenu) {
                return;
            }
            sourceAction = m_actions->action(transferActionName);
            if (!sourceAction || !sourceMenu->actions().contains(sourceAction)) {
                return;
            }
        } else {
            sourceAction = toolbarItem(name);
        }
        if (!sourceAction) {
            return;
        }
        if (sourceAction->objectName() == QLatin1String("paneLocation")) {
            if (targetPane && targetPane != paneOwning(sourceAction)) {
                return;
            }
            if (source == QLatin1String("palette")) {
                paletteLocationSource = toolbarFor(sourceAction);
                sourcePane = paneFor(paletteLocationSource);
            }
        }
        if (source == QLatin1String("toolbar") && !m_toolbar->actions().contains(sourceAction)) {
            return;
        }
        if (source == QLatin1String("pane")) {
            for (Pane *pane : m_panes) {
                if (pane->toolBar()->actions().contains(sourceAction)) {
                    sourcePane = pane;
                    break;
                }
            }
            if (!sourcePane) {
                return;
            }
        }
        auto *customItem = qobject_cast<CustomToolbarItem *>(sourceAction);
        const QString customName = customItem ? customItem->objectName() : sourceAction->objectName();
        if (ToolbarItems::isCustomItem(customName)) {
            // Each pane shows a saved command through its own item; the main toolbar shows the command itself.
            if (targetPane) {
                action = targetPane->toolbarAction(customName);
                if (!action) {
                    action = targetPane->addCustomToolbarItem(customName);
                }
            } else {
                action = customItem && customItem->source() ? customItem->source() : mainToolbarCustomItem(customName);
            }
        } else if (sourceAction->objectName() == QLatin1String("search_toolbar")) {
            action = targetPane ? targetPane->toolbarAction(QStringLiteral("search_toolbar")) : m_actions->action(QStringLiteral("search_toolbar"));
            if (!action) {
                return;
            }
        } else if (targetPane) {
            if (sourcePane) {
                const QString sharedName = sourcePane->sharedActionName(sourceAction);
                action = sharedName.isEmpty() ? targetPane->toolbarAction(sourceAction->objectName()) : targetPane->toolbarActionForSharedAction(sharedName);
            } else if (name.startsWith(QLatin1String("pane:"))) {
                const QStringList paneParts = name.split(QLatin1Char(':'));
                if (paneParts.size() == 3) {
                    for (Pane *pane : m_panes) {
                        if (pane->toolbarConfigId() == paneParts.at(1)) {
                            action = pane == targetPane ? sourceAction : targetPane->toolbarAction(sourceAction->objectName());
                            break;
                        }
                    }
                }
            } else {
                action = targetPane->toolbarActionForSharedAction(transferActionName);
            }
            if (!action) {
                return;
            }
        } else if (sourcePane) {
            const QString sharedName = sourcePane->sharedActionName(sourceAction);
            action = sharedName.isEmpty() ? sourceAction : m_actions->action(sharedName);
            if (!action) {
                return;
            }
        } else {
            action = sourceAction;
        }
        const QList<QToolBar *> availableToolbars = toolbars();
        if (source == QLatin1String("palette")
            && (sourceAction->objectName() == QLatin1String("search_toolbar") || sourceAction->objectName() == QLatin1String("paneLocation")
                    ? target->actions().contains(action)
                    : std::any_of(availableToolbars.cbegin(), availableToolbars.cend(), [action](QToolBar *toolbar) {
                          return toolbar->actions().contains(action);
                      }))) {
            return;
        }
    } else if (kind == QLatin1String("separator")) {
        if (targetPane) {
            return;
        }
        if (source == QLatin1String("toolbar")) {
            const QList<QAction *> toolbarActions = target->actions();
            const auto it = std::find_if(toolbarActions.cbegin(), toolbarActions.cend(), [&name](QAction *candidate) {
                return candidate->isSeparator() && candidate->objectName() == name;
            });
            if (it != toolbarActions.cend()) {
                action = *it;
            }
        }
        if (source == QLatin1String("toolbar") && !action) {
            return;
        }
        if (source == QLatin1String("palette")) {
            action = new QAction(this);
            action->setSeparator(true);
            action->setProperty("toolbarCustomizerOwned", true);
        }
    } else if (kind == QLatin1String("spacer")) {
        if (targetPane) {
            return;
        }
        if (source == QLatin1String("toolbar")) {
            const QList<QAction *> toolbarActions = target->actions();
            const auto it = std::find_if(toolbarActions.cbegin(), toolbarActions.cend(), [&name, this](QAction *candidate) {
                return kindForAction(candidate) == QLatin1String("spacer") && candidate->objectName() == name;
            });
            if (it != toolbarActions.cend()) {
                action = *it;
            }
        }
        if (source == QLatin1String("toolbar") && !action) {
            return;
        }
        if (source == QLatin1String("palette")) {
            auto *spacer = new QWidgetAction(this);
            spacer->setProperty("toolbarSpacer", true);
            spacer->setProperty("toolbarCustomizerOwned", true);
            auto *widget = new QWidget;
            widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            widget->setMinimumWidth(16);
            spacer->setDefaultWidget(widget);
            action = spacer;
        }
    } else {
        return;
    }

    QAction *before = nullptr;
    for (QAction *candidate : append ? QList<QAction *>() : target->actions()) {
        if (candidate == action) {
            continue;
        }
        const QRect rect = target->actionGeometry(candidate);
        const int coordinate = target->orientation() == Qt::Horizontal ? position.x() : position.y();
        const int center = target->orientation() == Qt::Horizontal ? rect.center().x() : rect.center().y();
        if (rect.isValid() && coordinate < center) {
            before = candidate;
            break;
        }
    }

    const bool transferWidget = sourceAction && sourceAction == action && qobject_cast<QWidgetAction *>(action)
        && action->objectName() != QLatin1String("search_toolbar") && sourcePane != targetPane;
    if (transferWidget && sourcePane) {
        sourcePane->removeToolbarAction(sourceAction);
    } else if (transferWidget && (source == QLatin1String("toolbar") || paletteLocationSource == m_toolbar)) {
        m_toolbar->removeAction(sourceAction);
    }
    if (targetPane) {
        if (append) {
            targetPane->appendToolbarAction(action);
        } else {
            targetPane->insertToolbarAction(action, position);
        }
    } else {
        target->removeAction(action);
        target->insertAction(before, action);
    }
    if (source == QLatin1String("toolbar") && target != m_toolbar) {
        m_toolbar->removeAction(sourceAction);
        if (qobject_cast<CustomToolbarItem *>(sourceAction)) {
            sourceAction->deleteLater();
        }
    } else if (sourcePane && sourcePane != targetPane && sourceAction != action) {
        sourcePane->removeToolbarAction(sourceAction);
    } else if (!transferWidget && sourcePane && targetPane != sourcePane && sourceAction == action) {
        sourcePane->removeToolbarAction(sourceAction);
    }
    if (sourceMenu) {
        sourceMenu->removeAction(sourceAction);
        KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QStringLiteral("Menus")).group(sourceMenu->objectName());
        QStringList hidden = group.readEntry(QStringLiteral("HiddenActions"), QStringList());
        if (!hidden.contains(sourceAction->objectName())) {
            hidden.append(sourceAction->objectName());
        }
        QStringList added = group.readEntry(QStringLiteral("AddedActions"), QStringList());
        added.removeAll(sourceAction->objectName());
        group.writeEntry(QStringLiteral("HiddenActions"), hidden);
        group.writeEntry(QStringLiteral("AddedActions"), added);
        saveMenuCustomizations(sourceMenu);
    }
    if (target == m_toolbar || source == QLatin1String("toolbar")) {
        saveToolbar();
    }
    installButtonFilter(action);
    saveToolbar();
    populateActions();
}

void ToolbarCustomizer::removeToolbarItem(const QString &kind, const QString &name)
{
    QAction *action = nullptr;
    if (kind == QLatin1String("action")) {
        action = toolbarItem(name);
    } else {
        for (QAction *candidate : m_toolbar->actions()) {
            if (kindForAction(candidate) == kind && (name.isEmpty() || candidate->objectName() == name)) {
                action = candidate;
                break;
            }
        }
    }
    if (action && m_toolbar->actions().contains(action)) {
        m_toolbar->removeAction(action);
        saveToolbar();
        populateActions();
        if (action->property("toolbarCustomizerOwned").toBool()) {
            action->deleteLater();
        }
    }
}

void ToolbarCustomizer::handleMenuDrop(QMenu *target, const QMimeData *mimeData, const QPoint &position)
{
    QStringList parts;
    if (!target || target->objectName().isEmpty() || !parsePayload(mimeData, &parts) || parts.at(1) != QLatin1String("action")) {
        return;
    }

    const QString source = parts.at(0);
    const QString name = parts.at(2);
    QAction *sourceAction = nullptr;
    QAction *menuAction = nullptr;
    QMenu *sourceMenu = nullptr;
    Pane *sourcePane = nullptr;
    QString globalName = name;
    if (source == QLatin1String("menu")) {
        const QStringList menuParts = name.split(QLatin1Char(':'));
        if (menuParts.size() != 3 || menuParts.at(0) != QLatin1String("menu")) {
            return;
        }
        globalName = menuParts.at(2);
        for (QMenu *menu : menus()) {
            if (menu->objectName() == menuParts.at(1)) {
                sourceMenu = menu;
                break;
            }
        }
        sourceAction = m_actions->action(globalName);
        if (!sourceMenu || !sourceAction || !sourceMenu->actions().contains(sourceAction)) {
            return;
        }
    } else {
        sourceAction = actionForPersistenceName(name);
        if (!sourceAction) {
            return;
        }
        if (source == QLatin1String("toolbar") && !m_toolbar->actions().contains(sourceAction)) {
            return;
        }
        if (source == QLatin1String("pane")) {
            for (Pane *pane : m_panes) {
                if (pane->toolBar()->actions().contains(sourceAction)) {
                    sourcePane = pane;
                    break;
                }
            }
            if (!sourcePane) {
                return;
            }
            globalName = sourcePane->sharedActionName(sourceAction);
            if (globalName.isEmpty()) {
                return;
            }
        } else if (source == QLatin1String("toolbar") && name.startsWith(QLatin1String("pane:"))) {
            for (Pane *pane : m_panes) {
                if (pane->toolbarAction(sourceAction->objectName()) == sourceAction) {
                    globalName = pane->sharedActionName(sourceAction);
                    break;
                }
            }
            if (globalName.isEmpty()) {
                return;
            }
        } else if (source != QLatin1String("toolbar") && source != QLatin1String("palette")) {
            return;
        }
    }

    menuAction = m_actions->action(globalName);
    if (!menuAction) {
        return;
    }
    QAction *before = target->actionAt(position);
    if (sourceMenu == target) {
        if (before == menuAction) {
            return;
        }
        target->insertAction(before, menuAction);
    } else if (!target->actions().contains(menuAction)) {
        target->insertAction(before, menuAction);
    }
    KConfigGroup targetGroup = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QStringLiteral("Menus")).group(target->objectName());
    QStringList targetHidden = targetGroup.readEntry(QStringLiteral("HiddenActions"), QStringList());
    targetHidden.removeAll(globalName);
    QStringList targetAdded = targetGroup.readEntry(QStringLiteral("AddedActions"), QStringList());
    if (!targetAdded.contains(globalName)) {
        targetAdded.append(globalName);
    }
    targetGroup.writeEntry(QStringLiteral("HiddenActions"), targetHidden);
    targetGroup.writeEntry(QStringLiteral("AddedActions"), targetAdded);
    saveMenuCustomizations(target);

    if (source == QLatin1String("toolbar")) {
        m_toolbar->removeAction(sourceAction);
        saveToolbar();
    } else if (sourcePane) {
        sourcePane->removeToolbarAction(sourceAction);
    } else if (sourceMenu && sourceMenu != target) {
        sourceMenu->removeAction(sourceAction);
        KConfigGroup sourceGroup =
            KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QStringLiteral("Menus")).group(sourceMenu->objectName());
        QStringList hidden = sourceGroup.readEntry(QStringLiteral("HiddenActions"), QStringList());
        if (!hidden.contains(globalName)) {
            hidden.append(globalName);
        }
        QStringList added = sourceGroup.readEntry(QStringLiteral("AddedActions"), QStringList());
        added.removeAll(globalName);
        sourceGroup.writeEntry(QStringLiteral("HiddenActions"), hidden);
        sourceGroup.writeEntry(QStringLiteral("AddedActions"), added);
        saveMenuCustomizations(sourceMenu);
    }
    populateActions();
}

void ToolbarCustomizer::saveMenuCustomizations(QMenu *menu)
{
    if (!menu || menu->objectName().isEmpty()) {
        return;
    }
    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QStringLiteral("Menus")).group(menu->objectName());
    QStringList order;
    for (QAction *action : menu->actions()) {
        if (!action->objectName().isEmpty()) {
            order.append(action->objectName());
        }
    }
    group.writeEntry(QStringLiteral("Order"), order);
    group.syncNow();
}

QStringList ToolbarCustomizer::toolbarConfiguration() const
{
    const KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    if (group.hasKey(QStringLiteral("Actions"))) {
        return group.readEntry(QStringLiteral("Actions"), QStringList());
    }
    QStringList items;
    for (QAction *action : m_toolbar->actions()) {
        const QString kind = kindForAction(action);
        if (kind == QLatin1String("action")) {
            const QString name = persistenceName(action);
            if (!name.isEmpty()) {
                items.append(QStringLiteral("action:") + name);
            }
        } else {
            items.append(kind);
        }
    }
    return items;
}

void ToolbarCustomizer::setToolbarConfiguration(const QStringList &actions)
{
    KConfigGroup group = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup));
    group.writeEntry(QStringLiteral("Actions"), actions);
    group.syncNow();
    restoreToolbar();
}

void ToolbarCustomizer::restoreMenuCustomizations()
{
    const KConfigGroup menuGroups = KSharedConfig::openConfig()->group(QLatin1String(ToolbarGroup)).group(QStringLiteral("Menus"));
    for (QMenu *menu : menus()) {
        if (menu->objectName().isEmpty()) {
            continue;
        }
        const KConfigGroup group = menuGroups.group(menu->objectName());
        const QStringList hidden = group.readEntry(QStringLiteral("HiddenActions"), QStringList());
        const QStringList added = group.readEntry(QStringLiteral("AddedActions"), QStringList());
        for (const QString &name : hidden) {
            if (QAction *action = m_actions->action(name)) {
                menu->removeAction(action);
            }
        }
        for (const QString &name : added) {
            if (QAction *action = m_actions->action(name); action && !menu->actions().contains(action)) {
                menu->addAction(action);
            }
        }
        const QStringList order = group.readEntry(QStringLiteral("Order"), QStringList());
        const QList<QAction *> menuActions = menu->actions();
        QAction *before = nullptr;
        for (auto it = order.crbegin(); it != order.crend(); ++it) {
            const auto action = std::find_if(menuActions.cbegin(), menuActions.cend(), [&it](QAction *candidate) {
                return candidate->objectName() == *it;
            });
            if (action != menuActions.cend()) {
                menu->insertAction(before, *action);
                before = *action;
            }
        }
    }
}
