// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbarreference.h"

#include <QTest>

using namespace Qt::StringLiterals;

class ToolbarReferenceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void matchesEveryWordInAnyField()
    {
        ToolbarReference::Entry entry;
        entry.name = u"view_sort_by_date"_s;
        entry.label = u"Sort by Date"_s;
        entry.location = u"View › Sort By"_s;
        entry.shortcut = u"Ctrl+Alt+D"_s;
        entry.description = u"Lists the newest files first"_s;

        QVERIFY(ToolbarReference::matches(entry, QString()));
        QVERIFY(ToolbarReference::matches(entry, u"  "_s));
        QVERIFY(ToolbarReference::matches(entry, u"date"_s));
        QVERIFY(ToolbarReference::matches(entry, u"VIEW date"_s));
        QVERIFY(ToolbarReference::matches(entry, u"ctrl+alt"_s));
        QVERIFY(ToolbarReference::matches(entry, u"newest"_s));
        QVERIFY(ToolbarReference::matches(entry, u"view_sort"_s));
        QVERIFY(!ToolbarReference::matches(entry, u"date size"_s));
        QVERIFY(!ToolbarReference::matches(entry, u"Go"_s));
    }

    void matchesIgnoringAccents()
    {
        ToolbarReference::Entry entry;
        entry.label = u"Créer un dossier"_s;
        QVERIFY(ToolbarReference::matches(entry, u"creer"_s));
        QVERIFY(ToolbarReference::matches(entry, u"CRÉER"_s));

        entry.label = u"Ordner erstellen"_s;
        QVERIFY(ToolbarReference::matches(entry, u"örd"_s));
    }

    void newNamesAreThoseNotKnown()
    {
        const QStringList current{u"go_home"_s, u"go_back"_s, u"new_action"_s, u"new_action"_s};
        QCOMPARE(ToolbarReference::newNames({}, current), QStringList());
        QCOMPARE(ToolbarReference::newNames({u"go_home"_s, u"go_back"_s, u"removed_action"_s}, current), QStringList{u"new_action"_s});
        QCOMPARE(ToolbarReference::newNames(current, current), QStringList());
    }

    void knownNamesKeepRemovedActions()
    {
        // An action that is missing for now is still known, so it is not new when it returns.
        QCOMPARE(ToolbarReference::knownNames({u"removed"_s, u"go_home"_s}, {u"go_home"_s, u"added"_s, QString()}),
                 (QStringList{u"added"_s, u"go_home"_s, u"removed"_s}));
    }

    void sortsNewActionsFirstThenByLabel()
    {
        QList<ToolbarReference::Entry> entries(4);
        entries[0].label = u"zoom 10"_s;
        entries[1].label = u"Zoom 9"_s;
        entries[2].label = u"Copy"_s;
        entries[2].isNew = true;
        entries[3].label = u"about"_s;
        ToolbarReference::sort(entries);
        QStringList labels;
        for (const ToolbarReference::Entry &entry : std::as_const(entries)) {
            labels.append(entry.label);
        }
        QCOMPARE(labels, (QStringList{u"Copy"_s, u"about"_s, u"Zoom 9"_s, u"zoom 10"_s}));
    }
};

QTEST_GUILESS_MAIN(ToolbarReferenceTest)
#include "toolbarreferencetest.moc"
