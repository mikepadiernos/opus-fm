// SPDX-License-Identifier: GPL-3.0-or-later

#include "formatversion.h"

#include <QJsonValue>
#include <QTest>

#include <limits>

using Check = FormatVersion::Check;
Q_DECLARE_METATYPE(Check)

class FormatVersionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void classifiesVersions_data()
    {
        QTest::addColumn<QJsonValue>("version");
        QTest::addColumn<Check>("expected");

        QTest::newRow("first") << QJsonValue(1) << Check::Supported;
        QTest::newRow("newest") << QJsonValue(3) << Check::Supported;
        QTest::newRow("whole double") << QJsonValue(2.0) << Check::Supported;
        QTest::newRow("newer") << QJsonValue(4) << Check::Newer;
        QTest::newRow("far newer") << QJsonValue(1e10) << Check::Newer;
        QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << Check::Invalid;
        QTest::newRow("null") << QJsonValue(QJsonValue::Null) << Check::Invalid;
        QTest::newRow("string") << QJsonValue(QStringLiteral("1")) << Check::Invalid;
        QTest::newRow("bool") << QJsonValue(true) << Check::Invalid;
        QTest::newRow("zero") << QJsonValue(0) << Check::Invalid;
        QTest::newRow("negative") << QJsonValue(-1) << Check::Invalid;
        QTest::newRow("fraction") << QJsonValue(1.5) << Check::Invalid;
        QTest::newRow("not a number") << QJsonValue(std::numeric_limits<double>::quiet_NaN()) << Check::Invalid;
    }

    void classifiesVersions()
    {
        QFETCH(QJsonValue, version);
        QFETCH(Check, expected);
        QCOMPARE(FormatVersion::check(version, 3), expected);
    }
};

QTEST_GUILESS_MAIN(FormatVersionTest)
#include "formatversiontest.moc"
