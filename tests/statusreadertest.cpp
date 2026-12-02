// SPDX-License-Identifier: GPL-3.0-or-later

#include "statusreader.h"

#include <QElapsedTimer>
#include <QSemaphore>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <atomic>
#include <memory>

using namespace Qt::StringLiterals;

class StatusReaderTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void aSlowReadDoesNotBlockTheCaller()
    {
        StatusReader reader;
        auto release = std::make_shared<QSemaphore>();
        QString applied;
        QElapsedTimer timer;
        timer.start();
        reader.read(
            [release] {
                release->acquire();
                return u"done"_s;
            },
            [&applied](const QString &result) {
                applied = result;
            });
        // The read waits for the semaphore, so returning at all proves it runs elsewhere.
        QVERIFY(timer.elapsed() < 1000);
        QVERIFY(reader.isReading());
        QVERIFY(applied.isEmpty());
        release->release();
        QTRY_COMPARE(applied, u"done"_s);
        QVERIFY(!reader.isReading());
    }

    void onlyTheLatestResultIsApplied()
    {
        StatusReader reader;
        QSignalSpy spy(&reader, &StatusReader::applied);
        auto first = std::make_shared<QSemaphore>();
        QStringList applied;
        const auto record = [&applied](const QString &result) {
            applied.append(result);
        };
        reader.read(
            [first] {
                first->acquire();
                return u"stale"_s;
            },
            record);
        reader.read(
            [] {
                return u"fresh"_s;
            },
            record);
        QTRY_COMPARE(applied, QStringList{u"fresh"_s});
        // The first read finishing later must not replace the newer result.
        first->release();
        QTest::qWait(100);
        QCOMPARE(applied, QStringList{u"fresh"_s});
        QCOMPARE(spy.size(), 1);
    }

    void aDelayCollapsesReadsStartedInQuickSuccession()
    {
        StatusReader reader;
        reader.setDelay(50);
        QCOMPARE(reader.delay(), 50);
        auto reads = std::make_shared<std::atomic_int>(0);
        QStringList applied;
        for (const QString &value : {u"a"_s, u"ab"_s, u"abc"_s}) {
            reader.read(
                [reads, value] {
                    ++*reads;
                    return value;
                },
                [&applied](const QString &result) {
                    applied.append(result);
                });
        }
        QVERIFY(reader.isReading());
        QCOMPARE(reads->load(), 0);
        QTRY_COMPARE(applied, QStringList{u"abc"_s});
        QCOMPARE(reads->load(), 1);
    }

    void cancelDropsPendingAndRunningReads()
    {
        StatusReader reader;
        auto release = std::make_shared<QSemaphore>();
        bool applied = false;
        reader.read(
            [release] {
                release->acquire();
                return 1;
            },
            [&applied](int) {
                applied = true;
            });
        reader.cancel();
        QVERIFY(!reader.isReading());
        release->release();
        QTest::qWait(100);
        QVERIFY(!applied);

        reader.setDelay(20);
        reader.read(
            [] {
                return 2;
            },
            [&applied](int) {
                applied = true;
            });
        reader.cancel();
        QTest::qWait(100);
        QVERIFY(!applied);
    }

    void destroyingTheReaderDiscardsARunningRead()
    {
        auto release = std::make_shared<QSemaphore>();
        auto finished = std::make_shared<QSemaphore>();
        auto applied = std::make_shared<bool>(false);
        {
            StatusReader reader;
            reader.read(
                [release, finished] {
                    release->acquire();
                    finished->release();
                    return 1;
                },
                [applied](int) {
                    *applied = true;
                });
        }
        release->release();
        QVERIFY(finished->tryAcquire(1, 5000));
        QTest::qWait(50);
        QVERIFY(!*applied);
    }
};

QTEST_GUILESS_MAIN(StatusReaderTest)
#include "statusreadertest.moc"
