// SPDX-License-Identifier: GPL-3.0-or-later

#include "compressedfile.h"
#include "archives.h"

#include <KCompressionDevice>
#include <KIO/CopyJob>
#include <KIO/ListJob>
#include <KIO/StatJob>
#include <KIO/StoredTransferJob>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <archive.h>
#include <archive_entry.h>

#include <optional>

using namespace Qt::StringLiterals;

class CompressedFileTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QString write(const QString &name, KCompressionDevice::CompressionType type, const QByteArray &content)
    {
        const QString path = m_root.filePath(name);
        KCompressionDevice device(path, type);
        if (!device.open(QIODevice::WriteOnly) || device.write(content) != content.size()) {
            return {};
        }
        device.close();
        return path;
    }

    /// Compresses @p content into @p name with a libarchive filter, for compressions KCompressionDevice can't write.
    QString writeRaw(const QString &name, int filter, const QByteArray &content)
    {
        const QString path = m_root.filePath(name);
        archive *writer = archive_write_new();
        archive_write_set_format_raw(writer);
        const int added = filter == ARCHIVE_FILTER_COMPRESS ? archive_write_add_filter_compress(writer) : archive_write_add_filter_lzma(writer);
        bool ok = added == ARCHIVE_OK && archive_write_open_filename(writer, QFile::encodeName(path).constData()) == ARCHIVE_OK;
        archive_entry *entry = archive_entry_new();
        archive_entry_set_pathname(entry, "data");
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_size(entry, content.size());
        ok = ok && archive_write_header(writer, entry) == ARCHIVE_OK;
        ok = ok && (content.isEmpty() || archive_write_data(writer, content.constData(), size_t(content.size())) == la_ssize_t(content.size()));
        archive_entry_free(entry);
        ok = archive_write_close(writer) == ARCHIVE_OK && ok;
        archive_write_free(writer);
        return ok ? path : QString();
    }

    static QString mimeOf(const QString &path)
    {
        return QMimeDatabase().mimeTypeForFile(path).name();
    }

