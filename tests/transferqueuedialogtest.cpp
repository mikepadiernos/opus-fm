// SPDX-License-Identifier: GPL-3.0-or-later

#include "transferqueuedialog.h"
#include "fileoperations.h"
#include "settings.h"
#include "transferqueue.h"

#include <KIO/AskUserActionInterface>
#include <KIO/CopyJob>
#include <KJobUiDelegate>

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeWidget>

#include <memory>

class ControllableJob : public KJob
{
public:
    ControllableJob()
    {
        setCapabilities(Killable | Suspendable);
    }
    void start() override
    {
    }

    void finish(int error = 0)
    {
        if (error) {
            setError(error);
            setErrorText(QStringLiteral("failure"));
        }
        emitResult();
    }

protected:
    bool doKill() override
    {
        return true;
    }
    bool doSuspend() override
    {
        return true;
    }
    bool doResume() override
    {
        return true;
    }
};

namespace
{
/// The questions KIO asked about a queued transfer.
struct Questions {
    QList<QUrl> renamedDestinations;
    QList<KIO::filesize_t> destinationSizes;
    QStringList skipReasons;
};

/// Answers KIO's questions for a queued transfer as a user would, and records them.
class AnswerConflicts : public KIO::AskUserActionInterface
{
public:
    AnswerConflicts(QObject *parent, KIO::RenameDialog_Result renameAnswer, std::shared_ptr<Questions> questions)
        : KIO::AskUserActionInterface(parent)
        , m_renameAnswer(renameAnswer)
        , m_questions(std::move(questions))
    {
    }

    /// Replaces the delegate of the job @p transfer starts with one that answers questions with @p rename or Cancel.
    static std::shared_ptr<Questions> installOn(QueuedTransfer *transfer, KIO::RenameDialog_Result rename)
    {
        auto questions = std::make_shared<Questions>();
        QObject::connect(transfer, &QueuedTransfer::jobStarted, transfer, [questions, rename](KJob *job) {
            auto *delegate = new KJobUiDelegate;
            new AnswerConflicts(delegate, rename, questions);
            job->setUiDelegate(delegate);
        });
        return questions;
    }

