// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbaritemseditor.h"
#include "symbolicicon.h"

#include <KLocalizedString>

#include <QAction>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

ToolbarItemsEditor::ToolbarItemsEditor(QWidget *parent)
    : QWidget(parent)
    , m_toolbars(new QComboBox(this))
    , m_list(new QListWidget(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(QMargins());
    auto *heading = new QLabel(i18nc("@title:group", "Items on This Toolbar"), this);
    QFont font = heading->font();
    font.setBold(true);
    heading->setFont(font);
    layout->addWidget(heading);

    auto *form = new QFormLayout;
    form->setContentsMargins(QMargins());
    m_toolbars->setObjectName(QStringLiteral("toolbarItemsToolbar"));
    form->addRow(i18nc("@label:listbox", "Toolbar:"), m_toolbars);
    layout->addLayout(form);

    m_list->setObjectName(QStringLiteral("toolbarItemsList"));
    m_list->setAccessibleName(i18nc("@info:whatsthis", "Items on the toolbar"));
    m_list->setAccessibleDescription(
        i18nc("@info:whatsthis", "Ctrl+Up and Ctrl+Down move the selected item, Delete removes it and the Menu key shows its options."));
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->installEventFilter(this);
    layout->addWidget(m_list);

    auto *buttons = new QHBoxLayout;
    const auto addButton = [this, buttons](const QString &objectName, const QString &icon, const QString &text, const QString &toolTip) {
        auto *button = new QPushButton(SymbolicIcon::fromTheme(icon), text, this);
        button->setObjectName(objectName);
        button->setToolTip(toolTip);
        buttons->addWidget(button);
        return button;
    };
    m_earlier = addButton(QStringLiteral("toolbarItemEarlier"),
                          QStringLiteral("go-up"),
                          i18nc("@action:button move a toolbar item towards the start", "Earlier"),
                          i18nc("@info:tooltip", "Move the item one place towards the start of the toolbar (Ctrl+Up)"));
    m_later = addButton(QStringLiteral("toolbarItemLater"),
                        QStringLiteral("go-down"),
                        i18nc("@action:button move a toolbar item towards the end", "Later"),
                        i18nc("@info:tooltip", "Move the item one place towards the end of the toolbar (Ctrl+Down)"));
    m_remove = addButton(QStringLiteral("toolbarItemRemove"),
                         QStringLiteral("list-remove"),
                         i18nc("@action:button", "Remove"),
                         i18nc("@info:tooltip", "Remove the item from this toolbar (Delete). Saved commands and actions are kept."));
    m_options = addButton(QStringLiteral("toolbarItemOptions"),
                          QStringLiteral("configure"),
                          i18nc("@action:button", "Options"),
                          i18nc("@info:tooltip", "Change the item's icon, label or button style (Menu key)"));
    buttons->addStretch();
    layout->addLayout(buttons);

    connect(m_toolbars, &QComboBox::activated, this, [this] {
        Q_EMIT toolbarChanged(currentToolbar());
    });
    connect(m_list, &QListWidget::currentRowChanged, this, &ToolbarItemsEditor::updateButtons);
    connect(m_earlier, &QPushButton::clicked, this, [this] {
        if (QAction *action = currentAction()) {
            Q_EMIT moveRequested(action, -1);
        }
    });
    connect(m_later, &QPushButton::clicked, this, [this] {
        if (QAction *action = currentAction()) {
            Q_EMIT moveRequested(action, 1);
        }
    });
    connect(m_remove, &QPushButton::clicked, this, [this] {
        if (QAction *action = currentAction()) {
            Q_EMIT removeRequested(action);
        }
    });
    connect(m_options, &QPushButton::clicked, this, [this] {
        requestOptions(m_options->mapToGlobal(m_options->rect().bottomLeft()));
    });
    connect(m_list, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) {
        if (QListWidgetItem *item = m_list->itemAt(position)) {
            m_list->setCurrentItem(item);
        }
        requestOptions(m_list->viewport()->mapToGlobal(position));
    });
    updateButtons();
}

void ToolbarItemsEditor::setToolbars(const QList<QPair<QString, QString>> &toolbars)
{
    const QString current = currentToolbar();
    m_toolbars->clear();
    for (const auto &[key, title] : toolbars) {
        m_toolbars->addItem(title, key);
    }
    setCurrentToolbar(current);
}

QString ToolbarItemsEditor::currentToolbar() const
{
    return m_toolbars->currentData().toString();
}

void ToolbarItemsEditor::setCurrentToolbar(const QString &key)
{
    const int index = m_toolbars->findData(key);
    if (index >= 0) {
        m_toolbars->setCurrentIndex(index);
    }
}

void ToolbarItemsEditor::setItems(const QList<Item> &items)
{
    QAction *current = currentAction();
    const int currentRow = m_list->currentRow();
    m_items = items;
    m_list->clear();
    for (const Item &item : items) {
        auto *entry = new QListWidgetItem(item.icon, item.label, m_list);
        entry->setToolTip(item.toolTip);
    }
    if (current) {
        setCurrentAction(current);
    }
    if (m_list->currentRow() < 0 && !items.isEmpty()) {
        // A removed entry leaves the keyboard on its neighbour.
        m_list->setCurrentRow(qBound(0, currentRow, int(items.size()) - 1));
    }
    updateButtons();
}

QAction *ToolbarItemsEditor::currentAction() const
{
    const int row = m_list->currentRow();
    return row >= 0 && row < m_items.size() ? m_items.at(row).action.data() : nullptr;
}

void ToolbarItemsEditor::setCurrentAction(QAction *action)
{
    for (int row = 0; row < m_items.size(); ++row) {
        if (m_items.at(row).action == action) {
            m_list->setCurrentRow(row);
            return;
        }
    }
}

bool ToolbarItemsEditor::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_list && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        QAction *action = currentAction();
        const Qt::KeyboardModifiers modifiers = key->modifiers() & ~Qt::KeypadModifier;
        if (action && modifiers == Qt::ControlModifier && (key->key() == Qt::Key_Up || key->key() == Qt::Key_Left)) {
            Q_EMIT moveRequested(action, -1);
            return true;
        }
        if (action && modifiers == Qt::ControlModifier && (key->key() == Qt::Key_Down || key->key() == Qt::Key_Right)) {
            Q_EMIT moveRequested(action, 1);
            return true;
        }
        if (action && modifiers == Qt::NoModifier && key->key() == Qt::Key_Delete) {
            Q_EMIT removeRequested(action);
            return true;
        }
        if ((modifiers == Qt::NoModifier && key->key() == Qt::Key_Menu) || (modifiers == Qt::ShiftModifier && key->key() == Qt::Key_F10)) {
            QListWidgetItem *item = m_list->currentItem();
            const QPoint position = item ? m_list->visualItemRect(item).bottomLeft() : QPoint();
            requestOptions(m_list->viewport()->mapToGlobal(position));
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ToolbarItemsEditor::updateButtons()
{
    const int row = m_list->currentRow();
    const bool valid = row >= 0 && row < m_items.size() && m_items.at(row).action;
    m_earlier->setEnabled(valid && row > 0);
    m_later->setEnabled(valid && row < m_items.size() - 1);
    m_remove->setEnabled(valid);
    m_options->setEnabled(valid && m_items.at(row).hasOptions);
}

void ToolbarItemsEditor::requestOptions(const QPoint &globalPosition)
{
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_items.size() || !m_items.at(row).hasOptions || !m_items.at(row).action) {
        return;
    }
    Q_EMIT optionsRequested(m_items.at(row).action, globalPosition);
}
