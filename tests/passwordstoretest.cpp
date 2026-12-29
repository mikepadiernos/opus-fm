// SPDX-License-Identifier: GPL-3.0-or-later

#include "passwordstore.h"
#include "fileencryption.h"
#include "passclient.h"
#include "secretclipboard.h"
#include "settings.h"
#include "totp.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
bool writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/// Runs a PassClient command and waits for its result.
PassClient::Result wait(const std::function<void(PassClient::Callback)> &command)
{
    PassClient::Result result;
    bool done = false;
    command([&](const PassClient::Result &finished) {
        result = finished;
        done = true;
    });
    if (!QTest::qWaitFor(
            [&] {
                return done;
            },
            60000)) {
        result.error = u"timed out"_s;
    }
    return result;
}

/// A copy of the stand-in pass program, made executable.
QString fakePass(const QTemporaryDir &dir)
{
    const QString target = dir.filePath(u"pass"_s);
    QFile::remove(target);
    if (!QFile::copy(QStringLiteral(OPUSFM_FAKE_PASS), target)) {
        return {};
    }
    QFile::setPermissions(target, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    return target;
}
}

class PasswordStoreTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_home.isValid());
        m_oldGnupgHome = qgetenv("GNUPGHOME");
        m_oldStore = qgetenv("PASSWORD_STORE_DIR");
        const QString gnupgHome = m_home.filePath(u"g"_s);
        QVERIFY(QDir().mkpath(gnupgHome));
        QFile::setPermissions(gnupgHome, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        qputenv("GNUPGHOME", gnupgHome.toLocal8Bit());
    }

    void cleanupTestCase()
    {
        if (!QStandardPaths::findExecutable(u"gpgconf"_s).isEmpty()) {
            QProcess::execute(u"gpgconf"_s, {u"--kill"_s, u"all"_s});
        }
        for (const auto &[name, value] : {std::pair{"GNUPGHOME", m_oldGnupgHome}, std::pair{"PASSWORD_STORE_DIR", m_oldStore}}) {
            if (value.isNull()) {
                qunsetenv(name);
            } else {
                qputenv(name, value);
            }
        }
    }

    void findsTheStoreFolder()
    {
        qunsetenv("PASSWORD_STORE_DIR");
        QCOMPARE(PasswordStore::defaultDirectory(), QDir::home().filePath(u".password-store"_s));
        qputenv("PASSWORD_STORE_DIR", "/tmp/elsewhere/");
        QCOMPARE(PasswordStore::defaultDirectory(), u"/tmp/elsewhere"_s);
        Settings::setPasswordStoreFolder(QUrl());
        QCOMPARE(PasswordStore::directory(), u"/tmp/elsewhere"_s);
        Settings::setPasswordStoreFolder(QUrl::fromLocalFile(u"/srv/passwords"_s));
        QCOMPARE(PasswordStore::directory(), u"/srv/passwords"_s);
        // Only local folders can hold a store.
        Settings::setPasswordStoreFolder(QUrl(u"sftp://host/store"_s));
        QCOMPARE(PasswordStore::directory(), u"/tmp/elsewhere"_s);
        Settings::setPasswordStoreFolder(QUrl());
        qunsetenv("PASSWORD_STORE_DIR");
    }

    void listsEntriesAndFolders()
    {
        QTemporaryDir dir;
        const QString store = dir.filePath(u"store"_s);
        QVERIFY(!PasswordStore::isInitialized(store));
        QVERIFY(PasswordStore::entries(store).isEmpty());
        QVERIFY(writeFile(store + u"/.gpg-id"_s, "key\n"));
        QVERIFY(writeFile(store + u"/email/work.gpg"_s, "x"));
        QVERIFY(writeFile(store + u"/email/home.gpg"_s, "x"));
        QVERIFY(writeFile(store + u"/bank.gpg"_s, "x"));
        QVERIFY(writeFile(store + u"/notes.txt"_s, "x"));
        QVERIFY(writeFile(store + u"/.git/secret.gpg"_s, "x"));
        QVERIFY(writeFile(store + u"/.extensions/otp.bash"_s, "x"));
        QVERIFY(writeFile(store + u"/servers/web/root.gpg"_s, "x"));
        QVERIFY(QDir().mkpath(store + u"/empty"_s));
        QVERIFY(writeFile(store + u"/.gpg"_s, "x"));
        QVERIFY(PasswordStore::isInitialized(store));
        QCOMPARE(PasswordStore::entries(store), (QStringList{u"bank"_s, u"email/home"_s, u"email/work"_s, u"servers/web/root"_s}));
        QCOMPARE(PasswordStore::folders(store), (QStringList{u"email"_s, u"empty"_s, u"servers"_s, u"servers/web"_s}));
        // A symbolic link back up the tree isn't followed forever.
        QVERIFY(QFile::link(store, store + u"/servers/loop"_s));
        QVERIFY(PasswordStore::entries(store).size() >= 4);
    }

    void mapsFilesToEntries()
    {
        QTemporaryDir dir;
        const QString store = dir.filePath(u"store"_s);
        QVERIFY(writeFile(store + u"/email/work.gpg"_s, "x"));
        QVERIFY(writeFile(store + u"/.git/x.gpg"_s, "x"));
        QVERIFY(writeFile(dir.filePath(u"store-other/a.gpg"_s), "x"));
        QCOMPARE(PasswordStore::entryForFile(store, store + u"/email/work.gpg"_s), u"email/work"_s);
        QCOMPARE(PasswordStore::entryForFile(store + u"/"_s, store + u"/email/../email/work.gpg"_s), u"email/work"_s);
        QVERIFY(PasswordStore::entryForFile(store, store + u"/.git/x.gpg"_s).isEmpty());
        QVERIFY(PasswordStore::entryForFile(store, dir.filePath(u"store-other/a.gpg"_s)).isEmpty());
        QVERIFY(PasswordStore::entryForFile(store, store + u"/email/missing.gpg"_s).isEmpty());
        QCOMPARE(PasswordStore::folderForPath(store, store), std::optional<QString>(QString()));
        QCOMPARE(PasswordStore::folderForPath(store, store + u"/email"_s), std::optional<QString>(u"email"_s));
        QVERIFY(!PasswordStore::folderForPath(store, store + u"/.git"_s));
        QVERIFY(!PasswordStore::folderForPath(store, dir.path()));
        // A link to an entry from outside the store names that entry.
        QVERIFY(QFile::link(store + u"/email/work.gpg"_s, dir.filePath(u"link.gpg"_s)));
        QCOMPARE(PasswordStore::entryForFile(store, dir.filePath(u"link.gpg"_s)), u"email/work"_s);
        QVERIFY(PasswordStore::contains(store, store + u"/email"_s));
        QVERIFY(!PasswordStore::contains(store, dir.filePath(u"store-other"_s)));
    }

    void validatesNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("valid");
        QTest::newRow("plain") << u"bank"_s << true;
        QTest::newRow("folders") << u"email/work account"_s << true;
        QTest::newRow("empty") << QString() << false;
        QTest::newRow("dash") << u"-rf"_s << false;
        QTest::newRow("absolute") << u"/etc/passwd"_s << false;
        QTest::newRow("parent") << u"a/../b"_s << false;
        QTest::newRow("hidden") << u"a/.git/b"_s << false;
        QTest::newRow("empty part") << u"a//b"_s << false;
        QTest::newRow("newline") << u"a\nb"_s << false;
    }

    void validatesNames()
    {
        QFETCH(QString, name);
        QFETCH(bool, valid);
        QCOMPARE(PasswordStore::isValidName(name), valid);
    }

    void parsesEntries()
    {
        const PasswordStore::Entry entry = PasswordStore::parse(
            u"s3cret pass\r\nlogin: alice\nURL: https://bank.example\nhttps://not.a.field\notpauth://totp/Bank:alice?secret=GEZDGNBVGY3TQOJQ\n\nfree text\n\n"_s);
        QCOMPARE(entry.password, u"s3cret pass"_s);
        QCOMPARE(entry.fields, (QList<PasswordStore::Field>{{u"login"_s, u"alice"_s}, {u"URL"_s, u"https://bank.example"_s}}));
        QCOMPARE(entry.otpUri, u"otpauth://totp/Bank:alice?secret=GEZDGNBVGY3TQOJQ"_s);
        QCOMPARE(entry.notes, u"https://not.a.field\n\nfree text"_s);
        QVERIFY(entry.extra.startsWith(u"login: alice\n"_s));
        QCOMPARE(PasswordStore::parse(u"only"_s).password, u"only"_s);
        QVERIFY(PasswordStore::parse(QString()).password.isEmpty());

        QCOMPARE(PasswordStore::compose(u"pw"_s, QString()), u"pw\n"_s);
        QCOMPARE(PasswordStore::compose(u"pw"_s, u"login: a\n\n"_s), u"pw\nlogin: a\n"_s);
        const QString text = PasswordStore::compose(entry.password, entry.extra);
        QCOMPARE(PasswordStore::parse(text), entry);
    }

    void generatesPasswords()
    {
        for (int i = 0; i < 50; ++i) {
            const QString password = PasswordStore::generate(12, true);
            QCOMPARE(password.size(), 12);
            QVERIFY(std::any_of(password.cbegin(), password.cend(), [](QChar c) {
                return c.isLower();
            }));
            QVERIFY(std::any_of(password.cbegin(), password.cend(), [](QChar c) {
                return c.isUpper();
            }));
            QVERIFY(std::any_of(password.cbegin(), password.cend(), [](QChar c) {
                return c.isDigit();
            }));
            QVERIFY(std::any_of(password.cbegin(), password.cend(), [](QChar c) {
                return QString(PasswordStore::symbols).contains(c);
            }));
            const QString plain = PasswordStore::generate(30, false);
            QVERIFY(std::all_of(plain.cbegin(), plain.cend(), [](QChar c) {
                return c.isLetterOrNumber() && c.unicode() < 128;
            }));
        }
        QCOMPARE(PasswordStore::generate(1, true).size(), PasswordStore::minimumLength);
        QCOMPARE(PasswordStore::generate(10000, true).size(), PasswordStore::maximumLength);
        QVERIFY(PasswordStore::generate(25, true) != PasswordStore::generate(25, true));
    }

    void computesOneTimePasswords_data()
    {
        // RFC 6238, appendix B.
        QTest::addColumn<int>("algorithm");
        QTest::addColumn<QByteArray>("secret");
        QTest::addColumn<qint64>("time");
        QTest::addColumn<QString>("code");
        const QByteArray sha1 = "12345678901234567890";
        const QByteArray sha256 = "12345678901234567890123456789012";
        const QByteArray sha512 = "1234567890123456789012345678901234567890123456789012345678901234";
        QTest::newRow("sha1 59") << int(QCryptographicHash::Sha1) << sha1 << qint64(59) << u"94287082"_s;
        QTest::newRow("sha1 1111111109") << int(QCryptographicHash::Sha1) << sha1 << qint64(1111111109) << u"07081804"_s;
        QTest::newRow("sha1 2000000000") << int(QCryptographicHash::Sha1) << sha1 << qint64(2000000000) << u"69279037"_s;
        QTest::newRow("sha256 59") << int(QCryptographicHash::Sha256) << sha256 << qint64(59) << u"46119246"_s;
        QTest::newRow("sha512 1234567890") << int(QCryptographicHash::Sha512) << sha512 << qint64(1234567890) << u"93441116"_s;
    }

    void computesOneTimePasswords()
    {
        QFETCH(int, algorithm);
        QFETCH(QByteArray, secret);
        QFETCH(qint64, time);
        QFETCH(QString, code);
        Totp::Parameters parameters;
        parameters.secret = secret;
        parameters.digits = 8;
        parameters.algorithm = QCryptographicHash::Algorithm(algorithm);
        QCOMPARE(Totp::code(parameters, time), code);
    }

    void readsOtpAddresses()
    {
        QCOMPARE(Totp::base32Decode(u"GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ"_s), QByteArray("12345678901234567890"));
        QCOMPARE(Totp::base32Decode(u"gezd gnbv gy3t qojq===="_s), QByteArray("1234567890"));
        QVERIFY(Totp::base32Decode(u"not base32!"_s).isEmpty());

        const auto bank = Totp::parseUri(u"otpauth://totp/Bank:alice%40example.org?secret=GEZDGNBVGY3TQOJQ&period=60&digits=8&algorithm=SHA256"_s);
        QVERIFY(bank);
        QCOMPARE(bank->issuer, u"Bank"_s);
        QCOMPARE(bank->account, u"alice@example.org"_s);
        QCOMPARE(bank->period, 60);
        QCOMPARE(bank->digits, 8);
        QCOMPARE(bank->algorithm, QCryptographicHash::Sha256);
        const auto plain = Totp::parseUri(u"otpauth://totp/alice?secret=GEZDGNBVGY3TQOJQ&issuer=Mail"_s);
        QVERIFY(plain);
        QCOMPARE(plain->issuer, u"Mail"_s);
        QCOMPARE(plain->digits, 6);
        QCOMPARE(Totp::code(*plain, 0).size(), 6);
        QCOMPARE(Totp::secondsRemaining(*plain, 59), 1);
        QCOMPARE(Totp::secondsRemaining(*plain, 60), 30);
        // Counter-based codes would need the counter written back, which pass-otp does.
        QVERIFY(!Totp::parseUri(u"otpauth://hotp/a?secret=GEZDGNBVGY3TQOJQ&counter=1"_s));
        QVERIFY(!Totp::parseUri(u"otpauth://totp/a?secret=!!"_s));
        QVERIFY(!Totp::parseUri(u"otpauth://totp/a?secret=GEZDGNBVGY3TQOJQ&digits=3"_s));
        QVERIFY(!Totp::parseUri(u"otpauth://totp/a?secret=GEZDGNBVGY3TQOJQ&algorithm=MD5"_s));
        QVERIFY(!Totp::parseUri(u"https://example.org"_s));
    }

    void copiesSecretsAndClearsThem()
    {
        QClipboard *clipboard = QGuiApplication::clipboard();
        SecretClipboard *secrets = SecretClipboard::instance();
        QSignalSpy cleared(secrets, &SecretClipboard::cleared);
        secrets->copy(u"hunter2"_s, 1);
        QCOMPARE(clipboard->text(), u"hunter2"_s);
        QVERIFY(SecretClipboard::isSecret(clipboard->mimeData()));
        QVERIFY(secrets->holdsSecret());
        QVERIFY(secrets->secondsRemaining() > 0);
        QVERIFY(cleared.wait(5000));
        QVERIFY(clipboard->text().isEmpty());
        QVERIFY(!secrets->holdsSecret());

        // Something copied afterwards is left alone.
        secrets->copy(u"hunter3"_s, 1);
        clipboard->setText(u"not a secret"_s);
        QVERIFY(!SecretClipboard::isSecret(clipboard->mimeData()));
        QVERIFY(cleared.wait(5000));
        QCOMPARE(clipboard->text(), u"not a secret"_s);

        secrets->copy(u"kept"_s, 0);
        QCOMPARE(secrets->secondsRemaining(), 0);
        secrets->clear();
        QVERIFY(clipboard->text().isEmpty());
    }

    void keepsSecretsOffTheCommandLine()
    {
        QTemporaryDir dir;
        const QString store = dir.filePath(u"store"_s);
        QVERIFY(writeFile(store + u"/.gpg-id"_s, "key\n"));
        PassClient client(store);
        client.setProgram(fakePass(dir));
        QVERIFY(client.isAvailable());
        QSignalSpy changed(&client, &PassClient::storeChanged);
        PassClient::Result result = wait([&](PassClient::Callback done) {
            client.insert(u"-n"_s, u"hunter2\nlogin: a\n"_s, false, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(readFile(store + u"/-n.gpg"_s), QByteArray("hunter2\nlogin: a\n"));
        const QByteArray calls = readFile(dir.filePath(u"calls.log"_s));
        QVERIFY(!calls.contains("hunter2"));
        // "--" keeps a name that starts with a dash from being read as an option.
        QVERIFY(calls.contains("insert --multiline -- -n"));

        result = wait([&](PassClient::Callback done) {
            client.show(u"-n"_s, done);
        });
        QVERIFY(result.ok());
        QCOMPARE(result.output, QByteArray("hunter2\nlogin: a\n"));
        QCOMPARE(changed.size(), 1);

        // An existing entry isn't replaced unless asked, and pass isn't asked either.
        result = wait([&](PassClient::Callback done) {
            client.insert(u"-n"_s, u"y\n"_s, false, done);
        });
        QVERIFY(!result.ok());
        QVERIFY(result.error.contains(u"already exists"_s));
        QCOMPARE(readFile(store + u"/-n.gpg"_s), QByteArray("hunter2\nlogin: a\n"));
        result = wait([&](PassClient::Callback done) {
            client.insert(u"-n"_s, u"new\n"_s, true, done);
        });
        QVERIFY(result.ok());
        QCOMPARE(readFile(store + u"/-n.gpg"_s), QByteArray("new\n"));

        result = wait([&](PassClient::Callback done) {
            client.show(u"missing"_s, done);
        });
        QVERIFY(!result.ok());
        QCOMPARE(result.error, u"Error: missing is not in the password store."_s);

        client.setProgram(dir.filePath(u"no-such-pass"_s));
        QVERIFY(!client.isAvailable());
        result = wait([&](PassClient::Callback done) {
            client.show(u"-n"_s, done);
        });
        QVERIFY(result.error.contains(u"isn't installed"_s));
    }

    void managesARealStore()
    {
        const QString pass = QStandardPaths::findExecutable(u"pass"_s);
        if (pass.isEmpty() || FileEncryption::findExecutable(FileEncryption::Tool::GnuPG).isEmpty()) {
            QSKIP("pass and GnuPG are needed to test a real store");
        }
        QProcess gpg;
        gpg.setStandardInputFile(QProcess::nullDevice());
        gpg.start(FileEncryption::findExecutable(FileEncryption::Tool::GnuPG),
                  {u"--batch"_s,
                   u"--no-tty"_s,
                   u"--pinentry-mode"_s,
                   u"loopback"_s,
                   u"--passphrase"_s,
                   QString(),
                   u"--quick-gen-key"_s,
                   u"Pass Test <pass@example.org>"_s,
                   u"default"_s,
                   u"default"_s,
                   u"never"_s});
        QVERIFY(gpg.waitForFinished(120000));
        QCOMPARE(gpg.exitCode(), 0);

        QTemporaryDir dir;
        const QString store = dir.filePath(u"store"_s);
        PassClient client(store);
        QCOMPARE(client.program(), pass);
        QList<FileEncryption::Key> keys;
        bool listed = false;
        client.encryptionKeys([&](const QList<FileEncryption::Key> &found, const QString &error) {
            QVERIFY2(error.isEmpty(), qPrintable(error));
            keys = found;
            listed = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(listed, 60000);
        QCOMPARE(keys.size(), 1);

        PassClient::Result result = wait([&](PassClient::Callback done) {
            client.init({keys.first().fingerprint}, QString(), done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QVERIFY(PasswordStore::isInitialized(store));

        const QString text = PasswordStore::compose(u"p@ss word"_s, u"login: alice\nurl: https://example.org"_s);
        result = wait([&](PassClient::Callback done) {
            client.insert(u"web/example"_s, text, false, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QCOMPARE(PasswordStore::entries(store), QStringList{u"web/example"_s});
        // The file is encrypted, not the text itself.
        QVERIFY(!readFile(store + u"/web/example.gpg"_s).contains("p@ss word"));
        result = wait([&](PassClient::Callback done) {
            client.show(u"web/example"_s, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        const PasswordStore::Entry entry = PasswordStore::parse(QString::fromUtf8(result.output));
        QCOMPARE(entry.password, u"p@ss word"_s);
        QCOMPARE(entry.fields.size(), 2);

        result = wait([&](PassClient::Callback done) {
            client.copy(u"web/example"_s, u"web/copy"_s, false, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        result = wait([&](PassClient::Callback done) {
            client.move(u"web/copy"_s, u"archive/old"_s, false, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QCOMPARE(PasswordStore::entries(store), (QStringList{u"archive/old"_s, u"web/example"_s}));
        result = wait([&](PassClient::Callback done) {
            client.remove(u"archive"_s, true, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QCOMPARE(PasswordStore::entries(store), QStringList{u"web/example"_s});

        QVERIFY(!client.hasGit());
        qputenv("GIT_AUTHOR_NAME", "Pass Test");
        qputenv("GIT_AUTHOR_EMAIL", "pass@example.org");
        qputenv("GIT_COMMITTER_NAME", "Pass Test");
        qputenv("GIT_COMMITTER_EMAIL", "pass@example.org");
        result = wait([&](PassClient::Callback done) {
            client.git({u"init"_s}, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QVERIFY(client.hasGit());
        result = wait([&](PassClient::Callback done) {
            client.insert(u"web/second"_s, u"two\n"_s, false, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        // pass commits each change once the store is kept in Git.
        result = wait([&](PassClient::Callback done) {
            client.git({u"log"_s, u"--format=%s"_s}, done);
        });
        QVERIFY2(result.ok(), qPrintable(result.error));
        QVERIFY(result.output.contains("web/second"));
        result = wait([&](PassClient::Callback done) {
            client.git({u"push"_s, u"nowhere"_s}, done);
        });
        // Git's own message is reported.
        QVERIFY(!result.ok());
        QVERIFY(!result.error.isEmpty());
    }

private:
    QTemporaryDir m_home;
    QByteArray m_oldGnupgHome;
    QByteArray m_oldStore;
};

QTEST_MAIN(PasswordStoreTest)
#include "passwordstoretest.moc"
