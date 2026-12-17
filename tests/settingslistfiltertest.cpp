// SPDX-License-Identifier: GPL-3.0-or-later

#include "embeddedmetadata.h"
#include "embeddedmetadatasettings.h"
#include "listfilterfield.h"
#include "mainwindow.h"
#include "settings.h"
#include "settingsaccessibility.h"
#include "settingsdialog.h"
#include "settingspersistence.h"
#include "textmatch.h"

#include <KFilePlacesModel>

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLayout>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include <memory>

using namespace Qt::StringLiterals;

class SettingsListFilterTest : public QObject
{
    Q_OBJECT

private:
    template<typename View = QTreeWidget>
    View *view(const QString &name) const
    {
        return m_dialog->findChild<View *>(name);
    }

    ListFilterField *filterOf(const QString &viewName) const
    {
        return m_dialog->findChild<ListFilterField *>(viewName + u"Filter"_s);
    }

    static bool shown(const QTreeWidgetItem *item)
    {
        for (; item; item = item->parent()) {
            if (item->isHidden()) {
                return false;
            }
        }
        return true;
    }

    // Whether item, or a heading it's under, has every word of query in one of its columns.
    static bool matches(const QTreeWidgetItem *item, const QString &query)
    {
        for (; item; item = item->parent()) {
            QStringList fields;
            for (int column = 0; column < item->columnCount(); ++column) {
                fields.append(TextMatch::folded(item->text(column)));
            }
            if (TextMatch::containsAll(fields, TextMatch::terms(query))) {
                return true;
            }
        }
        return false;
    }

    // The rows without children of tree, shown or all of them.
    static QList<QTreeWidgetItem *> leaves(QTreeWidget *tree, bool shownOnly)
    {
        QList<QTreeWidgetItem *> result;
        for (QTreeWidgetItemIterator it(tree); *it; ++it) {
            if ((*it)->childCount() == 0 && (!shownOnly || shown(*it))) {
                result.append(*it);
            }
        }
        return result;
    }

    static QLabel *note(QTreeWidget *tree)
    {
        return tree->viewport()->findChild<QLabel *>(QLatin1String(ListFilterField::NoMatchName));
    }

    QTreeWidgetItem *mappingRow(const QString &key) const
    {
        QTreeWidget *table = view(u"embeddedMetadataMappingTable"_s);
        for (int row = 0; row < table->topLevelItemCount(); ++row) {
            if (table->topLevelItem(row)->data(0, Qt::UserRole).toString() == key) {
                return table->topLevelItem(row);
            }
        }
        return nullptr;
    }

