// SPDX-License-Identifier: GPL-3.0-or-later

#include "transferqueuedialog.h"
#include "fileoperations.h"
#include "settings.h"
#include "transferqueue.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeWidget>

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
