// SPDX-License-Identifier: GPL-3.0-or-later

#include "administratorretry.h"
#include "adminmode.h"
#include "fileoperations.h"
#include "operationhistory.h"
#include "operationsdialog.h"
#include "settings.h"

#include <KIO/Global>
#include <KJob>

#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

using namespace Qt::StringLiterals;
using Kind = OperationRecord::Kind;

namespace
{
class FailingJob : public KJob
{
public:
    void start() override
    {
    }
    void finish(int error)
    {
        if (error) {
            setError(error);
            setErrorText(u"/etc/x.conf"_s);
        }
        emitResult();
    }
};
}

class AdministratorRetryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        m_source = m_dir.filePath(u"a.conf"_s);
        QFile file(m_source);
        QVERIFY(file.open(QIODevice::WriteOnly));
    }

    void init()
    {
        Settings::self()->setDefaults();
        Settings::self()->save();
    }

    void offersToRetryAsAdministrator()
    {
        OperationHistory history;
        AdministratorRetry retry(&history);
        QList<OperationRecord::Retry> runs;
        retry.setRunner([&runs](const OperationRecord::Retry &run, QWidget *) {
            runs.append(run);
        });
        retry.setAvailable([] {
            return true;
        });
        const QUrl system = QUrl::fromLocalFile(u"/etc"_s);
        retry.setWritable([](const QString &folder) {
            return folder != u"/etc"_s;
        });
        QSignalSpy offered(&retry, &AdministratorRetry::offered);

        auto *job = new FailingJob;
        OperationRecord *record = history.trackJob(job, Kind::Copy, {QUrl::fromLocalFile(m_source)}, system);
        job->finish(KIO::ERR_WRITE_ACCESS_DENIED);
        QTRY_COMPARE(offered.size(), 1);
        QCOMPARE(offered.first().first().value<OperationRecord *>(), record);
        QMessageBox *prompt = retry.prompt();
        QVERIFY(prompt);
        QVERIFY(prompt->informativeText().contains(u"Plasma asks"_s));
        auto *button = prompt->findChild<QPushButton *>(u"administratorRetryButton"_s);
        QVERIFY(button);
        button->click();
        QCOMPARE(runs.size(), 1);
        QCOMPARE(runs.first().kind, Kind::Copy);
        QCOMPARE(runs.first().destination, AdminMode::toAdmin(system));
        QCOMPARE(runs.first().sources, QList<QUrl>{AdminMode::toAdmin(QUrl::fromLocalFile(m_source))});
        QVERIFY(record->isRetried());
        QVERIFY(!retry.canRetry(record));
        QVERIFY(!retry.retry(record));
        QCOMPARE(runs.size(), 1);
    }

    void offersOnlyWhenItCanHelp()
    {
        OperationHistory history;
        AdministratorRetry retry(&history);
        retry.setRunner([](const OperationRecord::Retry &, QWidget *) { });
        bool available = true;
        retry.setAvailable([&available] {
            return available;
        });
        retry.setWritable([](const QString &folder) {
            return folder != u"/etc"_s;
        });
        QSignalSpy offered(&retry, &AdministratorRetry::offered);
        const auto fail = [&history](Kind kind, const QUrl &destination, int error) {
            auto *job = new FailingJob;
            OperationRecord *record = history.trackJob(job, kind, {QUrl::fromLocalFile(u"/etc/x.conf"_s)}, destination);
            job->finish(error);
            return record;
        };
        const QUrl system = QUrl::fromLocalFile(u"/etc"_s);
        const QUrl home = QUrl::fromLocalFile(m_dir.path());

        // Other errors, writable folders and the trash aren't offered.
        QVERIFY(!retry.canRetry(fail(Kind::Copy, system, KIO::ERR_DISK_FULL)));
        QVERIFY(!retry.canRetry(fail(Kind::Copy, home, KIO::ERR_ACCESS_DENIED)));
        QVERIFY(!retry.canRetry(fail(Kind::Trash, {}, KIO::ERR_ACCESS_DENIED)));
        QVERIFY(!retry.canRetry(fail(Kind::Copy, system, 0)));
        QTest::qWait(50);
        QCOMPARE(offered.size(), 0);

        // Not without kio-admin, nor when turned off in Preferences (M42).
        available = false;
        QVERIFY(!retry.canRetry(fail(Kind::Delete, {}, KIO::ERR_CANNOT_DELETE)));
        available = true;
        Settings::setOfferAdministratorRetry(false);
        auto *job = new FailingJob;
        OperationRecord *record = history.trackJob(job, Kind::Move, {QUrl::fromLocalFile(m_source)}, system);
        job->finish(KIO::ERR_ACCESS_DENIED);
        QTest::qWait(50);
        QCOMPARE(offered.size(), 0);
        // Operations can still retry it.
        QVERIFY(retry.canRetry(record));

        // Without the fingerprint hint, the offer doesn't say how Plasma asks.
        Settings::setOfferAdministratorRetry(true);
        Settings::setAdministratorFingerprintHint(false);
        QVERIFY(retry.hint().isEmpty());
        job = new FailingJob;
        history.trackJob(job, Kind::Copy, {QUrl::fromLocalFile(m_source)}, system);
        job->finish(KIO::ERR_WRITE_ACCESS_DENIED);
        QTRY_COMPARE(offered.size(), 1);
        QVERIFY(!retry.prompt()->informativeText().contains(u"Plasma asks"_s));
        retry.prompt()->close();
    }

    void retriesFromOperations()
    {
        Settings::setOfferAdministratorRetry(false);
        AdministratorRetry *shared = AdministratorRetry::shared();
        QList<OperationRecord::Retry> runs;
        shared->setRunner([&runs](const OperationRecord::Retry &run, QWidget *) {
            runs.append(run);
        });
        shared->setAvailable([] {
            return true;
        });
        shared->setWritable([](const QString &folder) {
            return folder != u"/etc"_s;
        });
        OperationHistory *history = FileOperations::operationHistory();
        auto *job = new FailingJob;
        history->trackJob(job, Kind::Copy, {QUrl::fromLocalFile(m_source)}, QUrl::fromLocalFile(u"/etc"_s));
        job->finish(KIO::ERR_WRITE_ACCESS_DENIED);

        OperationsDialog dialog(history);
        auto *list = dialog.findChild<QTreeWidget *>(u"operationsList"_s);
        auto *button = dialog.findChild<QPushButton *>(u"operationsRetryAsAdministrator"_s);
        QVERIFY(button);
        list->setCurrentItem(list->topLevelItem(list->topLevelItemCount() - 1));
        QVERIFY(button->isEnabled());
        button->click();
        QCOMPARE(runs.size(), 1);
        QVERIFY(AdminMode::isAdminUrl(runs.first().destination));
        QVERIFY(!button->isEnabled());
        shared->setAvailable([] {
            return false;
        });
        list->setCurrentItem(nullptr);
        list->setCurrentItem(list->topLevelItem(0));
        QVERIFY(!button->isVisibleTo(&dialog));
    }

private:
    QTemporaryDir m_dir;
    QString m_source;
};

QTEST_MAIN(AdministratorRetryTest)
#include "administratorretrytest.moc"
