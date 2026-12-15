// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KFilePlacesModel>
#include <KUrlRequester>

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
/// Whether @p widget is disabled itself, rather than with its whole group or page.
bool disabledOnItsOwn(const QWidget *widget)
{
    return !widget->isEnabled() && widget->parentWidget() && widget->parentWidget()->isEnabled();
}

/// Whether @p widget says why it's unavailable, as SettingsWidgets::explainUnavailable() does.
bool saysWhy(const QWidget *widget)
{
    return widget->toolTip().contains(u"vailable"_s) || widget->accessibleDescription().contains(u"vailable"_s);
}

/// The settings fields that are disabled on their own without saying why.
QSet<QString> unexplained(SettingsDialog &dialog)
{
    QSet<QString> names;
    for (QWidget *widget : dialog.findChildren<QWidget *>()) {
        if (widget->objectName().startsWith(u"kcfg_"_s) && disabledOnItsOwn(widget) && !saysWhy(widget)) {
            names.insert(widget->objectName());
        }
    }
    return names;
}

QLabel *problem(SettingsDialog &dialog, const QString &entry)
{
    return dialog.findChild<QLabel *>(u"kcfg_"_s + entry + u"Problem"_s);
}

bool canApply(SettingsDialog &dialog)
{
    return dialog.button(QDialogButtonBox::Ok)->isEnabled();
}
}

class SettingsValidationUiTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(SettingsPersistence::filePath(*Settings::self()->config()));
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        QVERIFY(Settings::self()->save());
        m_dialog = std::make_unique<SettingsDialog>(&m_places, nullptr);
        m_dialog->setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
    }

    void cleanup()
    {
        m_dialog.reset();
    }

    void errorIsShownBesideTheFieldAndBlocksApply()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *date = dialog.findChild<QLineEdit *>(u"kcfg_CustomDateFormat"_s);
        QLabel *message = problem(dialog, u"CustomDateFormat"_s);
        QVERIFY(date && message);
        QVERIFY(message->isHidden());

        // The message is the form row below the field.
        auto *form = qobject_cast<QFormLayout *>(date->parentWidget()->layout()->itemAt(0)->layout());
        QVERIFY(form);
        int fieldRow = -1;
        int messageRow = -1;
        QFormLayout::ItemRole role;
        form->getWidgetPosition(date, &fieldRow, &role);
        form->getWidgetPosition(message, &messageRow, &role);
        QCOMPARE(messageRow, fieldRow + 1);

        date->setText(u"--"_s);
        QVERIFY(!message->isHidden());
        QVERIFY(message->text().contains(u"yyyy"_s));
        QCOMPARE(date->accessibleDescription(), message->text());
        QVERIFY(!canApply(dialog));
        QVERIFY(!dialog.button(QDialogButtonBox::Apply)->isEnabled());
        auto *note = dialog.findChild<QLabel *>(u"settingsPendingChanges"_s);
        QVERIFY(note->isVisible());
        QVERIFY(note->text().contains(u"#invalid"_s));

        date->setText(u"yyyy-MM-dd"_s);
        QVERIFY(message->isHidden());
        QVERIFY(date->accessibleDescription().isEmpty());
        QVERIFY(canApply(dialog));
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());
        QCOMPARE(note->text(), u"Changes not applied"_s);
        dialog.button(QDialogButtonBox::Apply)->click();
        QTRY_COMPARE(Settings::customDateFormat(), u"yyyy-MM-dd"_s);
    }

    void showFocusesTheFieldOnItsPage()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *name = dialog.findChild<QLineEdit *>(u"kcfg_ChecksumFileName"_s);
        QVERIFY(name);
        name->clear();
        QVERIFY(!problem(dialog, u"ChecksumFileName"_s)->isHidden());
        dialog.showPage(dialog.pageIds().constFirst(), 0);
        QVERIFY(!name->isVisible());

        auto *note = dialog.findChild<QLabel *>(u"settingsPendingChanges"_s);
        Q_EMIT note->linkActivated(u"#invalid"_s);
        QVERIFY(name->isVisible());
        QTRY_VERIFY(name->hasFocus());
    }

    void fileNameChecks()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *suffix = dialog.findChild<QLineEdit *>(u"kcfg_SymlinkSuffix"_s);
        suffix->setText(u"/link"_s);
        QVERIFY(!problem(dialog, u"SymlinkSuffix"_s)->isHidden());
        QVERIFY(!canApply(dialog));
        suffix->setText(u" (link)"_s);
        QVERIFY(canApply(dialog));

        auto *destination = dialog.findChild<QLineEdit *>(u"kcfg_GalleryBatchDestination"_s);
        destination->setText(u"relative/folder"_s);
        QVERIFY(!canApply(dialog));
        destination->clear();
        QVERIFY(problem(dialog, u"GalleryBatchDestination"_s)->isHidden());
        QVERIFY(canApply(dialog));
    }

    void warningDoesNotBlockApply()
    {
        SettingsDialog &dialog = *m_dialog;
        QTemporaryDir root;
        QVERIFY(root.isValid());
        auto *home = dialog.findChild<KUrlRequester *>(u"kcfg_HomeUrl"_s);
        QVERIFY(home);
        home->setText(root.filePath(u"missing"_s));
        QLabel *message = problem(dialog, u"HomeUrl"_s);
        QVERIFY(!message->isHidden());
        QVERIFY(message->text().contains(u"doesn't exist"_s));
        QVERIFY(canApply(dialog));
        QTRY_VERIFY(dialog.button(QDialogButtonBox::Apply)->isEnabled());

        home->setText(root.path());
        QVERIFY(message->isHidden());
        home->clear();
        QVERIFY(!message->isHidden());
        QVERIFY(!canApply(dialog));
    }

    void unavailableFieldsAreNotChecked()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *mode = dialog.findChild<QComboBox *>(u"kcfg_StartupMode"_s);
        auto *left = dialog.findChild<KUrlRequester *>(u"kcfg_LeftStartUrl"_s);
        QVERIFY(mode && left);
        QVERIFY(mode->currentIndex() != Settings::EnumStartupMode::FixedFolders);
        QVERIFY(!left->isEnabled());
        left->setText(u"relative"_s);
        QVERIFY(problem(dialog, u"LeftStartUrl"_s)->isHidden());
        QVERIFY(canApply(dialog));

        mode->setCurrentIndex(Settings::EnumStartupMode::FixedFolders);
        Q_EMIT mode->activated(mode->currentIndex());
        QTRY_VERIFY(!problem(dialog, u"LeftStartUrl"_s)->isHidden());
        QVERIFY(!canApply(dialog));

        mode->setCurrentIndex(Settings::EnumStartupMode::HomeFolder);
        Q_EMIT mode->activated(mode->currentIndex());
        QTRY_VERIFY(problem(dialog, u"LeftStartUrl"_s)->isHidden());
        QVERIFY(canApply(dialog));
    }

    void unavailableOptionsSayWhy()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *show = dialog.findChild<QCheckBox *>(u"kcfg_ShowTrayIcon"_s);
        auto *minimize = dialog.findChild<QCheckBox *>(u"kcfg_MinimizeToTray"_s);
        QVERIFY(show && minimize);
        show->setChecked(false);
        QVERIFY(!minimize->isEnabled());
        QCOMPARE(minimize->toolTip(), u"Available when Show an icon in the system tray is on"_s);
        QCOMPARE(minimize->accessibleDescription(), minimize->toolTip());
        show->setChecked(true);
        QVERIFY(minimize->isEnabled());
        QVERIFY(minimize->toolTip().isEmpty());
        QVERIFY(minimize->accessibleDescription().isEmpty());

        // A field's own tooltip comes back once it's available.
        auto *split = dialog.findChild<QCheckBox *>(u"kcfg_ArchiveSplitByDefault"_s);
        QVERIFY(split);
        split->setChecked(false);
        QWidget *volumeSize = nullptr;
        for (QWidget *sibling : split->parentWidget()->findChildren<QSpinBox *>()) {
            if (sibling->toolTip().contains(u"Split into volumes"_s)) {
                volumeSize = sibling;
            }
        }
        QVERIFY(volumeSize);
        split->setChecked(true);
        QVERIFY(volumeSize->toolTip().contains(u"Compress offers"_s));
    }

    void everyUnavailableFieldSaysWhy()
    {
        SettingsDialog &dialog = *m_dialog;
        QStringList problems;
        for (const QString &name : unexplained(dialog)) {
            problems.append(name + u" is unavailable when the dialog opens"_s);
        }
        // Each option that turns other fields off must say what turns them back on.
        for (QCheckBox *master : dialog.findChildren<QCheckBox *>()) {
            if (!master->objectName().startsWith(u"kcfg_"_s) || !master->isEnabled()) {
                continue;
            }
            const QSet<QString> before = unexplained(dialog);
            master->toggle();
            for (const QString &name : unexplained(dialog) - before) {
                problems.append(name + u" is unavailable after toggling "_s + master->objectName());
            }
            master->toggle();
        }
        problems.sort();
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u"\n"_s)));
    }

    void customDigitsUseTheSameChecks()
    {
        SettingsDialog &dialog = *m_dialog;
        auto *style = dialog.findChild<QComboBox *>(u"kcfg_NumeralStyle"_s);
        auto *numerals = dialog.findChild<QLineEdit *>(u"kcfg_CustomNumerals"_s);
        auto *message = dialog.findChild<QLabel *>(u"numeralValidationError"_s);
        QVERIFY(style && numerals && message);
        QVERIFY(!numerals->isEnabled());
        QVERIFY(numerals->toolTip().contains(u"Custom"_s));
        QVERIFY(message->isHidden());
        style->setCurrentIndex(Settings::EnumNumeralStyle::CustomDigits);
        Q_EMIT style->activated(style->currentIndex());
        numerals->setText(u"123"_s);
        QVERIFY(!message->isHidden());
        QVERIFY(!canApply(dialog));
        numerals->setText(u"0123456789"_s);
        QVERIFY(message->isHidden());
        QVERIFY(canApply(dialog));
    }

private:
    KFilePlacesModel m_places;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsValidationUiTest)
#include "settingsvalidationuitest.moc"
