// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/**
 * The searchable reference of built-in actions shown while customizing
 * toolbars (#539).
 *
 * Each entry names an action, where it is in the menus and its shortcut, so
 * an action can be found by any of them. Actions that were not available the
 * last time the toolbars were customized, such as those introduced by an
 * update, are marked new until the next customization session ends.
 */
namespace ToolbarReference
{
struct Entry {
    /// The action's object name.
    QString name;
    /// The action's label, without accelerator markers.
    QString label;
    /// The menus that contain the action, such as "View › Sort By"; empty if it is in none.
    QString location;
    /// The action's shortcut as shown to the user; empty if it has none.
    QString shortcut;
    /// A longer description, such as the action's tooltip, when it differs from the label.
    QString description;
    /// Whether the action was not available when the toolbars were last customized.
    bool isNew = false;
};

/**
 * Whether @p entry matches a search. Every word of @p query must appear in
 * the entry's label, location, shortcut, description or name, ignoring case
 * and accents. An empty query matches every entry.
 */
bool matches(const Entry &entry, const QString &query);

/**
 * The names in @p current that are not in @p known. Nothing is new when no
 * names are known yet, so a first run does not mark every action new.
 */
QStringList newNames(const QStringList &known, const QStringList &current);

/// The names to remember once a customization session ends: @p known and @p current, sorted and without duplicates.
QStringList knownNames(const QStringList &known, const QStringList &current);

/// Sorts @p entries with new actions first, then by label in the user's locale.
void sort(QList<Entry> &entries);
}
