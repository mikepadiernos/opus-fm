// SPDX-License-Identifier: GPL-3.0-or-later

#include "foldersizes.h"
#include "deepfolderfixture.h"

#include <KFileItem>
#include <KIO/DirectorySizeJob>
#include <KIO/ListJob>
#include <KIO/UDSEntry>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{
KFileItem folderItem(const QUrl &url)
{
    KIO::UDSEntry entry;
    entry.fastInsert(KIO::UDSEntry::UDS_NAME, url.fileName());
    entry.fastInsert(KIO::UDSEntry::UDS_FILE_TYPE, S_IFDIR);
    return KFileItem(entry, url);
}

void writeFile(const QString &path, int size)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(size, 'x')), size);
}
}

class FolderSizesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void marksOnlyIncompleteSizes()
    {
        QCOMPARE(FolderSizes::displayText(u"12 KiB"_s, false), u"12 KiB"_s);
        QCOMPARE(FolderSizes::displayText(u"12 KiB"_s, true), u"≥ 12 KiB"_s);
    }

    void toolTipNamesFoldersRelativeToTheMeasuredFolder()
    {
        const QUrl folder = QUrl::fromLocalFile(u"/data/photos"_s);
        QVERIFY(FolderSizes::toolTip(folder, {}).isEmpty());

        const QString one = FolderSizes::toolTip(folder, {{QUrl::fromLocalFile(u"/data/photos/2024/private"_s), u"Access denied."_s}});
        QVERIFY2(one.startsWith(u"At least this size: 1 folder could not be read"_s), qPrintable(one));
        QVERIFY2(one.contains(u"• 2024/private"_s), qPrintable(one));
        QVERIFY2(one.contains(u"First error: Access denied."_s), qPrintable(one));

        QList<FolderSizes::Unreadable> many;
        for (int i = 0; i < 5; ++i) {
            many.append({QUrl::fromLocalFile(u"/data/photos/locked%1"_s.arg(i)), QString()});
        }
        const QString five = FolderSizes::toolTip(folder, many);
        QVERIFY2(five.startsWith(u"At least this size: 5 folders could not be read"_s), qPrintable(five));
        QVERIFY(five.contains(u"• locked2"_s));
        QVERIFY(!five.contains(u"locked3"_s));
        QVERIFY2(five.contains(u"and 2 more"_s), qPrintable(five));
        QVERIFY(!five.contains(u"First error"_s));

        // A folder outside the measured one keeps its full location.
        const QString outside = FolderSizes::toolTip(folder, {{QUrl::fromLocalFile(u"/elsewhere/x"_s), QString()}});
        QVERIFY2(outside.contains(u"• /elsewhere/x"_s), qPrintable(outside));
    }

    void recordsEachFolderOnce()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        KIO::DirectorySizeJob *job = KIO::directorySize(KFileItemList{folderItem(QUrl::fromLocalFile(dir.path()))});
        FolderSizes::Tracker *tracker = FolderSizes::Tracker::watch(job);
        QVERIFY(tracker);
        QCOMPARE(FolderSizes::Tracker::watch(job), tracker);
        QCOMPARE(FolderSizes::Tracker::of(job), tracker);
        tracker->record(QUrl::fromLocalFile(dir.filePath(u"a/"_s)), u"first"_s);
        tracker->record(QUrl::fromLocalFile(dir.filePath(u"a"_s)), u"second"_s);
        QCOMPARE(tracker->unreadable().size(), 1);
        QCOMPARE(tracker->unreadable().constFirst().error, u"first"_s);
        QVERIFY(job->exec());
    }

    void completeSizeHasNothingLeftOut()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"a/b"_s));
        writeFile(dir.filePath(u"a/b/file"_s), 30);
        KIO::DirectorySizeJob *job = KIO::directorySize(KFileItemList{folderItem(QUrl::fromLocalFile(dir.path()))});
        const FolderSizes::Tracker *tracker = FolderSizes::Tracker::watch(job);
        QVERIFY(job->exec());
        QCOMPARE(job->totalSize(), 30u);
        QVERIFY(!tracker->incomplete());
    }

    void subfolderThatCantBeListedMakesTheSizeIncomplete()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFile(dir.filePath(u"visible"_s), 40);
        const TooDeepFolder deep(dir.path());
        QVERIFY(!deep.path().isEmpty());
        KIO::DirectorySizeJob *job = KIO::directorySize(KFileItemList{folderItem(QUrl::fromLocalFile(dir.path()))});
        const FolderSizes::Tracker *tracker = FolderSizes::Tracker::watch(job);
        // KIO reports success and leaves the folder out of the total.
        QVERIFY2(job->exec(), qPrintable(job->errorString()));
        QCOMPARE(job->totalSize(), 40u);
        QVERIFY(tracker->incomplete());
        const QList<FolderSizes::Unreadable> unreadable = tracker->unreadable();
        QCOMPARE(unreadable.size(), 1);
        QVERIFY2(QUrl::fromLocalFile(dir.path()).isParentOf(unreadable.constFirst().url), qPrintable(unreadable.constFirst().url.toString()));
        QVERIFY(!unreadable.constFirst().error.isEmpty());
    }

    void folderWithoutReadPermissionMakesTheSizeIncomplete()
    {
        if (::geteuid() == 0) {
            QSKIP("root can read folders without read permission");
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"locked"_s));
        writeFile(dir.filePath(u"locked/file"_s), 10);
        writeFile(dir.filePath(u"visible"_s), 5);
        QVERIFY(::chmod(QFile::encodeName(dir.filePath(u"locked"_s)).constData(), 0) == 0);
        const auto restore = qScopeGuard([&dir] {
            ::chmod(QFile::encodeName(dir.filePath(u"locked"_s)).constData(), 0700);
        });
        KIO::DirectorySizeJob *job = KIO::directorySize(KFileItemList{folderItem(QUrl::fromLocalFile(dir.path()))});
        const FolderSizes::Tracker *tracker = FolderSizes::Tracker::watch(job);
        QVERIFY(job->exec());
        QCOMPARE(job->totalSize(), 5u);
        QCOMPARE(tracker->unreadable().size(), 1);
        QCOMPARE(tracker->unreadable().constFirst().url, QUrl::fromLocalFile(dir.filePath(u"locked"_s)));
    }

    void measuredItemThatCantBeListedIsRecordedWhenOthersSucceed()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"present"_s));
        writeFile(dir.filePath(u"present/file"_s), 7);
        const QUrl missing = QUrl::fromLocalFile(dir.filePath(u"missing"_s));
        KIO::DirectorySizeJob *job = KIO::directorySize(KFileItemList{folderItem(missing), folderItem(QUrl::fromLocalFile(dir.filePath(u"present"_s)))});
        const FolderSizes::Tracker *tracker = FolderSizes::Tracker::watch(job);
        // Only the last item's failure becomes the job's error.
        QVERIFY(job->exec());
        QCOMPARE(job->totalSize(), 7u);
        QCOMPARE(tracker->unreadable().size(), 1);
        QCOMPARE(tracker->unreadable().constFirst().url, missing);
    }

    void leftOutSentenceCountsFolders()
    {
        QCOMPARE(FolderSizes::leftOutSentence(1), u"1 folder could not be read and is not included."_s);
        QCOMPARE(FolderSizes::leftOutSentence(3), u"3 folders could not be read and are not included."_s);
    }
};

QTEST_GUILESS_MAIN(FolderSizesTest)

#include "foldersizestest.moc"
