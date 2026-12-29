// SPDX-License-Identifier: GPL-3.0-or-later

#include "installedapplications.h"

#include <KConfigGroup>
#include <KDesktopFile>
#include <KLocalizedString>
#include <KShell>

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QProcess>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace
{
/// The program an Exec line runs, skipping env and its variable assignments.
QString program(const QString &exec)
{
    const QStringList arguments = KShell::splitArgs(exec);
    qsizetype index = 0;
    if (index < arguments.size() && (arguments.at(index) == "env"_L1 || arguments.at(index).endsWith("/env"_L1))) {
        ++index;
        while (index < arguments.size() && arguments.at(index).contains(u'=') && !arguments.at(index).startsWith(u'/')) {
            ++index;
        }
    }
    return index < arguments.size() ? arguments.at(index) : QString();
}

bool overlaps(const QStringList &a, const QStringList &b)
{
    for (const QString &value : a) {
        if (b.contains(value, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

bool programExists(const QString &tryExec)
{
    if (tryExec.isEmpty()) {
        return true;
    }
    if (QDir::isAbsolutePath(tryExec)) {
        const QFileInfo info(tryExec);
        return info.isFile() && info.isExecutable();
    }
    return !QStandardPaths::findExecutable(tryExec).isEmpty();
}

QStringList runLines(const QString &program, const QStringList &arguments)
{
    QProcess process;
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(program, arguments);
    if (!process.waitForFinished(15000) || process.exitStatus() != QProcess::NormalExit) {
        process.kill();
        return {};
    }
    return QString::fromLocal8Bit(process.readAllStandardOutput()).split(u'\n', Qt::SkipEmptyParts);
}
}

namespace InstalledApplications
{
Environment Environment::system()
{
    Environment environment;
    environment.applicationDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    environment.home = QDir::homePath();
    environment.desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(u':', Qt::SkipEmptyParts);
    QStringList prefixes = {qEnvironmentVariable("HOMEBREW_PREFIX"), u"/home/linuxbrew/.linuxbrew"_s, environment.home + u"/.linuxbrew"_s};
    for (const QString &prefix : std::as_const(prefixes)) {
        if (prefix.isEmpty() || !QFileInfo(prefix).isDir() || environment.homebrewPrefixes.contains(QDir::cleanPath(prefix))) {
            continue;
        }
        environment.homebrewPrefixes.append(QDir::cleanPath(prefix));
        // Homebrew's applications are only in the menu when its share folder is in XDG_DATA_DIRS; listing them anyway shows what it installed.
        const QString applications = QDir::cleanPath(prefix) + u"/share/applications"_s;
        if (QFileInfo(applications).isDir() && !environment.applicationDirs.contains(applications)) {
            environment.applicationDirs.append(applications);
        }
    }
    return environment;
}

QList<Source> sources()
{
    return {Source::Distribution, Source::Foreign, Source::Flatpak, Source::Snap, Source::AppImage, Source::Homebrew, Source::Nix, Source::User};
}

QString id(Source source)
{
    switch (source) {
    case Source::Distribution:
        return u"distribution"_s;
    case Source::Foreign:
        return u"foreign"_s;
    case Source::Flatpak:
        return u"flatpak"_s;
    case Source::Snap:
        return u"snap"_s;
    case Source::AppImage:
        return u"appimages"_s;
    case Source::Homebrew:
        return u"homebrew"_s;
    case Source::Nix:
        return u"nix"_s;
    case Source::User:
        break;
    }
    return u"user"_s;
}

bool fromId(const QString &value, Source *source)
{
    for (const Source candidate : sources()) {
        if (id(candidate) == value) {
            *source = candidate;
            return true;
        }
    }
    return false;
}

QString title(Source source)
{
    switch (source) {
    case Source::Distribution:
        return i18nc("@item applications installed from", "Distribution Packages");
    case Source::Foreign:
        return i18nc("@item applications installed from, such as the AUR", "AUR and Other Packages");
    case Source::Flatpak:
        return i18nc("@item applications installed from", "Flatpak");
    case Source::Snap:
        return i18nc("@item applications installed from", "Snap");
    case Source::AppImage:
        return i18nc("@item applications installed from", "AppImages");
    case Source::Homebrew:
        return i18nc("@item applications installed from", "Homebrew");
    case Source::Nix:
        return i18nc("@item applications installed from", "Nix");
    case Source::User:
        break;
    }
    return i18nc("@item applications installed from", "Your Own Entries");
}

QString iconName(Source source)
{
    switch (source) {
    case Source::Distribution:
        return u"system-software-install"_s;
    case Source::Foreign:
        return u"folder-build"_s;
    case Source::Flatpak:
        return u"application-vnd.flatpak.ref"_s;
    case Source::Snap:
        return u"application-vnd.snap"_s;
    case Source::AppImage:
        return u"folder-appimage"_s;
    case Source::Homebrew:
    case Source::Nix:
        return u"package-x-generic"_s;
    case Source::User:
        break;
    }
    return u"user-home"_s;
}

Source sourceOf(const QString &desktopFile, const Environment &environment)
{
    const QString path = QDir::cleanPath(desktopFile);
    if (path.contains("/flatpak/exports/share/applications/"_L1)) {
        return Source::Flatpak;
    }
    const KDesktopFile desktop(path);
    const KConfigGroup group = desktop.desktopGroup();
    const QString exec = program(group.readEntry("Exec"));
    if (path.startsWith("/var/lib/snapd/desktop/applications/"_L1) || group.hasKey("X-SnapInstanceName") || exec.startsWith("/snap/bin/"_L1)) {
        return Source::Snap;
    }
    if (QFileInfo(path).fileName().startsWith("appimagekit_"_L1) || group.hasKey("X-AppImage-Path") || exec.endsWith(".appimage"_L1, Qt::CaseInsensitive)) {
        return Source::AppImage;
    }
    for (const QString &prefix : environment.homebrewPrefixes) {
        if (path.startsWith(prefix + u'/')) {
            return Source::Homebrew;
        }
    }
    if (path.startsWith("/nix/"_L1) || path.startsWith("/run/current-system/"_L1) || path.contains("/.nix-profile/"_L1)
        || path.contains("/.local/state/nix/profiles/"_L1) || path.contains("/etc/profiles/per-user/"_L1)) {
        return Source::Nix;
    }
    if (environment.foreignFiles.contains(path) || environment.foreignFiles.contains(QFileInfo(path).canonicalFilePath())) {
        return Source::Foreign;
    }
    if (!environment.home.isEmpty() && path.startsWith(QDir::cleanPath(environment.home) + u'/')) {
        return Source::User;
    }
    return Source::Distribution;
}

QList<Application> list(const Environment &environment)
{
    QList<Application> applications;
    QSet<QString> seen;
    for (const QString &dir : environment.applicationDirs) {
        if (!QFileInfo(dir).isDir()) {
            continue;
        }
        QStringList files;
        QDirIterator it(dir, {u"*.desktop"_s}, QDir::Files, QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);
        while (it.hasNext()) {
            files.append(it.next());
        }
        files.sort();
        for (const QString &file : std::as_const(files)) {
            // Earlier folders hide entries with the same identifier, even hidden ones, as the menu does.
            const QString desktopId = QDir(dir).relativeFilePath(file).replace(u'/', u'-');
            if (seen.contains(desktopId)) {
                continue;
            }
            seen.insert(desktopId);
            const KDesktopFile desktop(file);
            const KConfigGroup group = desktop.desktopGroup();
            if (group.readEntry("Type") != "Application"_L1 || group.readEntry("NoDisplay", false) || group.readEntry("Hidden", false)) {
                continue;
            }
            const QStringList onlyShowIn = group.readXdgListEntry("OnlyShowIn");
            if (!onlyShowIn.isEmpty() && !overlaps(onlyShowIn, environment.desktops)) {
                continue;
            }
            if (overlaps(group.readXdgListEntry("NotShowIn"), environment.desktops) || !programExists(group.readEntry("TryExec"))) {
                continue;
            }
            Application application;
            application.id = desktopId;
            application.desktopFile = QDir::cleanPath(file);
            application.name = desktop.readName();
            if (application.name.isEmpty()) {
                continue;
            }
            application.genericName = desktop.readGenericName();
            application.comment = desktop.readComment();
            application.icon = desktop.readIcon();
            application.source = sourceOf(file, environment);
            if (application.source == Source::AppImage) {
                application.appImage = group.readEntry("X-AppImage-Path");
                if (application.appImage.isEmpty()) {
                    const QString exec = program(group.readEntry("Exec"));
                    application.appImage = exec.endsWith(".appimage"_L1, Qt::CaseInsensitive) ? exec : QString();
                }
            }
            applications.append(application);
        }
    }
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    std::stable_sort(applications.begin(), applications.end(), [&collator](const Application &a, const Application &b) {
        const int order = collator.compare(a.name, b.name);
        return order != 0 ? order < 0 : a.id < b.id;
    });
    return applications;
}

QSet<QString> foreignPackageFiles()
{
    const QString pacman = QStandardPaths::findExecutable(u"pacman"_s);
    if (pacman.isEmpty()) {
        return {};
    }
    const QStringList packages = runLines(pacman, {u"-Qqm"_s});
    if (packages.isEmpty()) {
        return {};
    }
    QSet<QString> files;
    const QStringList lines = runLines(pacman, QStringList{u"-Qlq"_s} + packages);
    for (const QString &line : lines) {
        if (line.contains("/share/applications/"_L1) && line.endsWith(".desktop"_L1)) {
            files.insert(QDir::cleanPath(line));
        }
    }
    return files;
}
}