    void askUserRename(KJob *job,
                       const QString &,
                       const QUrl &,
                       const QUrl &destination,
                       KIO::RenameDialog_Options,
                       KIO::filesize_t,
                       KIO::filesize_t sizeDestination,
                       const QDateTime &,
                       const QDateTime &,
                       const QDateTime &,
                       const QDateTime &) override
    {
        m_questions->renamedDestinations.append(destination);
        m_questions->destinationSizes.append(sizeDestination);
        QMetaObject::invokeMethod(
            this,
            [this, job] {
                Q_EMIT askUserRenameResult(m_renameAnswer, QUrl(), job);
            },
            Qt::QueuedConnection);
    }
    void askUserSkip(KJob *job, KIO::SkipDialog_Options, const QString &reason) override
    {
        m_questions->skipReasons.append(reason);
        QMetaObject::invokeMethod(
            this,
            [this, job] {
                Q_EMIT askUserSkipResult(KIO::Result_Cancel, job);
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

private:
    KIO::RenameDialog_Result m_renameAnswer;
    std::shared_ptr<Questions> m_questions;
};

/// Restores the queue settings and clears the shared queue at the end of a test.
auto restoreQueueSettings()
{
    const auto policy = Settings::transferConflictPolicy();
    const bool enabled = Settings::transferQueueEnabled();
    const int concurrency = Settings::transferQueueConcurrency();
    return qScopeGuard([policy, enabled, concurrency] {
        Settings::setTransferConflictPolicy(policy);
        Settings::setTransferQueueEnabled(enabled);
        Settings::setTransferQueueConcurrency(concurrency);
        Settings::self()->save();
        FileOperations::transferQueue()->clearFinished();
    });
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(data) == data.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/// Fills @p folder with @p count files of 1 MiB with distinct contents, so a copy of it takes a while.
bool fillFolder(const QString &folder, int count)
{
    if (!QDir().mkpath(folder)) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        if (!writeFile(QStringLiteral("%1/%2.bin").arg(folder).arg(i, 3, 10, QLatin1Char('0')), QByteArray(1024 * 1024, char('a' + i % 26)))) {
            return false;
        }
    }
    return true;
}

/// Suspends @p transfer once its copy has finished its first file.
void suspendAfterTheFirstFile(QueuedTransfer *transfer)
{
    QObject::connect(transfer, &QueuedTransfer::jobStarted, transfer, [transfer](KJob *job) {
        auto *copy = qobject_cast<KIO::CopyJob *>(job);
        QVERIFY(copy);
        QObject::connect(copy,
                         &KIO::CopyJob::copyingDone,
                         transfer,
                         [transfer](KIO::Job *, const QUrl &, const QUrl &, const QDateTime &, bool directory, bool) {
                             if (!directory && transfer->state() == QueuedTransfer::State::Running) {
                                 transfer->suspend();
                             }
                         });
    });
}
}

class TransferQueueDialogTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void controlsSelectedJob()
    {
        TransferQueue queue;
        TransferQueueDialog dialog(&queue);
        auto *entry = queue.enqueue(QStringLiteral("example"), [] {
            return new ControllableJob;
        });
        QTRY_COMPARE(entry->state(), QueuedTransfer::State::Running);
        auto *list = dialog.findChild<QTreeWidget *>(QStringLiteral("transferQueueList"));
        QCOMPARE(list->topLevelItemCount(), 1);
        list->setCurrentItem(list->topLevelItem(0));
        auto *pause = dialog.findChild<QPushButton *>(QStringLiteral("transferQueuePause"));
        auto *resume = dialog.findChild<QPushButton *>(QStringLiteral("transferQueueResume"));
        auto *cancel = dialog.findChild<QPushButton *>(QStringLiteral("transferQueueCancel"));
        QVERIFY(pause->isEnabled());
        pause->click();
        QCOMPARE(entry->state(), QueuedTransfer::State::Paused);
        QVERIFY(resume->isEnabled());
        resume->click();
        QCOMPARE(entry->state(), QueuedTransfer::State::Running);
        QTimer::singleShot(0, [] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box);
            QVERIFY(box->text().contains(QStringLiteral("“example”")));
            QVERIFY(box->text().contains(QStringLiteral("stay at the destination")));
            QCOMPARE(box->defaultButton(), box->button(QMessageBox::No));
            box->button(QMessageBox::Yes)->click();
        });
        cancel->click();
        QCOMPARE(entry->state(), QueuedTransfer::State::Canceled);
        dialog.findChild<QPushButton *>(QStringLiteral("transferQueueClear"))->click();
        QCOMPARE(list->topLevelItemCount(), 0);
    }

