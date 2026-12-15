// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KActionCollection>
#include <KConfig>
#include <KConfigGroup>
#include <KFilePlacesModel>
#include <KPageWidget>

#include <QAbstractItemView>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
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

/// Presses Defaults and chooses to restore every page.
void restoreAllDefaults(SettingsDialog &dialog)
{
    dialog.setDefaultsChoice([](const QString &, const QString &) {
        return SettingsDialog::DefaultsScope::AllPages;
    });
    dialog.button(QDialogButtonBox::RestoreDefaults)->click();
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

    void buttonsSayTheyActOnEveryPage()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        for (const auto which : {QDialogButtonBox::Ok, QDialogButtonBox::Apply, QDialogButtonBox::Cancel, QDialogButtonBox::RestoreDefaults}) {
            QPushButton *button = dialog.button(which);
            QVERIFY(button);
            QVERIFY2(button->toolTip().contains(u"every page"_s) || which == QDialogButtonBox::Cancel, qPrintable(button->toolTip()));
            QCOMPARE(button->whatsThis(), button->toolTip());
        }
        QVERIFY(dialog.button(QDialogButtonBox::Cancel)->toolTip().contains(u"immediately"_s));
    }

    void pendingChangesNoteFollowsApply()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto *note = dialog.findChild<QLabel *>(u"settingsPendingChanges"_s);
        QVERIFY(note);
        QVERIFY(!note->isVisible());
        QCOMPARE(note->text(), u"Changes not applied"_s);

        suffixEdit(dialog)->setText(u" (link)"_s);
        QTRY_VERIFY(note->isVisible());
        dialog.button(QDialogButtonBox::Apply)->click();
        QTRY_VERIFY(!note->isVisible());
        QTRY_COMPARE(storedSuffix(), u" (link)"_s);
    }

    void defaultsShowDefaultsOnEveryPage()
    {
        KConfigSkeletonItem *item = Settings::self()->findItem(u"SymlinkSuffix"_s);
        QVERIFY(item);
        item->swapDefault();
        const QString defaultSuffix = item->property().toString();
        item->swapDefault();
        Settings::setSymlinkSuffix(u" (custom)"_s);
        QVERIFY(Settings::self()->save());

        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        // A page other than File Tools, which holds the suffix.
        dialog.showPage(dialog.pageIds().constFirst(), 0);
        QVERIFY(!suffixEdit(dialog)->isVisible());
        restoreAllDefaults(dialog);
        QCOMPARE(suffixEdit(dialog)->text(), defaultSuffix);
        // Shown, not applied.
        QCOMPARE(Settings::symlinkSuffix(), u" (custom)"_s);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Close;
        answerWith(dialog, asked, answer);
        dialog.reject();
        QCOMPARE(asked.size(), 1);
        QCOMPARE(storedSuffix(), u" (custom)"_s);
    }

    void inputThatCantBeAppliedStillAsks()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Save;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto *style = dialog.findChild<QComboBox *>(u"kcfg_NumeralStyle"_s);
        auto *numerals = dialog.findChild<QLineEdit *>(u"kcfg_CustomNumerals"_s);
        auto *note = dialog.findChild<QLabel *>(u"settingsPendingChanges"_s);
        QVERIFY(style && numerals && note);
        style->setCurrentIndex(Settings::EnumNumeralStyle::CustomDigits);
        Q_EMIT style->activated(style->currentIndex());
        numerals->setText(u"12"_s);
        QTRY_VERIFY(!dialog.button(QDialogButtonBox::Ok)->isEnabled());
        QVERIFY(!dialog.button(QDialogButtonBox::Apply)->isEnabled());
        QTRY_VERIFY(note->isVisible());

        // Apply can't save input that isn't valid, so Preferences stays open and shows it.
        dialog.showPage(dialog.pageIds().constFirst(), 0);
        QVERIFY(!numerals->isVisible());
        dialog.button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(asked.size(), 1);
        QTest::qWait(50);
        QVERIFY(dialog.isVisible());
        QVERIFY(numerals->isVisible());
        QTRY_VERIFY(numerals->hasFocus());
        QVERIFY(dialog.findChild<QLabel *>(u"numeralValidationError"_s)->isVisible());
        QCOMPARE(Settings::numeralStyle(), int(Settings::EnumNumeralStyle::LocaleDigits));

        answer = SettingsDialog::Dismissal::Close;
        dialog.button(QDialogButtonBox::Cancel)->click();
        QCOMPARE(asked.size(), 2);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(numerals->text(), Settings::customNumerals());
    }

    void discardRestoresTheSidebarPreview()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        QList<Question> asked;
        SettingsDialog::Dismissal answer = SettingsDialog::Dismissal::Close;
        answerWith(dialog, asked, answer);
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        auto *pages = dialog.findChild<KPageWidget *>();
        auto *size = dialog.findChild<QSpinBox *>(u"kcfg_SidebarIconSize"_s);
        QVERIFY(pages && size);
        const auto sidebarIconSize = [pages] {
            for (const QAbstractItemView *view : pages->findChildren<QAbstractItemView *>()) {
                if (view->model() == pages->model()) {
                    return view->iconSize();
                }
            }
            return QSize();
        };
        const QSize saved(Settings::sidebarIconSize(), Settings::sidebarIconSize());
        QCOMPARE(sidebarIconSize(), saved);

        // Preferences previews its own sidebar before Apply...
        size->setValue(40);
        QTRY_COMPARE(sidebarIconSize(), QSize(40, 40));
        // ...and shows the saved one again when the change is discarded.
        dialog.reject();
        QCOMPARE(asked.size(), 1);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(size->value(), saved.width());
        QCOMPARE(sidebarIconSize(), saved);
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
