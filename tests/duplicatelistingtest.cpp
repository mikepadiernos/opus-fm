// SPDX-License-Identifier: GPL-3.0-or-later

// A view that joins another view's listing of the same folder can get some
// items from KIO twice (#1236); the view lists the folder again so that each
// item shows once.

#include "foldertree.h"
#include "folderview.h"
#include "yazicolumns.h"

#include <KDirLister>

#include <QAbstractItemView>
#include <QDir>
#include <QFile>
#include <QItemSelectionModel>
#include <QListView>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

using namespace Qt::StringLiterals;

namespace
{
bool makeFiles(const QString &folder, int count)
{
    if (!QDir().mkpath(folder)) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        QFile file(QDir(folder).filePath(u"file-%1.txt"_s.arg(i, 5, 10, QLatin1Char('0'))));
        if (!file.open(QIODevice::WriteOnly)) {
            return false;
        }
    }
    return true;
}

bool makeFolders(const QString &parent, int count)
{
    for (int i = 0; i < count; ++i) {
        if (!QDir().mkpath(QDir(parent).filePath(u"folder-%1"_s.arg(i)))) {
            return false;
        }
    }
    return true;
}

QStringList selectedNames(const FolderView &view)
{
    QStringList names;
    const KFileItemList items = view.selectedItems();
    for (const KFileItem &item : items) {
        names.append(item.name());
    }
    names.sort();
    return names;
}
}

class DuplicateListingTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void listsAgainWhenItemsArriveTwice()
    {
        QTemporaryDir dir;
        QVERIFY(makeFiles(dir.path(), 5));
        const QUrl folder = QUrl::fromLocalFile(dir.path());
        FolderView view;
        view.resize(500, 400);
        view.show();
        view.setUrl(folder);
        QTRY_VERIFY(!view.isLoading());
        QTRY_COMPARE(view.itemCount(), 5);
        view.selectUrls({QUrl::fromLocalFile(dir.filePath(u"file-00002.txt"_s))});
        QCOMPARE(selectedNames(view), QStringList{u"file-00002.txt"_s});

        // As KIO does for a view that joined another listing: the items again, after the listing.
        auto *lister = view.findChild<KDirLister *>();
        QVERIFY(lister);
        Q_EMIT lister->itemsAdded(folder, lister->items());
        QCOMPARE(view.itemCount(), 10);
        QTRY_COMPARE(view.itemCount(), 5);
        QTRY_VERIFY(!view.isLoading());
        QCOMPARE(selectedNames(view), QStringList{u"file-00002.txt"_s});

        // Reloading starts a new listing, which is checked again.
        view.reload();
        QTRY_VERIFY(!view.isLoading());
        QTRY_COMPARE(view.itemCount(), 5);
        Q_EMIT lister->itemsAdded(folder, lister->items());
        QTRY_COMPARE(view.itemCount(), 5);
    }

    void leavesLaterChangesAlone()
    {
        QTemporaryDir dir;
        QVERIFY(makeFiles(dir.path(), 3));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(dir.path()));
        QTRY_VERIFY(!view.isLoading());
        QTRY_COMPARE(view.itemCount(), 3);
        // An item reported afterwards, such as a new file, is just added.
        auto *lister = view.findChild<KDirLister *>();
        Q_EMIT lister->itemsAdded(QUrl::fromLocalFile(dir.path()), {KFileItem(QUrl::fromLocalFile(dir.filePath(u"new.txt"_s)))});
        QCOMPARE(view.itemCount(), 4);
        QTest::qWait(100);
        QCOMPARE(view.itemCount(), 4);
        QVERIFY(!view.isLoading());
    }

    void folderTreeListsAgainWhenFoldersArriveTwice()
    {
        QTemporaryDir dir;
        QVERIFY(makeFolders(dir.path(), 4));
        const QUrl root = QUrl::fromLocalFile(dir.path());
        FolderTree tree({root});
        tree.show();
        auto *view = tree.findChild<QTreeView *>();
        QVERIFY(view);
        QTRY_COMPARE(view->model()->rowCount(), 1);
        tree.reveal(QUrl::fromLocalFile(dir.filePath(u"folder-2"_s)));
        const auto children = [view] {
            return view->model()->rowCount(view->model()->index(0, 0));
        };
        QTRY_COMPARE(children(), 4);
        auto *lister = tree.findChild<KDirLister *>();
        QVERIFY(lister);
        QTRY_VERIFY(lister->isFinished());

        Q_EMIT lister->itemsAdded(root, lister->itemsForDir(root));
        QCOMPARE(children(), 8);
        QTRY_COMPARE(children(), 4);
        QTest::qWait(50);
        QCOMPARE(children(), 4);
        // The tree stays expanded, with the revealed folder selected.
        QTRY_VERIFY(view->isExpanded(view->model()->index(0, 0)));
        QTRY_COMPARE(view->currentIndex().data().toString(), u"folder-2"_s);
    }

    void yaziParentColumnListsAgainWhenItemsArriveTwice()
    {
        QTemporaryDir dir;
        QVERIFY(makeFolders(dir.path(), 3));
        const QUrl parent = QUrl::fromLocalFile(dir.path());
        YaziColumns columns;
        columns.setUrl(QUrl::fromLocalFile(dir.filePath(u"folder-1"_s)));
        auto *column = columns.findChild<QListView *>(u"yaziParentColumn"_s);
        QVERIFY(column);
        QTRY_COMPARE(column->model()->rowCount(), 3);
        KDirLister *lister = nullptr;
        const QList<KDirLister *> listers = columns.findChildren<KDirLister *>();
        for (KDirLister *candidate : listers) {
            if (candidate->url().adjusted(QUrl::StripTrailingSlash) == parent.adjusted(QUrl::StripTrailingSlash)) {
                lister = candidate;
            }
        }
        QVERIFY(lister);
        QTRY_VERIFY(lister->isFinished());

        Q_EMIT lister->itemsAdded(parent, lister->items());
        QCOMPARE(column->model()->rowCount(), 6);
        QTRY_COMPARE(column->model()->rowCount(), 3);
    }

    void viewsListingAFolderTogetherShowEachItemOnce()
    {
        // The race depends on when KIO's items arrive, so several fresh folders are listed.
        constexpr int files = 1500;
        QTemporaryDir dir;
        for (int round = 0; round < 6; ++round) {
            const QString path = dir.filePath(u"round-%1"_s.arg(round));
            QVERIFY(makeFiles(path, files));
            const QUrl folder = QUrl::fromLocalFile(path);
            FolderView first;
            FolderView second;
            if (round % 2) {
                // Join while the first view is still listing, right after its first items, which always
                // makes KIO send the joining lister a batch twice.
                connect(
                    first.findChild<KDirLister *>(),
                    &KDirLister::itemsAdded,
                    &second,
                    [&second, folder] {
                        second.setUrl(folder);
                    },
                    Qt::SingleShotConnection);
                first.setUrl(folder);
            } else {
                first.setUrl(folder);
                second.setUrl(folder);
            }
            QTRY_VERIFY_WITH_TIMEOUT(!first.isLoading() && !second.isLoading(), 30000);
            QTRY_COMPARE_WITH_TIMEOUT(first.itemCount(), files, 10000);
            QTRY_COMPARE_WITH_TIMEOUT(second.itemCount(), files, 10000);
            QTest::qWait(50);
            QCOMPARE(first.itemCount(), files);
            QCOMPARE(second.itemCount(), files);
        }
    }
};

QTEST_MAIN(DuplicateListingTest)
#include "duplicatelistingtest.moc"
