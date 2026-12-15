// SPDX-License-Identifier: GPL-3.0-or-later

#include "windowfit.h"

#include <QTest>

class WindowFitTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keepsGeometryThatFits()
    {
        const QList<QRect> screens{QRect(0, 0, 1920, 1080), QRect(1920, 0, 2560, 1440)};
        QCOMPARE(WindowFit::fitted(QRect(100, 100, 800, 600), screens), QRect(100, 100, 800, 600));
        QCOMPARE(WindowFit::fitted(QRect(2000, 100, 800, 600), screens), QRect(2000, 100, 800, 600));
    }

    void movesGeometryFromAMissingDisplay()
    {
        // Saved on a second display to the right that is now disconnected.
        const QList<QRect> screens{QRect(0, 0, 1920, 1080)};
        QCOMPARE(WindowFit::fitted(QRect(2200, 200, 900, 600), screens), QRect(1020, 200, 900, 600));
        QCOMPARE(WindowFit::fitted(QRect(-3000, -50, 900, 600), screens), QRect(0, 0, 900, 600));
    }

    void prefersTheMostOverlappedArea()
    {
        const QList<QRect> screens{QRect(0, 0, 1920, 1080), QRect(1920, 0, 1920, 1080)};
        QCOMPARE(WindowFit::fitted(QRect(1800, 100, 800, 600), screens), QRect(1920, 100, 800, 600));
        QCOMPARE(WindowFit::fitted(QRect(1500, 100, 800, 600), screens), QRect(1120, 100, 800, 600));
    }

    void shrinksGeometryLargerThanTheArea()
    {
        // Saved at a larger resolution than the display now has.
        const QList<QRect> screens{QRect(0, 0, 1280, 720)};
        QCOMPARE(WindowFit::fitted(QRect(100, 50, 2000, 1200), screens), QRect(0, 0, 1280, 720));
        QCOMPARE(WindowFit::fitted(QRect(600, 50, 1000, 400), screens), QRect(280, 50, 1000, 400));
    }

    void ignoresMissingInput()
    {
        QCOMPARE(WindowFit::fitted(QRect(), {QRect(0, 0, 100, 100)}), QRect());
        QCOMPARE(WindowFit::fitted(QRect(5, 5, 50, 50), {}), QRect(5, 5, 50, 50));
        QCOMPARE(WindowFit::fitted(QRect(5, 5, 50, 50), {QRect()}), QRect(5, 5, 50, 50));
    }

    void savesTheRequestUntilTheUserMovesTheWindow()
    {
        const QRect requested(2200, 200, 900, 600);
        const QRect applied(1020, 200, 900, 600);
        QCOMPARE(WindowFit::geometryToSave(requested, applied, applied), requested);
        QCOMPARE(WindowFit::geometryToSave(requested, applied, QRect(300, 200, 900, 600)), QRect(300, 200, 900, 600));
        QCOMPARE(WindowFit::geometryToSave(QRect(), QRect(), QRect(10, 10, 50, 50)), QRect(10, 10, 50, 50));
    }
};

QTEST_GUILESS_MAIN(WindowFitTest)
#include "windowfittest.moc"
