// SPDX-License-Identifier: GPL-3.0-or-later

#include "checksums.h"

#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>

class ChecksumsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void createsAndVerifiesStandardChecksums()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString first = dir.filePath(QStringLiteral("alpha"));
        const QString second = dir.filePath(QStringLiteral("back\\slash\nname"));
        for (const QString &path : {first, second}) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write("abc"), 3);
        }
        const QString manifest = dir.filePath(QStringLiteral("sums.sha256"));
        const auto created = Checksums::create({first, second}, manifest);
        QVERIFY2(created.error.isEmpty(), qPrintable(created.error));
        QCOMPARE(created.entries.size(), 2);
        const auto verified = Checksums::verify(manifest);
        QVERIFY2(verified.error.isEmpty(), qPrintable(verified.error));
        QCOMPARE(verified.entries.size(), 2);
        QVERIFY(verified.entries.at(0).error.isEmpty());
        QVERIFY(verified.entries.at(1).error.isEmpty());
        const QString tool = QStandardPaths::findExecutable(QStringLiteral("sha256sum"));
        if (!tool.isEmpty()) {
            QProcess process;
            process.setWorkingDirectory(dir.path());
            process.start(tool, {QStringLiteral("-c"), manifest});
            QVERIFY(process.waitForFinished());
            QCOMPARE(process.exitCode(), 0);
        }
        QFile changed(first);
        QVERIFY(changed.open(QIODevice::WriteOnly | QIODevice::Truncate));
        changed.write("changed");
        changed.close();
        QVERIFY(QFile::remove(second));
        const auto mismatch = Checksums::verify(manifest);
        QVERIFY(mismatch.error.isEmpty());
        QVERIFY(!mismatch.entries.at(0).error.isEmpty());
        QVERIFY(!mismatch.entries.at(1).error.isEmpty());
    }

    void rejectsUnsafeEntriesAndPreservesFiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString fileName = dir.filePath(QStringLiteral("input"));
        QFile file(fileName);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("source");
        file.close();
        QVERIFY(!Checksums::create({fileName}, fileName).error.isEmpty());
        const QString outside = dir.filePath(QStringLiteral("../outside"));
        QVERIFY(!Checksums::create({fileName}, outside).error.isEmpty());
        const QString manifest = dir.filePath(QStringLiteral("sums"));
        const QString outputLink = dir.filePath(QStringLiteral("output-link"));
        QVERIFY(QFile::link(fileName, outputLink));
        QVERIFY(!Checksums::create({fileName}, outputLink).error.isEmpty());
        QFile output(manifest);
        QVERIFY(output.open(QIODevice::WriteOnly));
        output.write("untouched");
        output.close();
        const auto canceled = Checksums::create({fileName}, manifest, [] {
            return true;
        });
        QVERIFY(canceled.canceled);
        QVERIFY(output.open(QIODevice::ReadOnly));
        QCOMPARE(output.readAll(), QByteArray("untouched"));
        output.close();
        QVERIFY(output.open(QIODevice::WriteOnly | QIODevice::Truncate));
        output.write(QByteArray(64, '0') + "  ../outside\n");
        output.close();
        QVERIFY(!Checksums::verify(manifest).error.isEmpty());
        QVERIFY(output.open(QIODevice::WriteOnly | QIODevice::Truncate));
        output.write(QByteArray("\\") + QByteArray(64, '0') + "  bad\\x\n");
        output.close();
        QVERIFY(!Checksums::verify(manifest).error.isEmpty());
        QVERIFY(output.open(QIODevice::WriteOnly | QIODevice::Truncate));
        output.write(QByteArray(64, '0') + "  alias\n");
        output.close();
        QVERIFY(QFile::link(fileName, dir.filePath(QStringLiteral("alias"))));
        const auto result = Checksums::verify(manifest);
        QVERIFY(result.error.isEmpty());
        QCOMPARE(result.entries.size(), 1);
        QVERIFY(!result.entries.first().error.isEmpty());
        const QByteArray fifo = QFile::encodeName(dir.filePath(QStringLiteral("fifo")));
        QCOMPARE(::mkfifo(fifo.constData(), 0600), 0);
        QVERIFY(output.open(QIODevice::WriteOnly | QIODevice::Truncate));
        output.write(QByteArray(64, '0') + "  fifo\n");
        output.close();
        const auto special = Checksums::verify(manifest);
        QVERIFY(special.error.isEmpty());
        QVERIFY(!special.entries.first().error.isEmpty());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("source"));
    }

    void rejectsMalformedManifestEntries_data()
    {
        QTest::addColumn<QByteArray>("manifest");
        const QByteArray zeros(64, '0');
        QTest::newRow("absolute name") << zeros + "  /etc/passwd\n";
        QTest::newRow("parent name") << zeros + "  ..\n";
        QTest::newRow("current name") << zeros + "  .\n";
        QTest::newRow("invalid UTF-8") << zeros + "  \xff\n";
        QTest::newRow("escaped NUL") << QByteArray("\\") + zeros + "  a\\0\n";
        QTest::newRow("trailing backslash") << QByteArray("\\") + zeros + "  a\\\n";
        QTest::newRow("non-hex digest") << QByteArray(63, '0') + "g  input\n";
        QTest::newRow("MD5 digest") << QByteArray(32, '0') + "  input\n";
        QTest::newRow("single space") << zeros + " input\n";
        QTest::newRow("blank line") << zeros + "  input\n\n";
    }

    void rejectsMalformedManifestEntries()
    {
        QFETCH(QByteArray, manifest);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile input(dir.filePath(QStringLiteral("input")));
        QVERIFY(input.open(QIODevice::WriteOnly));
        input.close();
        QFile output(dir.filePath(QStringLiteral("sums")));
        QVERIFY(output.open(QIODevice::WriteOnly));
        QCOMPARE(output.write(manifest), manifest.size());
        output.close();
        const auto result = Checksums::verify(output.fileName());
        QVERIFY(!result.error.isEmpty());
        QVERIFY(result.entries.isEmpty());
    }

    void rejectsOversizedLinesWithoutSplittingThem()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile victim(dir.filePath(QStringLiteral("victim")));
        QVERIFY(victim.open(QIODevice::WriteOnly));
        victim.close();
        // The first 65,536 bytes form a valid entry on their own; the rest of
        // the same line would be a second valid entry if the line were split.
        const QByteArray zeros(64, '0');
        QByteArray line = zeros + "  " + QByteArray(65536 - 66, 'a');
        QCOMPARE(line.size(), 65536);
        line += zeros + "  victim\n";
        QFile output(dir.filePath(QStringLiteral("sums")));
        QVERIFY(output.open(QIODevice::WriteOnly));
        QCOMPARE(output.write(line), line.size());
        output.close();
        const auto oversized = Checksums::verify(output.fileName());
        QVERIFY(!oversized.error.isEmpty());
        QVERIFY(oversized.entries.isEmpty());

        // A line of exactly 65,536 bytes, including its line break, is accepted.
        QVERIFY(output.open(QIODevice::WriteOnly | QIODevice::Truncate));
        const QByteArray longest = zeros + "  " + QByteArray(65536 - 67, 'b') + "\n";
        QCOMPARE(longest.size(), 65536);
        QCOMPARE(output.write(longest), longest.size());
        output.close();
        const auto atLimit = Checksums::verify(output.fileName());
        QVERIFY2(atLimit.error.isEmpty(), qPrintable(atLimit.error));
        QCOMPARE(atLimit.entries.size(), 1);
        QVERIFY(!atLimit.entries.first().error.isEmpty());
    }

    void limitsTheNumberOfEntries()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QByteArray lines;
        for (int i = 0; i < 10000; ++i) {
            lines += QByteArray(64, '0') + "  missing-" + QByteArray::number(i) + "\n";
        }
        QFile output(dir.filePath(QStringLiteral("sums")));
        QVERIFY(output.open(QIODevice::WriteOnly));
        QCOMPARE(output.write(lines), lines.size());
        output.close();
        const auto atLimit = Checksums::verify(output.fileName());
        QVERIFY2(atLimit.error.isEmpty(), qPrintable(atLimit.error));
        QCOMPARE(atLimit.entries.size(), 10000);

        QVERIFY(output.open(QIODevice::Append));
        QVERIFY(output.write(QByteArray(64, '0') + "  missing-last\n") > 0);
        output.close();
        const auto overLimit = Checksums::verify(output.fileName());
        QVERIFY(!overLimit.error.isEmpty());
        QVERIFY(overLimit.entries.isEmpty());
    }
};

QTEST_GUILESS_MAIN(ChecksumsTest)
#include "checksumstest.moc"
