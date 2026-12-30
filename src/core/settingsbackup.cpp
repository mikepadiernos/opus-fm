// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsbackup.h"

#include "temporaryartifacts.h"
#include "workspacecatalog.h"

#include <KArchiveDirectory>
#include <KArchiveEntry>
#include <KArchiveFile>
#include <KCompressionDevice>
#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KTar>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>

#include <algorithm>
namespace
{
constexpr auto SettingsEntry = "settings.ini";
constexpr auto LayoutEntry = "layout.ini";
constexpr auto ManifestEntry = "manifest.txt";
constexpr auto ManifestContents = "opus-settings-backup\n1\n";
constexpr auto PendingRestoreFile = "pending-settings-restore.tar.gz";
constexpr qint64 MaxConfigSize = 32 * 1024 * 1024;
constexpr qint64 MaxArchiveSize = 64 * 1024 * 1024;
// Both configuration files at their limit, with room for the tar headers and padding.
constexpr qint64 MaxUncompressedSize = 2 * MaxConfigSize + 1024 * 1024;

struct BackupContents {
    QByteArray settings;
    QByteArray layout;
};

bool hasCredential(const QVariant &value)
{
    static const QRegularExpression credentials(
        QStringLiteral(R"((?:[a-z][a-z0-9+.-]*://)[^/\s?#@]+@|(?:password|username|credential|secret|token|api[_-]?key)\s*=)"),
        QRegularExpression::CaseInsensitiveOption);
    if (value.metaType().id() == QMetaType::QString) {
        return credentials.match(value.toString()).hasMatch();
    }
    if (value.metaType().id() == QMetaType::QStringList) {
        const QStringList values = value.toStringList();
        return std::any_of(values.cbegin(), values.cend(), [](const QString &item) {
            return credentials.match(item).hasMatch();
        });
    }
    if (value.metaType().id() == QMetaType::QVariantList) {
        const QVariantList values = value.toList();
        return std::any_of(values.cbegin(), values.cend(), [](const QVariant &item) {
            return hasCredential(item);
        });
    }
    return false;
}

bool isCredentialKey(const QString &key)
{
    static const QRegularExpression credentialKey(QStringLiteral(R"((?:password|username|credential|secret|token|api[_-]?key|private[_-]?key))"),
                                                  QRegularExpression::CaseInsensitiveOption);
    return credentialKey.match(key).hasMatch();
}

void copySanitizedEntries(const KConfigGroup &source, KConfigGroup &destination, const QString &path, bool stateConfig, bool allowWorkspaceCatalog)
{
    for (const QString &key : source.keyList()) {
        const QString value = source.readEntry(key, QString());
        const bool panelLocations =
            stateConfig && path == QLatin1String("Panels") && (key == QLatin1String("FoldersExpanded") || key == QLatin1String("CombinedExpanded"));
        const bool selectedWorkspaceCatalog = allowWorkspaceCatalog && path == QLatin1String("Workspaces") && key == QLatin1String("Catalog");
        if (!panelLocations && !isCredentialKey(key) && (selectedWorkspaceCatalog || !hasCredential(value))) {
            destination.writeEntry(key, value);
        }
    }
}

void copySanitizedGroup(const KConfigGroup &source, KConfigGroup &destination, const QString &path, bool stateConfig, bool allowWorkspaceCatalog)
{
    copySanitizedEntries(source, destination, path, stateConfig, allowWorkspaceCatalog);
    for (const QString &name : source.groupList()) {
        KConfigGroup destinationGroup = destination.group(name);
        const QString childPath = path.isEmpty() ? name : path + QLatin1Char('/') + name;
        copySanitizedGroup(source.group(name), destinationGroup, childPath, stateConfig, allowWorkspaceCatalog);
    }
}

QString copySanitizedConfig(const QString &sourcePath, const QString &destinationPath, bool stateConfig, bool allowWorkspaceCatalog)
{
    KConfig source(sourcePath, KConfig::SimpleConfig);
    KConfig destination(destinationPath, KConfig::SimpleConfig);
    const KConfigGroup sourceRoot = source.group(QString());
    KConfigGroup destinationRoot = destination.group(QString());
    copySanitizedEntries(sourceRoot, destinationRoot, {}, stateConfig, allowWorkspaceCatalog);
    for (const QString &name : source.groupList()) {
        if ((stateConfig && (name == QLatin1String("Session") || name == QLatin1String("Flat")))
            || (!stateConfig && (name == QLatin1String("CustomCommands") || name == QLatin1String("Credentials")))) {
            continue;
        }
        KConfigGroup destinationGroup = destination.group(name);
        destination.deleteGroup(name);
        copySanitizedGroup(source.group(name), destinationGroup, name, stateConfig, allowWorkspaceCatalog);
    }
    if (!destination.syncNow()) {
        return i18nc("@info", "Could not write the sanitized settings file.");
    }
    return {};
}

/// The file of @p config; KConfig::name() is relative to the config's location for KSharedConfig::openConfig().
QString configPath(const KSharedConfig::Ptr &config)
{
    QString path = config ? config->name() : QString();
    if (!path.isEmpty() && QDir::isRelativePath(path)) {
        path = QDir(QStandardPaths::writableLocation(config->locationType())).filePath(path);
    }
    return path;
}

QStringList excludedGroups(bool stateConfig)
{
    return stateConfig ? QStringList{QStringLiteral("Session"), QStringLiteral("Flat")}
                       : QStringList{QStringLiteral("CustomCommands"), QStringLiteral("Credentials")};
}

bool isExpandedLocationKey(const QString &key)
{
    return key == QLatin1String("FoldersExpanded") || key == QLatin1String("CombinedExpanded");
}

int groupCount(const QByteArray &contents)
{
    const QList<QByteArray> lines = contents.split('\n');
    return std::count_if(lines.cbegin(), lines.cend(), [](const QByteArray &line) {
        return line.startsWith('[');
    });
}

bool hasExcludedSettings(const QByteArray &contents, bool stateConfig)
{
    const QString text = QString::fromUtf8(contents);
    static const QRegularExpression sensitiveValues(
        QStringLiteral(R"((?:[a-z][a-z0-9+.-]*://)[^/\s?#@]+@|^[^=\r\n]*(?:password|username|credential|secret|token|api[_-]?key|private[_-]?key)[^=\r\n]*=)"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);
    static const QRegularExpression sensitiveGroups(QStringLiteral(R"(^\[(?:CustomCommands|Credentials)(?:\]\[[^\r\n]*)?\]$)"),
                                                    QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);
    if (sensitiveValues.match(text).hasMatch() || (!stateConfig && sensitiveGroups.match(text).hasMatch())) {
        return true;
    }
    if (stateConfig) {
        static const QRegularExpression transientGroups(QStringLiteral(R"(^\[(?:Session|Flat)(?:\]\[[^\r\n]*)?\]$)"),
                                                        QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);
        static const QRegularExpression expandedLocations(QStringLiteral(R"(^\s*(?:FoldersExpanded|CombinedExpanded)\s*=)"),
                                                          QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);
        return transientGroups.match(text).hasMatch() || expandedLocations.match(text).hasMatch();
    }
    return false;
}

/// Whether a group header or key carries KConfig options such as [$i] (immutable) or [$e] (expanded), which KConfig would honour in the user's own file.
bool hasConfigOptions(const QByteArray &contents)
{
    const QList<QByteArray> lines = contents.split('\n');
    return std::any_of(lines.cbegin(), lines.cend(), [](const QByteArray &line) {
        const QByteArray trimmed = line.trimmed();
        // KConfig reads options before decoding escapes, so the raw text shows every option.
        const QByteArray names = trimmed.startsWith('[') ? trimmed : trimmed.left(trimmed.indexOf('='));
        return names.contains("[$");
    });
}

bool hasExcludedEntries(const KConfigGroup &group, const QString &path, bool stateConfig)
{
    if (group.isImmutable()) {
        return true;
    }
    const QMap<QString, QString> entries = group.entryMap();
    for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
        if (isCredentialKey(it.key()) || hasCredential(it.value()) || group.isEntryImmutable(it.key())
            || (stateConfig && path == QLatin1String("Panels") && isExpandedLocationKey(it.key()))) {
            return true;
        }
    }
    const QStringList names = group.groupList();
    return std::any_of(names.cbegin(), names.cend(), [&group, &path, stateConfig](const QString &name) {
        return hasExcludedEntries(group.group(name), path.isEmpty() ? name : path + QLatin1Char('/') + name, stateConfig);
    });
}

/// Checks the groups and entries as KConfig reads them, after it trims lines and decodes escapes the text filters don't see.
bool hasExcludedConfig(const QString &path, bool stateConfig)
{
    const KConfig config(path, KConfig::SimpleConfig);
    if (config.isImmutable() || hasExcludedEntries(config.group(QString()), {}, stateConfig)) {
        return true;
    }
    const QStringList excluded = excludedGroups(stateConfig);
    const QStringList names = config.groupList();
    return std::any_of(names.cbegin(), names.cend(), [&config, &excluded, stateConfig](const QString &name) {
        return excluded.contains(name, Qt::CaseInsensitive) || hasExcludedEntries(config.group(name), name, stateConfig);
    });
}

QString writeAtomically(const QString &path, const QByteArray &contents);

/// Decompresses the gzip file at @p archivePath into @p tar, stopping once it exceeds MaxUncompressedSize.
bool decompressArchive(const QString &archivePath, QByteArray *tar, QString *error)
{
    KCompressionDevice device(archivePath, KCompressionDevice::GZip);
    if (!device.open(QIODevice::ReadOnly)) {
        *error = device.errorString();
        return false;
    }
    QByteArray chunk(64 * 1024, Qt::Uninitialized);
    while (true) {
        const qint64 count = device.read(chunk.data(), chunk.size());
        if (count < 0) {
            *error = i18nc("@info", "The selected file is not a supported Plasma Opus settings backup.");
            return false;
        }
        if (count == 0) {
            return true;
        }
        if (tar->size() + count > MaxUncompressedSize) {
            *error = i18nc("@info", "The backup is too large when decompressed.");
            return false;
        }
        tar->append(chunk.constData(), count);
    }
}

bool readArchive(const QString &archivePath, BackupContents *contents, QString *error)
{
    const QFileInfo archiveInfo(archivePath);
    if (!archiveInfo.isFile() || archiveInfo.isSymLink() || archiveInfo.size() <= 0 || archiveInfo.size() > MaxArchiveSize) {
        *error = i18nc("@info", "The selected backup is not a supported regular file.");
        return false;
    }

    // Decompressed here with a limit, as KTar would decompress a whole gzip file to a temporary file.
    QByteArray tar;
    if (!decompressArchive(archivePath, &tar, error)) {
        return false;
    }
    QBuffer tarDevice(&tar);
    KTar archive(&tarDevice);
    if (!archive.open(QIODevice::ReadOnly)) {
        *error = archive.errorString();
        return false;
    }
    const KArchiveDirectory *root = archive.directory();
    if (!root || root->entries().size() != 3) {
        *error = i18nc("@info", "The backup does not have the expected contents.");
        return false;
    }

    const auto readEntry = [root, error](const QString &name, QByteArray *data, bool manifest = false) {
        const KArchiveEntry *entry = root->entry(name);
        if (!entry || !entry->isFile()) {
            *error = i18nc("@info", "The backup is missing a required file: %1", name);
            return false;
        }
        const auto *file = static_cast<const KArchiveFile *>(entry);
        const qint64 limit = manifest ? 128 : MaxConfigSize;
        if (file->size() < 0 || file->size() > limit) {
            *error = i18nc("@info", "The backup contains an oversized file: %1", name);
            return false;
        }
        *data = file->data();
        if (data->size() != file->size()) {
            *error = i18nc("@info", "The backup file could not be read: %1", name);
            return false;
        }
        return true;
    };

    QByteArray manifest;
    if (!readEntry(QString::fromLatin1(ManifestEntry), &manifest, true) || manifest != QByteArray(ManifestContents)
        || !readEntry(QString::fromLatin1(SettingsEntry), &contents->settings) || !readEntry(QString::fromLatin1(LayoutEntry), &contents->layout)) {
        if (error->isEmpty()) {
            *error = i18nc("@info", "The selected file is not a supported Plasma Opus settings backup.");
        }
        return false;
    }
    if (hasConfigOptions(contents->settings) || hasConfigOptions(contents->layout)) {
        *error = i18nc("@info", "The backup contains locked settings or settings that expand environment variables, which must not be imported.");
        return false;
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        *error = i18nc("@info", "Could not create temporary files to check the backup.");
        return false;
    }
    const QString settingsPath = temporary.filePath(QString::fromLatin1(SettingsEntry));
    const QString layoutPath = temporary.filePath(QString::fromLatin1(LayoutEntry));
    *error = writeAtomically(settingsPath, contents->settings);
    if (error->isEmpty()) {
        *error = writeAtomically(layoutPath, contents->layout);
    }
    if (!error->isEmpty()) {
        return false;
    }
    if (hasExcludedSettings(contents->settings, false) || hasExcludedSettings(contents->layout, true) || hasExcludedConfig(settingsPath, false)
        || hasExcludedConfig(layoutPath, true)) {
        *error = i18nc("@info", "The backup contains credentials or configuration that must not be imported.");
        return false;
    }
    if (!archive.close()) {
        *error = archive.errorString();
        return false;
    }
    return true;
}

QString writeAtomically(const QString &path, const QByteArray &contents)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        return i18nc("@info", "Could not create the restore folder.");
    }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        return output.errorString();
    }
    if (output.write(contents) != contents.size()) {
        const QString error = output.errorString();
        output.cancelWriting();
        return error;
    }
    if (!output.commit()) {
        return output.errorString();
    }
    return {};
}

