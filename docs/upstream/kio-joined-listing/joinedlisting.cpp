// SPDX-FileCopyrightText: 2026 Plasma Opus contributors
// SPDX-License-Identifier: LGPL-2.0-or-later

// A KCoreDirLister that opens a folder another lister is still listing
// receives some items twice: the batches that arrive between joining and its
// CachedItemsJob running reach it both live, from slotEntries(), and from the
// cache, in emitItemsFromCache().

#include <KCoreDirLister>
#include <KFileItem>

#include <QDir>
#include <QFile>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

class JoinedListingTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void joiningListerGetsEachItemOnce()
    {
        // Large enough that the file worker sends the entries in several batches.
        constexpr int files = 1500;
        QTemporaryDir dir;
        for (int i = 0; i < files; ++i) {
            QFile file(dir.filePath(QStringLiteral("file-%1").arg(i)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const QUrl folder = QUrl::fromLocalFile(dir.path());

        KCoreDirLister first;
        KCoreDirLister second;
        QList<QUrl> received;
        connect(&second, &KCoreDirLister::itemsAdded, this, [&received](const QUrl &, const KFileItemList &items) {
            for (const KFileItem &item : items) {
                received.append(item.url());
            }
        });
        // The second lister joins while the first is still listing, right after its first batch,
        // as a second view opening the same folder does.
        connect(
            &first,
            &KCoreDirLister::itemsAdded,
            this,
            [&second, folder] {
                second.openUrl(folder);
            },
            Qt::SingleShotConnection);
        first.openUrl(folder);
        QTRY_VERIFY_WITH_TIMEOUT(first.isFinished() && second.isFinished() && !second.url().isEmpty(), 30000);
        QTest::qWait(200);

        const QSet<QUrl> distinct(received.cbegin(), received.cend());
        QCOMPARE(distinct.size(), files);
        // Fails: received.size() is 1701 with KIO 6.33, the second batch of 201 items arrives twice.
        QCOMPARE(received.size(), files);
    }
};

QTEST_GUILESS_MAIN(JoinedListingTest)
#include "joinedlisting.moc"
