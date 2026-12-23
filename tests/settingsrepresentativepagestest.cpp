// SPDX-License-Identifier: GPL-3.0-or-later

// Walks representative tabs of Preferences, one for each area, through the
// same steps: search, keyboard access, Apply, defaults, Cancel, a failed
// save and the notes on shared or later effects, and checked fields through
// validation. The dialog-wide tests
// check each convention on every page; these follow one setting through the
// whole cycle on pages of different kinds (#401).

#include "settings.h"
#include "settingsdialog.h"
#include "settingsimpact.h"
#include "settingspages.h"
#include "settingspersistence.h"
#include "settingsscope.h"

#include <KConfig>
#include <KConfigGroup>
#include <KCoreConfigSkeleton>
#include <KFilePlacesModel>
#include <KLineEdit>
#include <KMessageWidget>
#include <KUrlRequester>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using SettingsPages::PageRef;

namespace
{
QString settingsFile()
{
    return SettingsPersistence::filePath(*Settings::self()->config());
}

/// The value a fresh start of the app would read for @p entry.
bool stored(const QString &entry)
{
    const KConfigSkeletonItem *item = Settings::self()->findItem(entry);
    KConfig file(settingsFile(), KConfig::SimpleConfig);
    return file.group(item->group()).readEntry(item->key(), item->getDefault().toBool());
}

bool current(const QString &entry)
{
    return Settings::self()->findItem(entry)->property().toBool();
}

/// A text or folder setting as it's typed: a folder's local path.
QString text(const QVariant &value)
{
    return value.typeId() == QMetaType::QUrl ? value.toUrl().toLocalFile() : value.toString();
}

QString currentText(const QString &entry)
{
    return text(Settings::self()->findItem(entry)->property());
}

QString storedText(const QString &entry)
{
    const KConfigSkeletonItem *item = Settings::self()->findItem(entry);
    KConfig file(settingsFile(), KConfig::SimpleConfig);
    return text(file.group(item->group()).readEntry(item->key(), item->getDefault()));
}

/// What a combo box's index or a spin box's value shows.
int shown(const QWidget *control)
{
    if (const auto *combo = qobject_cast<const QComboBox *>(control)) {
        return combo->currentIndex();
    }
    return qobject_cast<const QSpinBox *>(control)->value();
}

/// The number the app uses for @p entry: a choice's index, or a whole number.
int currentNumber(const QString &entry)
{
    return Settings::self()->findItem(entry)->property().toInt();
}

/// The number a fresh start of the app would read for @p entry. A choice is
/// stored by name, so the name is mapped back to its index.
int storedNumber(const QString &entry)
{
    const KConfigSkeletonItem *item = Settings::self()->findItem(entry);
    KConfig file(settingsFile(), KConfig::SimpleConfig);
    const KConfigGroup group = file.group(item->group());
    if (const auto *choice = dynamic_cast<const KCoreConfigSkeleton::ItemEnum *>(item)) {
        const QList<KCoreConfigSkeleton::ItemEnum::Choice> choices = choice->choices();
        const QString name = group.readEntry(item->key(), choices.value(item->getDefault().toInt()).name);
        for (int index = 0; index < choices.size(); ++index) {
            if (choices.at(index).name == name) {
                return index;
            }
        }
        return -1;
    }
    return group.readEntry(item->key(), item->getDefault().toInt());
}

struct CheckRow {
    const char *name;
    QString page;
    QString tab;
    QString entry;
    QString search;
    // Whether the setting applies later or can be overridden, and says so.
    bool noted;
};

const QList<CheckRow> &checkRows()
{
    static const QList<CheckRow> rows{
        {"Interface › Previews", u"window"_s, u"previews"_s, u"ShowPreviews"_s, u"previews in new windows"_s, true},
        {"Themes › Motion and Accessibility",
         u"preferences-desktop-theme"_s,
         u"motion-and-accessibility"_s,
         u"SuspendEffectsInHighContrast"_s,
         u"suspend blur, translucency"_s,
         false},
        {"Branding › Presentation", u"org.kde.opusfilemanager"_s, u"presentation"_s, u"StartupPresentation"_s, u"brief presentation of the logo"_s, false},
        {"View › General", u"view-list-icons"_s, u"general"_s, u"ShowHiddenFiles"_s, u"hidden files in new windows"_s, true},
        {"Keyboard › Hints", u"input-keyboard"_s, u"hints"_s, u"ShortcutHints"_s, u"shortcut hints while a key sequence waits"_s, false},
        {"Tools › Search", u"utilities-terminal"_s, u"search"_s, u"RetainSearchHistory"_s, u"remember recent search queries"_s, false},
        {"Tagging › Privacy", u"tag"_s, u"privacy"_s, u"AllowEmbeddedMetadataWrites"_s, u"writing library values into files"_s, false},
        {"KDE Plasma › KRunner", u"plasma"_s, u"krunner"_s, u"RunnerEnabled"_s, u"saved workspaces and Favorites in KRunner"_s, false},
        {"Remote and Cloud › Remote Drives", u"folder-cloud"_s, u"remote-drives"_s, u"RemoteDriveMountAtLogin"_s, u"system tray at login to mount"_s, true},
        {"Remote and Cloud › LAN Sharing", u"folder-cloud"_s, u"lan-sharing"_s, u"LanShareAllowUploads"_s, u"allow uploads"_s, false},
        {"Security › Encryption", u"security-high"_s, u"encryption"_s, u"AesCryptActions"_s, u"AES Crypt's encrypt and decrypt"_s, false},
        {"Yazi Mode › Columns", u"view-file-columns"_s, u"columns"_s, u"YaziParentColumnVisible"_s, u"show the parent column"_s, true},
        {"Context Menu › Actions", u"application-menu"_s, u"actions"_s, u"ShowMoveToOtherPane"_s, u"move to other pane"_s, false},
        {"Folders › Metadata", u"folder"_s, u"metadata"_s, u"ShowFileRatings"_s, u"ratings in the rating column"_s, false},
        {"Archives › Defaults", u"package-x-generic"_s, u"defaults"_s, u"ArchivePromptForPassword"_s, u"offer a password for ZIP"_s, false},
        {"Workspaces › Search", u"view-grid"_s, u"search"_s, u"WorkspaceSearchByDefault"_s, u"limit new searches to the active workspace"_s, true},
        {"Editor › Editor", u"view-pim-notes"_s, u"editor"_s, u"EditorWordWrap"_s, u"wrap long lines"_s, false},
    };
    return rows;
}

struct FieldRow {
    const char *name;
    QString page;
    QString tab;
    QString entry;
    QString invalid;
    QString valid;
};

const QList<FieldRow> &fieldRows()
{
    static const QList<FieldRow> rows{
        {"Translation › Dates", u"preferences-desktop-locale"_s, u"dates"_s, u"CustomDateFormat"_s, u"--"_s, u"yyyy-MM-dd"_s},
        {"Tools › File Tools", u"utilities-terminal"_s, u"file-tools"_s, u"ChecksumFileName"_s, u".."_s, u"sums.sha256"_s},
        {"Gallery › Image Conversion", u"view-preview"_s, u"image-conversion"_s, u"GalleryBatchDestination"_s, u"relative/folder"_s, QDir::tempPath()},
        {"Interface › Folders and Tabs", u"window"_s, u"folders-and-tabs"_s, u"HomeUrl"_s, u"relative/folder"_s, QDir::tempPath()},
    };
    return rows;
}

struct ArrowRow {
    const char *name;
    QString page;
    QString tab;
    QString entry;
    QString search;
};

const QList<ArrowRow> &arrowRows()
{
    static const QList<ArrowRow> rows{
        {"Tagging › Privacy: combo box", u"tag"_s, u"privacy"_s, u"NewLibraryStorage"_s, u"store metadata"_s},
        {"Tools › File Tools: spin box", u"utilities-terminal"_s, u"file-tools"_s, u"SplitPartSizeMiB"_s, u"split part size"_s},
        {"Preferences › Preferences Window: spin box", u"configure"_s, u"settings-dialog"_s, u"SidebarIconSize"_s, u"sidebar icon size"_s},
        {"Applications › Media: combo box", u"applications-other"_s, u"media"_s, u"MediaBackend"_s, u"audio and video playback"_s},
    };
    return rows;
}

/// Top-level pages without a row, and where their settings are walked instead.
const QHash<QString, QString> &pagesWithoutRows()
{
    static const QHash<QString, QString> pages{
        {u"document-save"_s, u"Backup and Restore has actions rather than stored settings; SettingsDialogTest and SettingsRestoreTest cover them"_s},
    };
    return pages;
}
}

