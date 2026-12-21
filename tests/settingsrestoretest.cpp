// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsbackup.h"
#include "settingsdialog.h"
#include "settingseffect.h"
#include "settingsrestoredialog.h"

#include <KConfigGroup>
#include <KFilePlacesModel>
#include <KSharedConfig>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
struct Row {
    QString group;
    QString file;
    QString change;
};

QString pendingRestore()
{
    return SettingsBackup::pendingRestorePath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}
}

class SettingsRestoreTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(pendingRestore());
        const auto config = KSharedConfig::openConfig();
        const auto state = KSharedConfig::openStateConfig();
        for (const QString &name : {u"RestoreTestEdited"_s, u"RestoreTestDeleted"_s, u"RestoreTestNew"_s, u"CustomCommands"_s}) {
            config->deleteGroup(name);
        }
        state->deleteGroup(u"RestoreTestLayout"_s);
        state->deleteGroup(u"Session"_s);
        config->group(u"RestoreTestEdited"_s).writeEntry("Value", u"backup"_s);
        config->group(u"RestoreTestDeleted"_s).writeEntry("Value", u"backup"_s);
        state->group(u"RestoreTestLayout"_s).writeEntry("Main", 320);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());

        m_dialog = std::make_unique<SettingsDialog>(&m_places, nullptr);
        m_dialog->setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
        QVERIFY(m_backup.isValid());
        m_archive = m_backup.filePath(u"settings.tar.gz"_s);
        QFile::remove(m_archive);
        QVERIFY2(SettingsBackup::create(m_archive, config, state).isEmpty(), "backup creation failed");

        config->group(u"RestoreTestEdited"_s).writeEntry("Value", u"current"_s);
        config->deleteGroup(u"RestoreTestDeleted"_s);
        config->group(u"RestoreTestNew"_s).writeEntry("Value", u"current"_s);
        state->group(u"RestoreTestLayout"_s).writeEntry("Main", 640);
        // Kept as they are by a restore.
        config->group(u"CustomCommands"_s).writeEntry("Command", u"tool"_s);
        state->group(u"Session"_s).writeEntry("Tab", u"/current"_s);
        QVERIFY(config->syncNow());
        QVERIFY(state->syncNow());
        m_rows.clear();
        m_texts.clear();
    }

    void cleanup()
    {
        m_dialog.reset();
        QFile::remove(pendingRestore());
    }

    void previewListsReplacedKeptAndSharedData()
    {
        bool quitAsked = false;
        m_dialog->setSettingsRestoreHooks(
            [this](SettingsRestoreDialog &review) {
                read(review);
                return false;
            },
            [&quitAsked] {
                quitAsked = true;
                return false;
            });
        m_dialog->previewSettingsRestore(m_archive);

        QCOMPARE(m_rows.size(), 4);
        const auto row = [this](const QString &group) {
            for (const Row &row : std::as_const(m_rows)) {
                if (row.group == group) {
                    return row;
                }
            }
            return Row{};
        };
        QCOMPARE(row(u"RestoreTestEdited"_s).change, u"1 setting changes"_s);
        QCOMPARE(row(u"RestoreTestEdited"_s).file, u"Settings"_s);
        QCOMPARE(row(u"RestoreTestDeleted"_s).change, u"1 setting added"_s);
        QCOMPARE(row(u"RestoreTestNew"_s).change, u"1 setting removed"_s);
        QCOMPARE(row(u"RestoreTestLayout"_s).file, u"Layouts"_s);
        QVERIFY2(m_texts.value(u"settingsRestoreSummary"_s).contains(u"4 groups change"_s), qPrintable(m_texts.value(u"settingsRestoreSummary"_s)));
        QVERIFY(m_texts.value(u"settingsRestoreKept"_s).contains(u"Saved custom commands"_s));
        QVERIFY(m_texts.value(u"settingsRestoreShared"_s).contains(u"KDE Wallet"_s));
        QVERIFY(m_texts.value(u"settingsRestoreRestartNotice"_s).contains(u"starts again"_s));
        QVERIFY(!m_pendingShown);

        // Canceled: nothing is staged and nothing is asked.
        QVERIFY(!QFileInfo::exists(pendingRestore()));
        QVERIFY(!quitAsked);
        QCOMPARE(KSharedConfig::openConfig()->group(u"RestoreTestEdited"_s).readEntry("Value", QString()), u"current"_s);
    }

    void confirmingStagesTheRestoreForTheNextLaunch()
    {
        bool quitAsked = false;
        m_dialog->setSettingsRestoreHooks(
            [](SettingsRestoreDialog &) {
                return true;
            },
            [&quitAsked] {
                quitAsked = true;
                return false;
            });
        m_dialog->previewSettingsRestore(m_archive);
        QVERIFY(quitAsked);
        QVERIFY(QFileInfo::exists(pendingRestore()));
        // The saved settings only change when Plasma Opus starts again.
        QCOMPARE(KSharedConfig::openConfig()->group(u"RestoreTestEdited"_s).readEntry("Value", QString()), u"current"_s);
    }

    void previewNotesChangesThatArentApplied()
    {
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
        auto *date = m_dialog->findChild<QLineEdit *>(u"kcfg_CustomDateFormat"_s);
        QVERIFY(date);
        date->setText(u"dd.MM.yyyy"_s);
        m_dialog->setSettingsRestoreHooks(
            [this](SettingsRestoreDialog &review) {
                read(review);
                return false;
            },
            [] {
                return false;
            });
        m_dialog->previewSettingsRestore(m_archive);
        QVERIFY(m_pendingShown);
    }

    void backupPageSaysWhatEachActionChanges()
    {
        const auto text = [this](const QString &name) {
            auto *label = m_dialog->findChild<QLabel *>(name);
            return label ? label->text() : QString();
        };
        for (const QString &item : SettingsBackup::keptData()) {
            QVERIFY(text(u"settingsBackupKept"_s).contains(item));
        }
        for (const QString &item : SettingsBackup::sharedData()) {
            QVERIFY(text(u"settingsBackupShared"_s).contains(item));
        }
        QVERIFY(text(u"settingsBackupResetNotice"_s).contains(u"Restore Default Toolbars"_s));
        QVERIFY(text(u"settingsBackupResetNotice"_s).contains(u"Reset All Shortcuts"_s));
        auto *restore = m_dialog->findChild<QPushButton *>(u"restoreSettingsBackup"_s);
        QVERIFY(restore);
        QCOMPARE(restore->property("settingsEffect").toString(), SettingsEffect::kindName(SettingsEffect::Kind::Immediate));
        QVERIFY(restore->toolTip().contains(u"starts again"_s));
    }

    void describesEachKindOfChange()
    {
        using Change = SettingsBackup::Change;
        QCOMPARE(SettingsRestoreDialog::describe({false, u"A"_s, Change::Kind::Changed, 3}), u"3 settings change"_s);
        QCOMPARE(SettingsRestoreDialog::describe({false, u"A"_s, Change::Kind::Added, 1}), u"1 setting added"_s);
        QCOMPARE(SettingsRestoreDialog::describe({true, u"A"_s, Change::Kind::Removed, 2}), u"2 settings removed"_s);
    }

private:
    void read(SettingsRestoreDialog &review)
    {
        auto *tree = review.findChild<QTreeWidget *>(u"settingsRestoreChanges"_s);
        QVERIFY(tree);
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            const QTreeWidgetItem *item = tree->topLevelItem(i);
            m_rows.append({item->text(0), item->text(1), item->text(2)});
        }
        const auto labels = review.findChildren<QLabel *>();
        for (const QLabel *label : labels) {
            if (!label->objectName().isEmpty()) {
                m_texts.insert(label->objectName(), label->text());
            }
        }
        auto *pending = review.findChild<QLabel *>(u"settingsRestorePendingNotice"_s);
        QVERIFY(pending);
        m_pendingShown = !pending->isHidden();
    }

    KFilePlacesModel m_places;
    std::unique_ptr<SettingsDialog> m_dialog;
    QTemporaryDir m_backup;
    QString m_archive;
    QList<Row> m_rows;
    QHash<QString, QString> m_texts;
    bool m_pendingShown = false;
};

QTEST_MAIN(SettingsRestoreTest)

#include "settingsrestoretest.moc"
