// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

/**
 * Every application in the application menu (M35), as the Applications place
 * lists them, and the kind of installation each comes from.
 */
namespace InstalledApplications
{
enum class Source {
    /// Packages from the distribution's repositories.
    Distribution,
    /// Packages the package manager doesn't know the source of, such as AUR packages built with paru or yay.
    Foreign,
    Flatpak,
    Snap,
    AppImage,
    Homebrew,
    Nix,
    /// Entries in the user's own applications folder.
    User,
};

struct Application {
    /// The desktop entry's identifier, such as org.kde.kate.desktop.
    QString id;
    QString desktopFile;
    QString name;
    QString genericName;
    QString comment;
    QString icon;
    Source source = Source::Distribution;
    /// For an AppImage, the AppImage file the entry runs.
    QString appImage;
};

struct Environment {
    /// The applications folders, in XDG order: the user's first.
    QStringList applicationDirs;
    QString home;
    /// The session's desktops, as in XDG_CURRENT_DESKTOP.
    QStringList desktops;
    /// Desktop files that belong to foreign packages.
    QSet<QString> foreignFiles;
    /// Homebrew prefixes, such as /home/linuxbrew/.linuxbrew.
    QStringList homebrewPrefixes;

    /// The session's folders and desktops, without foreign packages, which foreignPackageFiles() reads.
    static Environment system();
};

QList<Source> sources();
/// A stable identifier, such as "flatpak", used as the folder name in the place.
QString id(Source source);
bool fromId(const QString &id, Source *source);
QString title(Source source);
QString iconName(Source source);

/// The menu's applications, sorted by name, as the menu shows them: hidden, other desktops' and missing programs are left out.
QList<Application> list(const Environment &environment);
/// The source of a desktop file in @p environment.
Source sourceOf(const QString &desktopFile, const Environment &environment);

/**
 * The desktop files of foreign packages, from pacman: packages not found in
 * any repository, such as AUR packages. Empty when pacman isn't installed.
 */
QSet<QString> foreignPackageFiles();
}
