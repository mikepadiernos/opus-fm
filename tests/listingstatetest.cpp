// SPDX-License-Identifier: GPL-3.0-or-later

#include "listingstate.h"

#include <QTest>

using ListingState::describe;
using ListingState::Input;

class ListingStateTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void shownItemsNeedNoMessage()
    {
        Input input;
        input.shown = 3;
        input.listed = 5;
        input.loading = true;
        input.error = QStringLiteral("Access denied");
        QVERIFY(describe(input).isEmpty());
    }

    void lockedAndErrorTakePrecedence()
    {
        Input input;
        input.locked = true;
        input.error = QStringLiteral("Access denied");
        input.loading = true;
        QCOMPARE(describe(input).title, QStringLiteral("This folder is locked"));
        input.locked = false;
        const ListingState::Message error = describe(input);
        QCOMPARE(error.title, QStringLiteral("Could not open this folder"));
        QVERIFY(error.hint.startsWith(QStringLiteral("Access denied\n")));
        QVERIFY(error.hint.contains(QStringLiteral("Reload")));
        input.error.clear();
        QCOMPARE(describe(input).title, QStringLiteral("Loading…"));
    }

    void distinguishesFilteredFromEmpty()
    {
        Input input;
        input.listed = 4;
        input.filter = QStringLiteral("report");
        const ListingState::Message filtered = describe(input);
        QCOMPARE(filtered.title, QStringLiteral("No items match “report”"));
        QVERIFY(filtered.hint.contains(QStringLiteral("Clear the filter")));

        input.filter.clear();
        QCOMPARE(describe(input).title, QStringLiteral("All 4 items here are hidden"));
        input.listed = 1;
        QCOMPARE(describe(input).title, QStringLiteral("The only item here is hidden"));

        input.listed = 0;
        input.filter = QStringLiteral("report");
        const ListingState::Message empty = describe(input);
        QCOMPARE(empty.title, QStringLiteral("This folder is empty"));
        QCOMPARE(empty.hint, QStringLiteral("Hidden files aren't shown."));
        input.hiddenFilesShown = true;
        QVERIFY(describe(input).hint.isEmpty());
    }

    void flatViewsDescribeSubfolders()
    {
        Input input;
        input.flat = true;
        input.listed = 2;
        QCOMPARE(describe(input).title, QStringLiteral("No files in this folder or its subfolders"));
        input.filter = QStringLiteral("x");
        QCOMPARE(describe(input).title, QStringLiteral("No items match “x”"));
    }
};

QTEST_GUILESS_MAIN(ListingStateTest)

#include "listingstatetest.moc"