QString filterWorkspaceCatalog(const QString &path, const QStringList &workspaceIds)
{
    KConfig config(path, KConfig::SimpleConfig);
    auto group = config.group(QStringLiteral("Workspaces"));
    WorkspaceCatalog::Catalog catalog;
    QString error;
    if (!WorkspaceCatalog::load(group, catalog, error)) {
        return error;
    }
    QSet<QString> selected(workspaceIds.cbegin(), workspaceIds.cend());
    QSet<QString> found;
    for (auto it = catalog.workspaces.begin(); it != catalog.workspaces.end();) {
        if (!selected.contains(it->id)) {
            it = catalog.workspaces.erase(it);
            continue;
        }
        found.insert(it->id);
        if (it->layout && it->layout->session) {
            for (PaneSession *pane : {&it->layout->session->left, &it->layout->session->right}) {
                for (QUrl &url : pane->tabs) {
                    url = url.adjusted(QUrl::RemoveUserInfo | QUrl::RemoveQuery | QUrl::RemoveFragment);
                }
            }
        }
        ++it;
    }
    if (found != selected) {
        return i18nc("@info", "One or more selected workspaces no longer exist.");
    }
    for (auto it = catalog.locationAssignments.begin(); it != catalog.locationAssignments.end();) {
        if (!selected.contains(it.value())) {
            it = catalog.locationAssignments.erase(it);
        } else {
            ++it;
        }
    }
    if (!selected.contains(catalog.activeId)) {
        catalog.activeId.clear();
    }
    if (!WorkspaceCatalog::save(group, catalog, error)) {
        return error;
    }
    if (hasCredential(QString::fromUtf8(group.readEntry("Catalog", QByteArray())))) {
        return i18nc("@info", "A workspace contains credential-like data that cannot be included in an export.");
    }
    return {};
}

