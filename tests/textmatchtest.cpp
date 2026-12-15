// SPDX-License-Identifier: GPL-3.0-or-later

#include "textmatch.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TextMatchTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void foldsCaseAndAccents()
    {
        QCOMPARE(TextMatch::folded(u"Äpfel Café ŒUVRE"_s), u"apfel cafe œuvre"_s);
        QCOMPARE(TextMatch::folded(QString()), QString());
    }

    void splitsQueriesIntoWords()
    {
        QCOMPARE(TextMatch::terms(u"  Tab   Größer\t"_s), (QStringList{u"tab"_s, TextMatch::folded(u"größer"_s)}));
        QCOMPARE(TextMatch::terms(u"Été"_s), QStringList{u"ete"_s});
        QVERIFY(TextMatch::terms(u"   "_s).isEmpty());
    }

    void requiresEveryWordInSomeField()
    {
        const QStringList fields{u"show hidden files"_s, u"view"_s};
        QVERIFY(TextMatch::containsAll(fields, {u"hid"_s, u"view"_s}));
        QVERIFY(!TextMatch::containsAll(fields, {u"hid"_s, u"tabs"_s}));
        QVERIFY(TextMatch::containsAll(fields, {}));
        QVERIFY(!TextMatch::containsAll({}, {u"a"_s}));
    }
};

QTEST_GUILESS_MAIN(TextMatchTest)
#include "textmatchtest.moc"
