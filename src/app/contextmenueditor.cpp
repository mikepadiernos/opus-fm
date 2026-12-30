// SPDX-License-Identifier: GPL-3.0-or-later

#include "contextmenueditor.h"

#include "contextmenulayout.h"
#include "settingswidgets.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QHash>
#include <QIcon>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace
{
QHash<QString, QString> labels()
{
    return {
        {QStringLiteral("new_menu"), i18nc("@item:inlistbox context menu entry", "Create New")},
        {QStringLiteral("open"), i18nc("@item:inlistbox context menu entry", "Open")},
        {QStringLiteral("open_in_tab"), i18nc("@item:inlistbox context menu entry", "Open in New Tab")},
        {QStringLiteral("open_in_other_pane"), i18nc("@item:inlistbox context menu entry", "Open in Other Pane")},
        {QStringLiteral("open_with"), i18nc("@item:inlistbox context menu entry", "Open With")},
        {QStringLiteral("edit"), i18nc("@item:inlistbox context menu entry", "Edit and Edit With")},
        {QStringLiteral("open_in_office"), i18nc("@item:inlistbox context menu entry", "Open in Office Application")},
        {QStringLiteral("cut"), i18nc("@item:inlistbox context menu entry", "Cut")},
        {QStringLiteral("copy"), i18nc("@item:inlistbox context menu entry", "Copy")},
        {QStringLiteral("paste"), i18nc("@item:inlistbox context menu entry", "Paste")},
        {QStringLiteral("copy_to"), i18nc("@item:inlistbox context menu entry", "Plasma Opus Copy to Other Pane / Copy To")},
        {QStringLiteral("move_to"), i18nc("@item:inlistbox context menu entry", "Plasma Opus Move to Other Pane / Move To")},
        {QStringLiteral("copy_move_menus"), i18nc("@item:inlistbox context menu entry", "KDE Copy To and Move To Submenus")},
        {QStringLiteral("new_tab"), i18nc("@item:inlistbox context menu entry", "New Tab")},
        {QStringLiteral("refresh"), i18nc("@item:inlistbox context menu entry", "Reload")},
        {QStringLiteral("rename"), i18nc("@item:inlistbox context menu entry", "Rename")},
        {QStringLiteral("batch_rename"), i18nc("@item:inlistbox context menu entry", "Batch Rename")},
        {QStringLiteral("create_symlink"), i18nc("@item:inlistbox context menu entry", "Create Symbolic Link")},
        {QStringLiteral("trash"), i18nc("@item:inlistbox context menu entry", "Move to Trash")},
        {QStringLiteral("delete"), i18nc("@item:inlistbox context menu entry", "Delete Permanently")},
        {QStringLiteral("terminal"), i18nc("@item:inlistbox context menu entry", "Open Terminal Here and Open Terminal With")},
        {QStringLiteral("content_chart"), i18nc("@item:inlistbox context menu entry", "Folder Content Chart")},
        {QStringLiteral("add_to_favorites"), i18nc("@item:inlistbox context menu entry", "Add to Favorites")},
        {QStringLiteral("add_to_places"), i18nc("@item:inlistbox context menu entry", "Add to Places")},
        {QStringLiteral("folder_look"), i18nc("@item:inlistbox context menu entry", "Folder Look")},
        {QStringLiteral("occupied_space"), i18nc("@item:inlistbox context menu entry", "Calculate Occupied Space")},
        {QStringLiteral("archives"), i18nc("@item:inlistbox context menu entry", "Extract, Test and Open Archives")},
        {QStringLiteral("compress"), i18nc("@item:inlistbox context menu entry", "Compress and Add to Archive")},
        {QStringLiteral("disk_image"), i18nc("@item:inlistbox context menu entry", "Mount or Unmount Disk Image")},
        {QStringLiteral("application_package"), i18nc("@item:inlistbox context menu entry", "Application Package")},
        {QStringLiteral("tags"), i18nc("@item:inlistbox context menu entry", "Tags, Fields and Metadata Import")},
        {QStringLiteral("metadata"), i18nc("@item:inlistbox context menu entry", "Metadata Submenu")},
        {QStringLiteral("nextcloud"), i18nc("@item:inlistbox context menu entry", "Nextcloud")},
        {QStringLiteral("protect"), i18nc("@item:inlistbox context menu entry", "Password Protection")},
        {QStringLiteral("encryption"), i18nc("@item:inlistbox context menu entry", "Encryption")},
        {QStringLiteral("passwords"), i18nc("@item:inlistbox context menu entry", "Open in Passwords")},
        {QStringLiteral("send_by_email"), i18nc("@item:inlistbox context menu entry", "Send by Email")},
        {QStringLiteral("copy_path"), i18nc("@item:inlistbox context menu entry", "Copy Path")},
        {ContextMenuLayout::ServiceMenus, i18nc("@item:inlistbox context menu entry", "KDE Service Menus and Plugins")},
        {QStringLiteral("properties"), i18nc("@item:inlistbox context menu entry", "Properties")},
    };
}
}

ContextMenuOrderField::ContextMenuOrderField(QWidget *parent)
    : QWidget(parent)
{
    hide();
}

QStringList ContextMenuOrderField::order() const
{
    return m_order;
}

