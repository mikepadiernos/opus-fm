// SPDX-License-Identifier: GPL-3.0-or-later

// A view that joins another view's listing of the same folder can get some
// items from KIO twice (#1236); the view lists the folder again so that each
// item shows once.

#include "folderview.h"

#include <KDirLister>

#include <QAbstractItemView>
#include <QDir>
#include <QFile>
#include <QItemSelectionModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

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
            first.setUrl(folder);
            if (round % 2) {
                // Join once some items have arrived, as a second tab opening the same folder does.
                QTRY_VERIFY(first.itemCount() > 0 || !first.isLoading());
            }
            second.setUrl(folder);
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
