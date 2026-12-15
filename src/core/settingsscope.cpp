// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsscope.h"
#include "themeprofiles.h"
#include "workspaceappearance.h"

#include <KCoreConfigSkeleton>
#include <KLocalizedString>

namespace SettingsScope
{
QHash<QString, QList<Source>> sources(const KCoreConfigSkeleton *settings)
{
    using enum Source;
    const QList<Source> folderFormat{PaneFormatLock, FolderFormat};
    QHash<QString, QList<Source>> table;
    const auto add = [&table](const QList<QString> &entries, const QList<Source> &sources) {
        for (const QString &entry : entries) {
            table.insert(entry, sources);
        }
    };
    // FolderView::loadFolderFormat() applies these only to folders without a format, in panes whose format isn't locked.
    add({QStringLiteral("DefaultViewMode"),
         QStringLiteral("SortColumn"),
         QStringLiteral("SortDescending"),
         QStringLiteral("ShowHiddenFiles"),
         QStringLiteral("GroupBy"),
         QStringLiteral("HiddenLast"),
         QStringLiteral("ShowSizeColumn"),
         QStringLiteral("ShowModifiedColumn"),
         QStringLiteral("ShowPermissionsColumn"),
         QStringLiteral("ShowOwnerColumn"),
         QStringLiteral("ShowGroupColumn"),
         QStringLiteral("ShowTypeColumn"),
         QStringLiteral("ShowRatingColumn"),
         QStringLiteral("AutomaticLocalFolderSizes"),
         QStringLiteral("AutomaticRemoteFolderSizes")},
        folderFormat);
    add({QStringLiteral("FolderColorRules")}, {FolderColor});
    // A pane keeps its own Yazi columns and preview, and layouts restore them.
    add({QStringLiteral("YaziPreviewVisible"),
         QStringLiteral("YaziPreviewContent"),
         QStringLiteral("YaziParentColumnVisible"),
         QStringLiteral("YaziColumnRatios")},
        {PaneChoice});
    add({QStringLiteral("YaziLeftPaneDefault"), QStringLiteral("YaziRightPaneDefault")}, {WorkspaceYaziMode, Restored});
    add({QStringLiteral("LeftLocationPresentation"), QStringLiteral("RightLocationPresentation")}, {PaneChoice, Restored});
    add({QStringLiteral("TransferConflictPolicy"),
         QStringLiteral("DropAction"),
         QStringLiteral("ArchiveOtherPaneByDefault"),
         QStringLiteral("DefaultSearchScope"),
         QStringLiteral("WorkspaceSearchByDefault")},
        {OperationChoice});
    add({QStringLiteral("FolderSyncRecursive"),
         QStringLiteral("FolderSyncCompareContents"),
         QStringLiteral("FolderSyncCompareLinks"),
         QStringLiteral("FolderSyncCopyPolicy")},
        {OperationChoice, SyncProfile});
    add({QStringLiteral("RemoteDefaultProtocol"), QStringLiteral("RemoteDefaultUser"), QStringLiteral("RemoteDefaultAuthentication")}, {ConnectionSettings});
    add({QStringLiteral("RemoteDriveSftpBackend"),
         QStringLiteral("RemoteDriveWebDavBackend"),
         QStringLiteral("RemoteDriveSmbBackend"),
         QStringLiteral("RemoteDriveReadOnly"),
         QStringLiteral("RemoteDriveMountFolder")},
        {MountOptions});
    add({QStringLiteral("WorkspaceDefaultBehaviorMode"),
         QStringLiteral("WorkspaceDefaultLocationPresentation"),
         QStringLiteral("WorkspaceDefaultSearchScope"),
         QStringLiteral("WorkspaceDefaultLayout"),
         QStringLiteral("WorkspaceDefaultPaneTabRestoration"),
         QStringLiteral("WorkspaceDefaultAppearance"),
         QStringLiteral("WorkspaceDefaultYaziMode")},
        {WorkspaceBehaviors});

    // The active workspace's appearance comes after the folder's own format and colour, as EffectiveAppearance applies it.
    QStringList appearance = WorkspaceAppearance::overrideEntries(settings);
    for (const QString &entry : ThemeProfiles::entries(settings)) {
        if (!appearance.contains(entry)) {
            appearance.append(entry);
        }
    }
    for (const QString &entry : std::as_const(appearance)) {
        table[entry].append(WorkspaceAppearance);
    }

    // Only entries the settings have, so the table can't describe a setting that doesn't exist.
    for (auto it = table.begin(); it != table.end();) {
        if (!settings->findItem(it.key())) {
            it = table.erase(it);
        } else {
            ++it;
        }
    }
    return table;
}

QList<Source> sourcesOf(const KCoreConfigSkeleton *settings, const QString &entry)
{
    return sources(settings).value(entry);
}

QString describe(Source source)
{
    switch (source) {
    case Source::PaneFormatLock:
        return i18nc("@info:tooltip item of a list", "the format locked in a pane, with View › Folder Format › Lock Current Pane Format");
    case Source::FolderFormat:
        return i18nc("@info:tooltip item of a list", "a format saved for the folder, or inherited from a folder above it");
    case Source::FolderColor:
        return i18nc("@info:tooltip item of a list", "a colour chosen for the folder itself");
    case Source::WorkspaceAppearance:
        return i18nc("@info:tooltip item of a list", "the active workspace's appearance overrides, then its theme profile");
    case Source::WorkspaceYaziMode:
        return i18nc("@info:tooltip item of a list", "the active workspace, when its behaviors include Yazi mode");
    case Source::PaneChoice:
        return i18nc("@info:tooltip item of a list", "the pane's own choice, made in the pane");
    case Source::Restored:
        return i18nc("@info:tooltip item of a list", "what the last session or a workspace layout restores");
    case Source::OperationChoice:
        return i18nc("@info:tooltip item of a list", "a choice made for one operation or search, in its window or with a modifier key");
    case Source::SyncProfile:
        return i18nc("@info:tooltip item of a list", "a comparison profile loaded in the folder synchronization window");
    case Source::ConnectionSettings:
        return i18nc("@info:tooltip item of a list", "a saved connection's own settings");
    case Source::MountOptions:
        return i18nc("@info:tooltip item of a list", "a connection's own Mount Options");
    case Source::WorkspaceBehaviors:
        return i18nc("@info:tooltip item of a list", "a workspace's own behaviors, once it is created");
    }
    return {};
}

QString explain(const QList<Source> &sources)
{
    if (sources.isEmpty()) {
        return {};
    }
    QStringList lines{i18nc("@info:tooltip", "This is a default. The first of these that applies is used instead:")};
    for (const Source source : sources) {
        lines.append(i18nc("@info:tooltip list item", "• %1", describe(source)));
    }
    return lines.join(QLatin1Char('\n'));
}
}