bool readWorkspaceCatalog(const QByteArray &settingsBytes, QTemporaryDir &temporary, WorkspaceCatalog::Catalog &catalog, QString *error)
{
    const QString path = temporary.filePath(QString::fromLatin1(SettingsEntry));
    *error = writeAtomically(path, settingsBytes);
    if (!error->isEmpty()) {
        return false;
    }
    KConfig config(path, KConfig::SimpleConfig);
    return WorkspaceCatalog::load(config.group(QStringLiteral("Workspaces")), catalog, *error);
}

bool workspaceConflict(const WorkspaceCatalog::Workspace &candidate, const WorkspaceCatalog::Catalog &current)
{
    return std::any_of(current.workspaces.cbegin(), current.workspaces.cend(), [&candidate](const auto &existing) {
        return existing.id == candidate.id || existing.name.trimmed().toCaseFolded() == candidate.name.trimmed().toCaseFolded();
    });
}

bool mergeWorkspaceProfiles(WorkspaceCatalog::Catalog &current,
                            const WorkspaceCatalog::Catalog &incoming,
                            bool replaceConflicts,
                            QStringList *imported,
                            QString *error)
{
    QStringList importedNames;
    for (const WorkspaceCatalog::Workspace &source : incoming.workspaces) {
        const auto conflict = std::find_if(current.workspaces.begin(), current.workspaces.end(), [&source](const auto &existing) {
            return existing.id == source.id || existing.name.trimmed().toCaseFolded() == source.name.trimmed().toCaseFolded();
        });
        if (conflict != current.workspaces.end() && !replaceConflicts) {
            continue;
        }
        WorkspaceCatalog::Workspace copy = source;
        if (conflict != current.workspaces.end()) {
            if (current.activeId == conflict->id) {
                copy.id = conflict->id;
            }
            const QString replacedId = conflict->id;
            current.workspaces.erase(conflict);
            for (auto assignment = current.locationAssignments.begin(); assignment != current.locationAssignments.end();) {
                if (assignment.value() == replacedId) {
                    assignment = current.locationAssignments.erase(assignment);
                } else {
                    ++assignment;
                }
            }
        }
        if (std::any_of(current.workspaces.cbegin(), current.workspaces.cend(), [&copy](const auto &existing) {
                return existing.name.trimmed().toCaseFolded() == copy.name.trimmed().toCaseFolded();
            })) {
            *error = i18nc("@info", "Workspace import would create a duplicate name: %1", copy.name);
            return false;
        }
        current.workspaces.append(copy);
        for (auto it = incoming.locationAssignments.cbegin(); it != incoming.locationAssignments.cend(); ++it) {
            if (it.value() != source.id || current.locationAssignments.contains(it.key())) {
                continue;
            }
            current.locationAssignments.insert(it.key(), copy.id);
        }
        importedNames.append(copy.name);
    }
    if (imported) {
        *imported = importedNames;
    }
    error->clear();
    return true;
}

