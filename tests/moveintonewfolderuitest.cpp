// SPDX-License-Identifier: GPL-3.0-or-later

#include "fileoperations.h"
#include "settings.h"

#include <KIO/FileUndoManager>

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDropEvent>
#include <QFile>
#include <QInputDialog>
#include <QMenu>
#include <QMimeData>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

class MoveIntoNewFolderUiTest : public QObject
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

    static QMenu *visibleMenu()
    {
        const QList<QWidget *> widgets = QApplication::topLevelWidgets();
        for (QWidget *widget : widgets) {
            if (auto *menu = qobject_cast<QMenu *>(widget); menu && menu->isVisible()) {
                return menu;
            }
        }
        return nullptr;
    }

    static QAction *actionNamed(QMenu *menu, const QString &text)
    {
        const QList<QAction *> actions = menu->actions();
        for (QAction *action : actions) {
            if (action->text().remove(QLatin1Char('&')).startsWith(text)) {
                return action;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
    }

    void init()
    {
        QDir(m_root.path()).removeRecursively();
        QVERIFY(QDir().mkpath(path(QStringLiteral("source"))));
        QVERIFY(QDir().mkpath(path(QStringLiteral("target/inner"))));
        for (const QString &name : {QStringLiteral("source/a.txt"), QStringLiteral("source/b.txt")}) {
            QFile file(path(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
    }

    void createsTheFolderMovesTheItemsAndRecordsBothSteps()
    {
        QString error;
        QVERIFY(FileOperations::moveIntoNewFolder({url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/b.txt"))},
                                                  url(QStringLiteral("target")),
                                                  QStringLiteral(" Bundle "),
                                                  error,
                                                  nullptr));
        QVERIFY(error.isEmpty());
        QTRY_VERIFY(QFile::exists(path(QStringLiteral("target/Bundle/a.txt"))) && QFile::exists(path(QStringLiteral("target/Bundle/b.txt"))));
        QTRY_VERIFY(!QFile::exists(path(QStringLiteral("source/a.txt"))));

        // Undo the move first, then the new folder. Each undo finishes before
        // the next starts, or removing the folder could fail and show an error.
        // The files arrive before the move job finishes and records its undo
        // step, and undo is already available for the new folder, so wait for
        // the move to be the step undo would revert.
        KIO::FileUndoManager *undo = KIO::FileUndoManager::self();
        QSignalSpy finished(undo, &KIO::FileUndoManager::undoJobFinished);
        QTRY_COMPARE(undo->undoText(), QStringLiteral("Und&o: Move"));
        undo->undo();
        QVERIFY(finished.wait());
        QVERIFY(QFile::exists(path(QStringLiteral("source/a.txt"))) && QFile::exists(path(QStringLiteral("source/b.txt"))));
        QVERIFY(QFileInfo(path(QStringLiteral("target/Bundle"))).isDir());
        QTRY_VERIFY(undo->isUndoAvailable());
        undo->undo();
        QVERIFY(finished.wait());
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/Bundle"))));
    }

    void neverUsesAnExistingFolder()
    {
        QVERIFY(QDir().mkpath(path(QStringLiteral("target/Bundle"))));
        QString error;
        QVERIFY(
            !FileOperations::moveIntoNewFolder({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target")), QStringLiteral("Bundle"), error, nullptr));
        QVERIFY(error.contains(QStringLiteral("Bundle")));
        QTest::qWait(100);
        QVERIFY(QFile::exists(path(QStringLiteral("source/a.txt"))));
        QVERIFY(QDir(path(QStringLiteral("target/Bundle"))).isEmpty());
    }

    void refusesUnusableNamesAndFoldersMovedIntoThemselves()
    {
        QString error;
        QVERIFY(
            !FileOperations::moveIntoNewFolder({url(QStringLiteral("source/a.txt"))}, url(QStringLiteral("target")), QStringLiteral("a/b"), error, nullptr));
        QVERIFY(!error.isEmpty());
        QVERIFY(
            !FileOperations::moveIntoNewFolder({url(QStringLiteral("target"))}, url(QStringLiteral("target/inner")), QStringLiteral("Bundle"), error, nullptr));
        QVERIFY(!error.isEmpty());
        QTest::qWait(100);
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/a"))));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("target/inner/Bundle"))));
    }

    void dropMenuOffersMoveIntoNewFolder()
    {
        const auto restore = qScopeGuard([] {
            Settings::setDropAction(Settings::EnumDropAction::Ask);
        });
        Settings::setDropAction(Settings::EnumDropAction::Ask);
        QWidget window;
        window.resize(300, 200);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QMimeData mime;
        mime.setUrls({url(QStringLiteral("source/a.txt")), url(QStringLiteral("source/b.txt"))});
        const QDropEvent event(QPointF(20, 20), Qt::CopyAction | Qt::MoveAction | Qt::LinkAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QVERIFY(FileOperations::drop(&event, url(QStringLiteral("target")), &window));

        QMenu *menu = nullptr;
        QTRY_VERIFY((menu = visibleMenu()));
        QVERIFY2(actionNamed(menu, QStringLiteral("Move Here")), "KIO's own actions stay in the menu");
        int newFolderEntries = 0;
        const QList<QAction *> entries = menu->actions();
        for (QAction *entry : entries) {
            newFolderEntries += entry->isVisible() && entry->text().contains(QStringLiteral("New Folder"), Qt::CaseInsensitive);
        }
        QCOMPARE(newFolderEntries, 1);
        QAction *action = actionNamed(menu, QStringLiteral("Move into New Folder"));
        QVERIFY(action);
        QVERIFY(action->isEnabled());

        // Answer the name dialog that opens once the menu has closed.
        QTimer answer;
        connect(&answer, &QTimer::timeout, this, [&answer] {
            if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                answer.stop();
                dialog->setTextValue(QStringLiteral("Bundle"));
                dialog->accept();
            }
        });
        answer.start(20);
        QTest::mouseClick(menu, Qt::LeftButton, {}, menu->actionGeometry(action).center());
        QTRY_VERIFY(QFile::exists(path(QStringLiteral("target/Bundle/a.txt"))) && QFile::exists(path(QStringLiteral("target/Bundle/b.txt"))));
        QVERIFY(!answer.isActive());
    }

    void dropMenuDisablesMovingAFolderIntoItself()
    {
        QWidget window;
        window.resize(300, 200);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QMimeData mime;
        mime.setUrls({url(QStringLiteral("target"))});
        const QDropEvent event(QPointF(20, 20), Qt::CopyAction | Qt::MoveAction | Qt::LinkAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QVERIFY(FileOperations::drop(&event, url(QStringLiteral("target/inner")), &window));

        QMenu *menu = nullptr;
        QTRY_VERIFY((menu = visibleMenu()));
        QAction *action = actionNamed(menu, QStringLiteral("Move into New Folder"));
        QVERIFY(action);
        QVERIFY(!action->isEnabled());
        menu->hide();
    }
};

QTEST_MAIN(MoveIntoNewFolderUiTest)
#include "moveintonewfolderuitest.moc"
