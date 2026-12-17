// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingssearch.h"

#include <QTest>

using namespace Qt::StringLiterals;
using SettingsSearch::Entry;
using SettingsSearch::Index;

namespace
{
QList<int> indexes(const QList<SettingsSearch::Match> &matches)
{
    QList<int> result;
    for (const SettingsSearch::Match &match : matches) {
        result.append(match.entry);
    }
    return result;
}
}

class SettingsSearchTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emptyQueryMatchesNothing()
    {
        const Index index({{u"View"_s, {}, {}, u"View"_s, {}}});
        QVERIFY(index.search(QString()).isEmpty());
        QVERIFY(index.search(u"  "_s).isEmpty());
        QCOMPARE(index.size(), 1);
    }

    void everyWordMustMatch()
    {
        const Index index({
            {u"View"_s, u"Files"_s, {}, u"Show hidden files"_s, {}},
            {u"View"_s, u"Files"_s, {}, u"Sort folders first"_s, {}},
        });
        QCOMPARE(indexes(index.search(u"hidden"_s)), QList<int>{0});
        // A word may match the tab or page while another matches the name.
        QCOMPARE(indexes(index.search(u"view sort"_s)), QList<int>{1});
        QVERIFY(index.search(u"hidden sort"_s).isEmpty());
    }

    void ignoresCaseAndAccents()
    {
        const Index index({{u"Thèmes"_s, {}, {}, u"Taille des icônes"_s, {}}});
        QCOMPARE(indexes(index.search(u"ICONES"_s)), QList<int>{0});
        QCOMPARE(indexes(index.search(u"themes"_s)), QList<int>{0});
    }

    void ranksNamesAboveDescriptions()
    {
        const Index index({
            {u"General"_s, {}, {}, u"Interface language"_s, u"Shown in the preview"_s},
            {u"Interface"_s, u"Previews"_s, {}, u"Size"_s, {}},
            {u"View"_s, {}, u"Preview"_s, u"Columns"_s, {}},
            {u"Gallery"_s, {}, {}, u"Image previews"_s, {}},
            {u"Applications"_s, {}, {}, u"Show previews"_s, {}},
        });
        // A word at the start of a name, the name, then the group, tab and description.
        QCOMPARE(indexes(index.search(u"preview"_s)), (QList<int>{3, 4, 2, 1, 0}));
    }

    void startOfAWordBeatsTheMiddle()
    {
        const Index index({
            {u"Tools"_s, {}, {}, u"Autostart"_s, {}},
            {u"Tools"_s, {}, {}, u"Start hidden"_s, {}},
        });
        QCOMPARE(indexes(index.search(u"start"_s)), (QList<int>{1, 0}));
    }

    void nameThatStartsWithTheQueryComesFirst()
    {
        const Index index({
            {u"View"_s, {}, {}, u"Hidden files shown last"_s, {}},
            {u"View"_s, {}, {}, u"Files hidden from view"_s, {}},
        });
        QCOMPARE(indexes(index.search(u"files hidden"_s)), (QList<int>{1, 0}));
    }

    void equalScoresKeepTheirOrder()
    {
        const Index index({
            {u"Interface"_s, {}, {}, u"Tab width"_s, {}},
            {u"View"_s, {}, {}, u"Tab colours"_s, {}},
            {u"Keyboard"_s, {}, {}, u"Tab order"_s, {}},
        });
        QCOMPARE(indexes(index.search(u"tab"_s)), (QList<int>{0, 1, 2}));
    }

    void notesMatchByTheirText()
    {
        const Index index({{u"Backup"_s, u"Backup"_s, {}, {}, u"Passwords stay in KWallet"_s}});
        const auto matches = index.search(u"kwallet"_s);
        QCOMPARE(matches.size(), 1);
        QVERIFY(matches.first().score > 0);
        QVERIFY(matches.first().direct);
    }

    void tellsWhetherTheEntryItselfMatched()
    {
        const Index index({
            {u"Keyboard"_s, u"Hints"_s, {}, u"Delay"_s, {}},
            {u"Keyboard"_s, {}, {}, u"Keyboard"_s, {}},
            {u"View"_s, {}, {}, u"Sort folders first"_s, {}},
        });
        const auto keyboard = index.search(u"keyboard"_s);
        QCOMPARE(keyboard.size(), 2);
        QCOMPARE(keyboard.at(0), (SettingsSearch::Match{1, 18, true}));
        QCOMPARE(keyboard.at(1), (SettingsSearch::Match{0, 3, false}));
        // A word matching the name makes the match direct even when another matches only the page.
        QCOMPARE(index.search(u"view sort"_s), QList<SettingsSearch::Match>{(SettingsSearch::Match{2, 15, true})});
    }

    void aPhraseBeatsScatteredWords()
    {
        const Index index({
            {u"Plasma"_s, u"Activities"_s, u"Workspaces and Folders"_s, u"Each Activity can name a workspace, never applied without asking"_s, {}},
            {u"Plasma"_s, u"Tray"_s, {}, u"Start hidden"_s, u"Applies when it starts without folders or a workspace"_s},
        });
        QCOMPARE(indexes(index.search(u"without folders or a workspace"_s)), (QList<int>{1, 0}));
    }
};

QTEST_GUILESS_MAIN(SettingsSearchTest)
#include "settingssearchtest.moc"