bool readFile(const QString &path, QByteArray *contents, bool *exists, QString *error)
{
    QFile input(path);
    *exists = input.exists();
    if (!*exists) {
        contents->clear();
        return true;
    }
    if (!input.open(QIODevice::ReadOnly)) {
        *error = input.errorString();
        return false;
    }
    *contents = input.readAll();
    if (input.error() != QFileDevice::NoError) {
        *error = input.errorString();
        return false;
    }
    return true;
}

void preserveCredentialEntries(const KConfigGroup &source, KConfigGroup &destination)
{
    for (const QString &key : source.keyList()) {
        const QString value = source.readEntry(key, QString());
        if (isCredentialKey(key) || hasCredential(value)) {
            destination.writeEntry(key, value);
        }
    }
    for (const QString &name : source.groupList()) {
        KConfigGroup destinationGroup = destination.group(name);
        preserveCredentialEntries(source.group(name), destinationGroup);
    }
}

QByteArray
mergeCurrentExcludedSettings(const QString &currentPath, const QByteArray &backupBytes, const QString &temporaryPath, bool stateConfig, QString *error)
{
    *error = writeAtomically(temporaryPath, backupBytes);
    if (!error->isEmpty()) {
        return {};
    }
    KConfig current(currentPath, KConfig::SimpleConfig);
    KConfig restored(temporaryPath, KConfig::SimpleConfig);
    // Excluded groups never come from a backup, even when the current settings don't have them.
    for (const QString &name : excludedGroups(stateConfig)) {
        restored.deleteGroup(name);
        if (current.hasGroup(name)) {
            KConfigGroup restoredGroup = restored.group(name);
            current.group(name).copyTo(&restoredGroup);
        }
    }
    KConfigGroup currentRoot = current.group(QString());
    KConfigGroup restoredRoot = restored.group(QString());
    preserveCredentialEntries(currentRoot, restoredRoot);
    for (const QString &name : current.groupList()) {
        KConfigGroup restoredGroup = restored.group(name);
        preserveCredentialEntries(current.group(name), restoredGroup);
    }
    if (stateConfig) {
        const KConfigGroup currentPanels = current.group(QStringLiteral("Panels"));
        KConfigGroup restoredPanels = restored.group(QStringLiteral("Panels"));
        for (const QString &key : {QStringLiteral("FoldersExpanded"), QStringLiteral("CombinedExpanded")}) {
            if (currentPanels.hasKey(key)) {
                restoredPanels.writeEntry(key, currentPanels.readEntry(key, QString()));
            } else if (restoredPanels.hasKey(key)) {
                restoredPanels.deleteEntry(key);
            }
        }
    }
    if (!restored.syncNow()) {
        *error = i18nc("@info", "Could not prepare restored settings.");
        return {};
    }
    QFile input(temporaryPath);
    if (!input.open(QIODevice::ReadOnly)) {
        *error = input.errorString();
        return {};
    }
    const QByteArray merged = input.readAll();
    if (input.error() != QFileDevice::NoError) {
        *error = input.errorString();
        return {};
    }
    return merged;
}

