// SPDX-License-Identifier: GPL-3.0-or-later

#include "contextmenulayout.h"

#include <QSet>

#include <array>

namespace
{
struct Entry {
    const char *id;
    const char *group;
};

constexpr std::array entries{
    Entry{"new_menu", "new"},
    Entry{"open", "open"},
    Entry{"open_in_tab", "open"},
    Entry{"open_in_other_pane", "open"},
    Entry{"open_with", "open"},
    Entry{"edit", "open"},
    Entry{"open_in_office", "open"},
    Entry{"cut", "clipboard"},
    Entry{"copy", "clipboard"},
    Entry{"paste", "clipboard"},
    Entry{"copy_to", "clipboard"},
    Entry{"move_to", "clipboard"},
    Entry{"copy_move_menus", "clipboard"},
    Entry{"new_tab", "location"},
    Entry{"refresh", "location"},
    Entry{"rename", "organize"},
    Entry{"batch_rename", "organize"},
    Entry{"create_symlink", "organize"},
    Entry{"trash", "organize"},
    Entry{"delete", "organize"},
    Entry{"terminal", "folder"},
    Entry{"content_chart", "folder"},
    Entry{"add_to_favorites", "folder"},
    Entry{"add_to_places", "folder"},
    Entry{"folder_look", "folder"},
    Entry{"occupied_space", "folder"},
    Entry{"archives", "archives"},
    Entry{"compress", "archives"},
    Entry{"disk_image", "archives"},
    Entry{"application_package", "archives"},
    Entry{"tags", "metadata"},
    Entry{"metadata", "metadata"},
    Entry{"nextcloud", "metadata"},
    Entry{"protect", "share"},
    Entry{"encryption", "share"},
    Entry{"passwords", "share"},
    Entry{"send_by_email", "share"},
    Entry{"copy_path", "path"},
    Entry{"service_menus", "services"},
    Entry{"properties", "properties"},
};

const Entry *find(const QString &id)
{
    for (const Entry &entry : entries) {
        if (id == QLatin1String(entry.id)) {
            return &entry;
        }
    }
    return nullptr;
}
}

namespace ContextMenuLayout
{
QStringList defaultOrder()
{
    QStringList order;
    order.reserve(entries.size());
    for (const Entry &entry : entries) {
        order.append(QLatin1String(entry.id));
    }
    return order;
}

bool isKnown(const QString &id)
{
    return find(id) != nullptr;
}

QString group(const QString &id)
{
    const Entry *entry = find(id);
    return entry ? QLatin1String(entry->group) : QString();
}

bool isHideable(const QString &id)
{
    return isKnown(id) && id != ServiceMenus;
}

QStringList normalized(const QStringList &order)
{
    QStringList result;
    QSet<QString> seen;
    for (const QString &id : order) {
        if (isKnown(id) && !seen.contains(id)) {
            result.append(id);
            seen.insert(id);
        }
    }
    // Entries added after the order was saved keep their default neighbour.
    const QStringList defaults = defaultOrder();
    for (int index = 0; index < defaults.size(); ++index) {
        const QString &id = defaults.at(index);
        if (seen.contains(id)) {
            continue;
        }
        qsizetype position = 0;
        for (int previous = index - 1; previous >= 0; --previous) {
            const qsizetype found = result.indexOf(defaults.at(previous));
            if (found >= 0) {
                position = found + 1;
                break;
            }
        }
        result.insert(position, id);
        seen.insert(id);
    }
    return result;
}

QStringList stored(const QStringList &order)
{
    const QStringList complete = normalized(order);
    return complete == defaultOrder() ? QStringList() : complete;
}
}
