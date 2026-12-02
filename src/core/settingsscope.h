// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

class KCoreConfigSkeleton;

/**
 * Settings whose saved value is a default that something else can take the
 * place of, such as a folder's format or the active workspace, and in which
 * order. This only describes the precedence that the code applies; it
 * doesn't change it.
 */
namespace SettingsScope
{
/// What can take the place of a saved default.
enum class Source {
    /// The format locked in a pane, with View › Folder Format › Lock Current Pane Format.
    PaneFormatLock,
    /// A format saved for the folder, or inherited from a folder above it.
    FolderFormat,
    /// A colour chosen for the folder itself.
    FolderColor,
    /// The active workspace's appearance overrides, then its theme profile.
    WorkspaceAppearance,
    /// The active workspace, when its behaviours include Yazi mode.
    WorkspaceYaziMode,
    /// The pane's own choice, made in the pane.
    PaneChoice,
    /// What the last session or a workspace layout restores.
    Restored,
    /// A choice made for one operation or search.
    OperationChoice,
    /// A comparison profile loaded for a synchronization.
    SyncProfile,
    /// A saved connection's own settings.
    ConnectionSettings,
    /// A connection's own mount options.
    MountOptions,
    /// A workspace's own behaviours.
    WorkspaceBehaviors,
};

/**
 * Every entry of @p settings whose saved value something can take the place
 * of, with what can, first to last. The first that applies is used, and the
 * saved value only when none does. Entries without a source aren't listed.
 */
QHash<QString, QList<Source>> sources(const KCoreConfigSkeleton *settings);

/// The sources of @p entry, first to last; empty when its saved value always applies.
QList<Source> sourcesOf(const KCoreConfigSkeleton *settings, const QString &entry);

/// What @p source is, as one item of a list.
QString describe(Source source);

/**
 * Explains that @p sources take the place of a saved default, first to last.
 * Empty when there are none.
 */
QString explain(const QList<Source> &sources);
}
