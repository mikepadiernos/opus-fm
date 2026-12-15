// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QString>

#include <optional>

class KCoreConfigSkeleton;

/**
 * Settings that don't take effect at once in every open window, and settings
 * that Plasma Opus saves in configuration that KDE or Plasma shares with
 * other applications. This only describes what the code does; it doesn't
 * change it.
 */
namespace SettingsImpact
{
/// When a setting takes effect, or where it is saved, when that isn't at once and only in Plasma Opus.
enum class Impact {
    /// Read only when Plasma Opus starts.
    Restart,
    /// Applied to new windows, and to open panes when they next open a folder without a format of its own.
    NewWindowsAndNextFolder,
    /// Applied to new windows only.
    NewWindows,
    /// Read when a gallery window opens.
    NewGalleries,
    /// Takes effect at the next login, through Plasma's Autostart.
    NextLogin,
    /// Saved in KIO's settings, which Dolphin and other KDE applications use.
    KioSettings,
    /// Saved in Plasma's global shortcuts.
    GlobalShortcuts,
    /// Saved in KDE's service menu settings, which Dolphin and other KDE applications use.
    ServiceMenus,
    /// Saved with the Places panel, which Dolphin and KDE file dialogs share.
    Places,
};

/**
 * Every entry of @p settings with an impact, and its impact. Entries that
 * take effect at once, and only in Plasma Opus, aren't listed.
 */
QHash<QString, Impact> impacts(const KCoreConfigSkeleton *settings);

/// The impact of @p entry; none when it takes effect at once, and only in Plasma Opus.
std::optional<Impact> impactOf(const KCoreConfigSkeleton *settings, const QString &entry);

/**
 * Whether @p impact saves the setting in configuration that other
 * applications read, so that changing it changes them too. Plasma Opus's own
 * global shortcut and Autostart entries are Plasma's to list but only
 * Plasma Opus's to use, so they don't count.
 */
bool sharedWithOtherApplications(Impact impact);

/// Explains @p impact, as a sentence that can follow a tooltip.
QString describe(Impact impact);
}
