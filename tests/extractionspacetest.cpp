// SPDX-License-Identifier: GPL-3.0-or-later

#include "extractionspace.h"

#include <KCompressionDevice>
#include <KTar>
#include <KZip>

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
constexpr qint64 MiB = 1024 * 1024;

bool writeArchive(KArchive &archive, const QList<QPair<QString, qint64>> &files)
{
    if (!archive.open(QIODevice::WriteOnly)) {
        return false;
    }
    for (const auto &[name, size] : files) {
        if (!archive.writeFile(name, QByteArray(size, 'x'))) {
            return false;
        }
    }
    return archive.close();
}

ExtractionSpace::Volume volume(const QString &id, qint64 available, const QString &path = u"/data"_s)
{
    return {path, id, available};
}

ExtractionSpace::Estimate sized(qint64 bytes, qint64 temporaryBytes = 0)
{
    ExtractionSpace::Estimate estimate;
    estimate.readable = true;
    estimate.bytes = bytes;
    estimate.entries = 1;
    estimate.temporaryBytes = temporaryBytes;
    return estimate;
}
}

class ExtractionSpaceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void zipSizesNeedNoTemporarySpace()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"files.zip"_s);
        KZip zip(path);
        QVERIFY(writeArchive(zip, {{u"a.txt"_s, 10000}, {u"b.txt"_s, 1}, {u"empty.txt"_s, 0}}));
        const auto estimate = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY2(estimate.readable, qPrintable(estimate.error));
        QCOMPARE(estimate.entries, 3);
        QCOMPARE(estimate.bytes, 12288 + 4096);
        QCOMPARE(estimate.unsized, 0);
        QVERIFY(!estimate.partial);
        QVERIFY(!estimate.isLowerBound());
        QCOMPARE(estimate.temporaryBytes, 0);
    }

    void compressedTarNeedsAnUncompressedCopyThroughKio()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"files.tar.gz"_s);
        KTar tar(path);
        QVERIFY(writeArchive(tar, {{u"a.txt"_s, 10000}, {u"b.txt"_s, 600}}));
        const auto kio = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY2(kio.readable, qPrintable(kio.error));
        QCOMPARE(kio.bytes, 12288 + 4096);
        // Two headers, 10240 and 1024 bytes of data and the end of the archive.
        QVERIFY2(kio.temporaryBytes >= 512 * 2 + 10240 + 1024 + 1024, qPrintable(QString::number(kio.temporaryBytes)));
        QCOMPARE(kio.temporaryBytes % 10240, 0);
        QVERIFY(kio.temporaryBytes > QFileInfo(path).size());

        const auto ark = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::Ark);
        QCOMPARE(ark.bytes, kio.bytes);
        QCOMPARE(ark.temporaryBytes, 0);
    }

    void plainTarIsCopiedAsItIs()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"files.tar"_s);
        KTar tar(path, u"application/x-tar"_s);
        QVERIFY(writeArchive(tar, {{u"a.txt"_s, 5000}}));
        const auto estimate = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY2(estimate.readable, qPrintable(estimate.error));
        QCOMPARE(estimate.bytes, 8192);
        QCOMPARE(estimate.temporaryBytes, QFileInfo(path).size());
        QCOMPARE(ExtractionSpace::estimate(path, ExtractionSpace::Extractor::Protected).temporaryBytes, 0);
    }

    void stopsAtTheTimeLimit()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"files.tar.gz"_s);
        KTar tar(path);
        QVERIFY(writeArchive(tar, {{u"a.txt"_s, 100}, {u"b.txt"_s, 100}, {u"c.txt"_s, 100}}));
        const auto estimate = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker, 0ms);
        QVERIFY(estimate.readable);
        QVERIFY(estimate.partial);
        QVERIFY(estimate.isLowerBound());
        QCOMPARE(estimate.entries, 1);
    }

    void singleCompressedFileIsDecompressedToSizeIt()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"dump.sql.gz"_s);
        KCompressionDevice device(path, KCompressionDevice::GZip);
        QVERIFY(device.open(QIODevice::WriteOnly));
        QCOMPARE(device.write(QByteArray(10000, 'x')), 10000);
        device.close();
        const auto estimate = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY2(estimate.readable, qPrintable(estimate.error));
        QCOMPARE(estimate.entries, 1);
        QCOMPARE(estimate.bytes, 12288);
        QCOMPARE(estimate.temporaryBytes, 0);
        QVERIFY(!estimate.isLowerBound());

        const auto partial = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker, 0ms);
        QVERIFY(partial.readable);
        QVERIFY(partial.isLowerBound());

        QFile file(path);
        QVERIFY(file.resize(file.size() - 4));
        const auto damaged = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY(!damaged.readable);
        QVERIFY(!damaged.error.isEmpty());
    }

    void unreadableArchive()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(u"broken.zip"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("this is not an archive");
        file.close();
        const auto estimate = ExtractionSpace::estimate(path, ExtractionSpace::Extractor::KioWorker);
        QVERIFY(!estimate.readable);
        QVERIFY(!estimate.error.isEmpty());
        const auto assessment = ExtractionSpace::assess(u"broken.zip"_s, estimate, volume(u"a"_s, 1), {});
        QVERIFY(!assessment.mayNotFit);
        QVERIFY(assessment.unknown);
        QVERIFY(assessment.text.contains(u"broken.zip"_s));
    }

    void localVolumeOfAMissingFolder()
    {
        QTemporaryDir dir;
        const auto existing = ExtractionSpace::localVolume(dir.path());
        const auto missing = ExtractionSpace::localVolume(dir.filePath(u"not/yet/created"_s));
        QVERIFY(existing.available > 0);
        QVERIFY(!existing.id.isEmpty());
        QCOMPARE(missing.id, existing.id);
        QCOMPARE(missing.path, dir.filePath(u"not/yet/created"_s));
        QVERIFY(!ExtractionSpace::temporaryFolder().isEmpty());
    }

    void fitsWithRoomToSpare()
    {
        const auto assessment = ExtractionSpace::assess(u"a.zip"_s, sized(1 * MiB), volume(u"a"_s, 1024 * MiB), {});
        QVERIFY(!assessment.mayNotFit);
        QVERIFY(!assessment.unknown);
    }

    void warnsWhenTheDestinationIsShort()
    {
        const auto assessment = ExtractionSpace::assess(u"a.zip"_s, sized(100 * MiB), volume(u"a"_s, 50 * MiB, u"/home/me"_s), {});
        QVERIFY(assessment.mayNotFit);
        QVERIFY2(assessment.text.contains(u"Extracting “a.zip” needs about 100.0 MiB in /home/me, which has 50.0 MiB free."_s), qPrintable(assessment.text));
        QVERIFY(assessment.text.contains(u"This is an estimate"_s));
    }

    void marginCoversFileSystemOverhead()
    {
        QCOMPARE(ExtractionSpace::withMargin(100 * MiB), 100 * MiB + MiB + 16 * MiB);
        QVERIFY(ExtractionSpace::assess(u"a.zip"_s, sized(10 * MiB), volume(u"a"_s, 20 * MiB), {}).mayNotFit);
        QVERIFY(!ExtractionSpace::assess(u"a.zip"_s, sized(10 * MiB), volume(u"a"_s, 30 * MiB), {}).mayNotFit);
    }

    void temporaryCopyOnTheSameFileSystemAddsUp()
    {
        const auto estimate = sized(100 * MiB, 100 * MiB);
        const auto same = ExtractionSpace::assess(u"a.tar.gz"_s, estimate, volume(u"root"_s, 150 * MiB), volume(u"root"_s, 150 * MiB, u"/tmp"_s));
        QVERIFY(same.mayNotFit);
        QVERIFY2(same.text.contains(u"needs about 200.0 MiB"_s), qPrintable(same.text));
        QVERIFY(same.text.contains(u"/tmp, on the same file system"_s));

        const auto separate = ExtractionSpace::assess(u"a.tar.gz"_s, estimate, volume(u"home"_s, 150 * MiB), volume(u"tmp"_s, 150 * MiB, u"/tmp"_s));
        QVERIFY(!separate.mayNotFit);
    }

    void warnsWhenTheTemporaryFolderIsShort()
    {
        const auto assessment =
            ExtractionSpace::assess(u"a.tar.gz"_s, sized(100 * MiB, 100 * MiB), volume(u"home"_s, 1024 * MiB), volume(u"tmp"_s, 10 * MiB, u"/tmp"_s));
        QVERIFY(assessment.mayNotFit);
        QVERIFY2(assessment.text.contains(u"temporary folder /tmp, which has 10.0 MiB free"_s), qPrintable(assessment.text));
    }

    void lowerBoundsSayAtLeast()
    {
        auto estimate = sized(100 * MiB);
        estimate.unsized = 2;
        const auto assessment = ExtractionSpace::assess(u"a.zip"_s, estimate, volume(u"a"_s, 50 * MiB), {});
        QVERIFY(assessment.mayNotFit);
        QVERIFY2(assessment.text.contains(u"needs at least 100.0 MiB"_s), qPrintable(assessment.text));
        QVERIFY(assessment.text.contains(u"does not record the size of 2 files"_s));

        estimate.unsized = 0;
        estimate.partial = true;
        QVERIFY(ExtractionSpace::assess(u"a.zip"_s, estimate, volume(u"a"_s, 50 * MiB), {}).text.contains(u"in time"_s));
    }

    void unknownFreeSpaceDoesNotWarn()
    {
        const auto assessment = ExtractionSpace::assess(u"a.zip"_s, sized(100 * GiB()), volume(QString(), -1), {});
        QVERIFY(!assessment.mayNotFit);
        QVERIFY(assessment.unknown);
        QVERIFY(assessment.text.contains(u"whose free space is unknown"_s));
    }

private:
    static constexpr qint64 GiB()
    {
        return 1024 * MiB;
    }
};

QTEST_GUILESS_MAIN(ExtractionSpaceTest)

#include "extractionspacetest.moc"