/// Adds the entries of @p group and its subgroups to @p entries, by subgroup path and key.
void collectEntries(const KConfigGroup &group, const QString &path, QMap<QString, QString> *entries)
{
    const QMap<QString, QString> own = group.entryMap();
    for (auto it = own.cbegin(); it != own.cend(); ++it) {
        entries->insert(path + QLatin1Char('\n') + it.key(), it.value());
    }
    for (const QString &name : group.groupList()) {
        collectEntries(group.group(name), path + QLatin1Char('/') + name, entries);
    }
}

/// The entries of every top-level group of the configuration file at @p path, by group name.
QMap<QString, QMap<QString, QString>> topLevelEntries(const QString &path)
{
    QMap<QString, QMap<QString, QString>> groups;
    const KConfig config(path, KConfig::SimpleConfig);
    QMap<QString, QString> root;
    const QMap<QString, QString> rootEntries = config.group(QString()).entryMap();
    for (auto it = rootEntries.cbegin(); it != rootEntries.cend(); ++it) {
        root.insert(QLatin1Char('\n') + it.key(), it.value());
    }
    if (!root.isEmpty()) {
        groups.insert(QString(), root);
    }
    for (const QString &name : config.groupList()) {
        QMap<QString, QString> entries;
        collectEntries(config.group(name), QString(), &entries);
        if (!entries.isEmpty()) {
            groups.insert(name, entries);
        }
    }
    return groups;
}

/// Appends to @p changes how the file at @p currentPath differs from the restored file at @p restoredPath.
void appendChanges(const QString &currentPath, const QString &restoredPath, bool layout, QList<SettingsBackup::Change> *changes)
{
    using Change = SettingsBackup::Change;
    const auto current = topLevelEntries(currentPath);
    const auto restored = topLevelEntries(restoredPath);
    QStringList names = current.keys() + restored.keys();
    names.removeDuplicates();
    names.sort(Qt::CaseInsensitive);
    for (const QString &name : std::as_const(names)) {
        const auto now = current.constFind(name);
        const auto then = restored.constFind(name);
        if (now == current.cend()) {
            changes->append({layout, name, Change::Kind::Added, int(then->size())});
            continue;
        }
        if (then == restored.cend()) {
            changes->append({layout, name, Change::Kind::Removed, int(now->size())});
            continue;
        }
        int differing = 0;
        for (auto it = now->cbegin(); it != now->cend(); ++it) {
            const auto other = then->constFind(it.key());
            differing += other == then->cend() || other.value() != it.value();
        }
        for (auto it = then->cbegin(); it != then->cend(); ++it) {
            differing += !now->contains(it.key());
        }
        if (differing > 0) {
            changes->append({layout, name, Change::Kind::Changed, differing});
        }
    }
}

