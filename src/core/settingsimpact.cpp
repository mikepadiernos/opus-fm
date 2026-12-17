// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsimpact.h"

#include <KCoreConfigSkeleton>
#include <KLocalizedString>

namespace SettingsImpact
{
QHash<QString, Impact> impacts(const KCoreConfigSkeleton *settings)
{
    using enum Impact;
    QHash<QString, Impact> table;
    const auto add = [&table](const QList<QString> &entries, Impact impact) {
        for (const QString &entry : entries) {
            table.insert(entry, impact);
        }
    };
    // main.cpp applies these before the first window opens.
    add({QStringLiteral("InterfaceLanguage"), QStringLiteral("RegionalLocale"), QStringLiteral("TranslationDirection")}, Restart);
    // MainWindow::applyViewDefaults() applies these to a new window's panes, and FolderView::loadFolderFormat() to folders without a format.
    add({QStringLiteral("DefaultViewMode"), QStringLiteral("SortColumn"), QStringLiteral("SortDescending"), QStringLiteral("ShowHiddenFiles")},
        NewWindowsAndNextFolder);
    add({QStringLiteral("ShowPreviews")}, NewWindows);
    // GalleryWindow reads these when it is created.
    add({QStringLiteral("GalleryInitialZoom"),
         QStringLiteral("GalleryShowThumbnails"),
         QStringLiteral("GalleryShowInformation"),
         QStringLiteral("GallerySlideshowInterval")},
        NewGalleries);
    add({QStringLiteral("RemoteDriveMountAtLogin"), QStringLiteral("CloudSyncAtLogin")}, NextLogin);
    // Saved in kiorc [PreviewSettings] MaximumSize.
    add({QStringLiteral("MaximumPreviewSize")}, KioSettings);
    // DesktopTray registers or clears the shortcut with KGlobalAccel.
    add({QStringLiteral("GlobalShortcut")}, GlobalShortcuts);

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

std::optional<Impact> impactOf(const KCoreConfigSkeleton *settings, const QString &entry)
{
    const QHash<QString, Impact> table = impacts(settings);
    const auto it = table.constFind(entry);
    if (it == table.cend()) {
        return std::nullopt;
    }
    return *it;
}

bool sharedWithOtherApplications(Impact impact)
{
    switch (impact) {
    case Impact::KioSettings:
    case Impact::ServiceMenus:
    case Impact::Places:
        return true;
    case Impact::Restart:
    case Impact::NewWindowsAndNextFolder:
    case Impact::NewWindows:
    case Impact::NewGalleries:
    case Impact::NextLogin:
    case Impact::GlobalShortcuts:
        return false;
    }
    return false;
}

QString describe(Impact impact)
{
    switch (impact) {
    case Impact::Restart:
        return i18nc("@info:tooltip", "Takes effect when Plasma Opus starts again.");
    case Impact::NewWindowsAndNextFolder:
        return i18nc("@info:tooltip", "Applies to new windows, and to open panes when they next open a folder without a format of its own.");
    case Impact::NewWindows:
        return i18nc("@info:tooltip", "Applies to windows opened after it is applied.");
    case Impact::NewGalleries:
        return i18nc("@info:tooltip", "Applies to galleries opened after it is applied.");
    case Impact::NextLogin:
        return i18nc("@info:tooltip", "Takes effect at your next login. Plasma's Autostart settings list the entry it adds.");
    case Impact::KioSettings:
        return i18nc("@info:tooltip", "Saved in KIO's settings, so it also applies to Dolphin and other KDE applications.");
    case Impact::GlobalShortcuts:
        return i18nc("@info:tooltip", "Saved in Plasma's global shortcuts, which Plasma's Shortcuts settings also list and change.");
    case Impact::ServiceMenus:
        return i18nc("@info:tooltip", "Saved in KDE's service menu settings, so it also applies to Dolphin and other KDE applications.");
    case Impact::Places:
        return i18nc("@info:tooltip", "Saved with the Places panel, so it also applies to Dolphin and KDE file dialogs.");
    }
    return {};
}
}
