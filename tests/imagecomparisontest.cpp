// SPDX-License-Identifier: GPL-3.0-or-later

#include "imagecomparison.h"

#include <QTest>

using ImageComparison::Viewport;

class ImageComparisonTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void normalizesRotation_data()
    {
        QTest::addColumn<int>("degrees");
        QTest::addColumn<int>("expected");
        QTest::newRow("none") << 0 << 0;
        QTest::newRow("right") << 90 << 90;
        QTest::newRow("half") << 180 << 180;
        QTest::newRow("left") << -90 << 270;
        QTest::newRow("full turn") << 360 << 0;
        QTest::newRow("several turns") << 810 << 90;
        QTest::newRow("several left") << -450 << 270;
        QTest::newRow("rounds to a quarter") << 100 << 90;
    }

    void normalizesRotation()
    {
        QFETCH(int, degrees);
        QFETCH(int, expected);
        QCOMPARE(ImageComparison::normalizedRotation(degrees), expected);
    }

    void fitsTheTurnedImage()
    {
        QCOMPARE(ImageComparison::fitScale(QSizeF(200, 100), QSizeF(100, 100), 0), 0.5);
        QCOMPARE(ImageComparison::fitScale(QSizeF(200, 100), QSizeF(100, 100), 180), 0.5);
        QCOMPARE(ImageComparison::fitScale(QSizeF(200, 100), QSizeF(100, 400), 90), 1.0);
        QCOMPARE(ImageComparison::fitScale(QSizeF(200, 100), QSizeF(100, 400), -90), 1.0);
        QCOMPARE(ImageComparison::fitScale(QSizeF(10, 10), QSizeF(100, 50), 0), 5.0);
        QCOMPARE(ImageComparison::fitScale(QSizeF(), QSizeF(100, 100), 0), 0.0);
        QCOMPARE(ImageComparison::fitScale(QSizeF(10, 10), QSizeF(0, 100), 0), 0.0);
    }

    void transformScalesAndRotates()
    {
        Viewport viewport;
        viewport.zoom = 2;
        viewport.rotation = 90;
        const QTransform transform = ImageComparison::transform(QSizeF(200, 100), QSizeF(100, 400), viewport);
        // Fitting the turned image scales it by 1; the zoom doubles that.
        const QPointF corner = transform.map(QPointF(200, 0));
        QCOMPARE(corner.x(), 0.0);
        QCOMPARE(corner.y(), 400.0);
        QCOMPARE(ImageComparison::transform(QSizeF(), QSizeF(100, 100), viewport), QTransform());
    }

    void transformKeepsZoomWithinLimits()
    {
        Viewport viewport;
        viewport.zoom = 1000;
        QCOMPARE(ImageComparison::transform(QSizeF(100, 100), QSizeF(100, 100), viewport).m11(), ImageComparison::maximumZoom);
        viewport.zoom = 0;
        QCOMPARE(ImageComparison::transform(QSizeF(100, 100), QSizeF(100, 100), viewport).m11(), ImageComparison::minimumZoom);
    }

    // Linked views of differently sized versions show the same part of each.
    void relativeCentreMapsBetweenSizes()
    {
        Viewport viewport;
        viewport.centre = ImageComparison::relativeCentre(QSizeF(400, 200), QPointF(100, 150));
        QCOMPARE(viewport.centre, QPointF(0.25, 0.75));
        QCOMPARE(ImageComparison::scenePoint(QSizeF(400, 200), viewport), QPointF(100, 150));
        QCOMPARE(ImageComparison::scenePoint(QSizeF(800, 400), viewport), QPointF(200, 300));
    }

    void relativeCentreStaysInTheImage()
    {
        QCOMPARE(ImageComparison::relativeCentre(QSizeF(100, 100), QPointF(-20, 250)), QPointF(0, 1));
        QCOMPARE(ImageComparison::relativeCentre(QSizeF(), QPointF(20, 20)), QPointF(0.5, 0.5));
        QCOMPARE(ImageComparison::relativeCentre(QSizeF(100, 100), QPointF(qQNaN(), 50)), QPointF(0.5, 0.5));
        Viewport outside;
        outside.centre = QPointF(2, -1);
        QCOMPARE(ImageComparison::scenePoint(QSizeF(100, 50), outside), QPointF(100, 0));
    }

    void zoomStaysWithinLimits()
    {
        Viewport viewport;
        viewport = ImageComparison::zoomed(viewport, 1.25);
        QCOMPARE(viewport.zoom, 1.25);
        for (int i = 0; i < 100; ++i) {
            viewport = ImageComparison::zoomed(viewport, 2);
        }
        QCOMPARE(viewport.zoom, ImageComparison::maximumZoom);
        for (int i = 0; i < 100; ++i) {
            viewport = ImageComparison::zoomed(viewport, 0.5);
        }
        QCOMPARE(viewport.zoom, ImageComparison::minimumZoom);
        QCOMPARE(ImageComparison::zoomed(viewport, 0).zoom, ImageComparison::minimumZoom);
        QCOMPARE(ImageComparison::zoomed(viewport, -2).zoom, ImageComparison::minimumZoom);
    }

    void rotationTurnsTheViewOnly()
    {
        Viewport viewport;
        viewport.zoom = 3;
        viewport.centre = QPointF(0.2, 0.4);
        viewport = ImageComparison::rotated(viewport, -90);
        QCOMPARE(viewport.rotation, 270);
        viewport = ImageComparison::rotated(viewport, 180);
        QCOMPARE(viewport.rotation, 90);
        QCOMPARE(viewport.zoom, 3.0);
        QCOMPARE(viewport.centre, QPointF(0.2, 0.4));
    }
};

QTEST_GUILESS_MAIN(ImageComparisonTest)

#include "imagecomparisontest.moc"
