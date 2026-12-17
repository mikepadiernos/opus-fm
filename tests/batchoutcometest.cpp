// SPDX-License-Identifier: GPL-3.0-or-later

#include "batchoutcome.h"

#include <QTest>

class BatchOutcomeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void stoppedAfterSaysCompletedWorkIsKept()
    {
        const QString text = BatchOutcome::stoppedAfter(2, 5);
        QVERIFY2(text.startsWith(QStringLiteral("Stopped after 2 of 5 items.")), qPrintable(text));
        QVERIFY(text.endsWith(BatchOutcome::keptAfterStop()));
        QVERIFY(BatchOutcome::keptAfterStop().contains(QStringLiteral("doesn't undo")));
    }

    void cappedAddsRemainingCount()
    {
        const QStringList lines{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"), QStringLiteral("d")};
        QCOMPARE(BatchOutcome::capped(lines, 4), lines);
        QCOMPARE(BatchOutcome::capped(lines, 10), lines);
        QCOMPARE(BatchOutcome::capped(lines, 2), (QStringList{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("…and 2 more")}));
        QCOMPARE(BatchOutcome::capped(lines, 3).last(), QStringLiteral("…and 1 more"));
        QCOMPARE(BatchOutcome::capped(lines, -1), QStringList{QStringLiteral("…and 4 more")});
        QVERIFY(BatchOutcome::capped({}, 0).isEmpty());
    }
};

QTEST_GUILESS_MAIN(BatchOutcomeTest)

#include "batchoutcometest.moc"