class SettingsRepresentativePagesTest : public QObject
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
        m_dialog = std::make_unique<SettingsDialog>(&m_places, nullptr);
        m_dialog->setConfirmation([](const QString &) {
            return true;
        });
        m_dialog->setDismissalConfirmation([](const QString &, bool) {
            return SettingsDialog::Dismissal::Close;
        });
        m_dialog->setDefaultsChoice([](const QString &, const QString &) {
            return SettingsDialog::DefaultsScope::Tab;
        });
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowActive(m_dialog.get()));
    }

    void cleanup()
    {
        m_dialog.reset();
        QDir(settingsFile()).removeRecursively();
    }

    void everyTopLevelPageHasARow()
    {
        // A new page is walked once it has a row (#879).
        QSet<QString> walked;
        for (const CheckRow &row : checkRows()) {
            walked.insert(row.page);
        }
        for (const FieldRow &row : fieldRows()) {
            walked.insert(row.page);
        }
        for (const ArrowRow &row : arrowRows()) {
            walked.insert(row.page);
        }
        QStringList missing;
        QSet<QString> pages;
        for (const PageRef &ref : m_dialog->pageRefs()) {
            pages.insert(ref.page);
            if (!walked.contains(ref.page) && !pagesWithoutRows().contains(ref.page) && !missing.contains(ref.page)) {
                missing.append(ref.page);
            }
        }
        QVERIFY2(missing.isEmpty(), qPrintable(u"Pages without a row: "_s + missing.join(u", "_s)));
        for (auto it = pagesWithoutRows().cbegin(); it != pagesWithoutRows().cend(); ++it) {
            QVERIFY2(pages.contains(it.key()), qPrintable(u"No longer a page: "_s + it.key()));
            QVERIFY2(!walked.contains(it.key()), qPrintable(u"Has a row now: "_s + it.key()));
        }
    }

    void pageWorksThroughTheCycle_data()
    {
        QTest::addColumn<QString>("page");
        QTest::addColumn<QString>("tab");
        QTest::addColumn<QString>("entry");
        QTest::addColumn<QString>("search");
        QTest::addColumn<bool>("noted");
        for (const CheckRow &row : checkRows()) {
            QTest::newRow(row.name) << row.page << row.tab << row.entry << row.search << row.noted;
        }
    }

    void pageWorksThroughTheCycle()
    {
        QFETCH(QString, page);
        QFETCH(QString, tab);
        QFETCH(QString, entry);
        QFETCH(QString, search);
        QFETCH(bool, noted);
        const PageRef ref{page, tab};
        QVERIFY2(m_dialog->pageRefs().contains(ref), qPrintable(ref.toString()));
        auto *box = m_dialog->findChild<QCheckBox *>(u"kcfg_"_s + entry);
        QVERIFY(box);
        const bool initial = box->isChecked();
        QCOMPARE(current(entry), initial);

        // Search: the setting is found by its label and Return focuses it.
        QLineEdit *field = searchField();
        QVERIFY(field);
        field->setFocus();
        QTest::keyClicks(field, search);
        QCOMPARE(m_dialog->currentPageRef(), ref);
        QTest::keyClick(field, Qt::Key_Return);
        QTRY_COMPARE(QApplication::focusWidget(), box);
        field->clear();
        QCOMPARE(m_dialog->currentPageRef(), ref);

        // Keyboard: Space changes it; Apply waits for it.
        box->setFocus();
        QTest::keyClick(box, Qt::Key_Space);
        QCOMPARE(box->isChecked(), !initial);
        QTRY_VERIFY(applyButton()->isEnabled());
        QCOMPARE(current(entry), initial);

        // Defaults: the tab's defaults show the default again, without applying.
        m_dialog->button(QDialogButtonBox::RestoreDefaults)->click();
        QCOMPARE(box->isChecked(), initial);
        QTRY_VERIFY(!applyButton()->isEnabled());

        // Apply: the change is used and saved for the next start.
        QTest::keyClick(box, Qt::Key_Space);
        QTRY_VERIFY(applyButton()->isEnabled());
        applyButton()->click();
        QTRY_VERIFY(!applyButton()->isEnabled());
        QCOMPARE(current(entry), !initial);
        QCOMPARE(stored(entry), !initial);

        // Cancel: an edit that isn't applied is dropped.
        QTest::keyClick(box, Qt::Key_Space);
        QCOMPARE(box->isChecked(), initial);
        QTest::keyClick(m_dialog.get(), Qt::Key_Escape);
        QTRY_VERIFY(!m_dialog->isVisible());
        QCOMPARE(box->isChecked(), !initial);
        QCOMPARE(current(entry), !initial);
        QCOMPARE(stored(entry), !initial);

        // A failed save keeps Preferences open with the change, and can be retried.
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
        QVERIFY(m_dialog->showPageRef(ref));
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));
        box->toggle();
        QTRY_VERIFY(applyButton()->isEnabled());
        m_dialog->button(QDialogButtonBox::Ok)->click();
        auto *message = m_dialog->findChild<KMessageWidget *>(u"settingsSaveMessage"_s);
        QVERIFY(message);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Error);
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(current(entry), initial);
        QVERIFY(QDir(settingsFile()).removeRecursively());
        auto *retry = m_dialog->findChild<QAction *>(u"settingsSaveRetry"_s);
        QVERIFY(retry);
        retry->trigger();
        QCOMPARE(message->messageType(), KMessageWidget::Positive);
        QCOMPARE(stored(entry), initial);

        // Later or shared effects, and overrides, are noted on the control.
        const auto impact = SettingsImpact::impactOf(Settings::self(), entry);
        const QList<SettingsScope::Source> sources = SettingsScope::sourcesOf(Settings::self(), entry);
        QCOMPARE(impact.has_value() || !sources.isEmpty(), noted);
        if (impact) {
            QVERIFY2(box->toolTip().contains(SettingsImpact::describe(*impact)), qPrintable(box->toolTip()));
        }
        if (!sources.isEmpty()) {
            QVERIFY2(box->toolTip().contains(SettingsScope::explain(sources).section(u'\n', 1, 1)), qPrintable(box->toolTip()));
        }
    }

    void fieldIsCheckedThroughTheCycle_data()
    {
        QTest::addColumn<QString>("page");
        QTest::addColumn<QString>("tab");
        QTest::addColumn<QString>("entry");
        QTest::addColumn<QString>("invalid");
        QTest::addColumn<QString>("valid");
        for (const FieldRow &row : fieldRows()) {
            QTest::newRow(row.name) << row.page << row.tab << row.entry << row.invalid << row.valid;
        }
    }

    void fieldIsCheckedThroughTheCycle()
    {
        QFETCH(QString, page);
        QFETCH(QString, tab);
        QFETCH(QString, entry);
        QFETCH(QString, invalid);
        QFETCH(QString, valid);
        const PageRef ref{page, tab};
        QVERIFY(m_dialog->showPageRef(ref));
        auto *field = m_dialog->findChild<QWidget *>(u"kcfg_"_s + entry);
        QVERIFY(field);
        auto *requester = qobject_cast<KUrlRequester *>(field);
        QLineEdit *edit = requester ? requester->lineEdit() : qobject_cast<QLineEdit *>(field);
        QVERIFY(edit);
        QTRY_VERIFY(edit->isVisible());
        auto *problem = m_dialog->findChild<QLabel *>(field->objectName() + u"Problem"_s);
        QVERIFY(problem);
        QVERIFY(problem->isHidden());
        const QString initial = currentText(entry);
        QCOMPARE(text(edit->text()), initial);

        // Validation: an invalid value is explained beside the field and read with it,
        // and OK and Apply wait for it.
        edit->setFocus();
        edit->selectAll();
        QTest::keyClicks(edit, invalid);
        QVERIFY(!problem->isHidden());
        QVERIFY(!problem->text().isEmpty());
        QCOMPARE(field->accessibleDescription(), problem->text());
        QVERIFY(!m_dialog->button(QDialogButtonBox::Ok)->isEnabled());
        QVERIFY(!applyButton()->isEnabled());

        // The note under the buttons leads back to the field from another page.
        QVERIFY(m_dialog->showPageRef(m_dialog->pageRefs().constFirst()));
        QVERIFY(!edit->isVisible());
        auto *note = m_dialog->findChild<QLabel *>(u"settingsPendingChanges"_s);
        QVERIFY(note);
        QVERIFY(note->text().contains(u"#invalid"_s));
        Q_EMIT note->linkActivated(u"#invalid"_s);
        QCOMPARE(m_dialog->currentPageRef(), ref);
        QTRY_COMPARE(QApplication::focusWidget(), edit);

        // Defaults: the tab's defaults clear the problem.
        m_dialog->button(QDialogButtonBox::RestoreDefaults)->click();
        QVERIFY(problem->isHidden());
        QVERIFY(m_dialog->button(QDialogButtonBox::Ok)->isEnabled());

        // Apply: a valid value is used and saved.
        edit->setFocus();
        edit->selectAll();
        QTest::keyClicks(edit, valid);
        QVERIFY(problem->isHidden());
        QTRY_VERIFY(applyButton()->isEnabled());
        applyButton()->click();
        QTRY_VERIFY(!applyButton()->isEnabled());
        QCOMPARE(currentText(entry), valid);
        QCOMPARE(storedText(entry), valid);

        // Cancel: an invalid edit is dropped and the saved value kept.
        edit->selectAll();
        QTest::keyClicks(edit, invalid);
        QVERIFY(!problem->isHidden());
        QTest::keyClick(m_dialog.get(), Qt::Key_Escape);
        QTRY_VERIFY(!m_dialog->isVisible());
        QCOMPARE(currentText(entry), valid);
        QCOMPARE(storedText(entry), valid);
        QCOMPARE(text(edit->text()), valid);

        // A failed save keeps Preferences open with the change, and can be retried (#879).
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
        QVERIFY(m_dialog->showPageRef(ref));
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));
        edit->setFocus();
        edit->clear();
        QTest::keyClicks(edit, initial);
        QVERIFY(problem->isHidden());
        QTRY_VERIFY(applyButton()->isEnabled());
        m_dialog->button(QDialogButtonBox::Ok)->click();
        auto *message = m_dialog->findChild<KMessageWidget *>(u"settingsSaveMessage"_s);
        QVERIFY(message);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Error);
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(currentText(entry), initial);
        QVERIFY(QDir(settingsFile()).removeRecursively());
        auto *retry = m_dialog->findChild<QAction *>(u"settingsSaveRetry"_s);
        QVERIFY(retry);
        retry->trigger();
        QCOMPARE(message->messageType(), KMessageWidget::Positive);
        QCOMPARE(storedText(entry), initial);
    }

    void controlIsChangedWithArrowKeys_data()
    {
        QTest::addColumn<QString>("page");
        QTest::addColumn<QString>("tab");
        QTest::addColumn<QString>("entry");
        QTest::addColumn<QString>("search");
        for (const ArrowRow &row : arrowRows()) {
            QTest::newRow(row.name) << row.page << row.tab << row.entry << row.search;
        }
    }

    void controlIsChangedWithArrowKeys()
    {
        QFETCH(QString, page);
        QFETCH(QString, tab);
        QFETCH(QString, entry);
        QFETCH(QString, search);
        const PageRef ref{page, tab};
        QVERIFY2(m_dialog->pageRefs().contains(ref), qPrintable(ref.toString()));
        QWidget *control = m_dialog->findChild<QWidget *>(u"kcfg_"_s + entry);
        QVERIFY(control);
        auto *combo = qobject_cast<QComboBox *>(control);
        QVERIFY(combo || qobject_cast<QSpinBox *>(control));
        // Down moves a combo box to the next choice; Up raises a spin box.
        const int forward = combo ? Qt::Key_Down : Qt::Key_Up;
        const int backward = combo ? Qt::Key_Up : Qt::Key_Down;
        const int initial = shown(control);
        QCOMPARE(currentNumber(entry), initial);
        QCOMPARE(storedNumber(entry), initial);
        const int changed = initial + 1;

        // Search: the setting is found by its label and Return focuses it.
        QLineEdit *field = searchField();
        QVERIFY(field);
        field->setFocus();
        QTest::keyClicks(field, search);
        QCOMPARE(m_dialog->currentPageRef(), ref);
        QTest::keyClick(field, Qt::Key_Return);
        QTRY_COMPARE(QApplication::focusWidget(), control);
        field->clear();
        QCOMPARE(m_dialog->currentPageRef(), ref);

        // Keyboard: an arrow key changes it; Apply waits for it.
        control->setFocus();
        QTest::keyClick(control, forward);
        QCOMPARE(shown(control), changed);
        QTRY_VERIFY(applyButton()->isEnabled());
        QCOMPARE(currentNumber(entry), initial);

        // Defaults: the tab's defaults show the default again, without applying.
        m_dialog->button(QDialogButtonBox::RestoreDefaults)->click();
        QCOMPARE(shown(control), initial);
        QTRY_VERIFY(!applyButton()->isEnabled());

        // Apply: the change is used and saved for the next start.
        QTest::keyClick(control, forward);
        QTRY_VERIFY(applyButton()->isEnabled());
        applyButton()->click();
        QTRY_VERIFY(!applyButton()->isEnabled());
        QCOMPARE(currentNumber(entry), changed);
        QCOMPARE(storedNumber(entry), changed);

        // Cancel: an edit that isn't applied is dropped.
        QTest::keyClick(control, backward);
        QCOMPARE(shown(control), initial);
        QTest::keyClick(m_dialog.get(), Qt::Key_Escape);
        QTRY_VERIFY(!m_dialog->isVisible());
        QCOMPARE(shown(control), changed);
        QCOMPARE(currentNumber(entry), changed);
        QCOMPARE(storedNumber(entry), changed);

        // A failed save keeps Preferences open with the change, and can be retried.
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
        QVERIFY(m_dialog->showPageRef(ref));
        QFile::remove(settingsFile());
        QVERIFY(QDir().mkpath(settingsFile()));
        QTest::keyClick(control, backward);
        QTRY_VERIFY(applyButton()->isEnabled());
        m_dialog->button(QDialogButtonBox::Ok)->click();
        auto *message = m_dialog->findChild<KMessageWidget *>(u"settingsSaveMessage"_s);
        QVERIFY(message);
        QTRY_VERIFY(!message->isHidden());
        QCOMPARE(message->messageType(), KMessageWidget::Error);
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(currentNumber(entry), initial);
        QVERIFY(QDir(settingsFile()).removeRecursively());
        auto *retry = m_dialog->findChild<QAction *>(u"settingsSaveRetry"_s);
        QVERIFY(retry);
        retry->trigger();
        QCOMPARE(message->messageType(), KMessageWidget::Positive);
        QCOMPARE(storedNumber(entry), initial);
    }

private:
    QLineEdit *searchField() const
    {
        QWidget *container = m_dialog->findChild<QWidget *>(u"KPageView::Search"_s);
        return container ? container->findChild<QLineEdit *>() : nullptr;
    }

    QPushButton *applyButton() const
    {
        return m_dialog->button(QDialogButtonBox::Apply);
    }

    KFilePlacesModel m_places;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsRepresentativePagesTest)

#include "settingsrepresentativepagestest.moc"
