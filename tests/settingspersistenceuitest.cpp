// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KConfig>
#include <KConfigGroup>
#include <KFilePlacesModel>
#include <KMessageWidget>
#include <KSharedConfig>

#include <QAction>
#include <QDialogButtonBox>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
QString settingsFile()
{
    return SettingsPersistence::filePath(*Settings::self()->config());
}

/// What a fresh start of the app would read for @p key in ToolDefaults.
QString storedToolDefault(const char *key)
{
    return KConfig(settingsFile(), KConfig::SimpleConfig).group(u"ToolDefaults"_s).readEntry(key, QString());
}

/// Changes @p key in ToolDefaults the way a text editor or another program would.
void writeElsewhere(const char *key, const QString &value)
{
    KConfig other(settingsFile(), KConfig::SimpleConfig);
    other.group(u"ToolDefaults"_s).writeEntry(key, value);
    QVERIFY(other.syncNow());
}

void edit(SettingsDialog &dialog, const QString &name, const QString &text)
{
    auto *line = dialog.findChild<QLineEdit *>(u"kcfg_"_s + name);
    QVERIFY(line);
    line->setText(text);
    QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
}

QString shown(SettingsDialog &dialog, const QString &name)
{
    auto *line = dialog.findChild<QLineEdit *>(u"kcfg_"_s + name);
    return line ? line->text() : u"<missing>"_s;
}

KMessageWidget *saveMessage(SettingsDialog &dialog)
{
    return dialog.findChild<KMessageWidget *>(u"settingsSaveMessage"_s);
}
}

class SettingsPersistenceUiTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QDir(settingsFile()).removeRecursively();
        QFile::remove(settingsFile());
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        QVERIFY(Settings::self()->save());
    }

    void cleanup()
    {
        QDir(settingsFile()).removeRecursively();
    }

    void appliedSettingsAreSavedAndShownAgain()
    {
        KFilePlacesModel places;
        {
            SettingsDialog dialog(&places, nullptr);
            dialog.show();
            edit(dialog, u"SymlinkSuffix"_s, u" (link)"_s);
            dialog.button(QDialogButtonBox::Apply)->click();
            QTRY_COMPARE(storedToolDefault("SymlinkSuffix"), u" (link)"_s);
            QVERIFY(saveMessage(dialog)->isHidden());
            QCOMPARE(Settings::symlinkSuffix(), u" (link)"_s);

            edit(dialog, u"ChecksumFileName"_s, u"sums.sha256"_s);
            dialog.button(QDialogButtonBox::Ok)->click();
            QTRY_VERIFY(!dialog.isVisible());
            QCOMPARE(dialog.result(), int(QDialog::Accepted));
            QCOMPARE(storedToolDefault("ChecksumFileName"), u"sums.sha256"_s);
        }
        {
            SettingsDialog reopened(&places, nullptr);
            QCOMPARE(shown(reopened, u"SymlinkSuffix"_s), u" (link)"_s);
            QCOMPARE(shown(reopened, u"ChecksumFileName"_s), u"sums.sha256"_s);
        }

        // As after a restart: the values come back from the file.
        Settings::self()->setDefaults();
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->load();
        QCOMPARE(Settings::symlinkSuffix(), u" (link)"_s);
        QCOMPARE(Settings::checksumFileName(), u"sums.sha256"_s);
    }

    void saveFailureKeepsPreferencesOpenAndCanBeRetried()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        dialog.show();
        // A folder where the file belongs can't be replaced, even by root.
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));

        edit(dialog, u"SymlinkSuffix"_s, u" (link)"_s);
        dialog.button(QDialogButtonBox::Ok)->click();
        KMessageWidget *message = saveMessage(dialog);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Error);
        QVERIFY(message->text().contains(settingsFile()));
        auto *retry = dialog.findChild<QAction *>(u"settingsSaveRetry"_s);
        QVERIFY(retry);
        QVERIFY(message->actions().contains(retry));
        QTest::qWait(50);
        QVERIFY(dialog.isVisible());
        // The setting still applies to this session.
        QCOMPARE(Settings::symlinkSuffix(), u" (link)"_s);

        retry->trigger();
        QCOMPARE(message->messageType(), KMessageWidget::Error);
        QVERIFY(dialog.isVisible());

        QVERIFY(QDir(settingsFile()).removeRecursively());
        retry->trigger();
        QCOMPARE(message->messageType(), KMessageWidget::Positive);
        QVERIFY(!message->actions().contains(retry));
        QCOMPARE(storedToolDefault("SymlinkSuffix"), u" (link)"_s);
    }

    void outsideChangesToUneditedSettingsAreLoaded()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        dialog.show();
        writeElsewhere("ChecksumFileName", u"theirs.sha256"_s);

        edit(dialog, u"SymlinkSuffix"_s, u" (link)"_s);
        dialog.button(QDialogButtonBox::Apply)->click();
        KMessageWidget *message = saveMessage(dialog);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Information);
        QVERIFY(dialog.isVisible());
        QCOMPARE(shown(dialog, u"ChecksumFileName"_s), u"theirs.sha256"_s);
        QCOMPARE(Settings::checksumFileName(), u"theirs.sha256"_s);
        QCOMPARE(storedToolDefault("ChecksumFileName"), u"theirs.sha256"_s);
        QCOMPARE(storedToolDefault("SymlinkSuffix"), u" (link)"_s);
        QVERIFY(!dialog.button(QDialogButtonBox::Apply)->isEnabled());

        // Nothing changed elsewhere since, so OK closes as usual.
        edit(dialog, u"SymlinkSuffix"_s, u" (alias)"_s);
        dialog.button(QDialogButtonBox::Ok)->click();
        QTRY_VERIFY(!dialog.isVisible());
        QCOMPARE(storedToolDefault("SymlinkSuffix"), u" (alias)"_s);
    }

    void editsReplacingOutsideChangesAreReported()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        dialog.show();
        writeElsewhere("SymlinkSuffix", u" (theirs)"_s);

        edit(dialog, u"SymlinkSuffix"_s, u" (mine)"_s);
        dialog.button(QDialogButtonBox::Ok)->click();
        KMessageWidget *message = saveMessage(dialog);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Warning);
        QVERIFY(message->text().contains(Settings::self()->findItem(u"SymlinkSuffix"_s)->label().remove(u':')));
        QTest::qWait(50);
        QVERIFY(dialog.isVisible());
        QCOMPARE(storedToolDefault("SymlinkSuffix"), u" (mine)"_s);
        QCOMPARE(shown(dialog, u"SymlinkSuffix"_s), u" (mine)"_s);

        // The report was seen, so OK now closes.
        dialog.button(QDialogButtonBox::Ok)->click();
        QTRY_VERIFY(!dialog.isVisible());
    }
};

QTEST_MAIN(SettingsPersistenceUiTest)
#include "settingspersistenceuitest.moc"
