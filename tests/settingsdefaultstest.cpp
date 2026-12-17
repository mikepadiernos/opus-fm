// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"
#include "settingswidgets.h"

#include <KFilePlacesModel>

#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
QString settingsFile()
{
    return SettingsPersistence::filePath(*Settings::self()->config());
}

// The pages and tabs the tests show, by page id and tab index.
constexpr auto Translation = "preferences-desktop-locale";
constexpr int DatesTab = 1;
constexpr auto Tools = "utilities-terminal";
constexpr int FileToolsTab = 13;
constexpr int SearchTab = 1;
constexpr auto Files = "folder";
constexpr int SelectionFiltersTab = 2;
constexpr auto Interface = "window";
constexpr int ConfirmationsTab = 3;
constexpr int PreviewsTab = 2;

struct Choice {
    QString question;
    QString tab;
};
}

class SettingsDefaultsTest : public QObject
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
        Settings::setSymlinkSuffix(u" (saved)"_s);
        QVERIFY(Settings::self()->save());
        m_dialog = std::make_unique<SettingsDialog>(&m_places, nullptr);
        m_dialog->setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
        m_dialog->setDefaultsChoice([this](const QString &question, const QString &tab) {
            m_asked.append({question, tab});
            return m_answer;
        });
        m_asked.clear();
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
    }

    void cleanup()
    {
        m_dialog.reset();
        QDir(settingsFile()).removeRecursively();
    }

    void asksWhichSettingsToRestore()
    {
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        m_answer = SettingsDialog::DefaultsScope::None;
        pressDefaults();
        QCOMPARE(m_asked.size(), 1);
        QCOMPARE(m_asked.constFirst().tab, u"Translation › Dates"_s);
        QVERIFY(m_asked.constFirst().question.contains(u"Translation › Dates only, or of every page"_s));
        QVERIFY(m_asked.constFirst().question.contains(u"Nothing is saved"_s));
        // Nothing is edited, so nothing is said about replacing changes.
        QVERIFY(!m_asked.constFirst().question.contains(u"replace"_s));
    }

    void cancelLeavesEverySetting()
    {
        dateEdit()->setText(u"dd.MM.yyyy"_s);
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        m_answer = SettingsDialog::DefaultsScope::None;
        pressDefaults();
        QCOMPARE(dateEdit()->text(), u"dd.MM.yyyy"_s);
        QCOMPARE(suffixEdit()->text(), u" (saved)"_s);
    }

    void tabDefaultsLeaveOtherPages()
    {
        dateEdit()->setText(u"dd.MM.yyyy"_s);
        suffixEdit()->setText(u" (edited)"_s);
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        m_answer = SettingsDialog::DefaultsScope::Tab;
        pressDefaults();
        QVERIFY(dateEdit()->text().isEmpty());
        QCOMPARE(suffixEdit()->text(), u" (edited)"_s);
        // Shown, not applied.
        QCOMPARE(Settings::customDateFormat(), QString());
        QCOMPARE(Settings::symlinkSuffix(), u" (saved)"_s);
        QTRY_VERIFY(m_dialog->button(QDialogButtonBox::Apply)->isEnabled());
    }

    void tabDefaultsRestoreSavedSettingsOfTheTab()
    {
        m_dialog->showPage(QString::fromLatin1(Tools), FileToolsTab);
        QVERIFY(suffixEdit()->isVisible());
        m_answer = SettingsDialog::DefaultsScope::Tab;
        pressDefaults();
        QCOMPARE(m_asked.constFirst().tab, u"Tools › File Tools"_s);
        QVERIFY(suffixEdit()->text().isEmpty());
        QTRY_VERIFY(m_dialog->button(QDialogButtonBox::Apply)->isEnabled());
        m_dialog->button(QDialogButtonBox::Apply)->click();
        QVERIFY(Settings::symlinkSuffix().isEmpty());
    }

    void cancelAfterTabDefaultsShowsSavedSettings()
    {
        m_dialog->showPage(QString::fromLatin1(Tools), FileToolsTab);
        m_answer = SettingsDialog::DefaultsScope::Tab;
        pressDefaults();
        QVERIFY(suffixEdit()->text().isEmpty());
        m_dialog->reject();
        QCOMPARE(suffixEdit()->text(), u" (saved)"_s);
        QCOMPARE(Settings::symlinkSuffix(), u" (saved)"_s);
    }

    void allPagesRestoreEveryPage()
    {
        dateEdit()->setText(u"dd.MM.yyyy"_s);
        m_dialog->showPage(QString::fromLatin1(Files), SelectionFiltersTab);
        m_answer = SettingsDialog::DefaultsScope::AllPages;
        pressDefaults();
        QVERIFY(dateEdit()->text().isEmpty());
        QVERIFY(suffixEdit()->text().isEmpty());
    }

    void questionSaysWhichChangesAreReplaced()
    {
        m_answer = SettingsDialog::DefaultsScope::None;
        dateEdit()->setText(u"dd.MM.yyyy"_s);
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        pressDefaults();
        QVERIFY(m_asked.constLast().question.contains(u"haven't applied on Translation › Dates are replaced either way"_s));
        QVERIFY(!m_asked.constLast().question.contains(u"other pages"_s));

        // The same edit seen from another tab.
        m_dialog->showPage(QString::fromLatin1(Tools), FileToolsTab);
        pressDefaults();
        QVERIFY(!m_asked.constLast().question.contains(u"either way"_s));
        QVERIFY(m_asked.constLast().question.contains(u"All Pages also replaces the changes you haven't applied on other pages"_s));
    }

    void settingsWithoutEntriesFollowTheChoice()
    {
        auto *filters = m_dialog->findChild<RuleListEditor *>(u"selectionFilterRules"_s);
        QVERIFY(filters);
        filters->setRules({u"*.txt"_s});
        m_answer = SettingsDialog::DefaultsScope::Tab;

        // Restoring another tab leaves the selection filters.
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        pressDefaults();
        QCOMPARE(filters->rules(), QStringList{u"*.txt"_s});
        QVERIFY(m_asked.constLast().question.contains(u"other pages"_s));

        // Restoring their own tab clears them.
        m_dialog->showPage(QString::fromLatin1(Files), SelectionFiltersTab);
        pressDefaults();
        QVERIFY(m_asked.constLast().question.contains(u"either way"_s));
        QVERIFY(filters->rules().isEmpty());
    }

    void questionSaysWhatDefaultsLeaveAndShare()
    {
        m_answer = SettingsDialog::DefaultsScope::None;
        m_dialog->showPage(QString::fromLatin1(Translation), DatesTab);
        pressDefaults();
        const QString dates = m_asked.constLast().question;
        QVERIFY2(dates.contains(u"Saved lists such as workspaces, searches and commands stay as they are"_s), qPrintable(dates));
        // The tab has no shared settings, so only All Pages restores them.
        QVERIFY2(dates.contains(u"All Pages also restores settings shared with other KDE applications"_s), qPrintable(dates));
        QVERIFY(!dates.contains(u"Some settings on"_s));

        // The confirmations are KIO's, shared with other KDE applications.
        m_dialog->showPage(QString::fromLatin1(Interface), ConfirmationsTab);
        pressDefaults();
        const QString confirmations = m_asked.constLast().question;
        QCOMPARE(m_asked.constLast().tab, u"Interface › Confirmations"_s);
        QVERIFY2(confirmations.contains(u"Some settings on Interface › Confirmations are shared with other KDE applications"_s), qPrintable(confirmations));
        QVERIFY(!confirmations.contains(u"All Pages also restores"_s));
        QVERIFY(confirmations.contains(u"Saved lists"_s));

        // The preview size limit is KIO's too, though Settings binds it.
        m_dialog->showPage(QString::fromLatin1(Interface), PreviewsTab);
        pressDefaults();
        QVERIFY2(m_asked.constLast().question.contains(u"Some settings on Interface › Previews are shared with other KDE applications"_s),
                 qPrintable(m_asked.constLast().question));

        // The toolbar search field only changes Plasma Opus's toolbar.
        m_dialog->showPage(QString::fromLatin1(Tools), SearchTab);
        pressDefaults();
        const QString search = m_asked.constLast().question;
        QVERIFY2(!search.contains(u"Some settings on"_s), qPrintable(search));
        QVERIFY2(search.contains(u"All Pages also restores settings shared with other KDE applications"_s), qPrintable(search));
    }

    void tooltipOffersTheChoice()
    {
        const QString tip = m_dialog->button(QDialogButtonBox::RestoreDefaults)->toolTip();
        QVERIFY2(tip.contains(u"tab shown"_s) && tip.contains(u"every page"_s), qPrintable(tip));
    }

private:
    void pressDefaults()
    {
        QPushButton *defaults = m_dialog->button(QDialogButtonBox::RestoreDefaults);
        QTRY_VERIFY(defaults->isEnabled());
        defaults->click();
    }

    QLineEdit *dateEdit() const
    {
        return m_dialog->findChild<QLineEdit *>(u"kcfg_CustomDateFormat"_s);
    }

    QLineEdit *suffixEdit() const
    {
        return m_dialog->findChild<QLineEdit *>(u"kcfg_SymlinkSuffix"_s);
    }

    KFilePlacesModel m_places;
    std::unique_ptr<SettingsDialog> m_dialog;
    QList<Choice> m_asked;
    SettingsDialog::DefaultsScope m_answer = SettingsDialog::DefaultsScope::None;
};

QTEST_MAIN(SettingsDefaultsTest)

#include "settingsdefaultstest.moc"
