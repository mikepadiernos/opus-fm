// SPDX-License-Identifier: GPL-3.0-or-later

#include "dbusasync.h"

#include <QDBusMessage>
#include <QObject>
#include <QTest>

#include <memory>

namespace
{
QDBusMessage missingServiceCall()
{
    return QDBusMessage::createMethodCall(QStringLiteral("org.kde.opusfilemanager.MissingTestService"),
                                          QStringLiteral("/Missing"),
                                          QStringLiteral("org.kde.opusfilemanager.Missing"),
                                          QStringLiteral("Ping"));
}
}

class DBusAsyncTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void reportsRepliesFromTheEventLoop()
    {
        // Whether or not a session bus runs, a missing service answers with an error.
        QObject context;
        int calls = 0;
        QDBusMessage received;
        DBusAsync::call(
            missingServiceCall(),
            &context,
            [&](const QDBusMessage &reply) {
                ++calls;
                received = reply;
            },
            2000);
        QCOMPARE(calls, 0);
        QTRY_COMPARE_WITH_TIMEOUT(calls, 1, 5000);
        QCOMPARE(received.type(), QDBusMessage::ErrorMessage);
        QVERIFY(!DBusAsync::hasValue(received));
    }

    void dropsRepliesOnceTheContextIsGone()
    {
        int calls = 0;
        auto context = std::make_unique<QObject>();
        DBusAsync::call(missingServiceCall(), context.get(), [&calls](const QDBusMessage &) {
            ++calls;
        });
        context.reset();
        QTest::qWait(200);
        QCOMPARE(calls, 0);
    }

    void recognizesRepliesWithValues()
    {
        const QDBusMessage call = missingServiceCall();
        QVERIFY(DBusAsync::hasValue(call.createReply(QVariantList{true})));
        QVERIFY(!DBusAsync::hasValue(call.createReply()));
        QVERIFY(!DBusAsync::hasValue(call.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.Failed"), QStringLiteral("failed"))));
    }
};

QTEST_GUILESS_MAIN(DBusAsyncTest)

#include "dbusasynctest.moc"
