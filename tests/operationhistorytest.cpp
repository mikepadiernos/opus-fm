// SPDX-License-Identifier: GPL-3.0-or-later

#include "operationhistory.h"
#include "transferqueue.h"

#include <KIO/AskUserActionInterface>
#include <KIO/CopyJob>
#include <KJobUiDelegate>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
class FinishableJob : public KJob
{
public:
    FinishableJob()
    {
        setCapabilities(Killable);
    }
    void start() override
    {
    }
    void succeed()
    {
        emitResult();
    }
    void fail(const QString &text)
    {
        setError(UserDefinedError);
        setErrorText(text);
        emitResult();
    }

protected:
    bool doKill() override
    {
        return true;
    }
};

void write(const QString &path, const QByteArray &data = "data")
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(data);
}

QUrl local(const QString &path)
{
    return QUrl::fromLocalFile(path);
}

KIO::CopyJob *quietCopy(const QList<QUrl> &sources, const QUrl &destination, bool autoSkip)
{
    KIO::CopyJob *job = KIO::copy(sources, destination, KIO::HideProgressInfo);
    job->setUiDelegate(nullptr);
    job->setAutoSkip(autoSkip);
    return job;
}

/// Answers KIO's conflict prompt with Skip, as a user would, and counts the
/// conflicts it was asked about.
class SkipConflicts : public KIO::AskUserActionInterface
{
public:
    explicit SkipConflicts(QObject *parent)
        : KIO::AskUserActionInterface(parent)
    {
    }
    int renames = 0;
    void askUserRename(KJob *job,
                       const QString &,
                       const QUrl &,
                       const QUrl &,
                       KIO::RenameDialog_Options,
                       KIO::filesize_t,
                       KIO::filesize_t,
                       const QDateTime &,
                       const QDateTime &,
                       const QDateTime &,
                       const QDateTime &) override
    {
        ++renames;
        QMetaObject::invokeMethod(
            this,
            [this, job] {
                Q_EMIT askUserRenameResult(KIO::Result_Skip, QUrl(), job);
            },
            Qt::QueuedConnection);
    }
    void askUserSkip(KJob *job, KIO::SkipDialog_Options, const QString &) override
    {
        QMetaObject::invokeMethod(
            this,
            [this, job] {
                Q_EMIT askUserSkipResult(KIO::Result_Skip, job);
            },
            Qt::QueuedConnection);
    }
    void askUserDelete(const QList<QUrl> &, DeletionType, ConfirmationType, QWidget *) override
    {
    }
    void requestUserMessageBox(MessageDialogType,
                               const QString &,
                               const QString &,
                               const QString &,
                               const QString &,
                               const QString &,
                               const QString &,
                               const QString &,
                               const QString &,
                               QWidget *) override
    {
    }
    void askIgnoreSslErrors(const QVariantMap &, QWidget *) override
    {
    }
};

bool always(const QUrl &)
{
    return true;
}
}

class OperationHistoryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void queuedCopyListsSkippedSources()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/a.txt"_s));
        write(dir.filePath(u"source/b.txt"_s));
        write(dir.filePath(u"destination/b.txt"_s), "kept");
        const QList<QUrl> sources{local(dir.filePath(u"source/a.txt"_s)), local(dir.filePath(u"source/b.txt"_s))};
        const QUrl destination = local(dir.filePath(u"destination"_s));

        TransferQueue queue;
        OperationHistory history;
        auto *transfer = queue.enqueue(u"copy"_s, [sources, destination] {
            return quietCopy(sources, destination, true);
        });
        OperationRecord *record = history.trackTransfer(transfer, OperationRecord::Kind::Copy, sources, destination);
        QCOMPARE(record->description(), u"copy"_s);
        QTRY_VERIFY_WITH_TIMEOUT(record->isFinished(), 20000);
        QCOMPARE(record->state(), OperationRecord::State::Completed);
        QCOMPARE(record->percent(), 100);
        QCOMPARE(record->transferredFiles(), 1);
        QCOMPARE(record->notTransferred(), QList<QUrl>{sources.at(1)});
        const auto plan = record->retryPlan();
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan.first().kind, OperationRecord::Kind::Copy);
        QCOMPARE(plan.first().sources, QList<QUrl>{sources.at(1)});
        QCOMPARE(plan.first().destination, destination);
        QVERIFY(record->canRetry());
        const QString report = record->report();
        QVERIFY2(report.contains(u"Completed, one item not fully transferred"_s), qPrintable(report));
        QVERIFY2(report.contains(u"Not fully transferred (1):\n  "_s + sources.at(1).toLocalFile()), qPrintable(report));
        QVERIFY2(report.contains(u"Files transferred: 1"_s), qPrintable(report));
    }

    void skippedItemInsideAFolderRetriesTheFolder()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/folder/a.txt"_s));
        write(dir.filePath(u"source/folder/b.txt"_s));
        write(dir.filePath(u"destination/folder/b.txt"_s), "kept");
        const QUrl folder = local(dir.filePath(u"source/folder"_s));
        const QUrl destination = local(dir.filePath(u"destination"_s));

        OperationHistory history;
        KIO::CopyJob *job = quietCopy({folder}, destination, false);
        auto *delegate = new KJobUiDelegate;
        auto *conflicts = new SkipConflicts(delegate);
        job->setUiDelegate(delegate);
        job->setWriteIntoExistingDirectories(true);
        OperationRecord *record = history.trackCopyJob(job);
        QCOMPARE(record->kind(), OperationRecord::Kind::Copy);
        QCOMPARE(record->destination(), destination);
        QTRY_VERIFY_WITH_TIMEOUT(record->isFinished(), 20000);
        QCOMPARE(record->state(), OperationRecord::State::Completed);
        QCOMPARE(conflicts->renames, 1);
        QVERIFY(QFile::exists(dir.filePath(u"destination/folder/a.txt"_s)));
        QCOMPARE(record->notTransferred(), QList<QUrl>{folder});
        const auto plan = record->retryPlan();
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan.first().sources, QList<QUrl>{folder});
        QCOMPARE(plan.first().destination, destination);
        QCOMPARE(plan.first().transferred, QList<QUrl>{local(dir.filePath(u"destination/folder/a.txt"_s))});
    }

    void retrySkipsTransferredFilesAndAsksAboutOthers()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/folder/a.txt"_s), "new");
        write(dir.filePath(u"source/folder/b.txt"_s), "new");
        write(dir.filePath(u"source/folder/c.txt"_s), "new");
        write(dir.filePath(u"destination/folder/a.txt"_s), "first");
        write(dir.filePath(u"destination/folder/b.txt"_s), "kept");
        const QUrl transferred = local(dir.filePath(u"destination/folder/a.txt"_s));

        KIO::CopyJob *job = quietCopy({local(dir.filePath(u"source/folder"_s))}, local(dir.filePath(u"destination"_s)), false);
        auto *delegate = new KJobUiDelegate;
        auto *inner = new SkipConflicts(delegate);
        job->setUiDelegate(delegate);
        job->setWriteIntoExistingDirectories(true);
        RetryConflicts *conflicts = RetryConflicts::install(job, {transferred});
        QVERIFY(conflicts);
        QCOMPARE(inner->parent(), conflicts);
        QSignalSpy result(job, &KJob::result);
        QVERIFY(result.wait(20000));
        QCOMPARE(job->error(), 0);
        QCOMPARE(conflicts->skippedCount(), 1);
        QCOMPARE(inner->renames, 1);
        QFile kept(dir.filePath(u"destination/folder/b.txt"_s));
        QVERIFY(kept.open(QIODevice::ReadOnly));
        QCOMPARE(kept.readAll(), QByteArray("kept"));
        QVERIFY(QFile::exists(dir.filePath(u"destination/folder/c.txt"_s)));
    }

    void retryWithoutAnInterfaceCancelsOtherConflicts()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/a.txt"_s));
        write(dir.filePath(u"destination/a.txt"_s), "kept");
        KIO::CopyJob *job = quietCopy({local(dir.filePath(u"source/a.txt"_s))}, local(dir.filePath(u"destination"_s)), false);
        RetryConflicts *conflicts = RetryConflicts::install(job, {});
        QVERIFY(conflicts);
        QSignalSpy result(job, &KJob::result);
        QVERIFY(result.wait(20000));
        QCOMPARE(job->error(), int(KIO::ERR_USER_CANCELED));
        QCOMPARE(conflicts->skippedCount(), 0);
    }

    void failedCopyRetriesSourcesThatStillExist()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/a.txt"_s));
        QDir().mkpath(dir.filePath(u"destination"_s));
        const QUrl present = local(dir.filePath(u"source/a.txt"_s));
        const QUrl missing = local(dir.filePath(u"source/missing.txt"_s));
        const QUrl destination = local(dir.filePath(u"destination"_s));

        OperationHistory history;
        OperationRecord *record = history.trackCopyJob(quietCopy({missing, present}, destination, false));
        QTRY_VERIFY_WITH_TIMEOUT(record->isFinished(), 20000);
        QCOMPARE(record->state(), OperationRecord::State::Failed);
        QVERIFY(!record->errorText().isEmpty());
        QVERIFY(record->notTransferred().contains(missing));
        const auto plan = record->retryPlan();
        QCOMPARE(plan.size(), 1);
        QVERIFY(!plan.first().sources.contains(missing));
        QVERIFY(QFile::exists(dir.filePath(u"destination/a.txt"_s)) || plan.first().sources.contains(present));
        QVERIFY2(record->report().contains(u"Error: "_s), qPrintable(record->report()));
    }

    void moveByRenamingIsComplete()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"source/folder/a.txt"_s));
        QDir().mkpath(dir.filePath(u"destination"_s));
        const QUrl folder = local(dir.filePath(u"source/folder"_s));

        OperationHistory history;
        KIO::CopyJob *job = KIO::move(folder, local(dir.filePath(u"destination"_s)), KIO::HideProgressInfo);
        job->setUiDelegate(nullptr);
        OperationRecord *record = history.trackCopyJob(job);
        QCOMPARE(record->kind(), OperationRecord::Kind::Move);
        QTRY_VERIFY_WITH_TIMEOUT(record->isFinished(), 20000);
        QCOMPARE(record->state(), OperationRecord::State::Completed);
        QVERIFY(QFile::exists(dir.filePath(u"destination/folder/a.txt"_s)));
        QVERIFY(record->notTransferred().isEmpty());
        QVERIFY(!record->canRetry());
    }

    void canceledWaitingTransferRetriesAllSources()
    {
        TransferQueue queue;
        queue.setConcurrency(1);
        auto *blocker = queue.enqueue(u"first"_s, [] {
            return new FinishableJob;
        });
        const QList<QUrl> sources{QUrl(u"sftp://host/a"_s), QUrl(u"sftp://host/b"_s)};
        const QUrl destination(u"sftp://host/destination"_s);
        auto *waiting = queue.enqueue(u"second"_s, [] {
            return new FinishableJob;
        });
        OperationHistory history;
        OperationRecord *record = history.trackTransfer(waiting, OperationRecord::Kind::Move, sources, destination);
        QTRY_COMPARE(blocker->state(), QueuedTransfer::State::Running);
        QCOMPARE(record->state(), OperationRecord::State::Waiting);
        QVERIFY(record->notTransferred().isEmpty());
        QVERIFY(record->canCancel());
        QVERIFY(record->cancel());
        QCOMPARE(record->state(), OperationRecord::State::Canceled);
        QVERIFY(record->finishedAt().isValid());
        QVERIFY(!record->canCancel());
        QCOMPARE(record->notTransferred(), sources);
        const auto plan = record->retryPlan(&always);
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan.first().kind, OperationRecord::Kind::Move);
        QCOMPARE(plan.first().sources, sources);
        QCOMPARE(plan.first().destination, destination);
        record->markRetried();
        QVERIFY(record->isRetried());
        QVERIFY(!record->canRetry(&always));
        QVERIFY(record->report().contains(u"Retry Failed was run"_s));
        blocker->kill();
    }

    void failedDeleteRetriesOnlyRemainingItems()
    {
        QTemporaryDir dir;
        write(dir.filePath(u"left.txt"_s));
        const QList<QUrl> sources{local(dir.filePath(u"left.txt"_s)), local(dir.filePath(u"gone.txt"_s))};
        OperationHistory history;
        auto *job = new FinishableJob;
        OperationRecord *record = history.trackJob(job, OperationRecord::Kind::Delete, sources);
        QCOMPARE(record->state(), OperationRecord::State::Running);
        QCOMPARE(record->description(), u"Delete 2 items permanently"_s);
        job->fail(u"Permission denied"_s);
        QCOMPARE(record->state(), OperationRecord::State::Failed);
        QCOMPARE(record->errorText(), u"Permission denied"_s);
        QCOMPARE(record->notTransferred(), sources);
        const auto plan = record->retryPlan();
        QCOMPARE(plan.size(), 1);
        QCOMPARE(plan.first().kind, OperationRecord::Kind::Delete);
        QCOMPARE(plan.first().sources, QList<QUrl>{sources.first()});
        const QString report = record->report();
        QVERIFY2(report.contains(u"Status: Failed"_s), qPrintable(report));
        QVERIFY2(report.contains(u"Error: Permission denied"_s), qPrintable(report));
        QVERIFY2(report.contains(u"May remain (2):"_s), qPrintable(report));
    }

    void completedTrashHasNothingToRetry()
    {
        OperationHistory history;
        auto *job = new FinishableJob;
        OperationRecord *record = history.trackJob(job, OperationRecord::Kind::Trash, {QUrl(u"file:///tmp/x"_s)});
        QCOMPARE(record->description(), u"Move one item to the Trash"_s);
        job->succeed();
        QCOMPARE(record->state(), OperationRecord::State::Completed);
        QVERIFY(record->notTransferred().isEmpty());
        QVERIFY(!record->canRetry(&always));
    }

    void cancelStopsATrackedJob()
    {
        OperationHistory history;
        auto *job = new FinishableJob;
        OperationRecord *record = history.trackJob(job, OperationRecord::Kind::Trash, {QUrl(u"file:///tmp/x"_s)});
        QVERIFY(record->canCancel());
        QVERIFY(record->cancel());
        QCOMPARE(record->state(), OperationRecord::State::Canceled);
        QVERIFY(record->errorText().isEmpty());
    }

    void clearingAndTheLimitKeepRunningOperations()
    {
        OperationHistory history;
        QSignalSpy changed(&history, &OperationHistory::changed);
        auto *running = new FinishableJob;
        auto *first = new FinishableJob;
        auto *second = new FinishableJob;
        OperationRecord *runningRecord = history.trackJob(running, OperationRecord::Kind::Delete, {QUrl(u"file:///tmp/r"_s)});
        history.trackJob(first, OperationRecord::Kind::Delete, {QUrl(u"file:///tmp/1"_s)});
        OperationRecord *secondRecord = history.trackJob(second, OperationRecord::Kind::Delete, {QUrl(u"file:///tmp/2"_s)});
        QCOMPARE(history.records().size(), 3);
        first->succeed();
        second->succeed();
        QVERIFY(changed.count() >= 5);
        history.setFinishedLimit(1);
        QCOMPARE(history.records(), (QList<OperationRecord *>{runningRecord, secondRecord}));
        history.clearFinished();
        QCOMPARE(history.records(), QList<OperationRecord *>{runningRecord});
        running->kill();
    }
};

QTEST_GUILESS_MAIN(OperationHistoryTest)

#include "operationhistorytest.moc"
