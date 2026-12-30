// SPDX-License-Identifier: GPL-3.0-or-later

#include "temporaryartifacts.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>

class TemporaryArtifactsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void foldersAreNamedForTheirPurpose()
    {
        const QString pattern = TemporaryArtifacts::folderTemplate(QStringLiteral("mail"));
        QCOMPARE(pattern, QDir::temp().filePath(QStringLiteral("opus-file-manager-mail-XXXXXX")));
        QString path;
        {
            QTemporaryDir folder(pattern);
            QVERIFY(folder.isValid());
            path = folder.path();
            QVERIFY(QFileInfo(path).fileName().startsWith(QLatin1String("opus-file-manager-mail-")));
            QCOMPARE(QFileInfo(path).absolutePath(), QDir::temp().absolutePath());
        }
        // The owner removes what it staged.
        QVERIFY(!QFileInfo::exists(path));
    }

    void filesKeepASafeSuffix_data()
    {
        QTest::addColumn<QString>("suffix");
        QTest::addColumn<QString>("expected");

        QTest::newRow("plain") << QStringLiteral("pdf") << QStringLiteral("pdf");
        QTest::newRow("digits") << QStringLiteral("mp3") << QStringLiteral("mp3");
        QTest::newRow("twelve") << QStringLiteral("abcdefghijkl") << QStringLiteral("abcdefghijkl");
        QTest::newRow("empty") << QString() << QStringLiteral("tmp");
        QTest::newRow("too long") << QStringLiteral("abcdefghijklm") << QStringLiteral("tmp");
        QTest::newRow("path") << QStringLiteral("x/../y") << QStringLiteral("tmp");
        QTest::newRow("dot") << QStringLiteral("tar.gz") << QStringLiteral("tmp");
        QTest::newRow("space") << QStringLiteral("a b") << QStringLiteral("tmp");
    }

    void filesKeepASafeSuffix()
    {
        QFETCH(QString, suffix);
        QFETCH(QString, expected);
        const QString pattern = TemporaryArtifacts::fileTemplate(QStringLiteral("preview"), suffix);
        QCOMPARE(pattern, QDir::temp().filePath(QStringLiteral("opus-file-manager-preview-XXXXXX.") + expected));
        QTemporaryFile file(pattern);
        QVERIFY(file.open());
        QCOMPARE(QFileInfo(file.fileName()).suffix(), expected);
        QCOMPARE(QFileInfo(file.fileName()).absolutePath(), QDir::temp().absolutePath());
    }
};

QTEST_GUILESS_MAIN(TemporaryArtifactsTest)
#include "temporaryartifactstest.moc"
