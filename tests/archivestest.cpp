// SPDX-License-Identifier: GPL-3.0-or-later

#include "archives.h"

#include <KTar>
#include <KZip>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class ArchivesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void browseUrlUsesTheArchiveWorker()
    {
        const QUrl url = Archives::browseUrl(QUrl::fromLocalFile(QStringLiteral("/data/photos.zip")), QStringLiteral("application/zip"));
        // Whichever worker the system registers for zip, such as zip or krarc.
        QVERIFY(!url.scheme().isEmpty());
        QVERIFY(url.scheme() != QStringLiteral("file"));
        QCOMPARE(url.path(), QStringLiteral("/data/photos.zip/"));
    }

    void browseUrlIsEmptyForOtherFiles()
    {
        QVERIFY(Archives::browseUrl(QUrl::fromLocalFile(QStringLiteral("/data/notes.txt")), QStringLiteral("text/plain")).isEmpty());
        QVERIFY(Archives::browseUrl(QUrl(QStringLiteral("sftp://host/a.zip")), QStringLiteral("application/zip")).isEmpty());
    }

    void baseNameDropsArchiveExtensions()
    {
        QCOMPARE(Archives::baseName(QStringLiteral("photos.tar.gz")), QStringLiteral("photos"));
        QCOMPARE(Archives::baseName(QStringLiteral("backup.2026.zip")), QStringLiteral("backup.2026"));
        QCOMPARE(Archives::baseName(QStringLiteral("README")), QStringLiteral("README"));
    }

    void integrityTestReadsArchiveEntries()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("valid.zip"));
        KZip archive(path);
        QVERIFY(archive.open(QIODevice::WriteOnly));
        QVERIFY(archive.writeFile(QStringLiteral("nested/file.txt"), QByteArray(100000, 'x')));
        QVERIFY(archive.close());

        QString error;
        QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Passed);
        QVERIFY(error.isEmpty());
    }

    void integrityTestRejectsInvalidArchive()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("invalid.zip"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("not a zip"), 9);
        file.close();

        QString error;
        QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Failed);
        QVERIFY(!error.isEmpty());
    }

    void integrityTestSupportsPasswordProtectedSevenZip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString sevenZip = QStandardPaths::findExecutable(QStringLiteral("7z"));
        if (sevenZip.isEmpty()) {
            QSKIP("7z is needed to create an encrypted test archive");
        }
        QFile input(dir.filePath(QStringLiteral("secret.txt")));
        QVERIFY(input.open(QIODevice::WriteOnly));
        QCOMPARE(input.write("protected data"), 14);
        input.close();
        const QString path = dir.filePath(QStringLiteral("protected.7z"));
        QProcess process;
        process.setWorkingDirectory(dir.path());
        process.start(sevenZip, {QStringLiteral("a"), QStringLiteral("-t7z"), QStringLiteral("-psecret"), QStringLiteral("-mhe=on"), path, input.fileName()});
        QVERIFY(process.waitForFinished());
        QCOMPARE(process.exitStatus(), QProcess::NormalExit);
        QCOMPARE(process.exitCode(), 0);

        QString error;
        const auto result = Archives::testIntegrity(path, QString(), &error);
        QVERIFY2(result == Archives::TestResult::PasswordRequired, qPrintable(error));
        QCOMPARE(Archives::testIntegrity(path, QStringLiteral("secret"), &error), Archives::TestResult::Passed);
        QCOMPARE(Archives::testIntegrity(path, QStringLiteral("wrong"), &error), Archives::TestResult::Failed);
    }

    // Formats without a dedicated checker are read entry by entry through KArchive.
    void integrityTestReadsCompressedTarArchives()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        for (const QString &name : {QStringLiteral("plain.tar"), QStringLiteral("packed.tar.gz"), QStringLiteral("packed.tar.xz")}) {
            const QString path = dir.filePath(name);
            KTar archive(path);
            QVERIFY(archive.open(QIODevice::WriteOnly));
            QVERIFY(archive.writeFile(QStringLiteral("folder/data.bin"), QByteArray(200000, 'd')));
            QVERIFY(archive.writeDir(QStringLiteral("empty")));
            QVERIFY(archive.close());
            QString error;
            QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Passed);
            QVERIFY2(error.isEmpty(), qPrintable(error));
        }
    }

    void integrityTestRejectsTruncatedTarArchives()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("cut.tar.gz"));
        KTar archive(path);
        QVERIFY(archive.open(QIODevice::WriteOnly));
        QVERIFY(archive.writeFile(QStringLiteral("data.bin"), randomBytes(300000)));
        QVERIFY(archive.close());
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.resize(file.size() / 2));
        file.close();

        QString error;
        QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Failed);
        QVERIFY(!error.isEmpty());
    }

    void integrityTestReportsUnsupportedFormatsAndBadPasswords()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("notes.rar5"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("data");
        file.close();
        QString error;
        QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Failed);
        QVERIFY(error.contains(QStringLiteral("rar5")));
        QCOMPARE(Archives::testIntegrity(path, QStringLiteral("a") + QChar::Null, &error), Archives::TestResult::Failed);
        QVERIFY(!error.isEmpty());
    }

    void extractsPasswordProtectedSevenZip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString sevenZip = QStandardPaths::findExecutable(QStringLiteral("7z"));
        if (sevenZip.isEmpty()) {
            QSKIP("7z is needed to create an encrypted test archive");
        }
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("input/nested")));
        QFile nested(dir.filePath(QStringLiteral("input/nested/file.txt")));
        QVERIFY(nested.open(QIODevice::WriteOnly));
        nested.write("protected data");
        nested.close();
        const QString path = dir.filePath(QStringLiteral("protected.7z"));
        QProcess process;
        process.setWorkingDirectory(dir.filePath(QStringLiteral("input")));
        process.start(sevenZip, {QStringLiteral("a"), QStringLiteral("-t7z"), QStringLiteral("-psecret"), path, QStringLiteral("nested")});
        QVERIFY(process.waitForFinished());
        QCOMPARE(process.exitCode(), 0);

        const QString destination = dir.filePath(QStringLiteral("out"));
        QCOMPARE(Archives::extractProtected(path, destination, QStringLiteral("secret")), QString());
        QFile extracted(dir.filePath(QStringLiteral("out/nested/file.txt")));
        QVERIFY(extracted.open(QIODevice::ReadOnly));
        QCOMPARE(extracted.readAll(), QByteArray("protected data"));
        // Extraction never merges into or overwrites an existing folder.
        QVERIFY(!Archives::extractProtected(path, destination, QStringLiteral("secret")).isEmpty());
        QVERIFY(!Archives::extractProtected(path, dir.filePath(QStringLiteral("wrong")), QStringLiteral("wrong")).isEmpty());
        QVERIFY(!Archives::extractProtected(path, QStringLiteral("relative"), QStringLiteral("secret")).isEmpty());
        QVERIFY(!Archives::extractProtected(path, dir.filePath(QStringLiteral("nul")), QStringLiteral("se") + QChar::Null).isEmpty());
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("nul"))));
    }

private:
    static QByteArray randomBytes(int size)
    {
        QByteArray bytes(size, Qt::Uninitialized);
        quint32 state = 12345;
        for (char &byte : bytes) {
            state = state * 1664525u + 1013904223u;
            byte = char(state >> 24);
        }
        return bytes;
    }
};

QTEST_GUILESS_MAIN(ArchivesTest)

#include "archivestest.moc"