void ContextMenuOrderField::setOrder(const QStringList &order)
{
    const QStringList stored = ContextMenuLayout::stored(order);
    if (stored == m_order) {
        return;
    }
    m_order = stored;
    Q_EMIT orderChanged();
}

ContextMenuEditor::ContextMenuEditor(QWidget *parent)
    : QWidget(parent)
    , m_list(new HiddenItemsList(this))
    , m_field(new ContextMenuOrderField(this))
    , m_up(new QPushButton(QIcon::fromTheme(QStringLiteral("go-up")), i18nc("@action:button", "Move Up"), this))
    , m_down(new QPushButton(QIcon::fromTheme(QStringLiteral("go-down")), i18nc("@action:button", "Move Down"), this))
{
    m_list->setDragDropMode(QAbstractItemView::InternalMove);
    m_list->setDefaultDropAction(Qt::MoveAction);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setMinimumHeight(260);
    m_list->setAccessibleName(i18nc("@info:accessible", "Context-menu entries, in menu order"));
    const QHash<QString, QString> names = labels();
    const QStringList ids = ContextMenuLayout::defaultOrder();
    for (const QString &id : ids) {
        m_list->addItem(id, names.value(id, id));
        QListWidgetItem *item = m_list->item(m_list->count() - 1);
        if (ContextMenuLayout::isHideable(id)) {
            item->setFlags(item->flags() | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
        } else {
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
            item->setToolTip(i18nc("@info:tooltip",
                                   "Choose which service menus to show on the Service Menus tab. Dolphin and other KDE applications share "
                                   "them, so their own order is kept."));
        }
    }

    auto *reset = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-reset")), i18nc("@action:button", "Reset"), this);
    reset->setObjectName(QStringLiteral("contextMenuReset"));
    reset->setToolTip(i18nc("@info:tooltip", "Restore the default order and show every entry"));
    m_up->setObjectName(QStringLiteral("contextMenuMoveUp"));
    m_down->setObjectName(QStringLiteral("contextMenuMoveDown"));

    auto *buttons = new QVBoxLayout;
    buttons->addWidget(m_up);
    buttons->addWidget(m_down);
    buttons->addStretch();
    buttons->addWidget(reset);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(m_list, 1);
    layout->addLayout(buttons);

    connect(m_up, &QPushButton::clicked, this, [this] {
        moveCurrent(-1);
    });
    connect(m_down, &QPushButton::clicked, this, [this] {
        moveCurrent(1);
    });
    connect(reset, &QPushButton::clicked, this, &ContextMenuEditor::reset);
    connect(m_list->model(), &QAbstractItemModel::rowsMoved, this, [this] {
        updateButtons();
        m_field->setOrder(shownOrder());
    });
    connect(m_field, &ContextMenuOrderField::orderChanged, this, [this] {
        arrange(m_field->order());
    });
    connect(m_list, &QListWidget::currentRowChanged, this, &ContextMenuEditor::updateButtons);
    updateButtons();
}

QStringList ContextMenuEditor::shownOrder() const
{
    QStringList ids;
    ids.reserve(m_list->count());
    for (int row = 0; row < m_list->count(); ++row) {
        ids.append(m_list->item(row)->data(Qt::UserRole).toString());
    }
    return ids;
}

void ContextMenuEditor::setOrder(const QStringList &order)
{
    m_field->setOrder(order);
}

void ContextMenuEditor::arrange(const QStringList &order)
{
    const QStringList ids = ContextMenuLayout::normalized(order);
    if (ids == shownOrder()) {
        return;
    }
    const QString current = m_list->currentItem() ? m_list->currentItem()->data(Qt::UserRole).toString() : QString();
    {
        const QSignalBlocker blocker(m_list);
        QHash<QString, QListWidgetItem *> items;
        while (m_list->count() > 0) {
            QListWidgetItem *item = m_list->takeItem(0);
            items.insert(item->data(Qt::UserRole).toString(), item);
        }
        for (const QString &id : ids) {
            m_list->insertItem(m_list->count(), items.take(id));
        }
        qDeleteAll(items);
        for (int row = 0; row < m_list->count(); ++row) {
            if (m_list->item(row)->data(Qt::UserRole).toString() == current) {
                m_list->setCurrentRow(row);
            }
        }
    }
    updateButtons();
}

HiddenItemsList *ContextMenuEditor::list() const
{
    return m_list;
}

ContextMenuOrderField *ContextMenuEditor::orderField() const
{
    return m_field;
}

void ContextMenuEditor::reset()
{
    m_list->setHiddenItems({});
    Q_EMIT m_list->hiddenItemsChanged();
    setOrder({});
}

void ContextMenuEditor::moveCurrent(int offset)
{
    const int row = m_list->currentRow();
    const int target = row + offset;
    if (row < 0 || target < 0 || target >= m_list->count()) {
        return;
    }
    {
        const QSignalBlocker blocker(m_list);
        QListWidgetItem *item = m_list->takeItem(row);
        m_list->insertItem(target, item);
        m_list->setCurrentRow(target);
    }
    updateButtons();
    m_field->setOrder(shownOrder());
}

void ContextMenuEditor::updateButtons()
{
    const int row = m_list->currentRow();
    m_up->setEnabled(row > 0);
    m_down->setEnabled(row >= 0 && row < m_list->count() - 1);
}