private Q_SLOTS:
    void initTestCase()
    {
        // KIO runs workers in threads of this process by default. A worker
        // can still be finishing a failed copy when the last test returns,
        // and the process then crashed while exiting. Separate worker
        // processes can't outlive the test this way. KIO reads this once,
        // before its first job.
        qputenv("KIO_ENABLE_WORKER_THREADS", "0");
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
    }

    void recognizesSingleCompressedFiles()
    {
        QVERIFY(CompressedFile::isSingleCompressed(u"application/gzip"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-gzip"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-bzip2"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-bzip"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-xz"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/zstd"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-lzip"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-lzma"_s));
        QVERIFY(CompressedFile::isSingleCompressed(u"application/x-compress"_s));
        // Subclasses of gzip keep their own handling.
        QVERIFY(!CompressedFile::isSingleCompressed(u"image/svg+xml-compressed"_s));
        QVERIFY(!CompressedFile::isSingleCompressed(u"application/x-compressed-tar"_s));
        QVERIFY(!CompressedFile::isSingleCompressed(u"application/zip"_s));
        QVERIFY(!CompressedFile::isSingleCompressed(u"text/plain"_s));
    }

    void namesTheInnerFile()
    {
        QCOMPARE(CompressedFile::innerName(u"dump.sql.gz"_s), u"dump.sql"_s);
        QCOMPARE(CompressedFile::innerName(u"notes.TXT.XZ"_s), u"notes.TXT"_s);
        QCOMPARE(CompressedFile::innerName(u"log.bz2"_s), u"log"_s);
        QCOMPARE(CompressedFile::innerName(u"data.zst"_s), u"data"_s);
        QCOMPARE(CompressedFile::innerName(u"data.lz"_s), u"data"_s);
        QCOMPARE(CompressedFile::innerName(u"data.lzma"_s), u"data"_s);
        QCOMPARE(CompressedFile::innerName(u"core.Z"_s), u"core"_s);
        // Pack's .z isn't compress's .Z.
        QCOMPARE(CompressedFile::innerName(u"core.z"_s), u"core.z"_s);
        QCOMPARE(CompressedFile::innerName(u"blob"_s), u"blob"_s);
        QCOMPARE(CompressedFile::innerName(u".gz"_s), u".gz"_s);
    }

    void buildsUrls()
    {
        QCOMPARE(CompressedFile::browseUrl(u"/tmp/a b/dump.sql.gz"_s).toString(), u"opus-compressed:/tmp/a b/dump.sql.gz/"_s);
        QCOMPARE(CompressedFile::innerUrl(u"/tmp/a b/dump.sql.gz"_s).path(), u"/tmp/a b/dump.sql.gz/dump.sql"_s);
    }

    void browseUrlPrefersArchiveWorkers()
    {
        const QString gz = write(u"dump.sql.gz"_s, KCompressionDevice::GZip, "select 1;\n");
        QVERIFY(!gz.isEmpty());
        QCOMPARE(mimeOf(gz), u"application/gzip"_s);
        const QUrl url = Archives::browseUrl(QUrl::fromLocalFile(gz), mimeOf(gz));
        QCOMPARE(url.scheme(), CompressedFile::scheme());
        QCOMPARE(url.path(), gz + u'/');
        QVERIFY(Archives::isSingleCompressed(QUrl::fromLocalFile(gz), mimeOf(gz)));
        QVERIFY(!Archives::isSingleCompressed(QUrl::fromLocalFile(gz), u"application/x-compressed-tar"_s));
        QCOMPARE(Archives::browseKind(mimeOf(gz)), Archives::BrowseKind::SingleCompressed);
        QCOMPARE(Archives::browseKind(u"application/x-compressed-tar"_s), Archives::BrowseKind::Archive);
        QCOMPARE(Archives::browseKind(u"text/plain"_s), Archives::BrowseKind::None);
        QVERIFY(!Archives::browseUrl(QUrl(u"sftp://host/dump.sql.gz"_s), mimeOf(gz)).isValid());
    }

    void verifiesEachCompression_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("type");
        QTest::newRow("gzip") << u"a.gz"_s << int(KCompressionDevice::GZip);
        QTest::newRow("bzip2") << u"a.bz2"_s << int(KCompressionDevice::BZip2);
        QTest::newRow("xz") << u"a.xz"_s << int(KCompressionDevice::Xz);
        QTest::newRow("zstd") << u"a.zst"_s << int(KCompressionDevice::Zstd);
    }

    void verifiesEachCompression()
    {
        QFETCH(QString, name);
        QFETCH(int, type);
        QByteArray content;
        for (int i = 0; i < 20000; ++i) {
            content += QByteArray::number(i) + '\n';
        }
        const QString path = write(name, KCompressionDevice::CompressionType(type), content);
        QVERIFY(!path.isEmpty());
        QVERIFY(CompressedFile::isSingleCompressed(mimeOf(path)));
        QCOMPARE(CompressedFile::verify(path, mimeOf(path)), QString());

        CompressedFile::Reader reader(path, mimeOf(path));
        QVERIFY2(reader.open(), qPrintable(reader.errorString()));
        QByteArray decompressed;
        QByteArray buffer(4096, Qt::Uninitialized);
        qint64 read;
        while ((read = reader.read(buffer.data(), buffer.size())) > 0) {
            decompressed += buffer.left(read);
        }
        QCOMPARE(read, 0);
        QCOMPARE(decompressed, content);
    }

    void readsCompressAndLzma_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("filter");
        QTest::addColumn<QString>("mime");
        QTest::newRow("compress") << u"dump.Z"_s << int(ARCHIVE_FILTER_COMPRESS) << u"application/x-compress"_s;
        QTest::newRow("lzma") << u"dump.lzma"_s << int(ARCHIVE_FILTER_LZMA) << u"application/x-lzma"_s;
    }

    void readsCompressAndLzma()
    {
        QFETCH(QString, name);
        QFETCH(int, filter);
        QFETCH(QString, mime);
        QByteArray content;
        for (int i = 0; i < 20000; ++i) {
            content += QByteArray::number(i) + '\n';
        }
        const QString path = writeRaw(name, filter, content);
        QVERIFY(!path.isEmpty());
        QCOMPARE(mimeOf(path), mime);
        QVERIFY(CompressedFile::isSingleCompressed(mimeOf(path)));
        QCOMPARE(CompressedFile::verify(path, mimeOf(path)), QString());
        QCOMPARE(CompressedFile::innerUrl(path).fileName(), u"dump"_s);

        CompressedFile::Reader reader(path, mimeOf(path));
        QVERIFY2(reader.open(), qPrintable(reader.errorString()));
        QByteArray decompressed;
        QByteArray buffer(4096, Qt::Uninitialized);
        qint64 read;
        while ((read = reader.read(buffer.data(), buffer.size())) > 0) {
            decompressed += buffer.left(read);
        }
        QCOMPARE(read, 0);
        QCOMPARE(decompressed, content);

        // Truncated data is reported for lzma. Compress stores no checksum or length, so a truncated .Z file
        // reads as shorter data; the caveat says so.
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.resize(file.size() / 2));
        file.close();
        QCOMPARE(CompressedFile::verify(path, mimeOf(path)).isEmpty(), filter == ARCHIVE_FILTER_COMPRESS);
    }

    void readsEmptyFiles()
    {
        const QString path = write(u"empty.txt.gz"_s, KCompressionDevice::GZip, {});
        QVERIFY(!path.isEmpty());
        QCOMPARE(CompressedFile::verify(path, u"application/gzip"_s), QString());
        CompressedFile::Reader reader(path, u"application/gzip"_s);
        QVERIFY2(reader.open(), qPrintable(reader.errorString()));
        char byte;
        QCOMPARE(reader.read(&byte, 1), 0);
    }

    void refusesMismatchedContents()
    {
        const QString path = m_root.filePath(u"plain.gz"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not compressed at all\n");
        file.close();
        QVERIFY(!CompressedFile::verify(path, u"application/gzip"_s).isEmpty());
        const QString xz = write(u"really-xz.gz"_s, KCompressionDevice::Xz, "data");
        QVERIFY(!CompressedFile::verify(xz, u"application/gzip"_s).isEmpty());
    }

    void reportsDamagedData()
    {
        QByteArray content(200000, 'x');
        for (int i = 0; i < content.size(); i += 7) {
            content[i] = char('a' + i % 26);
        }
        const QString path = write(u"damaged.gz"_s, KCompressionDevice::GZip, content);
        QVERIFY(!path.isEmpty());
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QByteArray bytes = file.readAll();
        for (int i = 40; i < 80; ++i) {
            bytes[i] = char(bytes[i] ^ 0x5a);
        }
        QVERIFY(file.seek(0));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        QVERIFY(!CompressedFile::verify(path, mimeOf(path)).isEmpty());
    }

    void reportsTruncatedData_data()
    {
        QTest::addColumn<int>("type");
        QTest::addColumn<int>("keep");
        QTest::newRow("gzip half") << int(KCompressionDevice::GZip) << -2;
        QTest::newRow("gzip after header") << int(KCompressionDevice::GZip) << 12;
        QTest::newRow("gzip without trailer") << int(KCompressionDevice::GZip) << -8;
        QTest::newRow("xz half") << int(KCompressionDevice::Xz) << -2;
        QTest::newRow("xz after header") << int(KCompressionDevice::Xz) << 14;
        QTest::newRow("zstd half") << int(KCompressionDevice::Zstd) << -2;
        QTest::newRow("bzip2 half") << int(KCompressionDevice::BZip2) << -2;
    }

    // A negative keep of -2 keeps half the file; any other negative keep drops that many bytes.
    void reportsTruncatedData()
    {
        QFETCH(int, type);
        QFETCH(int, keep);
        QByteArray content;
        for (int i = 0; i < 50000; ++i) {
            content += QByteArray::number(i * 7919) + '\n';
        }
        const QString path = write(u"truncated-%1-%2"_s.arg(type).arg(keep), KCompressionDevice::CompressionType(type), content);
        QVERIFY(!path.isEmpty());
        const QString mime = mimeOf(path);
        QVERIFY(CompressedFile::isSingleCompressed(mime));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.resize(keep == -2 ? file.size() / 2 : keep < 0 ? file.size() + keep : keep));
        file.close();
        QVERIFY(!CompressedFile::verify(path, mime).isEmpty());
    }

    void reportsChecksumMismatch()
    {
        const QString path = write(u"crc.gz"_s, KCompressionDevice::GZip, "checksum me\n");
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QByteArray bytes = file.readAll();
        bytes[bytes.size() - 8] = char(bytes[bytes.size() - 8] ^ 0xff);
        QVERIFY(file.seek(0));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        QVERIFY(!CompressedFile::verify(path, u"application/gzip"_s).isEmpty());
        QString error;
        QCOMPARE(Archives::testIntegrity(path, QString(), &error), Archives::TestResult::Failed);
        QVERIFY(!error.isEmpty());
        const QString intact = write(u"intact.txt.gz"_s, KCompressionDevice::GZip, "fine\n");
        QCOMPARE(Archives::testIntegrity(intact, QString(), &error), Archives::TestResult::Passed);
    }

    void readsConcatenatedGzipMembers()
    {
        const QString first = write(u"first.gz"_s, KCompressionDevice::GZip, "one\n");
        const QString second = write(u"second.gz"_s, KCompressionDevice::GZip, "two\n");
        QFile a(first);
        QFile b(second);
        QVERIFY(a.open(QIODevice::ReadOnly) && b.open(QIODevice::ReadOnly));
        const QByteArray joined = a.readAll() + b.readAll();
        const QString path = m_root.filePath(u"joined.log.gz"_s);
        QFile out(path);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(joined + QByteArray(16, '\0'));
        out.close();

        CompressedFile::Reader reader(path, u"application/gzip"_s);
        QVERIFY2(reader.open(), qPrintable(reader.errorString()));
        QByteArray decompressed;
        char buffer[3];
        qint64 read;
        while ((read = reader.read(buffer, sizeof(buffer))) > 0) {
            decompressed += QByteArray(buffer, read);
        }
        QCOMPARE(read, 0);
        QCOMPARE(decompressed, QByteArray("one\ntwo\n"));
    }

    void servesFilesThroughKio()
    {
        QByteArray content;
        for (int i = 0; i < 30000; ++i) {
            content += "row " + QByteArray::number(i) + '\n';
        }
        const QString path = write(u"served.sql.gz"_s, KCompressionDevice::GZip, content);
        QVERIFY(!path.isEmpty());

        KIO::ListJob *list = KIO::listDir(CompressedFile::browseUrl(path), KIO::HideProgressInfo);
        QStringList names;
        KIO::UDSEntry inner;
        connect(list, &KIO::ListJob::entries, this, [&](KIO::Job *, const KIO::UDSEntryList &entries) {
            for (const KIO::UDSEntry &entry : entries) {
                const QString name = entry.stringValue(KIO::UDSEntry::UDS_NAME);
                if (name != u"."_s) {
                    names << name;
                    inner = entry;
                }
            }
        });
        QVERIFY2(list->exec(), qPrintable(list->errorString()));
        QCOMPARE(names, QStringList{u"served.sql"_s});
        QVERIFY(!inner.contains(KIO::UDSEntry::UDS_SIZE));
        QVERIFY(!inner.isDir());

        KIO::StoredTransferJob *get = KIO::storedGet(CompressedFile::innerUrl(path), KIO::NoReload, KIO::HideProgressInfo);
        QVERIFY2(get->exec(), qPrintable(get->errorString()));
        QCOMPARE(get->data(), content);

        KIO::StatJob *stat = KIO::stat(CompressedFile::browseUrl(path), KIO::HideProgressInfo);
        QVERIFY2(stat->exec(), qPrintable(stat->errorString()));
        QVERIFY(stat->statResult().isDir());

        // Going up from the compressed file leaves the worker for the plain folder.
        QUrl parent = CompressedFile::browseUrl(path);
        parent.setPath(m_root.path() + u'/');
        KIO::StatJob *up = KIO::stat(parent, KIO::HideProgressInfo);
        QUrl redirected;
        connect(up, &KIO::StatJob::redirection, this, [&redirected](KIO::Job *, const QUrl &url) {
            redirected = url;
        });
        QVERIFY2(up->exec(), qPrintable(up->errorString()));
        QCOMPARE(redirected, QUrl::fromLocalFile(m_root.path()));
        QVERIFY(up->statResult().isDir());

        QUrl missing = CompressedFile::browseUrl(path);
        missing.setPath(missing.path() + u"other"_s);
        KIO::StoredTransferJob *bad = KIO::storedGet(missing, KIO::NoReload, KIO::HideProgressInfo);
        QVERIFY(!bad->exec());
        QCOMPARE(bad->error(), int(KIO::ERR_DOES_NOT_EXIST));
    }

    void reportsDamageThroughKio()
    {
        const QString path = write(u"broken.txt.gz"_s, KCompressionDevice::GZip, QByteArray(100000, 'q'));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.resize(file.size() - 4));
        file.close();
        KIO::StoredTransferJob *get = KIO::storedGet(CompressedFile::innerUrl(path), KIO::NoReload, KIO::HideProgressInfo);
        QVERIFY(!get->exec());
        QCOMPARE(get->error(), int(KIO::ERR_CANNOT_READ));
    }
    void discardsPartialCopyLeftByFailedKioCopy()
    {
        const QString path = write(u"partial.txt.gz"_s, KCompressionDevice::GZip, QByteArray(100000, 'q'));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.resize(file.size() - 4));
        file.close();
        const QString folder = m_root.filePath(u"failed-copy"_s);
        QVERIFY(QDir().mkpath(folder));
        const QString target = QDir(folder).filePath(u"partial.txt"_s);
        KIO::CopyJob *copy = KIO::copyAs(CompressedFile::innerUrl(path), QUrl::fromLocalFile(target), KIO::HideProgressInfo);
        QVERIFY(!copy->exec());
        QVERIFY(CompressedFile::discardPartialCopy(target, false));
        // The worker writing the target can create the partial file after the job fails.
        std::optional<bool> discarded;
        CompressedFile::discardLatePartialCopy(target, this, {}, [&discarded](bool result) {
            discarded = result;
        });
        QTRY_VERIFY_WITH_TIMEOUT(discarded.has_value(), 10000);
        QVERIFY(*discarded);
        QVERIFY2(QDir(folder).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty(),
                 qPrintable(QDir(folder).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).join(u',')));
    }

    void discardsAPartialFileThatAppearsLate()
    {
        const QString target = m_root.filePath(u"late.txt"_s);
        const QString partial = CompressedFile::partialCopyPath(target);
        std::optional<bool> discarded;
        CompressedFile::discardLatePartialCopy(
            target,
            this,
            {},
            [&discarded](bool result) {
                discarded = result;
            },
            1000);
        QTest::qWait(250);
        {
            QFile file(partial);
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write("partial"), qint64(7));
        }
        QTRY_VERIFY(!QFileInfo::exists(partial));
        QTRY_VERIFY_WITH_TIMEOUT(discarded.has_value(), 5000);
        QVERIFY(*discarded);
    }

    void leavesThePartialFileOfANewerCopy()
    {
        const QString target = m_root.filePath(u"newer.txt"_s);
        const QString partial = CompressedFile::partialCopyPath(target);
        {
            QFile file(partial);
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write("partial"), qint64(7));
        }
        bool superseded = false;
        std::optional<bool> discarded;
        CompressedFile::discardLatePartialCopy(
            target,
            this,
            [&superseded] {
                return superseded;
            },
            [&discarded](bool result) {
                discarded = result;
            },
            1000);
        superseded = true;
        QTRY_VERIFY_WITH_TIMEOUT(discarded.has_value(), 5000);
        QVERIFY(*discarded);
        QVERIFY(QFileInfo::exists(partial));
        QVERIFY(QFile::remove(partial));
    }

    void keepsPartialFileThatPredatesTheCopy()
    {
        const QString target = m_root.filePath(u"predated.txt"_s);
        QFile partial(CompressedFile::partialCopyPath(target));
        QVERIFY(partial.open(QIODevice::WriteOnly));
        QCOMPARE(partial.write("mine"), qint64(4));
        partial.close();
        QVERIFY(CompressedFile::discardPartialCopy(target, true));
        QVERIFY(QFileInfo::exists(partial.fileName()));
    }

    void discardingWithoutPartialFileSucceeds()
    {
        QVERIFY(CompressedFile::discardPartialCopy(m_root.filePath(u"none.txt"_s), false));
    }

    void refusesOtherFiles()
    {
        CompressedFile::Reader missing(m_root.filePath(u"missing.gz"_s), u"application/gzip"_s);
        QVERIFY(!missing.open());
        QVERIFY(!missing.errorString().isEmpty());
        CompressedFile::Reader zip(m_root.filePath(u"a.zip"_s), u"application/zip"_s);
        QVERIFY(!zip.open());
        QVERIFY(!zip.errorString().isEmpty());
    }
};

QTEST_GUILESS_MAIN(CompressedFileTest)

#include "compressedfiletest.moc"
