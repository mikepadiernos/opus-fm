// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingspersistence.h"

#include <KConfig>
#include <KConfigGroup>
#include <KCoreConfigSkeleton>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
class Skeleton : public KCoreConfigSkeleton
{
public:
    explicit Skeleton(const KSharedConfigPtr &config)
        : KCoreConfigSkeleton(config)
    {
        setCurrentGroup(u"General"_s);
        addItemString(u"Name"_s, m_name, u"default"_s);
        addItemInt(u"Count"_s, m_count, 1);
        setCurrentGroup(u"Other"_s);
        addItemBool(u"Flag"_s, m_flag, false);
    }

    QString m_name;
    int m_count = 1;
    bool m_flag = false;
};

void writeEntry(const QString &path, const QString &group, const QString &key, const QString &value)
{
    KConfig other(path, KConfig::SimpleConfig);
    other.group(group).writeEntry(key, value);
    QVERIFY(other.syncNow());
}
}

class SettingsPersistenceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void filePathResolvesRelativeAndAbsoluteNames()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString absolute = dir.filePath(u"absoluterc"_s);
        QCOMPARE(SettingsPersistence::filePath(KConfig(absolute, KConfig::SimpleConfig)), absolute);
        QCOMPARE(SettingsPersistence::filePath(KConfig(u"relativerc"_s, KConfig::SimpleConfig)),
                 QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/relativerc"_s);
    }

    void findsOnlyChangesMadeElsewhere()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(u"settingsrc"_s);
        Skeleton skeleton(KSharedConfig::openConfig(path, KConfig::SimpleConfig));
        skeleton.load();
        skeleton.m_name = u"mine"_s;
        QVERIFY(skeleton.save());
        const SettingsPersistence::Entries before = SettingsPersistence::stored(skeleton);
        QCOMPARE(before.value(u"Name"_s), std::optional<QString>(u"mine"_s));
        QVERIFY(!before.value(u"Count"_s).has_value());

        // Nothing changed.
        QVERIFY(SettingsPersistence::changedElsewhere(before, SettingsPersistence::stored(skeleton), SettingsPersistence::held(skeleton)).isEmpty());

        // This process saves a change of its own.
        skeleton.m_flag = true;
        QVERIFY(skeleton.save());
        QVERIFY(SettingsPersistence::changedElsewhere(before, SettingsPersistence::stored(skeleton), SettingsPersistence::held(skeleton)).isEmpty());

        // Another program changes two entries, one of them back to what this process holds.
        writeEntry(path, u"General"_s, u"Count"_s, u"7"_s);
        writeEntry(path, u"General"_s, u"Name"_s, u"theirs"_s);
        QCOMPARE(SettingsPersistence::changedElsewhere(before, SettingsPersistence::stored(skeleton), SettingsPersistence::held(skeleton)),
                 (QStringList{u"Count"_s, u"Name"_s}));
        {
            KConfig other(path, KConfig::SimpleConfig);
            other.group(u"General"_s).deleteEntry("Count");
            QVERIFY(other.syncNow());
        }
        QCOMPARE(SettingsPersistence::changedElsewhere(before, SettingsPersistence::stored(skeleton), SettingsPersistence::held(skeleton)),
                 QStringList{u"Name"_s});

        // Once this process reads the file again, the change is its own.
        skeleton.config()->reparseConfiguration();
        skeleton.load();
        QCOMPARE(skeleton.m_name, u"theirs"_s);
        QVERIFY(SettingsPersistence::changedElsewhere(before, SettingsPersistence::stored(skeleton), SettingsPersistence::held(skeleton)).isEmpty());
    }

    void reportsFilesThatCannotBeWrittenAndKeepsTheirEntries()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(u"blockedrc"_s);
        const KSharedConfigPtr blocked = KSharedConfig::openConfig(path, KConfig::SimpleConfig);
        const KSharedConfigPtr fine = KSharedConfig::openConfig(dir.filePath(u"finerc"_s), KConfig::SimpleConfig);
        // A folder where the file belongs can't be replaced, even by root.
        QVERIFY(QDir().mkpath(path));
        blocked->group(u"General"_s).writeEntry("Name", u"unsaved"_s);
        fine->group(u"General"_s).writeEntry("Name", u"saved"_s);
        QCOMPARE(SettingsPersistence::sync({blocked, fine, KSharedConfigPtr()}), QStringList{path});
        QCOMPARE(KConfig(dir.filePath(u"finerc"_s), KConfig::SimpleConfig).group(u"General"_s).readEntry("Name"), u"saved"_s);
        QCOMPARE(blocked->group(u"General"_s).readEntry("Name"), u"unsaved"_s);
        QVERIFY(blocked->isDirty());

        // Saving again once the file can be written keeps what was entered.
        QVERIFY(QDir(path).removeRecursively());
        QVERIFY(SettingsPersistence::sync({blocked}).isEmpty());
        QCOMPARE(KConfig(path, KConfig::SimpleConfig).group(u"General"_s).readEntry("Name"), u"unsaved"_s);
    }
};

QTEST_GUILESS_MAIN(SettingsPersistenceTest)
#include "settingspersistencetest.moc"
