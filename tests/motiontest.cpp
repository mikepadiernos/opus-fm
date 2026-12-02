// SPDX-License-Identifier: GPL-3.0-or-later

#include "motion.h"

#include <KConfig>
#include <KConfigGroup>

#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class MotionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void duration_data()
    {
        QTest::addColumn<int>("kind");
        QTest::addColumn<int>("styleDuration");
        QTest::addColumn<bool>("movementAllowed");
        QTest::addColumn<double>("desktopFactor");
        QTest::addColumn<int>("expected");

        const int movement = int(Motion::Kind::Movement);
        const int fade = int(Motion::Kind::Fade);
        QTest::newRow("movement follows the style") << movement << 150 << true << 1.0 << 150;
        QTest::newRow("fade follows the style") << fade << 150 << true << 1.0 << 150;
        QTest::newRow("reduced keeps fades") << fade << 75 << false << 1.0 << 75;
        QTest::newRow("reduced stops movement") << movement << 75 << false << 1.0 << 0;
        QTest::newRow("off stops fades") << fade << 0 << false << 1.0 << 0;
        QTest::newRow("off stops movement") << movement << 0 << false << 1.0 << 0;
        QTest::newRow("instant desktop stops movement") << movement << 150 << true << 0.0 << 0;
        QTest::newRow("instant desktop stops fades") << fade << 150 << true << 0.0 << 0;
        QTest::newRow("negative factor is instant") << fade << 150 << true << -1.0 << 0;
        QTest::newRow("slow desktop is left to the style") << movement << 150 << true << 4.0 << 150;
        QTest::newRow("long durations are capped") << fade << 2000 << true << 1.0 << 400;
        QTest::newRow("negative style duration") << fade << -5 << true << 1.0 << 0;
    }

    void duration()
    {
        QFETCH(int, kind);
        QFETCH(int, styleDuration);
        QFETCH(bool, movementAllowed);
        QFETCH(double, desktopFactor);
        QFETCH(int, expected);
        QCOMPARE(Motion::duration(Motion::Kind(kind), styleDuration, movementAllowed, desktopFactor), expected);
    }

    void readsPlasmaAnimationSpeed_data()
    {
        QTest::addColumn<QString>("value");
        QTest::addColumn<double>("expected");
        QTest::newRow("unset") << QString() << 1.0;
        QTest::newRow("instant") << QStringLiteral("0") << 0.0;
        QTest::newRow("faster") << QStringLiteral("0.5") << 0.5;
        QTest::newRow("slower") << QStringLiteral("2") << 2.0;
        QTest::newRow("negative") << QStringLiteral("-1") << 0.0;
        QTest::newRow("unreadable") << QStringLiteral("fast") << 1.0;
        QTest::newRow("not finite") << QStringLiteral("nan") << 1.0;
    }

    void readsPlasmaAnimationSpeed()
    {
        QFETCH(QString, value);
        QFETCH(double, expected);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KConfig config(dir.filePath(QStringLiteral("kdeglobals")), KConfig::SimpleConfig);
        KConfigGroup group = config.group(QStringLiteral("KDE"));
        if (!value.isNull()) {
            group.writeEntry("AnimationDurationFactor", value);
        }
        QCOMPARE(Motion::desktopFactor(group), expected);
    }
};

QTEST_GUILESS_MAIN(MotionTest)

#include "motiontest.moc"
