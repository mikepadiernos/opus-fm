// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KActionCollection>
#include <KConfig>
#include <KConfigGroup>
#include <KFilePlacesModel>

#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
QString settingsFile()
{
    return SettingsPersistence::filePath(*Settings::self()->config());
}

QString storedSuffix()
{
    return KConfig(settingsFile(), KConfig::SimpleConfig).group(u"ToolDefaults"_s).readEntry("SymlinkSuffix", QString());
}

QLineEdit *suffixEdit(SettingsDialog &dialog)
{
    return dialog.findChild<QLineEdit *>(u"kcfg_SymlinkSuffix"_s);
}

struct Question {
    QString text;
    bool failedSave = false;
};

/// Answers each question with @p answer and records it in @p asked.
void answerWith(SettingsDialog &dialog, QList<Question> &asked, const SettingsDialog::Dismissal &answer)
{
    dialog.setDismissalConfirmation([&asked, &answer](const QString &text, bool failedSave) {
        asked.append({text, failedSave});
        return answer;
    });
}
}

class SettingsDismissalTest : public QObject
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

    void closesWithoutAskingWhenNothingIsPending()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Stay;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // Nothing is pending until something is edited.
        QVERIFY(!dialog.button(QDialogButtonBox::Apply)->isEnabled());
        dialog.button(QDialogButtonBox::Cancel)->click();
        QVERIFY(!dialog.isVisible());
        QVERIFY(asked.isEmpty());

        // Applied changes aren't pending.
        dialog.show();
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
        dialog.button(QDialogButtonBox::Apply)->click();
        QTRY_COMPARE(storedSuffix(), u" (link)"_s);
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QVERIFY(!dialog.isVisible());
        QVERIFY(asked.isEmpty());
    }

    void keepEditingLeavesPendingChanges()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Stay;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());

        // Cancel, Escape and the window's close button all ask.
        dialog.button(QDialogButtonBox::Cancel)->click();
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QVERIFY(!dialog.close());
        QCOMPARE(asked.size(), 3);
        QVERIFY(!asked.first().failedSave);
        QVERIFY(asked.first().text.contains(u"immediately"_s));
        QVERIFY(dialog.isVisible());
        // Cancel no longer shows the stored settings before the answer.
        QCOMPARE(suffixEdit(dialog)->text(), u" (link)"_s);
        QVERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
        QCOMPARE(storedSuffix(), QString());
    }

    void discardShowsTheStoredSettingsAgain()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Close;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());

        QTest::keyClick(&dialog, Qt::Key_Escape);
        QCOMPARE(asked.size(), 1);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QCOMPARE(suffixEdit(dialog)->text(), QString());
        QCOMPARE(Settings::symlinkSuffix(), QString());
        QCOMPARE(storedSuffix(), QString());
    }

    void applyChoiceSavesAndCloses()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Save;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());

        dialog.close();
        QCOMPARE(asked.size(), 1);
        QTRY_VERIFY(!dialog.isVisible());
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(storedSuffix(), u" (link)"_s);
        QCOMPARE(Settings::symlinkSuffix(), u" (link)"_s);
    }

    void applyChoiceThatFailsToSaveStaysOpen()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Save;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());

        dialog.button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(asked.size(), 1);
        QTest::qWait(50);
        QVERIFY(dialog.isVisible());

        // Closing again asks about the failed save instead.
        answer = SettingsDialog::Dismissal::Stay;
        dialog.button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(asked.size(), 2);
        QVERIFY(asked.last().failedSave);
        QVERIFY(asked.last().text.contains(settingsFile()));
        QVERIFY(dialog.isVisible());
        QCOMPARE(suffixEdit(dialog)->text(), u" (link)"_s);

        // Try Again fails while the file can't be written, so Preferences stays.
        answer = SettingsDialog::Dismissal::Save;
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QCOMPARE(asked.size(), 3);
        QVERIFY(dialog.isVisible());

        QVERIFY(QDir(settingsFile()).removeRecursively());
        QTest::keyClick(&dialog, Qt::Key_Escape);
        QCOMPARE(asked.size(), 4);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(storedSuffix(), u" (link)"_s);
    }

    void closeAnywayAfterAFailedSave()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Close;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));
        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
        dialog.button(QDialogButtonBox::Apply)->click();
        QTRY_VERIFY(!dialog.findChild<QWidget *>(u"settingsSaveMessage"_s)->isHidden());

        dialog.button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(asked.size(), 1);
        QVERIFY(asked.first().failedSave);
        QVERIFY(!dialog.isVisible());
        // The applied value stays in effect for this session.
        QCOMPARE(Settings::symlinkSuffix(), u" (link)"_s);
    }

    void hiddenPreferencesClosesWithoutAsking()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Stay;
        answerWith(dialog, asked, answer);
        suffixEdit(dialog)->setText(u" (link)"_s);
        dialog.reject();
        QVERIFY(asked.isEmpty());
        QCOMPARE(suffixEdit(dialog)->text(), QString());
    }

    void closingItsWindowAsksFirst()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        Settings::setConfirmClosingMultipleTabs(false);
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(folder.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.actionCollection()->action(u"options_configure"_s)->trigger();
        QPointer<SettingsDialog> dialog = window.findChild<SettingsDialog *>();
        QVERIFY(dialog);
        QVERIFY(QTest::qWaitForWindowExposed(dialog));
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Stay;
        answerWith(*dialog, asked, answer);
        suffixEdit(*dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(dialog->button(QDialogButtonBox::Apply)->isEnabled());

        // Keep Editing keeps the window and Preferences open.
        QVERIFY(!window.close());
        QCOMPARE(asked.size(), 1);
        QVERIFY(window.isVisible());
        QVERIFY(dialog->isVisible());

        answer = SettingsDialog::Dismissal::Close;
        QVERIFY(window.close());
        QCOMPARE(asked.size(), 2);
        QCOMPARE(storedSuffix(), QString());
    }
};

QTEST_MAIN(SettingsDismissalTest)
#include "settingsdismissaltest.moc"
