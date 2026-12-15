// SPDX-License-Identifier: GPL-3.0-or-later

#include "newfolderdrop.h"

#include <QTest>

class NewFolderDropTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void acceptsOrdinaryNames()
    {
        QVERIFY(NewFolderDrop::nameError(QStringLiteral("Bundle")).isEmpty());
        QVERIFY(NewFolderDrop::nameError(QStringLiteral(".config")).isEmpty());
        QVERIFY(NewFolderDrop::nameError(QStringLiteral("  Photos 2026 ")).isEmpty());
        QCOMPARE(NewFolderDrop::folderName(QStringLiteral("  Photos 2026 ")), QStringLiteral("Photos 2026"));
    }

    void refusesUnusableNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("empty") << QString();
        QTest::newRow("spaces") << QStringLiteral("   ");
        QTest::newRow("dot") << QStringLiteral(".");
        QTest::newRow("dot dot") << QStringLiteral(" .. ");
        QTest::newRow("slash") << QStringLiteral("a/b");
        QTest::newRow("null") << QStringLiteral("a") + QChar::Null;
    }

    void refusesUnusableNames()
    {
        QFETCH(QString, name);
        QVERIFY(!NewFolderDrop::nameError(name).isEmpty());
    }

    void refusesMovingAFolderIntoItself()
    {
        const QUrl destination = QUrl::fromLocalFile(QStringLiteral("/data/a/inner"));
        QVERIFY(NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/a/inner/file.txt"))}, destination));
        QVERIFY(NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/b"))}, destination));
        QVERIFY(NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/a/inner2"))}, destination));
        QVERIFY(!NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/a"))}, destination));
        QVERIFY(
            !NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/b")), QUrl::fromLocalFile(QStringLiteral("/data/a/inner/"))}, destination));
        QVERIFY(!NewFolderDrop::canMoveInto({}, destination));
        QVERIFY(!NewFolderDrop::canMoveInto({QUrl::fromLocalFile(QStringLiteral("/data/b"))}, QUrl()));
    }

    void buildsTheFolderUrl()
    {
        QCOMPARE(NewFolderDrop::folderUrl(QUrl::fromLocalFile(QStringLiteral("/data/a/")), QStringLiteral(" Bundle ")),
                 QUrl::fromLocalFile(QStringLiteral("/data/a/Bundle")));
        QCOMPARE(NewFolderDrop::folderUrl(QUrl::fromLocalFile(QStringLiteral("/")), QStringLiteral("Bundle")), QUrl::fromLocalFile(QStringLiteral("/Bundle")));
        QCOMPARE(NewFolderDrop::folderUrl(QUrl(QStringLiteral("sftp://host/home/me")), QStringLiteral("Bundle")),
                 QUrl(QStringLiteral("sftp://host/home/me/Bundle")));
    }
};

QTEST_GUILESS_MAIN(NewFolderDropTest)
#include "newfolderdroptest.moc"
