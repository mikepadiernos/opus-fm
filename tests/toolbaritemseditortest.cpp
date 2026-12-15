// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbaritemseditor.h"
#include "customtoolbaritem.h"

#include <QAction>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

class ToolbarItemsEditorTest : public QObject
{
    Q_OBJECT

private:
    static QList<ToolbarItemsEditor::Item> items(const QList<QAction *> &actions)
    {
        QList<ToolbarItemsEditor::Item> listed;
        for (QAction *action : actions) {
            ToolbarItemsEditor::Item item;
            item.action = action;
            item.label = action->text();
            item.hasOptions = !action->isSeparator();
            listed.append(item);
        }
        return listed;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void movesRemovesAndShowsOptionsFromTheKeyboard()
    {
        ToolbarItemsEditor editor;
        QAction first(QStringLiteral("First"));
        QAction second(QStringLiteral("Second"));
        QAction separator;
        separator.setSeparator(true);
        editor.setToolbars({{QStringLiteral("main"), QStringLiteral("Main Toolbar")}, {QStringLiteral("pane"), QStringLiteral("Left Pane")}});
        QCOMPARE(editor.currentToolbar(), QStringLiteral("main"));
        editor.setItems(items({&first, &second, &separator}));
        editor.show();
        QVERIFY(QTest::qWaitForWindowExposed(&editor));

        auto *list = editor.findChild<QListWidget *>(QStringLiteral("toolbarItemsList"));
        auto *earlier = editor.findChild<QPushButton *>(QStringLiteral("toolbarItemEarlier"));
        auto *later = editor.findChild<QPushButton *>(QStringLiteral("toolbarItemLater"));
        auto *remove = editor.findChild<QPushButton *>(QStringLiteral("toolbarItemRemove"));
        auto *options = editor.findChild<QPushButton *>(QStringLiteral("toolbarItemOptions"));
        QVERIFY(list && earlier && later && remove && options);
        QCOMPARE(list->count(), 3);
        QCOMPARE(editor.currentAction(), &first);
        QVERIFY(!earlier->isEnabled());
        QVERIFY(later->isEnabled());

        QSignalSpy moved(&editor, &ToolbarItemsEditor::moveRequested);
        QSignalSpy removed(&editor, &ToolbarItemsEditor::removeRequested);
        QSignalSpy optionsShown(&editor, &ToolbarItemsEditor::optionsRequested);
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Down, Qt::ControlModifier);
        QTest::keyClick(list, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(moved.size(), 2);
        QCOMPARE(moved.at(0).at(0).value<QAction *>(), &first);
        QCOMPARE(moved.at(0).at(1).toInt(), 1);
        QCOMPARE(editor.currentAction(), &first);

        editor.setCurrentAction(&second);
        QVERIFY(earlier->isEnabled());
        QTest::keyClick(list, Qt::Key_Up, Qt::ControlModifier);
        QTest::keyClick(list, Qt::Key_Left, Qt::ControlModifier);
        QCOMPARE(moved.size(), 4);
        QCOMPARE(moved.at(2).at(0).value<QAction *>(), &second);
        QCOMPARE(moved.at(2).at(1).toInt(), -1);
        QCOMPARE(moved.at(3).at(1).toInt(), -1);

        QTest::keyClick(list, Qt::Key_Menu);
        QTest::keyClick(list, Qt::Key_F10, Qt::ShiftModifier);
        QCOMPARE(optionsShown.size(), 2);
        QCOMPARE(optionsShown.at(0).at(0).value<QAction *>(), &second);

        QTest::keyClick(list, Qt::Key_Delete);
        QCOMPARE(removed.size(), 1);
        QCOMPARE(removed.at(0).at(0).value<QAction *>(), &second);

        // A separator has no options to change.
        editor.setCurrentAction(&separator);
        QVERIFY(!options->isEnabled());
        QVERIFY(!later->isEnabled());
        QTest::keyClick(list, Qt::Key_Menu);
        QCOMPARE(optionsShown.size(), 2);

        // Listing the entries again keeps the current one, or moves to its neighbour once it is gone.
        editor.setCurrentAction(&second);
        editor.setItems(items({&second, &first, &separator}));
        QCOMPARE(editor.currentAction(), &second);
        editor.setItems(items({&first, &separator}));
        QCOMPARE(editor.currentAction(), &first);
        editor.setItems({});
        QVERIFY(!editor.currentAction());
        QVERIFY(!remove->isEnabled());
        QTest::keyClick(list, Qt::Key_Delete);
        QCOMPARE(removed.size(), 1);
    }

    void choosesAToolbar()
    {
        ToolbarItemsEditor editor;
        editor.setToolbars({{QStringLiteral("main"), QStringLiteral("Main Toolbar")}, {QStringLiteral("pane"), QStringLiteral("Left Pane")}});
        auto *toolbars = editor.findChild<QComboBox *>(QStringLiteral("toolbarItemsToolbar"));
        QVERIFY(toolbars);
        QSignalSpy changed(&editor, &ToolbarItemsEditor::toolbarChanged);
        toolbars->setCurrentIndex(1);
        Q_EMIT toolbars->activated(1);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.at(0).at(0).toString(), QStringLiteral("pane"));

        // Listing the toolbars again keeps the chosen one while it is still listed.
        editor.setToolbars({{QStringLiteral("main"), QStringLiteral("Main Toolbar")}, {QStringLiteral("pane"), QStringLiteral("Left Pane")}});
        QCOMPARE(editor.currentToolbar(), QStringLiteral("pane"));
        editor.setToolbars({{QStringLiteral("main"), QStringLiteral("Main Toolbar")}});
        QCOMPARE(editor.currentToolbar(), QStringLiteral("main"));
    }

    void paneItemsRunInTheirPane()
    {
        QAction source(QStringLiteral("Build docs"));
        source.setEnabled(false);
        CustomToolbarItem item(QStringLiteral("custom_command_preset_build"), QStringLiteral("Build docs"));
        item.setSource(&source);
        QVERIFY(!item.isEnabled());

        // A pane's item stays enabled while the active pane can't run the command.
        item.setPaneBound(true);
        QVERIFY(item.isPaneBound());
        QVERIFY(item.isEnabled());
        QSignalSpy ran(&source, &QAction::triggered);
        QSignalSpy refused(&item, &CustomToolbarItem::notRunnable);

        // Activating the item's pane decides whether the command can run.
        bool runnable = true;
        connect(&item, &CustomToolbarItem::aboutToRun, this, [&] {
            source.setEnabled(runnable);
        });
        item.trigger();
        QCOMPARE(ran.size(), 1);
        QCOMPARE(refused.size(), 0);
        QVERIFY(item.isEnabled());

        runnable = false;
        item.trigger();
        QCOMPARE(ran.size(), 1);
        QCOMPARE(refused.size(), 1);
        QVERIFY(refused.at(0).at(0).toString().contains(QStringLiteral("Build docs")));
        QVERIFY(item.isEnabled());

        // An item on the main toolbar follows the active pane's state instead.
        item.setPaneBound(false);
        QVERIFY(!item.isEnabled());
    }
};

QTEST_MAIN(ToolbarItemsEditorTest)

#include "toolbaritemseditortest.moc"
