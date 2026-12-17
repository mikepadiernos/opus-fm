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

#include <archive.h>
#include <archive_entry.h>

#include <memory>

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
        // A wrong password stops part way; the folder it started is removed.
        QVERIFY(!Archives::extractProtected(path, dir.filePath(QStringLiteral("wrong")), QStringLiteral("wrong")).isEmpty());
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("wrong"))));
        QVERIFY(!Archives::extractProtected(path, QStringLiteral("relative"), QStringLiteral("secret")).isEmpty());
        QVERIFY(!Archives::extractProtected(path, dir.filePath(QStringLiteral("nul")), QStringLiteral("se") + QChar::Null).isEmpty());
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("nul"))));
    }

    // Archives can name paths outside the destination, links and special files;
    // extraction refuses them without writing outside the folder it creates.
    void refusesUnsafeEntries_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("type");
        QTest::addColumn<QString>("link");
        QTest::newRow("parent") << QStringLiteral("../escape.txt") << int(AE_IFREG) << QString();
        QTest::newRow("nested parent") << QStringLiteral("inner/../../escape.txt") << int(AE_IFREG) << QString();
        QTest::newRow("absolute") << QStringLiteral("/tmp/opus-absolute-escape.txt") << int(AE_IFREG) << QString();
        QTest::newRow("backslash") << QStringLiteral("..\\escape.txt") << int(AE_IFREG) << QString();
        QTest::newRow("symbolic link") << QStringLiteral("link") << int(AE_IFLNK) << QStringLiteral("/etc/passwd");
        QTest::newRow("relative link") << QStringLiteral("link") << int(AE_IFLNK) << QStringLiteral("../escape.txt");
        QTest::newRow("hard link") << QStringLiteral("hard") << int(AE_IFREG) << QStringLiteral("safe.txt");
        QTest::newRow("fifo") << QStringLiteral("pipe") << int(AE_IFIFO) << QString();
    }

    void refusesUnsafeEntries()
    {
        QFETCH(QString, name);
        QFETCH(int, type);
        QFETCH(QString, link);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("work/inner")));
        const QString path = dir.filePath(QStringLiteral("work/hostile.tar"));
        // A safe entry first, so a partial folder would be left without cleanup.
        QVERIFY(writeTar(path, {{QStringLiteral("safe.txt"), AE_IFREG, QString()}, {name, type, link}}));

        const QString destination = dir.filePath(QStringLiteral("work/out"));
        const QString error = Archives::extractProtected(path, destination, QStringLiteral("unused"));
        QVERIFY2(error.contains(QStringLiteral("Unsafe or unsupported archive entry")), qPrintable(error));
        QVERIFY(!QFileInfo::exists(destination));
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("work/escape.txt"))));
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("escape.txt"))));
        QVERIFY(!QFileInfo::exists(QStringLiteral("/tmp/opus-absolute-escape.txt")));
    }

    void keepsExistingDestinations()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("plain.tar"));
        QVERIFY(writeTar(path, {{QStringLiteral("safe.txt"), AE_IFREG, QString()}}));
        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("existing")));
        QFile kept(dir.filePath(QStringLiteral("existing/kept.txt")));
        QVERIFY(kept.open(QIODevice::WriteOnly));
        kept.close();
        QVERIFY(!Archives::extractProtected(path, dir.filePath(QStringLiteral("existing")), QStringLiteral("unused")).isEmpty());
        QVERIFY(QFileInfo::exists(kept.fileName()));
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("existing/safe.txt"))));

        QCOMPARE(Archives::extractProtected(path, dir.filePath(QStringLiteral("new")), QStringLiteral("unused")), QString());
        QVERIFY(QFileInfo(dir.filePath(QStringLiteral("new/safe.txt"))).isFile());
    }

private:
    struct TarEntry {
        QString name;
        int type;
        QString link;
    };

    // Written with libarchive, which keeps names and link targets as given.
    static bool writeTar(const QString &path, const QList<TarEntry> &entries)
    {
        using WritePtr = std::unique_ptr<archive, decltype(&archive_write_free)>;
        WritePtr writer(archive_write_new(), archive_write_free);
        const QByteArray file = QFile::encodeName(path);
        if (!writer || archive_write_set_format_pax_restricted(writer.get()) != ARCHIVE_OK
            || archive_write_open_filename(writer.get(), file.constData()) != ARCHIVE_OK) {
            return false;
        }
        const QByteArray data("data");
        for (const TarEntry &item : entries) {
            std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(archive_entry_new(), archive_entry_free);
            const QByteArray name = item.name.toUtf8();
            const QByteArray link = item.link.toUtf8();
            archive_entry_set_pathname(entry.get(), name.constData());
            archive_entry_set_filetype(entry.get(), item.type);
            archive_entry_set_perm(entry.get(), 0644);
            const bool hardLink = item.type == AE_IFREG && !item.link.isEmpty();
            if (item.type == AE_IFLNK) {
                archive_entry_set_symlink(entry.get(), link.constData());
            } else if (hardLink) {
                archive_entry_set_hardlink(entry.get(), link.constData());
            }
            const bool hasData = item.type == AE_IFREG && !hardLink;
            archive_entry_set_size(entry.get(), hasData ? data.size() : 0);
            if (archive_write_header(writer.get(), entry.get()) != ARCHIVE_OK
                || (hasData && archive_write_data(writer.get(), data.constData(), size_t(data.size())) != data.size())) {
                return false;
            }
        }
        return archive_write_close(writer.get()) == ARCHIVE_OK;
    }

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
