// SPDX-License-Identifier: GPL-3.0-or-later

#include "panelextent.h"

#include <QTest>

class PanelExtentTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void recoversThePreferredExtent()
    {
        // A 1500px panel in a 2400px window was squeezed to 597px at 1000px.
        QCOMPARE(PanelExtent::recovered(1500, 2400, 597, 2400), 1500);
        QCOMPARE(PanelExtent::recovered(300, 1600, 200, 2400), 300);
    }

    void keepsTheShareAtIntermediateSizes()
    {
        QCOMPARE(PanelExtent::recovered(1500, 2400, 597, 1600), 1000);
        QCOMPARE(PanelExtent::recovered(1500, 2400, 597, 1000), 625);
    }

    void neverShrinksThePanel()
    {
        QCOMPARE(PanelExtent::recovered(1500, 2400, 700, 1000), 700);
        QCOMPARE(PanelExtent::recovered(400, 2400, 500, 2400), 500);
    }

    void ignoresInvalidValues()
    {
        QCOMPARE(PanelExtent::recovered(0, 2400, 300, 2400), 300);
        QCOMPARE(PanelExtent::recovered(500, 0, 300, 2400), 300);
        QCOMPARE(PanelExtent::recovered(500, 2400, 300, 0), 300);
        QCOMPARE(PanelExtent::recovered(500, 2400, 0, 2400), 0);
    }

    void rebalancesByWeight()
    {
        QCOMPARE(PanelExtent::rebalanced(1000, 1, 1, 0, 0), qMakePair(500, 500));
        QCOMPARE(PanelExtent::rebalanced(1000, 3, 1, 0, 0), qMakePair(750, 250));
        QCOMPARE(PanelExtent::rebalanced(1001, 1, 1, 0, 0), qMakePair(500, 501));
        QCOMPARE(PanelExtent::rebalanced(1000, 0, -2, 0, 0), qMakePair(500, 500));
    }

    void keepsMinimumSizes()
    {
        QCOMPARE(PanelExtent::rebalanced(1000, 3, 1, 0, 400), qMakePair(600, 400));
        QCOMPARE(PanelExtent::rebalanced(1000, 1, 3, 400, 0), qMakePair(400, 600));
        // Minimums larger than the total favour the first widget.
        QCOMPARE(PanelExtent::rebalanced(500, 1, 1, 400, 400), qMakePair(400, 100));
        QCOMPARE(PanelExtent::rebalanced(-5, 1, 1, 10, 10), qMakePair(0, 0));
    }
};

QTEST_GUILESS_MAIN(PanelExtentTest)

#include "panelextenttest.moc"
