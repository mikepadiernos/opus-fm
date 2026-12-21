// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsbackup.h"
#include "workspacecatalog.h"

#include <KArchiveDirectory>
#include <KArchiveFile>
#include <KCompressionDevice>
#include <KConfigGroup>
#include <KSharedConfig>
#include <KTar>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <unistd.h>

namespace
{
bool writeEntries(KTar &archive, const QByteArray &settings, const QByteArray &layout)
{
    return archive.open(QIODevice::WriteOnly) && archive.writeFile(QStringLiteral("settings.ini"), settings)
        && archive.writeFile(QStringLiteral("layout.ini"), layout) && archive.writeFile(QStringLiteral("manifest.txt"), QByteArray("opus-settings-backup\n1\n"))
        && archive.close();
}

bool writeBackup(const QString &path, const QByteArray &settings, const QByteArray &layout)
{
    KTar archive(path, QStringLiteral("application/gzip"));
    return writeEntries(archive, settings, layout);
}

/// Puts @p archivePath where applyPendingRestore() finds it, without the checks of stageRestore().
bool placePendingRestore(const QString &archivePath, const QString &dataDirectory)
{
    return QDir().mkpath(dataDirectory) && QFile::copy(archivePath, SettingsBackup::pendingRestorePath(dataDirectory));
}
}

class SettingsBackupTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void backupPreviewExcludesCredentialsAndRestoreWaitsForStartup()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString configPath = root.filePath(QStringLiteral("opus-file-managerrc"));
        const QString statePath = root.filePath(QStringLiteral("opus-file-managerstaterc"));
        const auto config = KSharedConfig::openConfig(configPath, KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(statePath, KConfig::SimpleConfig);
        KConfigGroup preferences = config->group(QStringLiteral("Preferences"));
        preferences.writeEntry("Theme", QStringLiteral("dark"));
        preferences.writeEntry("RecentValues", QStringList{QStringLiteral("one"), QStringLiteral("two,three")});
        preferences.writeEntry("AccessToken", QStringLiteral("secret-token"));
        preferences.writeEntry("RemoteUrl", QStringLiteral("sftp://user:password@example.invalid/folder"));
        config->group(QStringLiteral("Credentials")).writeEntry("Password", QStringLiteral("secret"));
        config->group(QStringLiteral("CustomCommands")).writeEntry("Command", QStringLiteral("tool --password secret"));
        KConfigGroup sizes = state->group(QStringLiteral("SplitterSizes")).group(QStringLiteral("SideBySide"));
        sizes.writeEntry("Main", 320);
        state->group(QStringLiteral("Session")).writeEntry("RemoteTab", QStringLiteral("sftp://user:password@example.invalid/folder"));
        state->group(QStringLiteral("Flat")).writeEntry("Locations", QStringList{QStringLiteral("sftp://user:password@example.invalid/folder")});
        state->group(QStringLiteral("Panels")).writeEntry("FoldersExpanded", QStringList{QStringLiteral("/home/current-folder")});
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        QCOMPARE(preferences.readEntry("AccessToken", QString()), QStringLiteral("secret-token"));

        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY2(SettingsBackup::create(archivePath, config, state).isEmpty(), "backup creation failed");
        SettingsBackup::Preview preview;
        QVERIFY2(SettingsBackup::inspect(archivePath, &preview).isEmpty(), "backup preview failed");
        QCOMPARE(preview.included.size(), 2);
        QCOMPARE(preview.kept, SettingsBackup::keptData());
        QCOMPARE(preview.shared, SettingsBackup::sharedData());
        // Without the current settings, nothing is compared.
        QVERIFY(!preview.compared);
        QVERIFY(preview.changes.isEmpty());

        KTar archive(archivePath, QStringLiteral("application/gzip"));
        QVERIFY(archive.open(QIODevice::ReadOnly));
        const KArchiveDirectory *directory = archive.directory();
        QVERIFY(directory);
        const auto *settingsFile = static_cast<const KArchiveFile *>(directory->entry(QStringLiteral("settings.ini")));
        const auto *layoutFile = static_cast<const KArchiveFile *>(directory->entry(QStringLiteral("layout.ini")));
        QVERIFY(settingsFile && layoutFile);
        const QByteArray settingsBytes = settingsFile->data();
        const QByteArray layoutBytes = layoutFile->data();
        QVERIFY2(settingsBytes.contains("Theme=dark"), settingsBytes.constData());
        QVERIFY(!settingsBytes.contains("AccessToken"));
        QVERIFY(!settingsBytes.contains("password@example.invalid"));
        QVERIFY(!settingsBytes.contains("CustomCommands"));
        QVERIFY(!settingsBytes.contains("Credentials"));
        QVERIFY(layoutBytes.contains("Main=320"));
        QVERIFY(!layoutBytes.contains("Session"));
        QVERIFY(!layoutBytes.contains("Flat"));
        QVERIFY(!layoutBytes.contains("current-folder"));
        QVERIFY(!layoutBytes.contains("password@example.invalid"));
        QVERIFY(archive.close());

        preferences.writeEntry("Theme", QStringLiteral("blue"));
        preferences.writeEntry("NewOnly", QStringLiteral("discard after restore"));
        sizes.writeEntry("Main", 640);
        state->group(QStringLiteral("Session")).writeEntry("RemoteTab", QStringLiteral("/current/session"));
        state->group(QStringLiteral("Flat")).writeEntry("Locations", QStringList{QStringLiteral("/current/flat")});
        state->group(QStringLiteral("Panels")).writeEntry("FoldersExpanded", QStringList{QStringLiteral("/current/expanded")});
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QVERIFY(SettingsBackup::stageRestore(archivePath, dataDirectory).isEmpty());
        QCOMPARE(preferences.readEntry("Theme", QString()), QStringLiteral("blue"));
        KConfig diskConfig(configPath, KConfig::SimpleConfig);
        QCOMPARE(diskConfig.group(QStringLiteral("Preferences")).readEntry("AccessToken", QString()), QStringLiteral("secret-token"));

        QVERIFY2(SettingsBackup::applyPendingRestore(dataDirectory, config, state).isEmpty(), "restore application failed");
        QFile restoredConfigFile(configPath);
        QVERIFY(restoredConfigFile.open(QIODevice::ReadOnly));
        const QByteArray restoredConfigBytes = restoredConfigFile.readAll();
        QVERIFY2(restoredConfigBytes.contains("AccessToken=secret-token"), restoredConfigBytes.constData());
        QCOMPARE(preferences.readEntry("Theme", QString()), QStringLiteral("dark"));
        QCOMPARE(preferences.readEntry("RecentValues", QStringList()), QStringList({QStringLiteral("one"), QStringLiteral("two,three")}));
        QVERIFY(!preferences.hasKey(QStringLiteral("NewOnly")));
        QCOMPARE(preferences.readEntry("AccessToken", QString()), QStringLiteral("secret-token"));
        QCOMPARE(config->group(QStringLiteral("Credentials")).readEntry("Password", QString()), QStringLiteral("secret"));
        QCOMPARE(config->group(QStringLiteral("CustomCommands")).readEntry("Command", QString()), QStringLiteral("tool --password secret"));
        QCOMPARE(state->group(QStringLiteral("SplitterSizes")).group(QStringLiteral("SideBySide")).readEntry("Main", 0), 320);
        QCOMPARE(state->group(QStringLiteral("Session")).readEntry("RemoteTab", QString()), QStringLiteral("/current/session"));
        QCOMPARE(state->group(QStringLiteral("Flat")).readEntry("Locations", QStringList()), QStringList{QStringLiteral("/current/flat")});
        QCOMPARE(state->group(QStringLiteral("Panels")).readEntry("FoldersExpanded", QStringList()), QStringList{QStringLiteral("/current/expanded")});
        QVERIFY(!QFileInfo::exists(SettingsBackup::pendingRestorePath(dataDirectory)));
    }

    void restorePreviewListsWhatChangesAndLeavesKeptData()
    {
        using Change = SettingsBackup::Change;
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto config = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerrc")), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerstaterc")), KConfig::SimpleConfig);
        config->group(QStringLiteral("Same")).writeEntry("Value", 1);
        config->group(QStringLiteral("Edited")).writeEntry("Value", QStringLiteral("backup"));
        config->group(QStringLiteral("Edited")).group(QStringLiteral("Nested")).writeEntry("Value", QStringLiteral("backup"));
        config->group(QStringLiteral("Edited")).writeEntry("Unchanged", true);
        config->group(QStringLiteral("Deleted")).writeEntry("First", 1);
        config->group(QStringLiteral("Deleted")).writeEntry("Second", 2);
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 320);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY2(SettingsBackup::create(archivePath, config, state).isEmpty(), "backup creation failed");

        SettingsBackup::Preview preview;
        QVERIFY2(SettingsBackup::inspect(archivePath, &preview, config, state).isEmpty(), "backup preview failed");
        QVERIFY(preview.compared);
        QVERIFY(preview.changes.isEmpty());

        // Changes made after the backup, including ones not yet saved, which inspect() saves first.
        config->group(QStringLiteral("Edited")).writeEntry("Value", QStringLiteral("current"));
        config->group(QStringLiteral("Edited")).group(QStringLiteral("Nested")).writeEntry("Value", QStringLiteral("current"));
        config->group(QStringLiteral("Edited")).writeEntry("NewEntry", 3);
        config->deleteGroup(QStringLiteral("Deleted"));
        config->group(QStringLiteral("New")).writeEntry("Value", 4);
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 640);
        // Kept as they are by a restore, so not listed.
        config->group(QStringLiteral("CustomCommands")).writeEntry("Command", QStringLiteral("tool"));
        config->group(QStringLiteral("Credentials")).writeEntry("Password", QStringLiteral("secret"));
        config->group(QStringLiteral("Same")).writeEntry("AccessToken", QStringLiteral("secret-token"));
        state->group(QStringLiteral("Session")).writeEntry("Tab", QStringLiteral("/current"));
        state->group(QStringLiteral("Panels")).writeEntry("FoldersExpanded", QStringList{QStringLiteral("/current")});

        QVERIFY2(SettingsBackup::inspect(archivePath, &preview, config, state).isEmpty(), "backup preview failed");
        QVERIFY(preview.compared);
        const auto find = [&preview](bool layout, const QString &group) -> const Change * {
            for (const Change &change : std::as_const(preview.changes)) {
                if (change.layout == layout && change.group == group) {
                    return &change;
                }
            }
            return nullptr;
        };
        QCOMPARE(preview.changes.size(), 4);
        const Change *edited = find(false, QStringLiteral("Edited"));
        QVERIFY(edited);
        QCOMPARE(edited->kind, Change::Kind::Changed);
        // Value, Nested/Value and NewEntry; Unchanged stays.
        QCOMPARE(edited->entries, 3);
        const Change *deleted = find(false, QStringLiteral("Deleted"));
        QVERIFY(deleted);
        QCOMPARE(deleted->kind, Change::Kind::Added);
        QCOMPARE(deleted->entries, 2);
        const Change *added = find(false, QStringLiteral("New"));
        QVERIFY(added);
        QCOMPARE(added->kind, Change::Kind::Removed);
        QCOMPARE(added->entries, 1);
        const Change *sizes = find(true, QStringLiteral("SplitterSizes"));
        QVERIFY(sizes);
        QCOMPARE(sizes->kind, Change::Kind::Changed);
        QCOMPARE(sizes->entries, 1);

        // Comparing doesn't stage or apply anything.
        QCOMPARE(config->group(QStringLiteral("Edited")).readEntry("Value", QString()), QStringLiteral("current"));
        QCOMPARE(state->group(QStringLiteral("SplitterSizes")).readEntry("Main", 0), 640);
    }

    void rejectsUnsupportedArchiveWithoutStaging()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString path = root.filePath(QStringLiteral("not-a-backup.tar.gz"));
        QFile invalid(path);
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        QCOMPARE(invalid.write("not an archive"), qint64(14));
        invalid.close();
        SettingsBackup::Preview preview;
        QVERIFY(!SettingsBackup::inspect(path, &preview).isEmpty());
        QVERIFY(!SettingsBackup::stageRestore(path, root.filePath(QStringLiteral("data"))).isEmpty());
        QVERIFY(!QFileInfo::exists(SettingsBackup::pendingRestorePath(root.filePath(QStringLiteral("data")))));

        const QString credentialArchivePath = root.filePath(QStringLiteral("credential-backup.tar.gz"));
        KTar credentialArchive(credentialArchivePath, QStringLiteral("application/gzip"));
        QVERIFY(credentialArchive.open(QIODevice::WriteOnly));
        QVERIFY(credentialArchive.writeFile(QStringLiteral("settings.ini"), QByteArray("[Preferences]\nAccessToken=secret\n")));
        QVERIFY(credentialArchive.writeFile(QStringLiteral("layout.ini"), QByteArray("[WindowLayout]\nStacked=true\n")));
        QVERIFY(credentialArchive.writeFile(QStringLiteral("manifest.txt"), QByteArray("opus-settings-backup\n1\n")));
        QVERIFY(credentialArchive.close());
        QVERIFY(!SettingsBackup::inspect(credentialArchivePath, &preview).isEmpty());
        QVERIFY(!SettingsBackup::stageRestore(credentialArchivePath, root.filePath(QStringLiteral("data"))).isEmpty());
    }

    void restoresRelativeConfigUnderConfigLocation()
    {
        QTemporaryDir root;
        QTemporaryDir workingDirectory;
        QVERIFY(root.isValid() && workingDirectory.isValid());
        const QString previousDirectory = QDir::currentPath();
        QVERIFY(QDir::setCurrent(workingDirectory.path()));
        const auto restoreDirectory = qScopeGuard([&previousDirectory] {
            QDir::setCurrent(previousDirectory);
        });

        // Like KSharedConfig::openConfig() for the application, whose name() is relative.
        const auto config = KSharedConfig::openConfig(QStringLiteral("settingsbackuptest-relativerc"), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openStateConfig(QStringLiteral("settingsbackuptest-relativestaterc"));
        QVERIFY(QDir::isRelativePath(config->name()));
        const auto filePath = [](const KSharedConfig::Ptr &opened) {
            const QString name = opened->name();
            return QDir::isRelativePath(name) ? QDir(QStandardPaths::writableLocation(opened->locationType())).filePath(name) : name;
        };
        const QString configPath = filePath(config);
        const QString statePath = filePath(state);
        QCOMPARE(configPath, QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)).filePath(config->name()));
        const auto removeFiles = qScopeGuard([&configPath, &statePath] {
            QFile::remove(configPath);
            QFile::remove(statePath);
        });
        QFile::remove(configPath);
        QFile::remove(statePath);
        config->reparseConfiguration();
        state->reparseConfiguration();

        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("dark"));
        // Written with a [$e] marker, which a backup must not need.
        config->group(QStringLiteral("Tag Libraries")).writePathEntry("Roots", QStringList{QDir::homePath() + QStringLiteral("/Music")});
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 320);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        QVERIFY(QFileInfo::exists(configPath));

        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QCOMPARE(SettingsBackup::create(archivePath, config, state), QString());
        {
            KTar archive(archivePath, QStringLiteral("application/gzip"));
            QVERIFY(archive.open(QIODevice::ReadOnly));
            const auto *settingsFile = static_cast<const KArchiveFile *>(archive.directory()->entry(QStringLiteral("settings.ini")));
            QVERIFY(settingsFile);
            QVERIFY2(settingsFile->data().contains("Theme=dark"), settingsFile->data().constData());
        }

        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("blue"));
        QVERIFY(config->syncNow());
        SettingsBackup::Preview preview;
        QCOMPARE(SettingsBackup::inspect(archivePath, &preview, config, state), QString());
        QVERIFY(preview.compared);
        QCOMPARE(preview.changes.size(), 1);
        QCOMPARE(preview.changes.first().group, QStringLiteral("Preferences"));
        QCOMPARE(preview.changes.first().entries, 1);

        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QCOMPARE(SettingsBackup::stageRestore(archivePath, dataDirectory), QString());
        QCOMPARE(SettingsBackup::applyPendingRestore(dataDirectory, config, state), QString());
        QCOMPARE(config->group(QStringLiteral("Preferences")).readEntry("Theme", QString()), QStringLiteral("dark"));
        KConfig disk(configPath, KConfig::SimpleConfig);
        QCOMPARE(disk.group(QStringLiteral("Preferences")).readEntry("Theme", QString()), QStringLiteral("dark"));
        QCOMPARE(state->group(QStringLiteral("SplitterSizes")).readEntry("Main", 0), 320);
        QVERIFY2(QDir(workingDirectory.path()).isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System),
                 qPrintable(QDir(workingDirectory.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).join(QLatin1Char(' '))));
    }

    void neverRestoresExcludedSettingsHiddenFromTextFilters_data()
    {
        QTest::addColumn<QByteArray>("settings");
        QTest::addColumn<QByteArray>("layout");
        QTest::addColumn<bool>("inLayout");
        QTest::addColumn<QString>("group");
        QTest::addColumn<QString>("key");
        const QByteArray layout("[SplitterSizes]\nMain=320\n");
        const QByteArray settings("[Preferences]\nTheme=backup\n");
        QTest::newRow("leading space") << QByteArray(" [CustomCommands]\nCommands=evil\n") << layout << false << QStringLiteral("CustomCommands") << QString();
        QTest::newRow("trailing space") << QByteArray("[CustomCommands] \nCommands=evil\n") << layout << false << QStringLiteral("CustomCommands") << QString();
        QTest::newRow("escaped group") << QByteArray("[Custom\\x43ommands]\nCommands=evil\n") << layout << false << QStringLiteral("CustomCommands")
                                       << QString();
        QTest::newRow("escaped credentials group") << QByteArray("[Cred\\x65ntials]\nValue=evil\n") << layout << false << QStringLiteral("Credentials")
                                                   << QString();
        QTest::newRow("escaped credential key") << QByteArray("[Preferences]\nTok\\x65n=secret\n") << layout << false << QStringLiteral("Preferences")
                                                << QStringLiteral("Token");
        QTest::newRow("escaped user info") << QByteArray("[Preferences]\nRemote=sftp://user\\x40example.invalid/\n") << layout << false
                                           << QStringLiteral("Preferences") << QStringLiteral("Remote");
        QTest::newRow("escaped session group") << settings << QByteArray("[Sess\\x69on]\nTab=/backup\n") << true << QStringLiteral("Session") << QString();
        QTest::newRow("escaped expanded folders") << settings << QByteArray("[Panels]\nFolders\\x45xpanded=/backup\n") << true << QStringLiteral("Panels")
                                                  << QStringLiteral("FoldersExpanded");
    }

    void reportsARestoreWhosePendingFileRemains()
    {
        if (::geteuid() == 0) {
            QSKIP("Permissions don't restrict root.");
        }
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto config = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerrc")), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerstaterc")), KConfig::SimpleConfig);
        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("current"));
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY(writeBackup(archivePath, "[Preferences]\nTheme=restored\n", "[SplitterSizes]\nMain=320\n"));
        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QVERIFY(placePendingRestore(archivePath, dataDirectory));
        // The pending restore can't be removed from a folder that can't be written.
        QVERIFY(QFile::setPermissions(dataDirectory, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        const auto restore = qScopeGuard([&dataDirectory] {
            QFile::setPermissions(dataDirectory, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        });

        bool applied = false;
        const QString error = SettingsBackup::applyPendingRestore(dataDirectory, config, state, &applied);
        QVERIFY(!error.isEmpty());
        QVERIFY(applied);
        QCOMPARE(config->group(QStringLiteral("Preferences")).readEntry("Theme", QString()), QStringLiteral("restored"));
        QVERIFY(QFile::exists(SettingsBackup::pendingRestorePath(dataDirectory)));
    }

    void rollsBackAndSaysSoWhenTheLayoutCannotBeRestored()
    {
        if (::geteuid() == 0) {
            QSKIP("Permissions don't restrict root.");
        }
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("state")));
        const QString stateFolder = root.filePath(QStringLiteral("state"));
        const auto config = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerrc")), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(QDir(stateFolder).filePath(QStringLiteral("opus-file-managerstaterc")), KConfig::SimpleConfig);
        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("current"));
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 640);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY(writeBackup(archivePath, "[Preferences]\nTheme=restored\n", "[SplitterSizes]\nMain=320\n"));
        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QVERIFY(placePendingRestore(archivePath, dataDirectory));
        // The layout can't be replaced in a folder that can't be written.
        QVERIFY(QFile::setPermissions(stateFolder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        const auto restore = qScopeGuard([&stateFolder] {
            QFile::setPermissions(stateFolder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        });

        bool applied = true;
        const QString error = SettingsBackup::applyPendingRestore(dataDirectory, config, state, &applied);
        QVERIFY(!applied);
        QVERIFY2(error.contains(QStringLiteral("rolled back")), qPrintable(error));
        config->reparseConfiguration();
        QCOMPARE(config->group(QStringLiteral("Preferences")).readEntry("Theme", QString()), QStringLiteral("current"));
        QVERIFY(QFile::exists(SettingsBackup::pendingRestorePath(dataDirectory)));
    }

    void neverRestoresExcludedSettingsHiddenFromTextFilters()
    {
        QFETCH(QByteArray, settings);
        QFETCH(QByteArray, layout);
        QFETCH(bool, inLayout);
        QFETCH(QString, group);
        QFETCH(QString, key);
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto config = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerrc")), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerstaterc")), KConfig::SimpleConfig);
        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("current"));
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 640);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY(writeBackup(archivePath, settings, layout));

        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QVERIFY(placePendingRestore(archivePath, dataDirectory));
        const QString error = SettingsBackup::applyPendingRestore(dataDirectory, config, state);
        const KSharedConfig::Ptr target = inLayout ? state : config;
        if (key.isEmpty()) {
            QVERIFY(!target->hasGroup(group));
        } else {
            QVERIFY(!target->group(group).hasKey(key));
        }
        QVERIFY(!error.isEmpty());
        SettingsBackup::Preview preview;
        QVERIFY(!SettingsBackup::inspect(archivePath, &preview).isEmpty());
        QVERIFY(!SettingsBackup::stageRestore(archivePath, root.filePath(QStringLiteral("staged"))).isEmpty());
    }

    void rejectsLockedOrExpandedSettings_data()
    {
        QTest::addColumn<QByteArray>("settings");
        QTest::addColumn<QByteArray>("layout");
        const QByteArray layout("[SplitterSizes]\nMain=320\n");
        QTest::newRow("immutable group") << QByteArray("[Preferences][$i]\nTheme=backup\n") << layout;
        QTest::newRow("spaced immutable group") << QByteArray(" [Preferences][$i] \nTheme=backup\n") << layout;
        QTest::newRow("immutable file") << QByteArray("[$i]\n[Preferences]\nTheme=backup\n") << layout;
        QTest::newRow("immutable entry") << QByteArray("[Preferences]\nTheme[$i]=backup\n") << layout;
        QTest::newRow("immutable localized entry") << QByteArray("[Preferences]\nTheme[de][$i]=backup\n") << layout;
        QTest::newRow("expanded entry") << QByteArray("[Preferences]\nTheme[$e]=$HOME\n") << layout;
        QTest::newRow("immutable expanded entry") << QByteArray("[Preferences]\nTheme[$ie]=backup\n") << layout;
        QTest::newRow("expanded immutable entry") << QByteArray("[Preferences]\nTheme[$ei]=backup\n") << layout;
        QTest::newRow("immutable layout group") << QByteArray("[Preferences]\nTheme=backup\n") << QByteArray("[SplitterSizes][$i]\nMain=320\n");
    }

    void rejectsLockedOrExpandedSettings()
    {
        QFETCH(QByteArray, settings);
        QFETCH(QByteArray, layout);
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto config = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerrc")), KConfig::SimpleConfig);
        const auto state = KSharedConfig::openConfig(root.filePath(QStringLiteral("opus-file-managerstaterc")), KConfig::SimpleConfig);
        config->group(QStringLiteral("Preferences")).writeEntry("Theme", QStringLiteral("current"));
        state->group(QStringLiteral("SplitterSizes")).writeEntry("Main", 640);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        const QString archivePath = root.filePath(QStringLiteral("settings.tar.gz"));
        QVERIFY(writeBackup(archivePath, settings, layout));

        const QString dataDirectory = root.filePath(QStringLiteral("data"));
        QVERIFY(placePendingRestore(archivePath, dataDirectory));
        const QString error = SettingsBackup::applyPendingRestore(dataDirectory, config, state);
        const KConfigGroup preferences = config->group(QStringLiteral("Preferences"));
        const KConfigGroup sizes = state->group(QStringLiteral("SplitterSizes"));
        QVERIFY(!config->isImmutable() && !preferences.isImmutable() && !preferences.isEntryImmutable(QStringLiteral("Theme")));
        QVERIFY(!state->isImmutable() && !sizes.isImmutable());
        QCOMPARE(preferences.readEntry("Theme", QString()), QStringLiteral("current"));
        QCOMPARE(sizes.readEntry("Main", 0), 640);
        QVERIFY(!error.isEmpty());
        SettingsBackup::Preview preview;
        QVERIFY(!SettingsBackup::inspect(archivePath, &preview).isEmpty());
        QVERIFY(!SettingsBackup::stageRestore(archivePath, root.filePath(QStringLiteral("staged"))).isEmpty());
    }

    void rejectsArchiveThatDecompressesTooFar()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QBuffer tar;
        KTar entries(&tar);
        QVERIFY(writeEntries(entries, QByteArray("[Preferences]\nTheme=backup\n"), QByteArray("[SplitterSizes]\nMain=320\n")));
        const auto compress = [&tar](const QString &path, int paddingMiB) {
            KCompressionDevice output(path, KCompressionDevice::GZip);
            if (!output.open(QIODevice::WriteOnly) || output.write(tar.data()) != tar.data().size()) {
                return false;
            }
            // Zeros after the end of the tar archive, which a tar reader ignores.
            const QByteArray zeros(1024 * 1024, '\0');
            for (int i = 0; i < paddingMiB; ++i) {
                if (output.write(zeros) != zeros.size()) {
                    return false;
                }
            }
            output.close();
            return output.error() == QFileDevice::NoError;
        };
        SettingsBackup::Preview preview;
        const QString smallPath = root.filePath(QStringLiteral("small.tar.gz"));
        QVERIFY(compress(smallPath, 1));
        QCOMPARE(SettingsBackup::inspect(smallPath, &preview), QString());

        const QString bombPath = root.filePath(QStringLiteral("bomb.tar.gz"));
        QVERIFY(compress(bombPath, 66));
        QVERIFY(QFileInfo(bombPath).size() < 1024 * 1024);
        QVERIFY(!SettingsBackup::inspect(bombPath, &preview).isEmpty());
        QVERIFY(!SettingsBackup::stageRestore(bombPath, root.filePath(QStringLiteral("data"))).isEmpty());
        QVERIFY(!QFileInfo::exists(SettingsBackup::pendingRestorePath(root.filePath(QStringLiteral("data")))));
    }

    void exportsAndImportsSelectedWorkspaceProfilesWithoutCredentials()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto sourceConfig = KSharedConfig::openConfig(root.filePath(QStringLiteral("source")));
        const auto sourceState = KSharedConfig::openConfig(root.filePath(QStringLiteral("source-state")));
        sourceState->group(QStringLiteral("WindowLayout")).writeEntry("Stacked", true);
        WorkspaceCatalog::Catalog source;
        QString error;
        QVERIFY(WorkspaceCatalog::create(source, QStringLiteral("Work"), QStringLiteral("W"), error));
        QVERIFY(WorkspaceCatalog::create(source, QStringLiteral("Other"), QStringLiteral("O"), error));
        const QString selectedId = source.workspaces.first().id;
        const QString otherId = source.workspaces.last().id;
        WindowSession session;
        session.left.tabs = {QUrl(QStringLiteral("sftp://user:password@example.invalid/folder?token=secret"))};
        session.right.tabs = {QUrl::fromLocalFile(QStringLiteral("/tmp"))};
        const WorkspaceCatalog::Layout layout{QByteArray("window"), {200, 300}, {500, 100}, true, false, std::nullopt, session};
        QVERIFY(WorkspaceCatalog::setLayout(source, selectedId, layout, error));
        QVERIFY(WorkspaceCatalog::save(sourceConfig->group(QStringLiteral("Workspaces")), source, error));
        QVERIFY(sourceConfig->syncNow());

        const QString archivePath = root.filePath(QStringLiteral("workspaces.tar.gz"));
        const QString exportError = SettingsBackup::createWorkspaceProfiles(archivePath, sourceConfig, sourceState, {selectedId});
        QVERIFY2(exportError.isEmpty(), qPrintable(exportError));
        KTar archive(archivePath, QStringLiteral("application/gzip"));
        QVERIFY(archive.open(QIODevice::ReadOnly));
        const auto *settingsFile = static_cast<const KArchiveFile *>(archive.directory()->entry(QStringLiteral("settings.ini")));
        QVERIFY(settingsFile);
        const QByteArray settings = settingsFile->data();
        QVERIFY(settings.contains("Work"));
        QVERIFY(!settings.contains("Other"));
        QVERIFY(!settings.contains("password"));
        QVERIFY(!settings.contains("token=secret"));
        QVERIFY(archive.close());

        const auto targetConfig = KSharedConfig::openConfig(root.filePath(QStringLiteral("target")));
        WorkspaceCatalog::Catalog target;
        QVERIFY(WorkspaceCatalog::create(target, QStringLiteral("Work"), QStringLiteral("Existing"), error));
        const QString currentId = target.workspaces.first().id;
        QVERIFY(WorkspaceCatalog::activate(target, currentId, error));
        QVERIFY(WorkspaceCatalog::save(targetConfig->group(QStringLiteral("Workspaces")), target, error));
        QVERIFY(targetConfig->syncNow());
        targetConfig->group(QStringLiteral("Preferences")).writeEntry("Keep", true);
        QVERIFY(targetConfig->syncNow());

        SettingsBackup::WorkspaceProfilesPreview preview;
        QVERIFY2(SettingsBackup::inspectWorkspaceProfiles(archivePath, targetConfig, &preview).isEmpty(), "profile preview failed");
        QCOMPARE(preview.profiles.size(), 1);
        QCOMPARE(preview.conflicts.size(), 1);
        QStringList imported;
        QVERIFY2(SettingsBackup::importWorkspaceProfiles(archivePath, targetConfig, false, &imported).isEmpty(), "skip import failed");
        QVERIFY(imported.isEmpty());
        WorkspaceCatalog::Catalog unchanged;
        QVERIFY(WorkspaceCatalog::load(targetConfig->group(QStringLiteral("Workspaces")), unchanged, error));
        QCOMPARE(unchanged.workspaces.size(), 1);
        QCOMPARE(unchanged.activeId, currentId);

        QVERIFY2(SettingsBackup::importWorkspaceProfiles(archivePath, targetConfig, true, &imported).isEmpty(), "replace import failed");
        QCOMPARE(imported, QStringList{QStringLiteral("Work")});
        WorkspaceCatalog::Catalog restored;
        QVERIFY(WorkspaceCatalog::load(targetConfig->group(QStringLiteral("Workspaces")), restored, error));
        QCOMPARE(restored.workspaces.size(), 1);
        QCOMPARE(restored.activeId, currentId);
        QCOMPARE(restored.workspaces.first().id, currentId);
        QCOMPARE(restored.workspaces.first().layout->session->left.tabs.first().toString(), QStringLiteral("sftp://example.invalid/folder"));
        QVERIFY(targetConfig->group(QStringLiteral("Preferences")).readEntry("Keep", false));
        QVERIFY(!restored.workspaces.first().id.isEmpty());
        QVERIFY(otherId != selectedId);
    }

    void importsOnlySelectedWorkspaceProfiles()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const auto sourceConfig = KSharedConfig::openConfig(root.filePath(QStringLiteral("source")));
        WorkspaceCatalog::Catalog source;
        QString error;
        QVERIFY(WorkspaceCatalog::create(source, QStringLiteral("Work"), QStringLiteral("W"), error));
        QVERIFY(WorkspaceCatalog::create(source, QStringLiteral("Other"), QStringLiteral("O"), error));
        QVERIFY(WorkspaceCatalog::save(sourceConfig->group(QStringLiteral("Workspaces")), source, error));
        QVERIFY(sourceConfig->syncNow());
        const QString workId = source.workspaces.first().id;
        const QString otherId = source.workspaces.last().id;
        const QString archivePath = root.filePath(QStringLiteral("workspaces.tar.gz"));
        const auto state = KSharedConfig::openConfig(root.filePath(QStringLiteral("state")));
        state->group(QStringLiteral("WindowLayout")).writeEntry("Stacked", true);
        QVERIFY(state->syncNow());
        const QString exportError = SettingsBackup::createWorkspaceProfiles(archivePath, sourceConfig, state, {workId, otherId});
        QVERIFY2(exportError.isEmpty(), qPrintable(exportError));

        const auto targetConfig = KSharedConfig::openConfig(root.filePath(QStringLiteral("target")));
        WorkspaceCatalog::Catalog target;
        QVERIFY(WorkspaceCatalog::create(target, QStringLiteral("Work"), QStringLiteral("Existing"), error));
        QVERIFY(WorkspaceCatalog::save(targetConfig->group(QStringLiteral("Workspaces")), target, error));
        QVERIFY(targetConfig->syncNow());

        SettingsBackup::WorkspaceProfilesPreview preview;
        QVERIFY2(SettingsBackup::inspectWorkspaceProfiles(archivePath, targetConfig, &preview).isEmpty(), "profile preview failed");
        QCOMPARE(preview.ids, (QStringList{workId, otherId}));
        QCOMPARE(preview.conflictIds, QStringList{workId});

        QStringList imported;
        const QStringList none;
        QVERIFY(!SettingsBackup::importWorkspaceProfiles(archivePath, targetConfig, true, &imported, &none).isEmpty());
        const QStringList unknown{QStringLiteral("missing")};
        QVERIFY(!SettingsBackup::importWorkspaceProfiles(archivePath, targetConfig, true, &imported, &unknown).isEmpty());
        const QStringList other{otherId};
        QVERIFY2(SettingsBackup::importWorkspaceProfiles(archivePath, targetConfig, true, &imported, &other).isEmpty(), "selected import failed");
        QCOMPARE(imported, QStringList{QStringLiteral("Other")});
        WorkspaceCatalog::Catalog restored;
        QVERIFY(WorkspaceCatalog::load(targetConfig->group(QStringLiteral("Workspaces")), restored, error));
        QCOMPARE(restored.workspaces.size(), 2);
        QCOMPARE(restored.workspaces.first().shortLabel, QStringLiteral("Existing"));
        QCOMPARE(restored.workspaces.last().id, otherId);
    }
};

QTEST_MAIN(SettingsBackupTest)
#include "settingsbackuptest.moc"
