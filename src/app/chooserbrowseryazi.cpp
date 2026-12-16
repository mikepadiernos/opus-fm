// SPDX-License-Identifier: GPL-3.0-or-later

#include "chooserbrowser.h"

#include "folderview.h"
#include "settings.h"
#include "yazicolumns.h"
#include "yazikeys.h"

#include <KLocalizedString>
#include <KUrlNavigator>

#include <QAbstractItemView>
#include <QAction>
#include <QKeyEvent>
#include <QSet>
#include <QVBoxLayout>

bool ChooserBrowser::eventFilter(QObject *watched, QEvent *event)
{
    if (m_mode != ViewMode::Yazi || watched != m_view->currentView() || !m_view->currentView()->hasFocus()
        || (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride)) {
        return QWidget::eventFilter(watched, event);
    }
    auto *key = static_cast<QKeyEvent *>(event);
    if ((key->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier || (key->key() != Qt::Key_Return && key->key() != Qt::Key_Enter)) {
        return QWidget::eventFilter(watched, event);
    }
    event->accept();
    if (event->type() == QEvent::KeyPress) {
        m_columns->keys()->cancel();
        Q_EMIT selectionConfirmed();
    }
    return true;
}

void ChooserBrowser::setViewMode(ViewMode mode)
{
    if (mode == m_mode) {
        return;
    }
    if (m_mode == ViewMode::Yazi) {
        m_view->currentView()->removeEventFilter(this);
        m_columns->setPreviewEnabled(false);
        m_columns->setUrl({});
        m_layout->removeWidget(m_columns);
        m_layout->addWidget(m_columns->takeCurrentView(), 1);
        m_columns->hide();
        m_view->show();
    }
    m_mode = mode;
    m_view->setViewMode(mode == ViewMode::Grid ? FolderView::ViewMode::Icons : FolderView::ViewMode::Details);
    if (mode == ViewMode::Yazi) {
        initializeColumns();
        m_layout->removeWidget(m_view);
        m_columns->setCurrentView(m_view);
        m_columns->setShowHiddenFiles(m_view->showHiddenFiles());
        m_columns->setUrl(m_view->url());
        m_columns->setPreviewEnabled(true);
        m_layout->addWidget(m_columns, 1);
        m_columns->show();
        m_view->currentView()->installEventFilter(this);
    }
    m_view->currentView()->setFocus();
}

void ChooserBrowser::initializeColumns()
{
    if (m_columns) {
        return;
    }
    m_columns = new YaziColumns(this);
    connect(m_columns, &YaziColumns::folderRequested, m_navigator, &KUrlNavigator::setLocationUrl);
    connect(m_columns, &YaziColumns::itemRequested, this, &ChooserBrowser::showItem);
    connect(m_columns->keys(), &YaziKeys::commandTriggered, this, &ChooserBrowser::runYaziCommand);
    configureYaziKeys();
}

void ChooserBrowser::configureYaziKeys()
{
    using YaziMode::Command;
    const QSet<Command> navigation{Command::MoveUp,
                                   Command::MoveDown,
                                   Command::MoveFirst,
                                   Command::MoveLast,
                                   Command::PageUp,
                                   Command::PageDown,
                                   Command::HalfPageUp,
                                   Command::HalfPageDown,
                                   Command::Parent,
                                   Command::Open,
                                   Command::FocusParent,
                                   Command::FocusCurrent,
                                   Command::FocusPreview};
    YaziKeys *keys = m_columns->keys();
    keys->setPreset(Settings::yaziKeyPreset() == Settings::EnumYaziKeyPreset::Vim ? YaziMode::Preset::Vim : YaziMode::Preset::Standard);
    YaziMode::Keymap keymap = keys->keymap();
    keymap.bindings.removeIf([this, &navigation](const YaziMode::Binding &binding) {
        return !navigation.contains(binding.command) && !m_commandActions.contains(binding.command)
            && !(m_multiple && YaziMode::isSelectionCommand(binding.command));
    });
    keys->setKeymap(keymap);
}

void ChooserBrowser::runYaziCommand(YaziMode::Command command, int count)
{
    using YaziMode::Command;
    if (QAction *mapped = m_commandActions.value(command)) {
        mapped->trigger();
        return;
    }
    if (YaziMode::isSelectionCommand(command) && m_columns->focusedColumn() == YaziColumns::Column::Parent) {
        m_columns->showMessage(i18nc("@info:status", "Select items in the current column; the parent column only opens folders."));
        return;
    }
    switch (command) {
    case Command::Parent:
        showItem(YaziMode::parentFolder(m_view->url()), YaziMode::parentItem(m_view->url()));
        break;
    case Command::Open:
        if (m_columns->focusedColumn() == YaziColumns::Column::Parent) {
            m_columns->openParentItem();
        } else {
            m_view->activateCurrentItem();
        }
        break;
    case Command::FocusParent:
        m_columns->focusColumn(YaziColumns::Column::Parent);
        break;
    case Command::FocusCurrent:
        m_columns->focusColumn(YaziColumns::Column::Current);
        break;
    case Command::FocusPreview:
        m_columns->focusColumn(YaziColumns::Column::Preview);
        break;
    case Command::SelectAll:
        m_columns->selectAll();
        break;
    case Command::VisualSelection:
        m_columns->toggleVisualSelection();
        break;
    case Command::ToggleSelection:
    case Command::ToggleSelectionDown:
        m_columns->toggleSelection(command == Command::ToggleSelectionDown, count);
        break;
    default:
        m_columns->moveFocus(command, count);
        break;
    }
}

void ChooserBrowser::showItem(const QUrl &folder, const QUrl &item)
{
    if (folder.isEmpty()) {
        m_columns->showMessage(i18nc("@info:status", "This location has no parent folder to open."));
        return;
    }
    m_pendingFolder = folder;
    m_pendingItem = item;
    m_navigator->setLocationUrl(folder);
    if (!m_view->isLoading()) {
        applyPendingSelection();
    }
}

void ChooserBrowser::applyPendingSelection()
{
    if (!m_pendingItem.isEmpty() && m_view->url().matches(m_pendingFolder, QUrl::StripTrailingSlash)) {
        m_view->selectUrls({m_pendingItem});
        m_pendingItem.clear();
    }
}