    void showDialog(const QString &pageId, int tab)
    {
        m_dialog->showPage(pageId, tab);
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowActive(m_dialog.get()));
    }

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
        Settings::setConfirmClosingMultipleTabs(false);
        QVERIFY(Settings::self()->save());
        m_window = std::make_unique<MainWindow>();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
        m_dialog->setYaziKeyConfirmation([](const QString &, const QStringList &) {
            return true;
        });
    }

    void cleanup()
    {
        m_dialog.reset();
        m_window.reset();
    }

    void longListsHaveANamedFilterAboveThem()
    {
        const QList<std::pair<QString, QString>> expected{
            {u"embeddedMetadataKeyTree"_s, u"Filter properties to read"_s},
            {u"embeddedMetadataMappingTable"_s, u"Filter properties to import"_s},
            {u"keyboardCustomizedShortcuts"_s, u"Filter customized shortcuts"_s},
            {u"keyboardNavigationShortcuts"_s, u"Filter navigation shortcuts"_s},
            {u"yaziKeyBindings"_s, u"Filter preset keys"_s},
        };
        for (const auto &[name, label] : expected) {
            QTreeWidget *tree = view(name);
            ListFilterField *filter = filterOf(name);
            QVERIFY2(tree && filter, qPrintable(name));
            QCOMPARE(SettingsAccessibility::name(filter), label);
            QVERIFY(!filter->placeholderText().isEmpty());
            QVERIFY(filter->isClearButtonEnabled());
            QVERIFY(!filter->toolTip().isEmpty());
            QCOMPARE(filter->parentWidget(), tree->parentWidget());
            QVERIFY(filter->parentWidget()->layout()->indexOf(filter) < filter->parentWidget()->layout()->indexOf(tree));
            QCOMPARE(m_dialog->findChildren<ListFilterField *>(name + u"Filter"_s).size(), 1);
        }
    }

    void showsOnlyMatchingRowsUntilCleared()
    {
        QTreeWidget *tree = view(u"keyboardNavigationShortcuts"_s);
        ListFilterField *filter = filterOf(u"keyboardNavigationShortcuts"_s);
        const QList<QTreeWidgetItem *> all = leaves(tree, false);
        QVERIFY(all.size() > 2);
        QTreeWidgetItem *wanted = all.at(1);
        const QString name = wanted->text(0);

        filter->setText(name.toUpper());
        QVERIFY(shown(wanted));
        const QList<QTreeWidgetItem *> listed = leaves(tree, true);
        QVERIFY(listed.size() < all.size());
        for (QTreeWidgetItem *item : listed) {
            QVERIFY2(matches(item, name), qPrintable(item->text(0)));
        }
        QVERIFY(!note(tree) || note(tree)->isHidden());

        filter->clear();
        QCOMPARE(leaves(tree, true).size(), all.size());
    }

    void saysWhenNothingMatches()
    {
        QTreeWidget *tree = view(u"yaziKeyBindings"_s);
        ListFilterField *filter = filterOf(u"yaziKeyBindings"_s);
        filter->setText(u"  qqzzxx  "_s);
        QVERIFY(leaves(tree, true).isEmpty());
        QLabel *label = note(tree);
        QVERIFY(label);
        QVERIFY(!label->isHidden());
        QCOMPARE(label->text(), u"No entries match “qqzzxx”."_s);

        filter->clear();
        QVERIFY(label->isHidden());
        QCOMPARE(leaves(tree, true).size(), tree->topLevelItemCount());
    }

    void escapeClearsTheFilterBeforeClosing()
    {
        showDialog(u"view-file-columns"_s, 2);
        QTreeWidget *tree = view(u"yaziKeyBindings"_s);
        ListFilterField *filter = filterOf(u"yaziKeyBindings"_s);
        QSignalSpy rejected(m_dialog.get(), &QDialog::rejected);
        filter->setFocus();
        QTRY_VERIFY(filter->hasFocus());
        QTest::keyClicks(filter, u"move"_s);
        QVERIFY(leaves(tree, true).size() < tree->topLevelItemCount());

        QTest::keyClick(filter, Qt::Key_Escape);
        QVERIFY(filter->text().isEmpty());
        QCOMPARE(leaves(tree, true).size(), tree->topLevelItemCount());
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(rejected.size(), 0);

        QTest::keyClick(filter, Qt::Key_Escape);
        QTRY_COMPARE(rejected.size(), 1);
    }

    void downAndReturnMoveToTheFirstMatch()
    {
        showDialog(u"input-keyboard"_s, 1);
        QTreeWidget *tree = view(u"keyboardNavigationShortcuts"_s);
        ListFilterField *filter = filterOf(u"keyboardNavigationShortcuts"_s);
        QSignalSpy accepted(m_dialog.get(), &QDialog::accepted);
        const QList<QTreeWidgetItem *> all = leaves(tree, false);
        QTreeWidgetItem *wanted = all.last();
        tree->setCurrentItem(all.first(), 0, QItemSelectionModel::NoUpdate);
        const QList<QTreeWidgetItem *> selected = tree->selectedItems();

        filter->setFocus();
        QTRY_VERIFY(filter->hasFocus());
        filter->setText(wanted->text(0));
        QVERIFY(!shown(all.first()));
        QTest::keyClick(filter, Qt::Key_Return);
        QTRY_VERIFY(tree->hasFocus());
        QCOMPARE(tree->currentItem(), leaves(tree, true).first());
        QCOMPARE(tree->selectedItems(), selected);
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(accepted.size(), 0);

        // A current row that is still shown stays current.
        QTreeWidgetItem *current = tree->currentItem();
        filter->setFocus();
        QTRY_VERIFY(filter->hasFocus());
        QTest::keyClick(filter, Qt::Key_Down);
        QTRY_VERIFY(tree->hasFocus());
        QCOMPARE(tree->currentItem(), current);
        QCOMPARE(accepted.size(), 0);
    }

    void filtersAgainWhenTheListIsRefilled()
    {
        QTreeWidget *tree = view(u"yaziKeyBindings"_s);
        ListFilterField *filter = filterOf(u"yaziKeyBindings"_s);
        auto *preset = m_dialog->findChild<QComboBox *>(u"kcfg_YaziKeyPreset"_s);
        QVERIFY(preset);
        const QString wanted = u"Move down"_s;
        filter->setText(wanted);
        QVERIFY(!leaves(tree, true).isEmpty());

        preset->setCurrentIndex(Settings::EnumYaziKeyPreset::Vim);
        QTRY_VERIFY(!leaves(tree, true).isEmpty() && leaves(tree, true).size() < tree->topLevelItemCount());
        for (QTreeWidgetItem *item : leaves(tree, true)) {
            QVERIFY2(matches(item, wanted), qPrintable(item->text(1)));
        }
        QCOMPARE(filter->text(), wanted);
    }

    void changesSurviveFilteringAndClearing()
    {
        auto *keys = m_dialog->findChild<EmbeddedMetadataKeyList *>(u"kcfg_DisabledEmbeddedMetadataKeys"_s);
        auto *table = m_dialog->findChild<EmbeddedMetadataMappingTable *>(u"kcfg_EmbeddedMetadataMappings"_s);
        QVERIFY(keys && table);
        QTreeWidget *tree = view(u"embeddedMetadataKeyTree"_s);
        const QString genre = EmbeddedMetadata::displayName(u"genre"_s);

        // Unchecking a property while the list is filtered keeps it unchecked afterwards.
        filterOf(u"embeddedMetadataKeyTree"_s)->setText(genre);
        QTreeWidgetItem *item = nullptr;
        for (QTreeWidgetItem *leaf : leaves(tree, true)) {
            if (leaf->data(0, Qt::UserRole).toString() == u"genre"_s) {
                item = leaf;
            }
        }
        QVERIFY(item);
        // Its heading is shown, expanded, to hold it.
        QVERIFY(item->parent()->isExpanded());
        item->setCheckState(0, Qt::Unchecked);
        filterOf(u"embeddedMetadataKeyTree"_s)->clear();
        QCOMPARE(keys->disabledKeys(), QStringList{u"genre"_s});
        QCOMPARE(leaves(tree, true).size(), EmbeddedMetadata::keys().size());

        // A target chosen while the table is filtered is kept too.
        ListFilterField *mappingFilter = filterOf(u"embeddedMetadataMappingTable"_s);
        mappingFilter->setText(EmbeddedMetadata::displayName(u"model"_s));
        QVERIFY(shown(mappingRow(u"model"_s)));
        QComboBox *model = table->target(u"model"_s);
        model->setCurrentIndex(model->findData(u"tags"_s));
        mappingFilter->clear();
        QCOMPARE(table->mappings(), QStringList{u"model=tags"_s});
        QCOMPARE(model->currentData().toString(), u"tags"_s);
    }

    void uncheckedPropertiesStayOutOfTheMappings()
    {
        auto *keys = m_dialog->findChild<EmbeddedMetadataKeyList *>(u"kcfg_DisabledEmbeddedMetadataKeys"_s);
        auto *table = m_dialog->findChild<EmbeddedMetadataMappingTable *>(u"kcfg_EmbeddedMetadataMappings"_s);
        auto *onRefresh = m_dialog->findChild<QCheckBox *>(u"kcfg_ImportEmbeddedMetadataOnRefresh"_s);
        QVERIFY(keys && table && onRefresh);
        QTreeWidget *tree = view(u"embeddedMetadataMappingTable"_s);
        ListFilterField *filter = filterOf(u"embeddedMetadataMappingTable"_s);
        const QString genre = EmbeddedMetadata::displayName(u"genre"_s);

        keys->setKeyEnabled(u"genre"_s, false);
        QVERIFY(!shown(mappingRow(u"genre"_s)));

        // An unchecked property doesn't match the filter, and clearing it doesn't show it.
        filter->setText(genre);
        QVERIFY(!shown(mappingRow(u"genre"_s)));
        filter->clear();
        QVERIFY(!shown(mappingRow(u"genre"_s)));
        QCOMPARE(leaves(tree, true).size(), EmbeddedMetadata::keys().size() - 1);
        keys->setKeyEnabled(u"genre"_s, true);
        QVERIFY(shown(mappingRow(u"genre"_s)));

        // Filtering a mapping out of view doesn't stop it from being imported.
        QComboBox *model = table->target(u"model"_s);
        model->setCurrentIndex(model->findData(u"tags"_s));
        QVERIFY(table->hasVisibleMappings());
        QVERIFY(onRefresh->isEnabled());
        filter->setText(genre);
        QVERIFY(!shown(mappingRow(u"model"_s)));
        QVERIFY(table->hasVisibleMappings());
        QVERIFY(onRefresh->isEnabled());
    }

private:
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsListFilterTest)

#include "settingslistfiltertest.moc"