QString
createArchive(const QString &archivePath, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig, const QStringList *workspaceIds = nullptr)
{
    if (!appConfig || !stateConfig || configPath(appConfig).isEmpty() || configPath(stateConfig).isEmpty()) {
        return i18nc("@info", "The application settings are unavailable.");
    }
    if (!appConfig->syncNow() || !stateConfig->syncNow()) {
        return i18nc("@info", "Could not save the current settings before creating the backup.");
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        return i18nc("@info", "Could not create temporary files for the backup.");
    }
    const QString settingsPath = temporary.filePath(QString::fromLatin1(SettingsEntry));
    const QString layoutPath = temporary.filePath(QString::fromLatin1(LayoutEntry));
    QString error = copySanitizedConfig(configPath(appConfig), settingsPath, false, workspaceIds != nullptr);
    if (error.isEmpty()) {
        error = copySanitizedConfig(configPath(stateConfig), layoutPath, true, false);
    }
    if (error.isEmpty() && workspaceIds) {
        error = filterWorkspaceCatalog(settingsPath, *workspaceIds);
    }
    if (!error.isEmpty()) {
        return i18nc("@info", "Could not prepare the backup: %1", error);
    }

    const QString temporaryArchive = temporary.filePath(QStringLiteral("backup.tar.gz"));
    KTar archive(temporaryArchive, QStringLiteral("application/gzip"));
    if (!archive.open(QIODevice::WriteOnly)) {
        return archive.errorString();
    }
    if (!archive.addLocalFile(settingsPath, QString::fromLatin1(SettingsEntry)) || !archive.addLocalFile(layoutPath, QString::fromLatin1(LayoutEntry))
        || !archive.writeFile(QString::fromLatin1(ManifestEntry), QString::fromLatin1(ManifestContents).toUtf8()) || !archive.close()) {
        return archive.errorString();
    }

    QFile input(temporaryArchive);
    if (!input.open(QIODevice::ReadOnly) || input.size() > MaxArchiveSize) {
        return input.isOpen() ? i18nc("@info", "The settings backup is too large.") : input.errorString();
    }
    QSaveFile output(archivePath);
    if (!output.open(QIODevice::WriteOnly)) {
        return output.errorString();
    }
    const QByteArray bytes = input.readAll();
    if (bytes.size() != input.size() || output.write(bytes) != bytes.size()) {
        const QString writeError = output.errorString();
        output.cancelWriting();
        return writeError;
    }
    if (!output.commit()) {
        return output.errorString();
    }
    return {};
}
}

QString SettingsBackup::create(const QString &archivePath, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig)
{
    return createArchive(archivePath, appConfig, stateConfig);
}

QString SettingsBackup::createWorkspaceProfiles(const QString &archivePath,
                                                const KSharedConfig::Ptr &appConfig,
                                                const KSharedConfig::Ptr &stateConfig,
                                                const QStringList &workspaceIds)
{
    if (workspaceIds.isEmpty() || QSet<QString>(workspaceIds.cbegin(), workspaceIds.cend()).size() != workspaceIds.size()) {
        return i18nc("@info", "Select one or more distinct workspace profiles to export.");
    }
    return createArchive(archivePath, appConfig, stateConfig, &workspaceIds);
}

QString SettingsBackup::inspect(const QString &archivePath, Preview *preview, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig)
{
    if (!preview) {
        return i18nc("@info", "A backup preview is required.");
    }
    BackupContents contents;
    QString error;
    if (!readArchive(archivePath, &contents, &error)) {
        return error;
    }
    preview->included = {
        i18nc("@item:inlistbox", "Plasma Opus settings: %1 groups, %2 KiB", groupCount(contents.settings), (contents.settings.size() + 1023) / 1024),
        i18nc("@item:inlistbox", "Window and panel layouts: %1 groups, %2 KiB", groupCount(contents.layout), (contents.layout.size() + 1023) / 1024),
    };
    preview->kept = keptData();
    preview->shared = sharedData();
    preview->changes.clear();
    preview->compared = false;
    if (!appConfig || !stateConfig) {
        return {};
    }
    const QString appPath = configPath(appConfig);
    const QString statePath = configPath(stateConfig);
    if (appPath.isEmpty() || statePath.isEmpty() || appPath == statePath) {
        return i18nc("@info", "The application settings are unavailable.");
    }
    if (!appConfig->syncNow() || !stateConfig->syncNow()) {
        return i18nc("@info", "Could not save the current settings to compare them with the backup.");
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        return i18nc("@info", "Could not create temporary files to compare the backup.");
    }
    // The same merge as applyPendingRestore(), so excluded and credential entries count as kept.
    const QString settingsPath = temporary.filePath(QStringLiteral("settings.ini"));
    const QString layoutPath = temporary.filePath(QStringLiteral("layout.ini"));
    mergeCurrentExcludedSettings(appPath, contents.settings, settingsPath, false, &error);
    if (error.isEmpty()) {
        mergeCurrentExcludedSettings(statePath, contents.layout, layoutPath, true, &error);
    }
    if (!error.isEmpty()) {
        return error;
    }
    appendChanges(appPath, settingsPath, false, &preview->changes);
    appendChanges(statePath, layoutPath, true, &preview->changes);
    preview->compared = true;
    return {};
}

