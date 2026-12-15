// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsscope.h"
#include "settings.h"
#include "themeprofiles.h"
#include "workspaceappearance.h"

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;
using SettingsScope::Source;

class SettingsScopeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void everyEntryExists()
    {
        const auto sources = SettingsScope::sources(Settings::self());
        QVERIFY(!sources.isEmpty());
        for (auto it = sources.cbegin(); it != sources.cend(); ++it) {
            QVERIFY2(Settings::self()->findItem(it.key()), qPrintable(it.key()));
            QVERIFY2(!it.value().isEmpty(), qPrintable(it.key()));
        }
    }

    void folderFormatComesBeforeTheWorkspace()
    {
        // FolderView applies a locked or saved folder format first; the workspace's view mode replaces only the default.
        QCOMPARE(SettingsScope::sourcesOf(Settings::self(), u"DefaultViewMode"_s),
                 (QList<Source>{Source::PaneFormatLock, Source::FolderFormat, Source::WorkspaceAppearance}));
        QCOMPARE(SettingsScope::sourcesOf(Settings::self(), u"SortColumn"_s), (QList<Source>{Source::PaneFormatLock, Source::FolderFormat}));
        QCOMPARE(SettingsScope::sourcesOf(Settings::self(), u"FolderColorRules"_s), (QList<Source>{Source::FolderColor, Source::WorkspaceAppearance}));
        QCOMPARE(SettingsScope::sourcesOf(Settings::self(), u"YaziLeftPaneDefault"_s), (QList<Source>{Source::WorkspaceYaziMode, Source::Restored}));
        QCOMPARE(SettingsScope::sourcesOf(Settings::self(), u"FolderSyncCopyPolicy"_s), (QList<Source>{Source::OperationChoice, Source::SyncProfile}));
    }

    void everyWorkspaceAppearanceEntryIsListed()
    {
        QStringList entries = WorkspaceAppearance::overrideEntries(Settings::self());
        entries.append(ThemeProfiles::entries(Settings::self()));
        QVERIFY(entries.contains(u"ColorScheme"_s));
        for (const QString &entry : std::as_const(entries)) {
            QVERIFY2(SettingsScope::sourcesOf(Settings::self(), entry).endsWith(Source::WorkspaceAppearance), qPrintable(entry));
        }
    }

    void settingsWithoutASourceAreOmitted()
    {
        QVERIFY(SettingsScope::sourcesOf(Settings::self(), u"ConfirmClosingMultipleTabs"_s).isEmpty());
        QVERIFY(SettingsScope::sourcesOf(Settings::self(), u"WidgetStyle"_s).isEmpty());
        QVERIFY(SettingsScope::sourcesOf(Settings::self(), u"NoSuchEntry"_s).isEmpty());
    }

    void explainsInOrder()
    {
        QVERIFY(SettingsScope::explain({}).isEmpty());
        const QStringList lines = SettingsScope::explain({Source::PaneFormatLock, Source::FolderFormat}).split(u'\n');
        QCOMPARE(lines.size(), 3);
        QCOMPARE(lines.at(0), u"This is a default. The first of these that applies is used instead:"_s);
        QCOMPARE(lines.at(1), u"• "_s + SettingsScope::describe(Source::PaneFormatLock));
        QCOMPARE(lines.at(2), u"• "_s + SettingsScope::describe(Source::FolderFormat));
    }

    void describesEverySource()
    {
        for (int source = int(Source::PaneFormatLock); source <= int(Source::WorkspaceBehaviors); ++source) {
            QVERIFY2(!SettingsScope::describe(Source(source)).isEmpty(), qPrintable(QString::number(source)));
        }
    }
};

QTEST_GUILESS_MAIN(SettingsScopeTest)

#include "settingsscopetest.moc"
