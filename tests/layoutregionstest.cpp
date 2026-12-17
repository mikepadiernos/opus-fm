// SPDX-License-Identifier: GPL-3.0-or-later

#include "layoutregions.h"

#include <QTest>

using namespace Qt::StringLiterals;
using LayoutRegions::Pane;
using LayoutRegions::Region;

namespace
{
enum class ThreeWay {
    Pane,
    Below,
    Right,
    Left,
};
}

class LayoutRegionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void filePanesStayInTheMiddleColumn()
    {
        QCOMPARE(LayoutRegions::regions(Pane::Files), QList<Region>{Region::MiddleColumn});
        QCOMPARE(LayoutRegions::dockAreas(Pane::Files), Qt::DockWidgetAreas());
        QVERIFY(LayoutRegions::canFloat(Pane::Files));
    }

    void sidebarPanesUseEitherSideColumn()
    {
        for (const Pane pane : {Pane::Navigation, Pane::Information}) {
            QCOMPARE(LayoutRegions::regions(pane), (QList<Region>{Region::LeftColumn, Region::RightColumn}));
            QCOMPARE(LayoutRegions::dockAreas(pane), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
            QVERIFY(!LayoutRegions::canFloat(pane));
        }
    }

    void embeddedPanesUseSideColumnsAndFooter()
    {
        const Qt::DockWidgetAreas docked = Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea;
        for (const Pane pane : {Pane::Preview, Pane::Editor, Pane::Metadata, Pane::Tags}) {
            const QList<Region> regions = LayoutRegions::regions(pane);
            QVERIFY(regions.contains(Region::LeftColumn));
            QVERIFY(regions.contains(Region::RightColumn));
            QVERIFY(regions.contains(Region::Footer));
            QVERIFY(!regions.contains(Region::Header));
            QCOMPARE(LayoutRegions::dockAreas(pane), docked);
        }
        // The preview and editor can also share the middle column with the file panes.
        QVERIFY(LayoutRegions::regions(Pane::Preview).contains(Region::MiddleColumn));
        QVERIFY(LayoutRegions::regions(Pane::Editor).contains(Region::MiddleColumn));
        QVERIFY(LayoutRegions::canFloat(Pane::Editor));
        QVERIFY(LayoutRegions::canFloat(Pane::Metadata));
        QVERIFY(!LayoutRegions::canFloat(Pane::Tags));
    }

    void terminalAndSearchShareTheMiddleColumn()
    {
        for (const Pane pane : {Pane::Terminal, Pane::Search}) {
            QCOMPARE(LayoutRegions::regions(pane), QList<Region>{Region::MiddleColumn});
            QCOMPARE(LayoutRegions::dockAreas(pane), Qt::DockWidgetAreas());
        }
    }

    void regionsMapToDockAreas()
    {
        for (const Region region : {Region::LeftColumn, Region::RightColumn, Region::Footer}) {
            QCOMPARE(LayoutRegions::region(LayoutRegions::dockArea(region)), region);
        }
        QCOMPARE(LayoutRegions::dockArea(Region::Header), Qt::NoDockWidgetArea);
        QCOMPARE(LayoutRegions::dockArea(Region::MiddleColumn), Qt::NoDockWidgetArea);
        QCOMPARE(LayoutRegions::region(Qt::TopDockWidgetArea), Region::Header);
        QCOMPARE(LayoutRegions::region(Qt::NoDockWidgetArea), Region::MiddleColumn);
    }

    void sideColumnsAreSizedAcross()
    {
        QVERIFY(LayoutRegions::sizedAcross(Qt::LeftDockWidgetArea));
        QVERIFY(LayoutRegions::sizedAcross(Qt::RightDockWidgetArea));
        QVERIFY(!LayoutRegions::sizedAcross(Qt::BottomDockWidgetArea));
    }

    void dockSizeKeysKeepEarlierNames()
    {
        // Sizes saved before the left column existed keep their keys.
        QCOMPARE(LayoutRegions::dockSizeKey(u"PreviewDock"_s, Qt::RightDockWidgetArea), u"PreviewDockRight"_s);
        QCOMPARE(LayoutRegions::dockSizeKey(u"PreviewDock"_s, Qt::BottomDockWidgetArea), u"PreviewDockBelow"_s);
        QCOMPARE(LayoutRegions::dockSizeKey(u"PreviewDock"_s, Qt::LeftDockWidgetArea), u"PreviewDockLeft"_s);
    }

    void placementsRoundTrip()
    {
        for (const ThreeWay placement : {ThreeWay::Below, ThreeWay::Right, ThreeWay::Left}) {
            QCOMPARE(LayoutRegions::dockPlacement(LayoutRegions::placementDockArea(placement), ThreeWay::Pane), placement);
        }
        QCOMPARE(LayoutRegions::placementDockArea(ThreeWay::Left), Qt::LeftDockWidgetArea);
        QCOMPARE(LayoutRegions::placementDockArea(ThreeWay::Below), Qt::BottomDockWidgetArea);
        QCOMPARE(LayoutRegions::placementDockArea(ThreeWay::Right), Qt::RightDockWidgetArea);
        QCOMPARE(LayoutRegions::dockPlacement(Qt::TopDockWidgetArea, ThreeWay::Pane), ThreeWay::Pane);
    }
};

QTEST_GUILESS_MAIN(LayoutRegionsTest)

#include "layoutregionstest.moc"
