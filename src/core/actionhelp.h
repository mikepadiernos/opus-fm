// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>

/**
 * Contextual help for pane actions, view modes, customization and the parts
 * of a pane, shown by KDE's What's This? (Shift+F1, or Help › What's This?)
 * when the user asks for it, without onboarding or changes to any setting.
 */
namespace ActionHelp
{
/// The parts of a pane that explain themselves.
enum class Region {
    FolderList,
    TabBar,
    LocationBar,
    FilterBar,
};

/// The names of the window actions that have help.
QStringList actionNames();

/// The help for the window action @p actionName, or an empty string without one.
QString text(const QString &actionName);

/// The help for a part of a pane.
QString text(Region region);

/**
 * @p help followed by a line naming the first non-empty shortcut of
 * @p shortcuts as Plasma shows it, or @p help unchanged without one.
 */
QString withShortcut(const QString &help, const QList<QKeySequence> &shortcuts);
}
