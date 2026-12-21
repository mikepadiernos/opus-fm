// SPDX-License-Identifier: GPL-3.0-or-later

#include "linkednavigation.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class LinkedNavigationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void mapsDescendantsAndRoots()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("left/sub/child")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("right/sub/child")));
        const QUrl left = QUrl::fromLocalFile(dir.filePath(QStringLiteral("left")));
        const QUrl right = QUrl::fromLocalFile(dir.filePath(QStringLiteral("right")));
        const auto mapped = LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub/child"))));
        QVERIFY2(mapped.error.isEmpty(), qPrintable(mapped.error));
        QCOMPARE(mapped.target, QUrl::fromLocalFile(dir.filePath(QStringLiteral("right/sub/child"))));
        QCOMPARE(LinkedNavigation::target(left, right, left).target, right);
    }

    void rejectsMissingRemoteAndEscapes()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("left/sub")));
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("right")));
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("outside")));
        const QUrl left = QUrl::fromLocalFile(dir.filePath(QStringLiteral("left")));
        const QUrl right = QUrl::fromLocalFile(dir.filePath(QStringLiteral("right")));
        QVERIFY(!LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub")))).error.isEmpty());
        QVERIFY(!LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.path())).error.isEmpty());
        QVERIFY(!LinkedNavigation::target(left, right, QUrl(QStringLiteral("sftp://host/folder"))).error.isEmpty());
        QVERIFY(QFile::link(dir.filePath(QStringLiteral("outside")), dir.filePath(QStringLiteral("left/link"))));
        QVERIFY(QFile::link(dir.filePath(QStringLiteral("outside")), dir.filePath(QStringLiteral("right/sub"))));
        QVERIFY(!LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/link")))).error.isEmpty());
        QVERIFY(!LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub")))).error.isEmpty());
    }

    void followsLinksInsideTheRootsAndNoticesRemovedFolders()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("left/sub")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("right/inner")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("right/sub")));
        const QUrl left = QUrl::fromLocalFile(dir.filePath(QStringLiteral("left")));
        const QUrl right = QUrl::fromLocalFile(dir.filePath(QStringLiteral("right")));

        // A link that stays inside the root maps by the path it was opened through.
        QVERIFY(QFile::link(dir.filePath(QStringLiteral("left/sub")), dir.filePath(QStringLiteral("left/inner"))));
        const auto inner = LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/inner"))));
        QVERIFY2(inner.error.isEmpty(), qPrintable(inner.error));
        QCOMPARE(inner.target, QUrl::fromLocalFile(dir.filePath(QStringLiteral("right/inner"))));

        // A matching folder removed after linking is reported, not followed.
        QVERIFY(LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub")))).error.isEmpty());
        QVERIFY(QDir(dir.filePath(QStringLiteral("right/sub"))).removeRecursively());
        const auto removed = LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub"))));
        QVERIFY(!removed.error.isEmpty());
        QVERIFY(removed.target.isEmpty());

        // So is a root removed after linking.
        QVERIFY(QDir(dir.filePath(QStringLiteral("right"))).removeRecursively());
        QVERIFY(!LinkedNavigation::target(left, right, QUrl::fromLocalFile(dir.filePath(QStringLiteral("left/sub")))).error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(LinkedNavigationTest)
#include "linkednavigationtest.moc"
