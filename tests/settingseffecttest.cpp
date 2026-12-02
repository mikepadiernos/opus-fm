// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingseffect.h"
#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KFilePlacesModel>
#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTest>
#include <QTimer>

using namespace Qt::StringLiterals;
using SettingsEffect::Kind;

namespace
{
QString settingsFile()
{
    return SettingsPersistence::filePath(*Settings::self()->config());
}

struct Expected {
    const char *name;
    Kind kind;
};

// The buttons on the pages of Preferences that act outside Apply, OK and Cancel.
const Expected expectedButtons[] = {
    {"openPlasmaLanguageSettings", Kind::External},
    {"createSettingsBackup", Kind::SavedOnly},
    {"restoreSettingsBackup", Kind::Immediate},
    {"importWorkspaceProfiles", Kind::Immediate},
    {"manageWorkspaces", Kind::Manager},
    {"clearSearchHistory", Kind::Immediate},
    {"managePathFilters", Kind::Manager},
    {"manageSavedSearches", Kind::Manager},
    {"openFileSearchSettings", Kind::External},
    {"manageBatchRenamePresets", Kind::Manager},
    {"manageCommands", Kind::Manager},
    {"openFileAssociations", Kind::External},
    {"configureTextEditor", Kind::External},
    {"yaziConfigureShortcuts", Kind::External},
    {"serviceMenuDownload", Kind::Manager},
    {"taggingAddLibrary", Kind::Immediate},
    {"taggingRemoveLibrary", Kind::Immediate},
    {"taggingMoveLibraryMetadata", Kind::Immediate},
    {"saveThemeProfile", Kind::Immediate},
    {"importThemeProfile", Kind::Immediate},
    {"removeThemeProfile", Kind::Immediate},
    {"configureMainToolbarEntries", Kind::AfterClose},
    {"resetToolbarCustomization", Kind::AfterClose},
    {"configureCombinedPanelSections", Kind::AfterClose},
    {"editorWorkspaceVaultManage", Kind::Manager},
    {"setDefaultFileManager", Kind::Immediate},
    {"openDefaultApplications", Kind::External},
    {"installFileManagerActivation", Kind::Immediate},
    {"removeFileManagerActivation", Kind::Immediate},
    {"installFileChooserPortal", Kind::Immediate},
    {"restoreFileChooserPortal", Kind::Immediate},
    {"forgetFileChooserFolders", Kind::Immediate},
    {"openNotificationSettings", Kind::External},
    {"openShortcutSettings", Kind::External},
    {"openActivitySettings", Kind::External},
    {"openKdeConnectSettings", Kind::External},
    {"openPlasmaSearchSettings", Kind::External},
    {"openOnlineAccountsSettings", Kind::External},
    {"kwinInstall", Kind::Immediate},
    {"kwinEnable", Kind::Immediate},
    {"kwinDisable", Kind::Immediate},
    {"kwinRemove", Kind::Immediate},
    {"openKWinScriptsSettings", Kind::External},
    {"openKWinRulesSettings", Kind::External},
    {"openBalooSettings", Kind::External},
    {"openFileAssociationsSettings", Kind::External},
    {"openEbookFileAssociationsSettings", Kind::External},
    {"openDefaultApplicationsSettings", Kind::External},
    {"openWalletManager", Kind::External},
    {"openAutostartSettings", Kind::External},
    {"openCloudSyncAutostartSettings", Kind::External},
    {"manageNextcloudAccounts", Kind::Manager},
    {"folderGatesProtect", Kind::Immediate},
    {"folderGatesUnlock", Kind::Immediate},
    {"folderGatesLock", Kind::Immediate},
    {"folderGatesLockAll", Kind::Immediate},
    {"folderGatesChangePassword", Kind::Immediate},
    {"folderGatesRemove", Kind::Immediate},
    {"keyboardConfigureShortcuts", Kind::External},
    {"keyboardResetShortcuts", Kind::Immediate},
    {"keyboardShowMap", Kind::SavedOnly},
    {"keyboardImportShortcuts", Kind::Immediate},
    {"keyboardExportShortcuts", Kind::SavedOnly},
    {"keyboardNavigationConfigure", Kind::External},
    {"keyboardNavigationMap", Kind::SavedOnly},
    {"keyboardVimConfigure", Kind::External},
    {"keyboardVimMap", Kind::SavedOnly},
    {"keyboardHintsConfigure", Kind::External},
    {"keyboardHintsMap", Kind::SavedOnly},
    {"keyboardLabelHintsConfigure", Kind::External},
    {"keyboardCommandPaletteClearHistory", Kind::Immediate},
    {"keyboardCommandPaletteConfigure", Kind::External},
    {"thumbnailCacheClear", Kind::Immediate},
};
}

class SettingsEffectTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(settingsFile());
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        Settings::setConfirmClosingMultipleTabs(false);
        QVERIFY(Settings::self()->save());
    }

    void explanationFollowsTheTooltip()
    {
        QPushButton button;
        button.setToolTip(u"Forget recent searches"_s);
        SettingsEffect::mark(&button, Kind::Immediate);
        const QString note = SettingsEffect::describe(Kind::Immediate);
        QCOMPARE(button.toolTip(), u"Forget recent searches\n"_s + note);
        QCOMPARE(button.whatsThis(), button.toolTip());
        QCOMPARE(button.accessibleDescription(), button.toolTip());
        QCOMPARE(button.property("settingsEffect").toString(), u"immediate"_s);

        // A tooltip set later, such as for another state, keeps the explanation.
        button.setToolTip(u"Remove the script"_s);
        QCOMPARE(button.toolTip(), u"Remove the script\n"_s + note);
        QCOMPARE(button.accessibleDescription(), button.toolTip());
    }

    void explanationStandsAloneOrInRichText()
    {
        QPushButton plain;
        SettingsEffect::mark(&plain, Kind::SavedOnly);
        QCOMPARE(plain.toolTip(), SettingsEffect::describe(Kind::SavedOnly));

        QPushButton rich;
        rich.setToolTip(u"<b>Bold</b> tip"_s);
        SettingsEffect::mark(&rich, Kind::Immediate);
        QVERIFY2(rich.toolTip().startsWith(u"<b>Bold</b> tip<br/>"_s), qPrintable(rich.toolTip()));
    }

    void markingAgainReplacesTheExplanation()
    {
        QPushButton button;
        button.setToolTip(u"Tip"_s);
        SettingsEffect::mark(&button, Kind::Immediate);
        SettingsEffect::mark(&button, Kind::External, SettingsEffect::systemSettings());
        QCOMPARE(button.toolTip(), u"Tip\n"_s + SettingsEffect::describe(Kind::External, SettingsEffect::systemSettings()));
        QCOMPARE(button.property("settingsEffect").toString(), u"external"_s);
        button.setToolTip(u"Other"_s);
        QCOMPARE(button.toolTip().count(u"System Settings"_s), 1);
    }

    void describesEveryKind()
    {
        for (const Kind kind : {Kind::Immediate, Kind::Manager, Kind::External, Kind::SavedOnly, Kind::AfterClose}) {
            QVERIFY(!SettingsEffect::describe(kind, u"System Settings"_s).isEmpty());
            QVERIFY(!SettingsEffect::kindName(kind).isEmpty());
        }
        QVERIFY(SettingsEffect::describe(Kind::External, u"System Settings"_s).contains(u"System Settings"_s));
        QVERIFY(SettingsEffect::describe(Kind::External, u"System Settings"_s).contains(u"Cancel"_s));
        QVERIFY(SettingsEffect::describe(Kind::Immediate).contains(u"Cancel"_s));
        QVERIFY(SettingsEffect::describe(Kind::Manager).contains(u"Cancel"_s));
    }

    void buttonsSayHowTheyAct()
    {
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        QVERIFY(places);
        SettingsDialog dialog(places, &window);
        for (const Expected &expected : expectedButtons) {
            const QString name = QString::fromLatin1(expected.name);
            auto *button = dialog.findChild<QAbstractButton *>(name);
            QVERIFY2(button, qPrintable(name));
            QCOMPARE(button->property("settingsEffect").toString(), SettingsEffect::kindName(expected.kind));
            QVERIFY2(!button->toolTip().isEmpty(), qPrintable(name));
            QCOMPARE(button->accessibleDescription(), button->toolTip());
        }
        auto *panes = dialog.findChild<QAbstractButton *>(u"configureFirstPaneToolbarEntries"_s);
        QVERIFY(panes);
        QCOMPARE(panes->property("settingsEffect").toString(), SettingsEffect::kindName(Kind::AfterClose));
    }

    void actionButtonsAreClassified()
    {
        // A convention for new pages: a button that opens, configures, manages,
        // clears or forgets something says how it acts, unless it only shows a page.
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        SettingsDialog dialog(places, &window);
        const QRegularExpression verbs(u"^(Open|Configure|Manage|Clear|Forget|Install|Set |Restore Previous|Reset All)"_s);
        const auto boxButtons = dialog.findChild<QDialogButtonBox *>()->buttons();
        const auto buttons = dialog.findChildren<QPushButton *>();
        // Clear Association edits the pending associations, which wait for Apply.
        const QStringList pending{u"activityClearAssociation"_s};
        const auto inPreview = [](const QWidget *widget) {
            for (; widget; widget = widget->parentWidget()) {
                if (widget->objectName() == u"styleSheetPreview"_s) {
                    return true;
                }
            }
            return false;
        };
        QStringList unclassified;
        for (QPushButton *button : buttons) {
            const QString text = KLocalizedString::removeAcceleratorMarker(button->text());
            if (boxButtons.contains(button) || !verbs.match(text).hasMatch() || pending.contains(button->objectName()) || inPreview(button)) {
                continue;
            }
            if (!button->property("settingsEffect").isValid()) {
                unclassified.append(button->objectName() + u" ("_s + text + u')');
            }
        }
        QVERIFY2(unclassified.isEmpty(), qPrintable(unclassified.join(u", "_s)));
    }

    void afterCloseKeepsPreferencesOpenWhenEditingContinues()
    {
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        SettingsDialog dialog(places, &window);
        int asked = 0;
        dialog.setDismissalConfirmation([&asked](const QString &, bool) {
            ++asked;
            return SettingsDialog::Dismissal::Stay;
        });
        window.show();
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        bool opened = false;
        QTimer watch;
        watchCustomizer(window, watch, opened);
        editSuffix(dialog, u" (edited)"_s);

        clickSections(dialog);
        QCOMPARE(asked, 1);
        QTest::qWait(100);
        QVERIFY(dialog.isVisible());
        QVERIFY(!opened);
        QCOMPARE(suffixEdit(dialog)->text(), u" (edited)"_s);
        QVERIFY(Settings::symlinkSuffix().isEmpty());
        dialog.setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
    }

    void afterCloseDiscardsThenOpensTheEditor()
    {
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        SettingsDialog dialog(places, &window);
        dialog.setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
        window.show();
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        bool opened = false;
        QTimer watch;
        watchCustomizer(window, watch, opened);
        editSuffix(dialog, u" (edited)"_s);

        clickSections(dialog);
        QTRY_VERIFY(opened);
        QVERIFY(!dialog.isVisible());
        QVERIFY(Settings::symlinkSuffix().isEmpty());
        // Shown again as saved, as after Cancel.
        QVERIFY(suffixEdit(dialog)->text().isEmpty());
    }

    void afterCloseAppliesThenOpensTheEditor()
    {
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        SettingsDialog dialog(places, &window);
        dialog.setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Save;
        });
        window.show();
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        bool opened = false;
        QTimer watch;
        watchCustomizer(window, watch, opened);
        editSuffix(dialog, u" (edited)"_s);

        clickSections(dialog);
        QTRY_VERIFY(opened);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(Settings::symlinkSuffix(), u" (edited)"_s);
    }

    void afterCloseWithoutChangesClosesAtOnce()
    {
        MainWindow window;
        auto *places = window.findChild<KFilePlacesModel *>();
        SettingsDialog dialog(places, &window);
        int asked = 0;
        dialog.setDismissalConfirmation([&asked](const QString &, bool) {
            ++asked;
            return SettingsDialog::Dismissal::Stay;
        });
        window.show();
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        bool opened = false;
        QTimer watch;
        watchCustomizer(window, watch, opened);

        clickSections(dialog);
        QTRY_VERIFY(opened);
        QCOMPARE(asked, 0);
        QVERIFY(!dialog.isVisible());
    }

private:
    static QLineEdit *suffixEdit(SettingsDialog &dialog)
    {
        return dialog.findChild<QLineEdit *>(u"kcfg_SymlinkSuffix"_s);
    }

    static void editSuffix(SettingsDialog &dialog, const QString &text)
    {
        QLineEdit *edit = suffixEdit(dialog);
        QVERIFY(edit);
        edit->setText(text);
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
    }

    static void clickSections(SettingsDialog &dialog)
    {
        auto *configure = dialog.findChild<QPushButton *>(u"configureCombinedPanelSections"_s);
        QVERIFY(configure && configure->isEnabled());
        configure->click();
    }

    /// Sets @p opened once the combined panel's section editor opens, and closes it.
    static void watchCustomizer(MainWindow &window, QTimer &watch, bool &opened)
    {
        watch.setInterval(10);
        QObject::connect(&watch, &QTimer::timeout, &window, [&window, &watch, &opened] {
            if (auto *customizer = window.findChild<QDialog *>(u"combinedPanelSectionsDialog"_s)) {
                opened = true;
                watch.stop();
                customizer->reject();
            }
        });
        watch.start();
    }
};

QTEST_MAIN(SettingsEffectTest)

#include "settingseffecttest.moc"