    void appliesConflictPolicyToQueuedTransfers()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("destination")));
        const QString sourcePath = root.filePath(QStringLiteral("source/item.txt"));
        const QString destinationPath = root.filePath(QStringLiteral("destination/item.txt"));
        const auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(data) == data.size();
        };
        const auto read = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        QVERIFY(write(sourcePath, "new"));
        QVERIFY(write(destinationPath, "existing"));
        const auto previous = Settings::transferConflictPolicy();
        const auto restore = qScopeGuard([previous] {
            Settings::setTransferConflictPolicy(previous);
            FileOperations::transferQueue()->clearFinished();
        });
        const auto source = QUrl::fromLocalFile(sourcePath);
        const auto destination = QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        auto *skipped = FileOperations::copy({source}, destination, nullptr);
        QVERIFY(skipped);
        QSignalSpy skipResult(skipped, &KJob::result);
        QTRY_COMPARE_WITH_TIMEOUT(skipResult.size(), 1, 15000);
        QCOMPARE(skipped->error(), 0);
        QCOMPARE(read(destinationPath), QByteArray("existing"));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Rename);
        auto *renamed = FileOperations::copy({source}, destination, nullptr);
        QVERIFY(renamed);
        QSignalSpy renameResult(renamed, &KJob::result);
        QTRY_COMPARE_WITH_TIMEOUT(renameResult.size(), 1, 15000);
        QCOMPARE(renamed->error(), 0);
        const QStringList entries = QDir(root.filePath(QStringLiteral("destination"))).entryList(QDir::Files);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(read(destinationPath), QByteArray("existing"));
        const QString renamedPath =
            root.filePath(QStringLiteral("destination/") + (entries.first() == QLatin1String("item.txt") ? entries.last() : entries.first()));
        QCOMPARE(read(renamedPath), QByteArray("new"));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Overwrite);
        auto *overwritten = FileOperations::move({source}, destination, nullptr);
        QVERIFY(overwritten);
        QSignalSpy overwriteResult(overwritten, &KJob::result);
        QTRY_COMPARE_WITH_TIMEOUT(overwriteResult.size(), 1, 15000);
        QCOMPARE(overwritten->error(), 0);
        QCOMPARE(read(destinationPath), QByteArray("new"));
        QVERIFY(!QFile::exists(sourcePath));
    }

    void appliesTheQueuedPolicyToDestinationsCreatedWhileWaiting()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("destination")));
        const auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(data) == data.size();
        };
        const auto read = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const auto source = [&root](const QString &name) {
            return QUrl::fromLocalFile(root.filePath(QStringLiteral("source/") + name));
        };
        const auto target = [&root](const QString &name) {
            return root.filePath(QStringLiteral("destination/") + name);
        };
        for (const QString &name : {QStringLiteral("skip.txt"), QStringLiteral("rename.txt"), QStringLiteral("overwrite.txt")}) {
            QVERIFY(write(source(name).toLocalFile(), "new " + name.toUtf8()));
        }
        const auto policy = Settings::transferConflictPolicy();
        const bool enabled = Settings::transferQueueEnabled();
        const int concurrency = Settings::transferQueueConcurrency();
        const auto restore = qScopeGuard([policy, enabled, concurrency] {
            Settings::setTransferConflictPolicy(policy);
            Settings::setTransferQueueEnabled(enabled);
            Settings::setTransferQueueConcurrency(concurrency);
            FileOperations::transferQueue()->clearFinished();
        });
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        TransferQueue *queue = FileOperations::transferQueue();
        QCOMPARE(queue->concurrency(), 1);

        // A running transfer holds the queue, so the copies wait.
        ControllableJob *blocker = nullptr;
        auto *hold = queue->enqueue(QStringLiteral("blocker"), [&blocker] {
            blocker = new ControllableJob;
            return blocker;
        });
        QTRY_VERIFY(blocker);
        const auto destination = QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        auto *skipped = qobject_cast<QueuedTransfer *>(FileOperations::copy({source(QStringLiteral("skip.txt"))}, destination, nullptr));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Rename);
        auto *renamed = qobject_cast<QueuedTransfer *>(FileOperations::copy({source(QStringLiteral("rename.txt"))}, destination, nullptr));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Overwrite);
        auto *overwritten = qobject_cast<QueuedTransfer *>(FileOperations::copy({source(QStringLiteral("overwrite.txt"))}, destination, nullptr));
        QVERIFY(skipped && renamed && overwritten);
        for (auto *transfer : {skipped, renamed, overwritten}) {
            QCOMPARE(transfer->state(), QueuedTransfer::State::Waiting);
        }

        // The destinations appear after the transfers are queued, and a later
        // policy change doesn't affect the transfers already queued.
        QVERIFY(write(target(QStringLiteral("skip.txt")), "existing skip"));
        QVERIFY(write(target(QStringLiteral("rename.txt")), "existing rename"));
        QVERIFY(write(target(QStringLiteral("overwrite.txt")), "existing overwrite"));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        QSignalSpy skipResult(skipped, &KJob::result);
        QSignalSpy renameResult(renamed, &KJob::result);
        QSignalSpy overwriteResult(overwritten, &KJob::result);
        blocker->finish();
        QCOMPARE(hold->state(), QueuedTransfer::State::Completed);
        QTRY_COMPARE_WITH_TIMEOUT(skipResult.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(renameResult.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(overwriteResult.size(), 1, 15000);
        QCOMPARE(skipped->error(), 0);
        QCOMPARE(renamed->error(), 0);
        QCOMPARE(overwritten->error(), 0);

        QCOMPARE(read(target(QStringLiteral("skip.txt"))), QByteArray("existing skip"));
        QCOMPARE(read(target(QStringLiteral("rename.txt"))), QByteArray("existing rename"));
        const QStringList renamedCopies = QDir(destination.toLocalFile()).entryList({QStringLiteral("rename*")}, QDir::Files);
        QCOMPARE(renamedCopies.size(), 2);
        const QString copy = renamedCopies.first() == QLatin1String("rename.txt") ? renamedCopies.last() : renamedCopies.first();
        QCOMPARE(read(target(copy)), QByteArray("new rename.txt"));
        QCOMPARE(read(target(QStringLiteral("overwrite.txt"))), QByteArray("new overwrite.txt"));
    }

    void reopenedDialogControlsTransfersAndShowsFailures()
    {
        TransferQueue queue;
        queue.setConcurrency(2);
        ControllableJob *failing = nullptr;
        auto *running = queue.enqueue(QStringLiteral("running"), [] {
            return new ControllableJob;
        });
        auto *failed = queue.enqueue(QStringLiteral("failed"), [&failing] {
            failing = new ControllableJob;
            return failing;
        });
        QTRY_COMPARE(running->state(), QueuedTransfer::State::Running);
        QTRY_VERIFY(failing);
        {
            // Closing the dialog leaves the transfers running.
            TransferQueueDialog first(&queue);
            first.show();
            first.close();
        }
        failing->finish(KJob::UserDefinedError);
        QCOMPARE(failed->state(), QueuedTransfer::State::Failed);
        QCOMPARE(running->state(), QueuedTransfer::State::Running);

        TransferQueueDialog dialog(&queue);
        auto *list = dialog.findChild<QTreeWidget *>(QStringLiteral("transferQueueList"));
        QVERIFY(list);
        QCOMPARE(list->topLevelItemCount(), 2);
        QCOMPARE(list->topLevelItem(0)->text(1), QStringLiteral("Running"));
        QCOMPARE(list->topLevelItem(1)->text(1), QStringLiteral("Failed"));
        QCOMPARE(list->topLevelItem(1)->text(4), QStringLiteral("failure"));

        list->setCurrentItem(list->topLevelItem(0));
        dialog.findChild<QPushButton *>(QStringLiteral("transferQueuePause"))->click();
        QCOMPARE(running->state(), QueuedTransfer::State::Paused);
        dialog.findChild<QPushButton *>(QStringLiteral("transferQueueResume"))->click();
        QCOMPARE(running->state(), QueuedTransfer::State::Running);

        // Clearing removes only the failed transfer.
        dialog.findChild<QPushButton *>(QStringLiteral("transferQueueClear"))->click();
        QCOMPARE(list->topLevelItemCount(), 1);
        QCOMPARE(list->topLevelItem(0)->text(0), QStringLiteral("running"));
        QCOMPARE(running->state(), QueuedTransfer::State::Running);
    }

    void preferencesConcurrencyAppliesToARunningQueue()
    {
        const auto restore = restoreQueueSettings();
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        TransferQueue *queue = FileOperations::transferQueue();
        QList<ControllableJob *> jobs(4, nullptr);
        QList<QueuedTransfer *> transfers;
        for (int i = 0; i < 3; ++i) {
            transfers.append(queue->enqueue(QStringLiteral("job %1").arg(i), [&jobs, i] {
                jobs[i] = new ControllableJob;
                return jobs[i];
            }));
        }
        QTRY_VERIFY(jobs.at(0));
        QTest::qWait(20);
        QCOMPARE(transfers.at(1)->state(), QueuedTransfer::State::Waiting);

        // Saving a higher limit in Preferences starts the waiting transfers at once (#501).
        Settings::setTransferQueueConcurrency(3);
        Settings::self()->save();
        QTRY_VERIFY(jobs.at(1) && jobs.at(2));
        for (QueuedTransfer *transfer : std::as_const(transfers)) {
            QCOMPARE(transfer->state(), QueuedTransfer::State::Running);
        }

        // A lower limit holds new transfers until enough running ones finish.
        Settings::setTransferQueueConcurrency(1);
        Settings::self()->save();
        transfers.append(queue->enqueue(QStringLiteral("job 3"), [&jobs] {
            jobs[3] = new ControllableJob;
            return jobs[3];
        }));
        jobs.at(0)->finish();
        jobs.at(1)->finish();
        QTest::qWait(20);
        QCOMPARE(transfers.at(3)->state(), QueuedTransfer::State::Waiting);
        jobs.at(2)->finish();
        QTRY_VERIFY(jobs.at(3));
        QCOMPARE(transfers.at(3)->state(), QueuedTransfer::State::Running);
        jobs.at(3)->finish();
    }

    void asksAboutADestinationCreatedWhileWaiting()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("destination")));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/overwrite.txt")), "new overwrite"));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/skip.txt")), "new skip"));
        const auto restore = restoreQueueSettings();
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Ask);
        TransferQueue *queue = FileOperations::transferQueue();
        ControllableJob *blocker = nullptr;
        queue->enqueue(QStringLiteral("blocker"), [&blocker] {
            blocker = new ControllableJob;
            return blocker;
        });
        QTRY_VERIFY(blocker);
        const QUrl destination = QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")));
        auto *overwritten = qobject_cast<QueuedTransfer *>(
            FileOperations::copy({QUrl::fromLocalFile(root.filePath(QStringLiteral("source/overwrite.txt")))}, destination, nullptr));
        auto *skipped =
            qobject_cast<QueuedTransfer *>(FileOperations::copy({QUrl::fromLocalFile(root.filePath(QStringLiteral("source/skip.txt")))}, destination, nullptr));
        QVERIFY(overwritten && skipped);
        const auto overwriteQuestions = AnswerConflicts::installOn(overwritten, KIO::Result_Overwrite);
        const auto skipQuestions = AnswerConflicts::installOn(skipped, KIO::Result_Skip);

        // The destinations appear while the transfers wait; the question names them and their actual size (#500).
        QVERIFY(writeFile(root.filePath(QStringLiteral("destination/overwrite.txt")), "existing, longer than the new file"));
        QVERIFY(writeFile(root.filePath(QStringLiteral("destination/skip.txt")), "existing skip"));
        QSignalSpy overwriteResult(overwritten, &KJob::result);
        QSignalSpy skipResult(skipped, &KJob::result);
        blocker->finish();
        QTRY_COMPARE_WITH_TIMEOUT(overwriteResult.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(skipResult.size(), 1, 15000);
        QCOMPARE(overwriteQuestions->renamedDestinations, QList<QUrl>{QUrl::fromLocalFile(root.filePath(QStringLiteral("destination/overwrite.txt")))});
        QCOMPARE(overwriteQuestions->destinationSizes, QList<KIO::filesize_t>{34});
        QCOMPARE(skipQuestions->renamedDestinations.size(), 1);
        QCOMPARE(overwritten->error(), 0);
        QCOMPARE(skipped->error(), 0);
        QCOMPARE(readFile(root.filePath(QStringLiteral("destination/overwrite.txt"))), QByteArray("new overwrite"));
        QCOMPARE(readFile(root.filePath(QStringLiteral("destination/skip.txt"))), QByteArray("existing skip"));
    }

    void queuedTransferIntoARemovedDestinationFolderFails()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("removed")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("replaced")));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/copied.txt")), "copied"));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/moved.txt")), "moved"));
        const auto restore = restoreQueueSettings();
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        TransferQueue *queue = FileOperations::transferQueue();
        ControllableJob *blocker = nullptr;
        queue->enqueue(QStringLiteral("blocker"), [&blocker] {
            blocker = new ControllableJob;
            return blocker;
        });
        QTRY_VERIFY(blocker);
        const QString removed = root.filePath(QStringLiteral("removed"));
        const QString replaced = root.filePath(QStringLiteral("replaced"));
        auto *copied = qobject_cast<QueuedTransfer *>(
            FileOperations::copy({QUrl::fromLocalFile(root.filePath(QStringLiteral("source/copied.txt")))}, QUrl::fromLocalFile(removed), nullptr));
        auto *moved = qobject_cast<QueuedTransfer *>(
            FileOperations::move({QUrl::fromLocalFile(root.filePath(QStringLiteral("source/moved.txt")))}, QUrl::fromLocalFile(replaced), nullptr));
        QVERIFY(copied && moved);

        // While they wait, one destination folder is removed and the other replaced by a file (#500).
        QVERIFY(QDir(removed).removeRecursively());
        QVERIFY(QDir(replaced).removeRecursively());
        QVERIFY(writeFile(replaced, "a file now"));
        QSignalSpy copyResult(copied, &KJob::result);
        QSignalSpy moveResult(moved, &KJob::result);
        blocker->finish();
        QTRY_COMPARE_WITH_TIMEOUT(copyResult.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(moveResult.size(), 1, 15000);
        QCOMPARE(copied->state(), QueuedTransfer::State::Failed);
        QCOMPARE(moved->state(), QueuedTransfer::State::Failed);
        QVERIFY(copied->failure().contains(removed));
        QVERIFY(moved->failure().contains(replaced));

        // Neither item was written in the destination folder's place, and the moved item is still in its source.
        QVERIFY(!QFileInfo::exists(removed));
        QCOMPARE(readFile(replaced), QByteArray("a file now"));
        QCOMPARE(readFile(root.filePath(QStringLiteral("source/moved.txt"))), QByteArray("moved"));
    }

    void destinationFileReplacedByAFolderWhileWaiting()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("destination")));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/item")), "new item"));
        QVERIFY(writeFile(root.filePath(QStringLiteral("destination/item")), "old item"));
        const auto restore = restoreQueueSettings();
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        TransferQueue *queue = FileOperations::transferQueue();
        ControllableJob *blocker = nullptr;
        queue->enqueue(QStringLiteral("blocker"), [&blocker] {
            blocker = new ControllableJob;
            return blocker;
        });
        QTRY_VERIFY(blocker);
        const QUrl destination = QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")));
        const QUrl source = QUrl::fromLocalFile(root.filePath(QStringLiteral("source/item")));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Overwrite);
        auto *overwritten = qobject_cast<QueuedTransfer *>(FileOperations::copy({source}, destination, nullptr));
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        auto *skipped = qobject_cast<QueuedTransfer *>(FileOperations::copy({source}, destination, nullptr));
        QVERIFY(overwritten && skipped);
        AnswerConflicts::installOn(overwritten, KIO::Result_Cancel);
        AnswerConflicts::installOn(skipped, KIO::Result_Cancel);

        // The destination file becomes a folder while the transfers wait (#500).
        QVERIFY(QFile::remove(root.filePath(QStringLiteral("destination/item"))));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("destination/item")));
        QVERIFY(writeFile(root.filePath(QStringLiteral("destination/item/kept.txt")), "kept"));
        QSignalSpy overwriteResult(overwritten, &KJob::result);
        QSignalSpy skipResult(skipped, &KJob::result);
        blocker->finish();
        QTRY_COMPARE_WITH_TIMEOUT(overwriteResult.size(), 1, 15000);
        QTRY_COMPARE_WITH_TIMEOUT(skipResult.size(), 1, 15000);

        // A file never replaces the folder: overwriting fails rather than reporting success, and skipping skips.
        QVERIFY(QFileInfo(root.filePath(QStringLiteral("destination/item"))).isDir());
        QCOMPARE(readFile(root.filePath(QStringLiteral("destination/item/kept.txt"))), QByteArray("kept"));
        QCOMPARE(overwritten->state(), QueuedTransfer::State::Failed);
        QVERIFY(!overwritten->failure().isEmpty());
        QCOMPARE(skipped->state(), QueuedTransfer::State::Completed);
    }

    void canceledCopyKeepsFinishedFilesAndStartsTheNext()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        constexpr int Count = 40;
        const QString folder = root.filePath(QStringLiteral("source/folder"));
        QVERIFY(fillFolder(folder, Count));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("destination")));
        QVERIFY(writeFile(root.filePath(QStringLiteral("source/next.txt")), "next"));
        const auto restore = restoreQueueSettings();
        Settings::setTransferQueueEnabled(true);
        Settings::setTransferQueueConcurrency(1);
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        const QUrl destination = QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")));
        auto *first = qobject_cast<QueuedTransfer *>(FileOperations::copy({QUrl::fromLocalFile(folder)}, destination, nullptr));
        QVERIFY(first);
        suspendAfterTheFirstFile(first);
        auto *next =
            qobject_cast<QueuedTransfer *>(FileOperations::copy({QUrl::fromLocalFile(root.filePath(QStringLiteral("source/next.txt")))}, destination, nullptr));
        QVERIFY(next);
        QSignalSpy nextResult(next, &KJob::result);

        // Cancelling a paused copy part-way keeps what it copied and runs the next transfer (#499).
        QTRY_COMPARE_WITH_TIMEOUT(first->state(), QueuedTransfer::State::Paused, 15000);
        QCOMPARE(next->state(), QueuedTransfer::State::Waiting);
        QVERIFY(first->kill(KJob::EmitResult));
        QCOMPARE(first->state(), QueuedTransfer::State::Canceled);
        QCOMPARE(first->error(), int(KJob::KilledJobError));
        QTRY_COMPARE_WITH_TIMEOUT(nextResult.size(), 1, 15000);
        QCOMPARE(next->error(), 0);
        QCOMPARE(readFile(root.filePath(QStringLiteral("destination/next.txt"))), QByteArray("next"));

        // KIO copies local files quickly, so how many were copied depends on timing; each one is complete.
        const QStringList copied = QDir(root.filePath(QStringLiteral("destination/folder"))).entryList({QStringLiteral("*.bin")}, QDir::Files);
        QVERIFY(!copied.isEmpty());
        for (const QString &name : copied) {
            QCOMPARE(readFile(root.filePath(QStringLiteral("destination/folder/") + name)), readFile(folder + u'/' + name));
        }
        QCOMPARE(QDir(folder).entryList(QDir::Files).size(), Count);
    }

    void copiesThroughKio()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("destination")));
        const QString path = root.filePath(QStringLiteral("source.txt"));
        QFile source(path);
        QVERIFY(source.open(QIODevice::WriteOnly));
        source.write("queue contents");
        source.close();
        auto *job = FileOperations::copy({QUrl::fromLocalFile(path)}, QUrl::fromLocalFile(root.filePath(QStringLiteral("destination"))), nullptr);
        QVERIFY(job);
        auto *entry = qobject_cast<QueuedTransfer *>(job);
        QVERIFY(entry);
        QVERIFY(entry->description().contains(root.filePath(QStringLiteral("destination"))));
        QSignalSpy result(job, &KJob::result);
        QTRY_COMPARE_WITH_TIMEOUT(result.size(), 1, 15000);
        QCOMPARE(job->error(), 0);
        QFile output(root.filePath(QStringLiteral("destination/source.txt")));
        QVERIFY(output.open(QIODevice::ReadOnly));
        QCOMPARE(output.readAll(), QByteArray("queue contents"));
        FileOperations::transferQueue()->clearFinished();
    }
};

QTEST_MAIN(TransferQueueDialogTest)
#include "transferqueuedialogtest.moc"
