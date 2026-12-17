// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"

#include <KActionCollection>
#include <KIO/BatchRenameJob>
#include <KIO/CopyJob>
#include <KIO/FileUndoManager>
#include <KIO/MkdirJob>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QTest>

// Records the errors KIO would otherwise show in a message box.
class RecordingUi : public KIO::FileUndoManager::UiInterface
{
public:
    void jobError(KIO::Job *job) override
    {
        errors.append(job->errorString());
    }
    bool copiedFileWasModified(const QUrl &, const QUrl &, const QDateTime &, const QDateTime &) override
    {
        ++modifiedPrompts;
        return true;
    }

    static QStringList errors;
    static int modifiedPrompts;
};

QStringList RecordingUi::errors;
int RecordingUi::modifiedPrompts = 0;

// The redo evaluation (#747): runs each operation Plasma Opus records with
// KIO's undo history as the application does, undoes it, then redoes it with
// KIO's own redo. The tests pin what KIO's redo does, including the cases that
// keep it out of the window, so a change in KIO shows up here.
class UndoRedoTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QString path(const QString &relative) const
    {
        return m_root.filePath(relative);
    }

    QUrl url(const QString &relative) const
    {
        return QUrl::fromLocalFile(path(relative));
    }

    static QByteArray contents(const QString &file)
    {
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

    static bool write(const QString &file, const QByteArray &data)
    {
        QFile f(file);
        return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
    }

    // KIO compares modification times in whole seconds.
    static bool writeLater(const QString &file, const QByteArray &data, int seconds)
    {
        QFile f(file);
        return f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.flush()
            && f.setFileTime(QDateTime::currentDateTime().addSecs(seconds), QFileDevice::FileModificationTime);
    }

    static KIO::FileUndoManager *undo()
    {
        return KIO::FileUndoManager::self();
    }

    static bool finish(KIO::Job *job)
    {
        job->setUiDelegate(nullptr);
        return job->exec();
    }

    static bool runUndo()
    {
        QSignalSpy finished(undo(), &KIO::FileUndoManager::undoJobFinished);
        if (!undo()->isUndoAvailable()) {
            return false;
        }
        undo()->undo();
        return finished.wait(15000);
    }

    static bool runRedo()
    {
        QSignalSpy finished(undo(), &KIO::FileUndoManager::undoJobFinished);
        if (!undo()->isRedoAvailable()) {
            return false;
        }
        undo()->redo();
        return finished.wait(15000);
    }

    bool copy(const QList<QUrl> &sources, const QUrl &destination)
    {
        KIO::CopyJob *job = KIO::copy(sources, destination, KIO::HideProgressInfo);
        undo()->recordCopyJob(job);
        return finish(job);
    }

    bool move(const QList<QUrl> &sources, const QUrl &destination)
    {
        KIO::CopyJob *job = KIO::move(sources, destination, KIO::HideProgressInfo);
        undo()->recordCopyJob(job);
        return finish(job);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        undo()->setUiInterface(new RecordingUi);
    }

    void init()
    {
        QDir(m_root.path()).removeRecursively();
        QVERIFY(QDir().mkpath(path(QStringLiteral("source/folder"))));
        QVERIFY(QDir().mkpath(path(QStringLiteral("target"))));
        QVERIFY(write(path(QStringLiteral("source/a.txt")), "alpha"));
        QVERIFY(write(path(QStringLiteral("source/b.txt")), "beta"));
        QVERIFY(write(path(QStringLiteral("source/folder/inner.txt")), "inner"));
        RecordingUi::errors.clear();
        RecordingUi::modifiedPrompts = 0;
    }

    void copyIsRedoneAfterUndo()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/folder"))}, url(QStringLiteral("target"))));
        QVERIFY(QFile::exists(path(QStringLiteral("target/folder/inner.txt"))));
        QVERIFY(!undo()->isRedoAvailable());

        QVERIFY(runUndo());
        QVERIFY(!QFile::exists(path(QStringLiteral("target/a.txt"))));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/folder"))));
        QVERIFY(undo()->isRedoAvailable());
        QCOMPARE(undo()->redoText(), QStringLiteral("&Redo: Copy"));

        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("target/a.txt"))), QByteArray("alpha"));
        QCOMPARE(contents(path(QStringLiteral("target/folder/inner.txt"))), QByteArray("inner"));
        QVERIFY(!undo()->isRedoAvailable());
        QCOMPARE(undo()->undoText(), QStringLiteral("Und&o: Copy"));
        QVERIFY(RecordingUi::errors.isEmpty());

        // The redone copy can be undone again.
        QVERIFY(runUndo());
        QVERIFY(!QFile::exists(path(QStringLiteral("target/a.txt"))));
        QVERIFY(QFile::exists(path(QStringLiteral("source/a.txt"))));
    }

    void moveIsRedoneAfterUndo()
    {
        QVERIFY(move({url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/folder"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QCOMPARE(contents(path(QStringLiteral("source/a.txt"))), QByteArray("alpha"));
        QVERIFY(QFile::exists(path(QStringLiteral("source/folder/inner.txt"))));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/folder"))));

        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("target/a.txt"))), QByteArray("alpha"));
        QCOMPARE(contents(path(QStringLiteral("target/folder/inner.txt"))), QByteArray("inner"));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("source/a.txt"))));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("source/folder"))));
        QVERIFY(RecordingUi::errors.isEmpty());
    }

    void renamesAreRedone()
    {
        // As KIO::RenameFileDialog records a single rename.
        KIO::CopyJob *rename = KIO::moveAs(url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/renamed.txt")), KIO::HideProgressInfo);
        undo()->recordJob(KIO::FileUndoManager::Rename, {url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("source/renamed.txt")), rename);
        QVERIFY(finish(rename));
        QVERIFY(runUndo());
        QVERIFY(QFile::exists(path(QStringLiteral("source/a.txt"))));
        QCOMPARE(undo()->redoText(), QStringLiteral("&Redo: Rename"));
        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("source/renamed.txt"))), QByteArray("alpha"));
        QVERIFY(!QFile::exists(path(QStringLiteral("source/a.txt"))));

        // As it records a batch rename.
        const QList<QUrl> sources{url(QStringLiteral("source/renamed.txt")), url(QStringLiteral("source/b.txt"))};
        KIO::BatchRenameJob *batch = KIO::batchRename(sources, QStringLiteral("item#"), 1, QLatin1Char('#'), KIO::HideProgressInfo);
        undo()->recordJob(KIO::FileUndoManager::BatchRename, sources, QUrl(), batch);
        QVERIFY(finish(batch));
        QVERIFY(QFile::exists(path(QStringLiteral("source/item1.txt"))));
        QVERIFY(runUndo());
        QVERIFY(QFile::exists(path(QStringLiteral("source/renamed.txt"))) && QFile::exists(path(QStringLiteral("source/b.txt"))));
        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("source/item1.txt"))), QByteArray("alpha"));
        QCOMPARE(contents(path(QStringLiteral("source/item2.txt"))), QByteArray("beta"));
        QVERIFY(RecordingUi::errors.isEmpty());
    }

    void newFolderIsRedone()
    {
        // As FileOperations::createFolder records it.
        KIO::MkdirJob *job = KIO::mkdir(url(QStringLiteral("target/New Folder")));
        undo()->recordJob(KIO::FileUndoManager::Mkdir, {}, url(QStringLiteral("target/New Folder")), job);
        QVERIFY(finish(job));
        QVERIFY(runUndo());
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/New Folder"))));
        QVERIFY(runRedo());
        QVERIFY(QFileInfo(path(QStringLiteral("target/New Folder"))).isDir());
        QVERIFY(RecordingUi::errors.isEmpty());
    }

    void trashIsRedone()
    {
        // As KIO::DeleteOrTrashJob records it.
        const QList<QUrl> sources{url(QStringLiteral("source/a.txt"))};
        KIO::Job *job = KIO::trash(sources, KIO::HideProgressInfo);
        undo()->recordJob(KIO::FileUndoManager::Trash, sources, QUrl(QStringLiteral("trash:/")), job);
        if (!finish(job)) {
            QSKIP(qPrintable(QStringLiteral("The trash is unavailable: %1").arg(job->errorString())));
        }
        QVERIFY(!QFile::exists(path(QStringLiteral("source/a.txt"))));
        QVERIFY(runUndo());
        QCOMPARE(contents(path(QStringLiteral("source/a.txt"))), QByteArray("alpha"));
        QCOMPARE(undo()->redoText(), QStringLiteral("&Redo: Trash"));
        QVERIFY(runRedo());
        QVERIFY(!QFile::exists(path(QStringLiteral("source/a.txt"))));
        QVERIFY(RecordingUi::errors.isEmpty());
        // The redone trashing records where the item went, so it can be undone again.
        QVERIFY(runUndo());
        QCOMPARE(contents(path(QStringLiteral("source/a.txt"))), QByteArray("alpha"));
    }

    void aNewOperationClearsRedo()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QVERIFY(undo()->isRedoAvailable());
        QVERIFY(copy({url(QStringLiteral("source/b.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(!undo()->isRedoAvailable());
    }

    void redoNeverOverwritesANewItem()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QVERIFY(write(path(QStringLiteral("target/a.txt")), "newer"));

        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("target/a.txt"))), QByteArray("newer"));
        QCOMPARE(RecordingUi::errors.size(), 1);
        // A refused redo is dropped from both histories.
        QVERIFY(!undo()->isRedoAvailable());
    }

    void redoStopsWhenTheSourceIsGone()
    {
        QVERIFY(move({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QVERIFY(QFile::remove(path(QStringLiteral("source/a.txt"))));

        QVERIFY(runRedo());
        QVERIFY(!QFile::exists(path(QStringLiteral("target/a.txt"))));
        QCOMPARE(RecordingUi::errors.size(), 1);
        QVERIFY(!undo()->isRedoAvailable());
    }

    void aPartialRedoKeepsWhatItDid()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/b.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        const bool undoBefore = undo()->isUndoAvailable();
        const QString undoTextBefore = undo()->undoText();
        QVERIFY(write(path(QStringLiteral("target/b.txt")), "newer"));

        QVERIFY(runRedo());
        // The first item was copied again before the second was refused. Neither
        // history holds the partial redo, so it can't be undone from the menu.
        QCOMPARE(contents(path(QStringLiteral("target/a.txt"))), QByteArray("alpha"));
        QCOMPARE(contents(path(QStringLiteral("target/b.txt"))), QByteArray("newer"));
        QCOMPARE(RecordingUi::errors.size(), 1);
        QVERIFY(!undo()->isRedoAvailable());
        QCOMPARE(undo()->isUndoAvailable(), undoBefore);
        QCOMPARE(undo()->undoText(), undoTextBefore);
    }

    // A move that KIO performs by renaming is redone on whatever item now has
    // the original name: nothing is lost, but it isn't the item undone.
    void redoMovesWhateverNowHasTheOriginalName()
    {
        QVERIFY(QFile::link(QStringLiteral("a.txt"), path(QStringLiteral("source/link"))));
        QVERIFY(move({url(QStringLiteral("source/link"))}, url(QStringLiteral("target"))));
        QVERIFY(QFileInfo(path(QStringLiteral("target/link"))).isSymLink());
        QVERIFY(runUndo());
        QVERIFY(QFileInfo(path(QStringLiteral("source/link"))).isSymLink());
        QVERIFY(QFile::remove(path(QStringLiteral("source/link"))));
        QVERIFY(write(path(QStringLiteral("source/link")), "a regular file"));

        QVERIFY(runRedo());
        QVERIFY(RecordingUi::errors.isEmpty());
        QVERIFY(!QFileInfo(path(QStringLiteral("target/link"))).isSymLink());
        QCOMPARE(contents(path(QStringLiteral("target/link"))), QByteArray("a regular file"));
    }

    // The finding that keeps redo out of Plasma Opus: redoing a link moved
    // across file systems deletes whatever is at the link's original path,
    // without checking that it is still the link.
    void redoOfALinkMovedAcrossFileSystemsDeletesAReplacement()
    {
        QTemporaryDir other(QStringLiteral("/dev/shm/undoredotest-XXXXXX"));
        if (!other.isValid() || QStorageInfo(other.path()).device() == QStorageInfo(m_root.path()).device()) {
            QSKIP("Needs a temporary folder on another file system (/dev/shm).");
        }
        const QString link = other.filePath(QStringLiteral("link"));
        QVERIFY(QFile::link(QStringLiteral("a.txt"), link));
        QVERIFY(move({QUrl::fromLocalFile(link)}, url(QStringLiteral("target"))));
        QVERIFY(QFileInfo(path(QStringLiteral("target/link"))).isSymLink());
        QVERIFY(runUndo());
        QVERIFY(QFileInfo(link).isSymLink());
        QVERIFY(QFile::remove(link));
        QVERIFY(write(link, "a regular file"));

        QVERIFY(runRedo());
        QVERIFY(RecordingUi::errors.isEmpty());
        QVERIFY2(!QFileInfo::exists(link), "KIO now keeps the replacement: re-evaluate offering redo");
        QVERIFY(QFileInfo(path(QStringLiteral("target/link"))).isSymLink());
    }

    // Redo copies a source as it is now, not as it was; undoing the redone
    // copy still asks before deleting it.
    void redoCopiesAChangedSourceAsItIsNow()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QVERIFY(writeLater(path(QStringLiteral("source/a.txt")), "changed", 120));

        QVERIFY(runRedo());
        QCOMPARE(contents(path(QStringLiteral("target/a.txt"))), QByteArray("changed"));
        QVERIFY(RecordingUi::errors.isEmpty());
        QVERIFY(runUndo());
        QCOMPARE(RecordingUi::modifiedPrompts, 1);
    }

    void undoOfARedoneCopyStillAsksAfterAnEdit()
    {
        QVERIFY(copy({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QVERIFY(runUndo());
        QVERIFY(runRedo());
        QVERIFY(writeLater(path(QStringLiteral("target/a.txt")), "edited copy", 600));
        QVERIFY(runUndo());
        QCOMPARE(RecordingUi::modifiedPrompts, 1);
    }

    void windowOffersUndoWithoutRedo()
    {
        MainWindow window;
        QVERIFY(!window.actionCollection()->action(QStringLiteral("edit_redo")));
        QAction *undoAction = window.actionCollection()->action(QStringLiteral("edit_undo"));
        QVERIFY(undoAction);
        QCOMPARE(undoAction->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Z));

        QVERIFY(copy({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target"))));
        QTRY_VERIFY(undoAction->isEnabled());
        QSignalSpy finished(undo(), &KIO::FileUndoManager::undoJobFinished);
        undoAction->trigger();
        QVERIFY(finished.wait(15000));
        QVERIFY(!QFile::exists(path(QStringLiteral("target/a.txt"))));
        // Prompts and errors belong to the window that asked.
        QCOMPARE(undo()->uiInterface()->parentWidget(), &window);

        // A trigger with nothing left to undo does nothing; KIO would assert.
        while (undo()->isUndoAvailable()) {
            QVERIFY(runUndo());
        }
        undoAction->setEnabled(true);
        undoAction->trigger();
        QTest::qWait(50);
        QVERIFY(QFile::exists(path(QStringLiteral("source/a.txt"))));
    }
};

int main(int argc, char **argv)
{
    // The trash worker runs in its own process, so isolate it through the
    // environment rather than test mode alone.
    QTemporaryDir home;
    if (!home.isValid()) {
        return 1;
    }
    qputenv("HOME", home.path().toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toLocal8Bit());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toLocal8Bit());
    qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toLocal8Bit());
    qputenv("XDG_STATE_HOME", home.filePath(QStringLiteral("state")).toLocal8Bit());
    QApplication app(argc, argv);
    UndoRedoTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "undoredotest.moc"
