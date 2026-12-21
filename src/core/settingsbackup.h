// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KSharedConfig>

#include <QList>
#include <QStringList>

namespace SettingsBackup
{
/// How restoring a backup changes one top-level group of the current settings or layouts.
struct Change {
    enum class Kind {
        /// The group is only in the backup.
        Added,
        /// The group is in both, with different entries.
        Changed,
        /// The group is only in the current settings and isn't kept.
        Removed,
    };
    /// Whether the group is in the window and panel layouts rather than the settings.
    bool layout = false;
    /// The group's name in the configuration file; empty for entries outside any group.
    QString group;
    Kind kind = Kind::Changed;
    /// The number of entries, including those of subgroups, that are added, changed or removed.
    int entries = 0;
};

struct Preview {
    /// What the backup contains.
    QStringList included;
    /// The app-owned data a backup leaves out, which restoring keeps as it is; see keptData().
    QStringList kept;
    /// The shared KDE data a backup neither contains nor changes; see sharedData().
    QStringList shared;
    /// What restoring changes, when inspect() compared the backup with the current settings.
    QList<Change> changes;
    /// Whether inspect() compared the backup with the current settings.
    bool compared = false;
};

/// The app-owned data a backup leaves out and restoring keeps as it is.
QStringList keptData();
/// The data shared with KDE and other applications that a backup neither contains nor changes.
QStringList sharedData();

struct WorkspaceProfilesPreview {
    /// A label for each profile in the backup.
    QStringList profiles;
    /// The identity of each profile, in the same order as @c profiles.
    QStringList ids;
    /// The labels of profiles whose name or identity matches an existing workspace.
    QStringList conflicts;
    /// The identities of the conflicting profiles.
    QStringList conflictIds;
};

QString create(const QString &archivePath, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig);
QString createWorkspaceProfiles(const QString &archivePath,
                                const KSharedConfig::Ptr &appConfig,
                                const KSharedConfig::Ptr &stateConfig,
                                const QStringList &workspaceIds);
/**
 * Checks a backup and describes it in @p preview. When @p appConfig and
 * @p stateConfig are given, they are saved and compared with the backup, as
 * applyPendingRestore() would merge it, to list what restoring changes.
 * @returns an error message, or an empty string on success
 */
QString inspect(const QString &archivePath, Preview *preview, const KSharedConfig::Ptr &appConfig = {}, const KSharedConfig::Ptr &stateConfig = {});
QString inspectWorkspaceProfiles(const QString &archivePath, const KSharedConfig::Ptr &appConfig, WorkspaceProfilesPreview *preview);
/**
 * Imports workspace profiles from a backup without changing other settings.
 * @param replaceConflicts whether a profile replaces an existing workspace with
 *        the same name or identity, instead of being skipped
 * @param imported receives the names of the imported profiles
 * @param workspaceIds the identities of the profiles to import, as listed by
 *        inspectWorkspaceProfiles(); nullptr imports every profile
 * @returns an error message, or an empty string on success
 */
QString importWorkspaceProfiles(const QString &archivePath,
                                const KSharedConfig::Ptr &appConfig,
                                bool replaceConflicts,
                                QStringList *imported = nullptr,
                                const QStringList *workspaceIds = nullptr);
QString pendingRestorePath(const QString &dataDirectory);
QString stageRestore(const QString &archivePath, const QString &dataDirectory);
/**
 * Applies a restore staged by stageRestore() and removes it.
 * @p applied, when given, is set when the settings were restored, which can
 * be the case even with an error: when the pending restore can't be removed,
 * it would be applied again at the next start.
 * @returns an error message, or an empty string on success
 */
QString applyPendingRestore(const QString &dataDirectory, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig, bool *applied = nullptr);
}