QStringList SettingsBackup::keptData()
{
    return {i18nc("@item:inlistbox", "Current tabs, folder locations and expanded folders"),
            i18nc("@item:inlistbox", "Saved custom commands"),
            i18nc("@item:inlistbox", "Credentials and entries that look like them, such as passwords, tokens and addresses with a user name")};
}

QStringList SettingsBackup::sharedData()
{
    return {i18nc("@item:inlistbox", "KIO settings shared with other KDE applications, such as confirmations and the preview size limit"),
            i18nc("@item:inlistbox", "The places list and which of its sections are shown, shared with Dolphin"),
            i18nc("@item:inlistbox", "Which KDE service menu actions the context menu shows, shared with Dolphin"),
            i18nc("@item:inlistbox", "Global shortcuts, which KDE's shortcut service keeps"),
            i18nc("@item:inlistbox", "Passwords that KDE Wallet keeps")};
}

QString SettingsBackup::inspectWorkspaceProfiles(const QString &archivePath, const KSharedConfig::Ptr &appConfig, WorkspaceProfilesPreview *preview)
{
    if (!appConfig || !preview) {
        return i18nc("@info", "A workspace import preview and application settings are required.");
    }
    BackupContents contents;
    QString error;
    if (!readArchive(archivePath, &contents, &error)) {
        return error;
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        return i18nc("@info", "Could not create temporary files to inspect workspace profiles.");
    }
    WorkspaceCatalog::Catalog incoming;
    if (!readWorkspaceCatalog(contents.settings, temporary, incoming, &error)) {
        return error;
    }
    WorkspaceCatalog::Catalog current;
    if (!WorkspaceCatalog::load(appConfig->group(QStringLiteral("Workspaces")), current, error)) {
        return error;
    }
    preview->profiles.clear();
    preview->ids.clear();
    preview->conflicts.clear();
    preview->conflictIds.clear();
    for (const WorkspaceCatalog::Workspace &workspace : incoming.workspaces) {
        const QString label = i18nc("@item:inlistbox workspace profile with short label", "%1 (%2)", workspace.name, workspace.shortLabel);
        preview->profiles.append(label);
        preview->ids.append(workspace.id);
        if (workspaceConflict(workspace, current)) {
            preview->conflicts.append(label);
            preview->conflictIds.append(workspace.id);
        }
    }
    return {};
}

QString SettingsBackup::importWorkspaceProfiles(const QString &archivePath,
                                                const KSharedConfig::Ptr &appConfig,
                                                bool replaceConflicts,
                                                QStringList *imported,
                                                const QStringList *workspaceIds)
{
    if (!appConfig || appConfig->name().isEmpty()) {
        return i18nc("@info", "The application settings are unavailable.");
    }
    if (workspaceIds && workspaceIds->isEmpty()) {
        return i18nc("@info", "Select one or more workspace profiles to import.");
    }
    BackupContents contents;
    QString error;
    if (!readArchive(archivePath, &contents, &error)) {
        return error;
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        return i18nc("@info", "Could not create temporary files to import workspace profiles.");
    }
    WorkspaceCatalog::Catalog incoming;
    if (!readWorkspaceCatalog(contents.settings, temporary, incoming, &error)) {
        return error;
    }
    if (workspaceIds) {
        for (const QString &id : *workspaceIds) {
            if (std::none_of(incoming.workspaces.cbegin(), incoming.workspaces.cend(), [&id](const auto &workspace) {
                    return workspace.id == id;
                })) {
                return i18nc("@info", "A selected workspace profile is not in the backup.");
            }
        }
        incoming.workspaces.removeIf([workspaceIds](const WorkspaceCatalog::Workspace &workspace) {
            return !workspaceIds->contains(workspace.id);
        });
    }
    if (!appConfig->syncNow()) {
        return i18nc("@info", "Could not save current settings before importing workspace profiles.");
    }
    const KConfigGroup group = appConfig->group(QStringLiteral("Workspaces"));
    WorkspaceCatalog::Catalog current;
    if (!WorkspaceCatalog::load(group, current, error)) {
        return error;
    }
    const WorkspaceCatalog::Catalog expected = current;
    if (!mergeWorkspaceProfiles(current, incoming, replaceConflicts, imported, &error)) {
        return error;
    }
    if (imported && imported->isEmpty()) {
        return {};
    }
    if (!WorkspaceCatalog::saveIfUnchanged(group, expected, current, error)) {
        return error;
    }
    return {};
}

