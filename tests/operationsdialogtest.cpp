// SPDX-License-Identifier: GPL-3.0-or-later

#include "operationsdialog.h"
#include "fileoperations.h"
#include "operationhistory.h"
#include "settings.h"
#include "transferqueue.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeWidget>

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

protected:
    bool doKill() override
    {
        return true;
    }
};

bool write(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}
}

class OperationsDialogTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void retriesSkippedItemsAndReports()
    {
        QTemporaryDir root;
        QVERIFY(write(root.filePath(u"source/a.txt"_s), "a"));
        QVERIFY(write(root.filePath(u"source/b.txt"_s), "b"));
        QVERIFY(write(root.filePath(u"destination/b.txt"_s), "kept"));
        const auto previous = Settings::transferConflictPolicy();
        const auto restore = qScopeGuard([previous] {
            Settings::setTransferConflictPolicy(previous);
            FileOperations::transferQueue()->clearFinished();
            FileOperations::operationHistory()->clearFinished();
        });
        Settings::setTransferConflictPolicy(Settings::EnumTransferConflictPolicy::Skip);
        const QUrl a = QUrl::fromLocalFile(root.filePath(u"source/a.txt"_s));
        const QUrl b = QUrl::fromLocalFile(root.filePath(u"source/b.txt"_s));
        const QUrl destination = QUrl::fromLocalFile(root.filePath(u"destination"_s));
        QVERIFY(FileOperations::copy({a, b}, destination, nullptr));

        OperationHistory *history = FileOperations::operationHistory();
        OperationsDialog dialog(history);
        QList<OperationRecord::Retry> retried;
        dialog.setRetryHandler([&retried](const OperationRecord::Retry &retry, QWidget *) {
            retried.append(retry);
        });
        auto *list = dialog.findChild<QTreeWidget *>(u"operationsList"_s);
        QCOMPARE(list->topLevelItemCount(), 1);
        QVERIFY(list->topLevelItem(0)->text(0).contains(root.filePath(u"destination"_s)));
        OperationRecord *record = history->records().constLast();
        QTRY_VERIFY_WITH_TIMEOUT(record->isFinished(), 20000);
        list->setCurrentItem(list->topLevelItem(0));
        QCOMPARE(list->topLevelItem(0)->text(1), u"Completed"_s);
        QCOMPARE(list->topLevelItem(0)->text(4), u"One item not fully transferred"_s);

        auto *cancel = dialog.findChild<QPushButton *>(u"operationsCancel"_s);
        auto *retry = dialog.findChild<QPushButton *>(u"operationsRetry"_s);
        QVERIFY(!cancel->isEnabled());
        QVERIFY(retry->isEnabled());
        retry->click();
        QCOMPARE(retried.size(), 1);
        QCOMPARE(retried.first().kind, OperationRecord::Kind::Copy);
        QCOMPARE(retried.first().sources, QList<QUrl>{b});
        QCOMPARE(retried.first().destination, destination);
        QVERIFY(record->isRetried());
        QVERIFY(!retry->isEnabled());
        QCOMPARE(list->topLevelItem(0)->text(4), u"One item not fully transferred (retried)"_s);
        QCOMPARE(dialog.findChild<QLabel *>(u"operationsStatus"_s)->text(), u"Retrying one item."_s);

        dialog.findChild<QPushButton *>(u"operationsCopyReport"_s)->click();
        const QString report = QApplication::clipboard()->text();
        QVERIFY2(report.contains(record->description()), qPrintable(report));
        QVERIFY2(report.contains(b.toLocalFile()), qPrintable(report));

        dialog.findChild<QPushButton *>(u"operationsDetails"_s)->click();
        auto *details = dialog.findChild<QDialog *>(u"operationsDetailsDialog"_s);
        QVERIFY(details);
        QCOMPARE(details->findChild<QPlainTextEdit *>(u"operationsDetailsText"_s)->toPlainText(), record->report());
        details->close();

        dialog.findChild<QPushButton *>(u"operationsClear"_s)->click();
        QCOMPARE(list->topLevelItemCount(), 0);
    }

    void cancelsAfterConfirmation()
    {
        OperationHistory history;
        OperationsDialog dialog(&history);
        auto *job = new FinishableJob;
        OperationRecord *record = history.trackJob(job, OperationRecord::Kind::Trash, {QUrl(u"file:///tmp/example"_s)});
        auto *list = dialog.findChild<QTreeWidget *>(u"operationsList"_s);
        list->setCurrentItem(list->topLevelItem(0));
        auto *cancel = dialog.findChild<QPushButton *>(u"operationsCancel"_s);
        auto *clear = dialog.findChild<QPushButton *>(u"operationsClear"_s);
        QVERIFY(cancel->isEnabled());
        QVERIFY(!clear->isEnabled());
        QTimer::singleShot(0, [] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box);
            QVERIFY(box->text().contains(u"“Move one item to the Trash”"_s));
            QCOMPARE(box->defaultButton(), box->button(QMessageBox::No));
            box->button(QMessageBox::Yes)->click();
        });
        cancel->click();
        QCOMPARE(record->state(), OperationRecord::State::Canceled);
        QCOMPARE(list->topLevelItem(0)->text(1), u"Canceled"_s);
        QVERIFY(!cancel->isEnabled());
        QVERIFY(clear->isEnabled());
    }

    void doesNotRetryIntoAMissingFolder()
    {
        QTemporaryDir root;
        QVERIFY(write(root.filePath(u"a.txt"_s), "a"));
        TransferQueue queue;
        queue.setConcurrency(1);
        auto *blocker = queue.enqueue(u"first"_s, [] {
            return new FinishableJob;
        });
        auto *waiting = queue.enqueue(u"second"_s, [] {
            return new FinishableJob;
        });
        OperationHistory history;
        const QUrl missing = QUrl::fromLocalFile(root.filePath(u"missing"_s));
        OperationRecord *record = history.trackTransfer(waiting, OperationRecord::Kind::Copy, {QUrl::fromLocalFile(root.filePath(u"a.txt"_s))}, missing);
        QVERIFY(record->cancel());
        OperationsDialog dialog(&history);
        bool called = false;
        dialog.setRetryHandler([&called](const OperationRecord::Retry &, QWidget *) {
            called = true;
        });
        auto *list = dialog.findChild<QTreeWidget *>(u"operationsList"_s);
        list->setCurrentItem(list->topLevelItem(0));
        QCOMPARE(list->topLevelItem(0)->text(4), u"One item not finished"_s);
        dialog.findChild<QPushButton *>(u"operationsRetry"_s)->click();
        QVERIFY(!called);
        QVERIFY(!record->isRetried());
        QVERIFY(dialog.findChild<QLabel *>(u"operationsStatus"_s)->text().contains(u"no longer exists"_s));
        blocker->kill();
    }
};

QTEST_MAIN(OperationsDialogTest)
#include "operationsdialogtest.moc"
