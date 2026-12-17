// SPDX-License-Identifier: GPL-3.0-or-later

#include "actionhelp.h"

#include <QTest>

using namespace Qt::StringLiterals;

class ActionHelpTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void coversPaneActionsViewModesAndCustomization()
    {
        const QStringList names = ActionHelp::actionNames();
        for (const QString &name : {u"toggle_view_mode"_s,
                                    u"compact_view"_s,
                                    u"card_view"_s,
                                    u"toggle_yazi_mode"_s,
                                    u"switch_pane"_s,
                                    u"copy_to_other_pane"_s,
                                    u"show_filter_bar"_s,
                                    u"customize_main_toolbar"_s,
                                    u"keyboard_map"_s}) {
            QVERIFY2(names.contains(name), qPrintable(name));
        }
        for (const QString &name : names) {
            const QString help = ActionHelp::text(name);
            QVERIFY2(help.size() > 20, qPrintable(name));
            QVERIFY2(help.endsWith(QLatin1Char('.')), qPrintable(name));
        }
        QVERIFY(ActionHelp::text(u"no_such_action"_s).isEmpty());
        QVERIFY(ActionHelp::text(u"toggle_view_mode"_s).contains(u"Preferences › View › General"_s));
    }

    void explainsPaneRegions()
    {
        for (const auto region : {ActionHelp::Region::FolderList, ActionHelp::Region::TabBar, ActionHelp::Region::LocationBar, ActionHelp::Region::FilterBar}) {
            QVERIFY(!ActionHelp::text(region).isEmpty());
        }
        QVERIFY(ActionHelp::text(ActionHelp::Region::FilterBar).contains(u"Clear name filter"_s));
    }

    void namesTheFirstShortcut()
    {
        const QString help = u"Opens a tab."_s;
        QCOMPARE(ActionHelp::withShortcut(help, {}), help);
        QCOMPARE(ActionHelp::withShortcut(help, {QKeySequence()}), help);
        const QKeySequence keys(Qt::CTRL | Qt::Key_T);
        QCOMPARE(ActionHelp::withShortcut(help, {QKeySequence(), keys, QKeySequence(Qt::Key_F2)}),
                 help + u"\n\nShortcut: "_s + keys.toString(QKeySequence::NativeText));
    }
};

QTEST_GUILESS_MAIN(ActionHelpTest)

#include "actionhelptest.moc"
