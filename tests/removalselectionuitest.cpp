// SPDX-License-Identifier: GPL-3.0-or-later

#include "fileoperations.h"
#include "folderview.h"
#include "settings.h"

#include <KFileItem>
#include <KIO/DeleteJob>
#include <KIO/DropJob>
#include <KJob>

#include <QAbstractItemView>
#include <QDBusConnection>
#include <QDir>
#include <QDropEvent>
#include <QFile>
#include <QMimeData>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

namespace
{
/// A job that finishes only when told to, as a cancelled or failed removal would.
class FakeJob : public KJob
{
public:
    FakeJob()
    {
        setAutoDelete(false);
    }
    void start() override
    {
    }
    void fail()
    {
        setError(KJob::UserDefinedError);
        emitResult();
    }
    void succeed()
    {
        emitResult();
    }
};
}

// KIO tells listers what a job removed over D-Bus (KDirNotify).
#define REQUIRE_SESSION_BUS()                                                                                                                                  \
    if (!QDBusConnection::sessionBus().isConnected()) {                                                                                                        \
        QSKIP("KIO removal notifications need a session bus; see opusfm-removalselectionui-dbus.");                                                            \
    }

class RemovalSelectionUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *m_dir = nullptr;
    QString m_root;

    QUrl url(const QString &name) const
    {
        return QUrl::fromLocalFile(m_root + QLatin1Char('/') + name);
    }

    QList<QUrl> urls(const QStringList &names) const
    {
        QList<QUrl> result;
        for (const QString &name : names) {
            result.append(url(name));
        }
        return result;
    }

    static QStringList selectedNames(const FolderView &view)
    {
        QStringList names;
        for (const KFileItem &item : view.selectedItems()) {
            names.append(item.name());
        }
        names.sort();
        return names;
    }

    void openView(FolderView &view)
    {
        view.setUrl(QUrl::fromLocalFile(m_root));
        QTRY_COMPARE(view.itemCount(), 4);
    }

    void removeWithKio(FolderView &view, const QStringList &names)
    {
        const QList<QUrl> removed = urls(names);
        view.selectUrls(removed);
        QCOMPARE(selectedNames(view), names);
        KIO::DeleteJob *job = KIO::del(removed, KIO::HideProgressInfo);
        view.followRemoval(removed, job);
        QVERIFY(job->exec());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        m_dir = new QTemporaryDir;
        QVERIFY(m_dir->isValid());
        m_root = QDir(m_dir->path()).canonicalPath();
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt"), QStringLiteral("c.txt"), QStringLiteral("d.txt")}) {
            QFile file(m_root + QLatin1Char('/') + name);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("text\n");
        }
    }

    void cleanup()
    {
        delete m_dir;
        m_dir = nullptr;
    }

    void selectsTheNextItem()
    {
        REQUIRE_SESSION_BUS();
        FolderView view;
        openView(view);
        removeWithKio(view, {QStringLiteral("b.txt")});
        QTRY_COMPARE(view.itemCount(), 3);
        QTRY_COMPARE(selectedNames(view), QStringList({QStringLiteral("c.txt")}));
        QCOMPARE(view.currentView()->currentIndex().data().toString(), QStringLiteral("c.txt"));
    }

    void selectsThePreviousItemAfterTheLast()
    {
        REQUIRE_SESSION_BUS();
        FolderView view;
        openView(view);
        removeWithKio(view, {QStringLiteral("d.txt")});
        QTRY_COMPARE(view.itemCount(), 3);
        QTRY_COMPARE(selectedNames(view), QStringList({QStringLiteral("c.txt")}));
    }

    void selectsTheItemAfterTheFirstOfAGapSelection()
    {
        REQUIRE_SESSION_BUS();
        FolderView view;
        openView(view);
        removeWithKio(view, {QStringLiteral("b.txt"), QStringLiteral("d.txt")});
        QTRY_COMPARE(view.itemCount(), 2);
        QTRY_COMPARE(selectedNames(view), QStringList({QStringLiteral("c.txt")}));
    }

    void followsDragAndDropMoves_data()
    {
        QTest::addColumn<bool>("move");
        QTest::newRow("move") << true;
        QTest::newRow("copy") << false;
    }

    void followsDragAndDropMoves()
    {
        REQUIRE_SESSION_BUS();
        QFETCH(bool, move);
        const auto dropAction = Settings::dropAction();
        Settings::setDropAction(move ? Settings::EnumDropAction::Move : Settings::EnumDropAction::Copy);
        QTemporaryDir target;
        QVERIFY(target.isValid());
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        QMimeData mime;
        mime.setUrls({url(QStringLiteral("b.txt"))});
        const QDropEvent event(QPointF(), Qt::CopyAction | Qt::MoveAction, &mime, Qt::LeftButton, Qt::NoModifier);
        KIO::DropJob *job = FileOperations::drop(&event, QUrl::fromLocalFile(target.path()), nullptr, view.currentView()->viewport());
        QVERIFY(job);
        const bool finished = job->exec();
        Settings::setDropAction(dropAction);
        QVERIFY(finished);
        if (move) {
            QTRY_COMPARE(view.itemCount(), 3);
            QTRY_COMPARE(selectedNames(view), QStringList({QStringLiteral("c.txt")}));
        } else {
            QTRY_VERIFY(QFile::exists(target.filePath(QStringLiteral("b.txt"))));
            QTest::qWait(100);
            QCOMPARE(selectedNames(view), QStringList({QStringLiteral("b.txt")}));
        }
    }

    void ignoresExternalRemovals()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        QTRY_COMPARE(view.itemCount(), 3);
        QTest::qWait(100);
        QVERIFY(selectedNames(view).isEmpty());
    }

    void ignoresAFailedJob()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        FakeJob job;
        view.followRemoval({url(QStringLiteral("b.txt"))}, &job);
        job.fail();
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        QTRY_COMPARE(view.itemCount(), 3);
        QTest::qWait(100);
        QVERIFY(selectedNames(view).isEmpty());
    }

    void stopsFollowingItemsTheJobLeft()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        FakeJob job;
        view.followRemoval({url(QStringLiteral("b.txt"))}, &job);
        // The job ends without removing b.txt, so removing it later is an external change.
        job.succeed();
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        QTRY_COMPARE(view.itemCount(), 3);
        QTest::qWait(100);
        QVERIFY(selectedNames(view).isEmpty());
    }

    void followsItemsReportedAfterTheJobEnds()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        FakeJob job;
        view.followRemoval({url(QStringLiteral("b.txt"))}, &job);
        // Removed before the job ends, but reported by the folder only afterwards.
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        job.succeed();
        QTRY_COMPARE(view.itemCount(), 3);
        QTRY_COMPARE(selectedNames(view), QStringList({QStringLiteral("c.txt")}));
    }

    void keepsTheUsersOwnSelection()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        FakeJob job;
        view.followRemoval({url(QStringLiteral("b.txt"))}, &job);
        view.selectUrls({url(QStringLiteral("a.txt"))});
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        QTRY_COMPARE(view.itemCount(), 3);
        QTest::qWait(100);
        QCOMPARE(selectedNames(view), QStringList({QStringLiteral("a.txt")}));
    }

    void ignoresAnotherFolderListedMeanwhile()
    {
        FolderView view;
        openView(view);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        FakeJob job;
        view.followRemoval({url(QStringLiteral("b.txt"))}, &job);
        QVERIFY(QDir(m_root).mkdir(QStringLiteral("inner")));
        view.setUrl(url(QStringLiteral("inner")));
        QTRY_COMPARE(view.itemCount(), 0);
        view.setUrl(QUrl::fromLocalFile(m_root));
        QTRY_COMPARE(view.itemCount(), 5);
        view.selectUrls({url(QStringLiteral("b.txt"))});
        QVERIFY(QFile::remove(m_root + QStringLiteral("/b.txt")));
        QTRY_COMPARE(view.itemCount(), 4);
        QTest::qWait(100);
        QVERIFY(selectedNames(view).isEmpty());
    }
};

QTEST_MAIN(RemovalSelectionUiTest)

#include "removalselectionuitest.moc"
