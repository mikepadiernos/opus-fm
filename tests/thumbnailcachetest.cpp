// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnailcache.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{
void writeFile(const QString &path, int size)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(size, 'x')), qint64(size));
}
}

class ThumbnailCacheTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void pathIsTheSharedCache()
    {
        QCOMPARE(ThumbnailCache::path(), QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + u"/thumbnails"_s);
    }

    void missingAndEmptyFoldersAreEmpty()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QCOMPARE(ThumbnailCache::measure(dir.filePath(u"missing"_s)).files, 0);
        QCOMPARE(ThumbnailCache::measure(dir.path()).bytes, 0);
        QCOMPARE(ThumbnailCache::measure({}).files, 0);
        const ThumbnailCache::Cleared cleared = ThumbnailCache::clear(dir.filePath(u"missing"_s));
        QCOMPARE(cleared.files, 0);
        QCOMPARE(cleared.failed, 0);
        QVERIFY(QDir(dir.path()).exists());
    }

    void measuresAndClearsEverySizeKeepingTheFolders()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDir root(dir.path());
        for (const QString &sub : {u"normal"_s, u"large"_s, u"x-large"_s, u"fail/gnome-thumbnail-factory"_s}) {
            QVERIFY(root.mkpath(sub));
        }
        writeFile(dir.filePath(u"normal/a.png"_s), 100);
        writeFile(dir.filePath(u"normal/.hidden.png"_s), 20);
        writeFile(dir.filePath(u"large/b.png"_s), 300);
        writeFile(dir.filePath(u"fail/gnome-thumbnail-factory/c.png"_s), 5);

        const ThumbnailCache::Usage usage = ThumbnailCache::measure(dir.path());
        QCOMPARE(usage.files, 4);
        QCOMPARE(usage.bytes, 425);

        const ThumbnailCache::Cleared cleared = ThumbnailCache::clear(dir.path());
        QCOMPARE(cleared.files, 4);
        QCOMPARE(cleared.bytes, 425);
        QCOMPARE(cleared.failed, 0);
        QCOMPARE(ThumbnailCache::measure(dir.path()).files, 0);
        // Applications writing thumbnails expect the size folders to exist.
        for (const QString &sub : {u"normal"_s, u"large"_s, u"x-large"_s, u"fail/gnome-thumbnail-factory"_s}) {
            QVERIFY2(root.exists(sub), qPrintable(sub));
        }
    }

    void symbolicLinksAreRemovedNotFollowed()
    {
        QTemporaryDir outside;
        QTemporaryDir dir;
        QVERIFY(outside.isValid() && dir.isValid());
        writeFile(outside.filePath(u"keep.png"_s), 50);
        QVERIFY(QDir(dir.path()).mkpath(u"normal"_s));
        QVERIFY(QFile::link(outside.path(), dir.filePath(u"normal/folder-link"_s)));
        QVERIFY(QFile::link(outside.filePath(u"keep.png"_s), dir.filePath(u"normal/file-link.png"_s)));

        const ThumbnailCache::Usage usage = ThumbnailCache::measure(dir.path());
        QCOMPARE(usage.files, 2);
        QCOMPARE(usage.bytes, 0);

        QCOMPARE(ThumbnailCache::clear(dir.path()).files, 2);
        QVERIFY(QFile::exists(outside.filePath(u"keep.png"_s)));
        QVERIFY(!QFileInfo(dir.filePath(u"normal/folder-link"_s)).isSymLink());
        QVERIFY(!QFileInfo(dir.filePath(u"normal/file-link.png"_s)).isSymLink());
    }

    void filesThatCantBeRemovedAreCounted()
    {
        if (::geteuid() == 0) {
            QSKIP("root can remove files from read-only folders");
        }
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"normal"_s));
        QVERIFY(QDir(dir.path()).mkpath(u"large"_s));
        writeFile(dir.filePath(u"normal/a.png"_s), 10);
        writeFile(dir.filePath(u"large/b.png"_s), 30);
        const QByteArray locked = QFile::encodeName(dir.filePath(u"normal"_s));
        QVERIFY(::chmod(locked.constData(), 0555) == 0);
        const ThumbnailCache::Cleared cleared = ThumbnailCache::clear(dir.path());
        ::chmod(locked.constData(), 0755);
        QCOMPARE(cleared.files, 1);
        QCOMPARE(cleared.bytes, 30);
        QCOMPARE(cleared.failed, 1);
    }
};

QTEST_GUILESS_MAIN(ThumbnailCacheTest)

#include "thumbnailcachetest.moc"
