// SPDX-License-Identifier: GPL-3.0-or-later

#include "filtersummary.h"

#include <QTest>

using namespace Qt::StringLiterals;

class FilterSummaryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void saysNothingWithoutFilterText()
    {
        FilterSummary::Input input;
        input.shown = 4;
        input.unfiltered = 4;
        input.listed = 4;
        QVERIFY(FilterSummary::countText(input).isEmpty());
        QVERIFY(FilterSummary::statusText(input).isEmpty());
        QVERIFY(FilterSummary::description(input).isEmpty());
    }

    void countsShownAndUnfilteredItems()
    {
        FilterSummary::Input input;
        input.filter = NameFilter(u"rep"_s);
        input.shown = 3;
        input.unfiltered = 12;
        input.listed = 12;
        QCOMPARE(FilterSummary::countText(input), u"3 of 12"_s);
        QCOMPARE(FilterSummary::statusText(input), u"3 of 12 items shown"_s);
        QVERIFY(FilterSummary::description(input).startsWith(u"3 of 12 items in this folder match “rep”."_s));
    }

    void neverShowsMoreThanAll()
    {
        // Counts can be read between two updates of a listing.
        FilterSummary::Input input;
        input.filter = NameFilter(u"a"_s);
        input.shown = 5;
        input.unfiltered = 2;
        QCOMPARE(FilterSummary::countText(input), u"5 of 5"_s);
    }

    void namesTheScope_data()
    {
        QTest::addColumn<NameFilter::Scope>("scope");
        QTest::addColumn<QString>("label");
        QTest::addColumn<QString>("sentence");
        QTest::newRow("files") << NameFilter::Scope::Files << u"Files"_s << u"applies to file names; folders stay shown"_s;
        QTest::newRow("folders") << NameFilter::Scope::Folders << u"Folders"_s << u"applies to folder names; files stay shown"_s;
        QTest::newRow("both") << NameFilter::Scope::FilesAndFolders << u"Files and Folders"_s << u"applies to file and folder names"_s;
    }

    void namesTheScope()
    {
        QFETCH(NameFilter::Scope, scope);
        QFETCH(QString, label);
        QFETCH(QString, sentence);
        QCOMPARE(FilterSummary::scopeText(scope), label);
        FilterSummary::Input input;
        input.filter = NameFilter(u"x"_s, scope);
        QVERIFY(FilterSummary::description(input).contains(sentence));
    }

    void saysWhatClearingDoesNotShow()
    {
        FilterSummary::Input input;
        input.filter = NameFilter(u"x"_s);
        input.shown = 1;
        input.unfiltered = 5;
        input.listed = 8;
        QString text = FilterSummary::description(input);
        QVERIFY(text.contains(u"hide 3 more items; clearing the filter doesn't show them"_s));
        QVERIFY(text.contains(u"Hidden files aren't shown."_s));
        QVERIFY(text.contains(u"use Search"_s));

        input.listed = 5;
        input.hiddenFilesShown = true;
        text = FilterSummary::description(input);
        QVERIFY(!text.contains(u"more item"_s));
        QVERIFY(!text.contains(u"Hidden files"_s));

        // A flat listing hides folders itself, which the filter isn't responsible for.
        input.listed = 9;
        input.flat = true;
        QVERIFY(!FilterSummary::description(input).contains(u"more item"_s));
    }
};

QTEST_GUILESS_MAIN(FilterSummaryTest)

#include "filtersummarytest.moc"
