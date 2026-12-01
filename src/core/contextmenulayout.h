// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

/**
 * The order and grouping of Plasma Opus entries in the file listing's context
 * menus.
 *
 * One ordered list of entry ids serves both the selected-items menu and the
 * empty-space menu; each menu shows the entries that apply to it in that
 * order. Entries in different groups are separated. KDE service-menu actions
 * form a single "service_menus" entry: its position can change, but its
 * contents and their visibility are managed separately, because Dolphin and
 * other KDE applications share them.
 */
namespace ContextMenuLayout
{
/// The id of the entry that holds the KDE service-menu and plugin actions.
inline constexpr QLatin1StringView ServiceMenus{"service_menus"};

/// Every entry id, in the default order.
QStringList defaultOrder();

/// Whether @p id names a known entry.
bool isKnown(const QString &id);

/// The separator group of @p id, or an empty string for an unknown id.
QString group(const QString &id);

/// Whether @p id can be hidden; the service-menu entry cannot.
bool isHideable(const QString &id);

/**
 * Returns the complete order for a saved @p order: unknown and repeated ids
 * are dropped, and each missing id is placed after the entry that precedes it
 * in the default order, or first when no such entry is present. An empty list
 * gives the default order.
 */
QStringList normalized(const QStringList &order);

/// The value to save for @p order: empty when it matches the default order.
QStringList stored(const QStringList &order);
}
