// SPDX-License-Identifier: GPL-3.0-or-later

#include "startupprofile.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class StartupProfileTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void statusMemory()
    {
        const QByteArray status = "Name:\topus-file-manager\nVmPeak:\t  900000 kB\nVmHWM:\t  123456 kB\nVmRSS:\t   98765 kB\nRssAnon:\t 1 kB\n";
        const StartupProfile::Memory memory = StartupProfile::parseStatus(status);
        QCOMPARE(memory.residentKiB, 98765);
        QCOMPARE(memory.peakKiB, 123456);
    }

    void missingStatusFieldsAreUnknown()
    {
        StartupProfile::Memory memory = StartupProfile::parseStatus("Name:\tx\nVmRSSx:\t5 kB\nVmHWM:\tmany kB\n");
        QCOMPARE(memory.residentKiB, -1);
        QCOMPARE(memory.peakKiB, -1);
        memory = StartupProfile::parseStatus({});
        QCOMPARE(memory.residentKiB, -1);
    }

    void currentMemoryIsRead()
    {
        const StartupProfile::Memory memory = StartupProfile::currentMemory();
        QVERIFY(memory.residentKiB > 0);
        QVERIFY(memory.peakKiB >= memory.residentKiB);
    }

    void startTicks_data()
    {
        QTest::addColumn<QByteArray>("stat");
        QTest::addColumn<qint64>("ticks");
        const QByteArray tail = " S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 4242 99 100";
        QTest::newRow("plain") << QByteArray("1234 (opus-file-man)" + tail) << qint64(4242);
        // The name can hold spaces and parentheses; fields are counted after the last.
        QTest::newRow("odd name") << QByteArray("1234 (a) (b c)" + tail) << qint64(4242);
        QTest::newRow("no name") << QByteArray("1234 opus" + tail) << qint64(-1);
        QTest::newRow("short") << QByteArray("1234 (x) S 1 2 3") << qint64(-1);
        QTest::newRow("not a number") << QByteArray("1234 (x) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 soon") << qint64(-1);
        QTest::newRow("empty") << QByteArray() << qint64(-1);
    }

    void startTicks()
    {
        QFETCH(QByteArray, stat);
        QFETCH(qint64, ticks);
        const std::optional<qint64> parsed = StartupProfile::parseStartTicks(stat);
        QCOMPARE(parsed.value_or(-1), ticks);
    }

    void processAge()
    {
        const std::optional<double> age = StartupProfile::processAgeMilliseconds();
        QVERIFY(age);
        QVERIFY(*age >= 0);
        // The test started moments ago, not before the machine.
        QVERIFY(*age < 24 * 60 * 60 * 1000.0);
    }

    void recorderOffsetsMarksByItsOrigin()
    {
        StartupProfile::Recorder recorder(40);
        recorder.mark(u"first"_s);
        QTest::qWait(5);
        recorder.mark(u"second"_s);
        const QList<StartupProfile::Mark> marks = recorder.marks();
        QCOMPARE(marks.size(), 2);
        QCOMPARE(marks.at(0).name, u"first"_s);
        QVERIFY(marks.at(0).milliseconds >= 40);
        QVERIFY(marks.at(1).milliseconds >= marks.at(0).milliseconds + 4);
        QVERIFY(marks.at(1).memory.residentKiB > 0);
        QVERIFY(recorder.contains(u"second"_s));
        QVERIFY(!recorder.contains(u"third"_s));
    }

    void jsonLine()
    {
        StartupProfile::Recorder recorder;
        recorder.mark(u"main"_s, 12.3456789, {1000, 2000});
        recorder.mark(u"page:window"_s, 250, {-1, -1});
        const QByteArray line = recorder.toJson({{u"label"_s, u"warm"_s}});
        QVERIFY(!line.contains('\n'));
        const QJsonObject object = QJsonDocument::fromJson(line).object();
        QCOMPARE(object.value(u"run"_s).toObject().value(u"label"_s).toString(), u"warm"_s);
        const QJsonArray marks = object.value(u"marks"_s).toArray();
        QCOMPARE(marks.size(), 2);
        const QJsonObject main = marks.at(0).toObject();
        QCOMPARE(main.value(u"name"_s).toString(), u"main"_s);
        QCOMPARE(main.value(u"ms"_s).toDouble(), 12.346);
        QCOMPARE(main.value(u"rssKiB"_s).toInteger(), 1000);
        QCOMPARE(main.value(u"peakKiB"_s).toInteger(), 2000);
        QCOMPARE(marks.at(1).toObject().value(u"rssKiB"_s).toInteger(), -1);
    }

    void runsAreAppended()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(u"profile.jsonl"_s);
        StartupProfile::Recorder recorder;
        recorder.mark(u"main"_s, 1, {});
        QVERIFY(recorder.appendTo(path, {{u"label"_s, u"first"_s}}));
        QVERIFY(recorder.appendTo(path, {{u"label"_s, u"second"_s}}));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = file.readAll().split('\n');
        QCOMPARE(lines.size(), 3);
        QVERIFY(lines.last().isEmpty());
        QCOMPARE(QJsonDocument::fromJson(lines.at(1)).object().value(u"run"_s).toObject().value(u"label"_s).toString(), u"second"_s);
    }

    void unwritableFileIsReported()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        StartupProfile::Recorder recorder;
        QString error;
        // A folder can't be opened as a file.
        QVERIFY(!recorder.appendTo(dir.path(), {}, &error));
        QVERIFY(!error.isEmpty());
    }

    void offWithoutTheVariable()
    {
        qunsetenv("OPUSFM_STARTUP_PROFILE");
        QVERIFY(!StartupProfile::enabled());
        StartupProfile::begin();
        StartupProfile::mark(u"ignored"_s);
        QVERIFY(!StartupProfile::marked(u"main"_s));
        QVERIFY(!StartupProfile::marked(u"ignored"_s));
        QVERIFY(!StartupProfile::finish({}));
    }

    void recordsTheProcessOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(u"profile.jsonl"_s);
        qputenv("OPUSFM_STARTUP_PROFILE", QFile::encodeName(path));
        QVERIFY(StartupProfile::enabled());
        QCOMPARE(StartupProfile::outputPath(), path);
        StartupProfile::begin();
        StartupProfile::begin();
        StartupProfile::mark(u"window-shown"_s);
        QVERIFY(StartupProfile::marked(u"main"_s));
        QVERIFY(StartupProfile::marked(u"window-shown"_s));
        QVERIFY(StartupProfile::originIsProcessStart());
        QVERIFY(StartupProfile::finish({{u"label"_s, u"test"_s}}));
        QVERIFY(!StartupProfile::finish({}));
        qunsetenv("OPUSFM_STARTUP_PROFILE");

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QList<QByteArray> lines = file.readAll().trimmed().split('\n');
        QCOMPARE(lines.size(), 1);
        const QJsonObject object = QJsonDocument::fromJson(lines.constFirst()).object();
        QCOMPARE(object.value(u"run"_s).toObject().value(u"origin"_s).toString(), u"process"_s);
        const QJsonArray marks = object.value(u"marks"_s).toArray();
        QCOMPARE(marks.size(), 2);
        QCOMPARE(marks.at(0).toObject().value(u"name"_s).toString(), u"main"_s);
        // Measured from the process start, so the test's own startup comes first.
        QVERIFY(marks.at(0).toObject().value(u"ms"_s).toDouble() > 0);
        QVERIFY(marks.at(1).toObject().value(u"ms"_s).toDouble() >= marks.at(0).toObject().value(u"ms"_s).toDouble());
    }
};

QTEST_GUILESS_MAIN(StartupProfileTest)

#include "startupprofiletest.moc"