QString SettingsBackup::pendingRestorePath(const QString &dataDirectory)
{
    return QDir(dataDirectory).filePath(QString::fromLatin1(PendingRestoreFile));
}

QString SettingsBackup::stageRestore(const QString &archivePath, const QString &dataDirectory)
{
    const QFileInfo archiveInfo(archivePath);
    if (!archiveInfo.isFile() || archiveInfo.isSymLink() || archiveInfo.size() <= 0 || archiveInfo.size() > MaxArchiveSize) {
        return i18nc("@info", "The selected backup is not a supported regular file.");
    }
    QFile input(archivePath);
    if (!input.open(QIODevice::ReadOnly)) {
        return input.errorString();
    }
    const QByteArray bytes = input.readAll();
    if (input.error() != QFileDevice::NoError || bytes.size() != input.size()) {
        return input.errorString();
    }
    if (!QDir().mkpath(dataDirectory)) {
        return i18nc("@info", "Could not create the restore folder.");
    }
    QTemporaryFile candidate(QDir(dataDirectory).filePath(QStringLiteral(".restore-XXXXXX.tar.gz")));
    if (!candidate.open()) {
        return candidate.errorString();
    }
    if (candidate.write(bytes) != bytes.size() || !candidate.flush()) {
        return candidate.errorString();
    }
    const QString candidatePath = candidate.fileName();
    candidate.close();
    BackupContents contents;
    QString error;
    if (!readArchive(candidatePath, &contents, &error)) {
        return error;
    }
    return writeAtomically(pendingRestorePath(dataDirectory), bytes);
}

QString
SettingsBackup::applyPendingRestore(const QString &dataDirectory, const KSharedConfig::Ptr &appConfig, const KSharedConfig::Ptr &stateConfig, bool *applied)
{
    if (applied) {
        *applied = false;
    }
    const QString pendingPath = pendingRestorePath(dataDirectory);
    if (!QFileInfo::exists(pendingPath)) {
        return {};
    }
    const QString appPath = configPath(appConfig);
    const QString statePath = configPath(stateConfig);
    if (appPath.isEmpty() || statePath.isEmpty() || appPath == statePath) {
        return i18nc("@info", "The application settings could not be opened for restore.");
    }

    BackupContents contents;
    QString error;
    if (!readArchive(pendingPath, &contents, &error)) {
        return error;
    }
    if (!appConfig->syncNow() || !stateConfig->syncNow()) {
        return i18nc("@info", "Could not save current settings before applying the restore.");
    }

    QByteArray oldAppConfig;
    QByteArray oldStateConfig;
    bool hadAppConfig = false;
    bool hadStateConfig = false;
    if (!readFile(appPath, &oldAppConfig, &hadAppConfig, &error) || !readFile(statePath, &oldStateConfig, &hadStateConfig, &error)) {
        return error;
    }
    QTemporaryDir temporary(TemporaryArtifacts::folderTemplate(QStringLiteral("backup")));
    if (!temporary.isValid()) {
        return i18nc("@info", "Could not create temporary files for the restore.");
    }
    const QByteArray restoredSettings =
        mergeCurrentExcludedSettings(appPath, contents.settings, temporary.filePath(QStringLiteral("settings.ini")), false, &error);
    if (!error.isEmpty()) {
        return error;
    }
    const QByteArray restoredLayout = mergeCurrentExcludedSettings(statePath, contents.layout, temporary.filePath(QStringLiteral("layout.ini")), true, &error);
    if (!error.isEmpty()) {
        return error;
    }
    error = writeAtomically(appPath, restoredSettings);
    if (!error.isEmpty()) {
        return error;
    }
    error = writeAtomically(statePath, restoredLayout);
    if (!error.isEmpty()) {
        if (hadAppConfig) {
            const QString rollbackError = writeAtomically(appPath, oldAppConfig);
            if (!rollbackError.isEmpty()) {
                return i18nc("@info", "%1 The application settings could not be rolled back: %2", error, rollbackError);
            }
        } else {
            if (!QFile::remove(appPath)) {
                return i18nc("@info", "%1 The partially restored application settings could not be removed.", error);
            }
        }
        return i18nc("@info", "%1 The application settings were rolled back, so nothing was restored.", error);
    }
    appConfig->reparseConfiguration();
    stateConfig->reparseConfiguration();
    if (applied) {
        *applied = true;
    }
    if (!QFile::remove(pendingPath)) {
        return i18nc("@info", "Settings were restored, but the pending restore file could not be removed.");
    }
    return {};
}
