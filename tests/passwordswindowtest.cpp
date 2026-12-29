// SPDX-License-Identifier: GPL-3.0-or-later

#include "passwordswindow.h"
#include "fileoperations.h"
#include "passclient.h"
#include "passwordentrydialog.h"
#include "passwordstore.h"
#include "secretclipboard.h"
#include "settings.h"

#include <KFileItem>
#include <KMessageWidget>
#include <KPasswordLineEdit>

#include <QAction>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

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

QStringList visibleNames(QTreeView *view)
{
    QStringList names;
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < view->model()->rowCount(parent); ++row) {
            const QModelIndex index = view->model()->index(row, 0, parent);
            names.append(index.data(PasswordsWindow::NameRole).toString());
            visit(index);
        }
    };
    visit(QModelIndex());
    return names;
}
}

class PasswordsWindowTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        // The stand-in is found as pass, like the real program would be.
        const QString bin = m_dir.filePath(u"bin"_s);
        QVERIFY(QDir().mkpath(bin));
        QVERIFY(QFile::copy(QStringLiteral(OPUSFM_FAKE_PASS), bin + u"/pass"_s));
        QFile::setPermissions(bin + u"/pass"_s, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        qputenv("PATH", QByteArray(bin.toLocal8Bit() + ':' + qgetenv("PATH")));
    }

    void init()
    {
        m_store = m_dir.filePath(u"store"_s);
        QDir(m_store).removeRecursively();
        QVERIFY(writeFile(m_store + u"/.gpg-id"_s, "test@example.org\n"));
        QVERIFY(writeFile(m_store + u"/email/work.gpg"_s,
                          "w0rk pass\nlogin: alice\nurl: https://mail.example\notpauth://totp/Mail:alice?secret=GEZDGNBVGY3TQOJQ\nDesk 4\n"));
        QVERIFY(writeFile(m_store + u"/email/home.gpg"_s, "h0me\n"));
        QVERIFY(writeFile(m_store + u"/bank.gpg"_s, "b4nk\n"));
        Settings::setPasswordStoreFolder(QUrl::fromLocalFile(m_store));
        Settings::setPasswordsRevealed(false);
        Settings::setPasswordClipboardSeconds(45);
        Settings::self()->save();
    }

    void listsAndFiltersTheStore()
    {
        PasswordsWindow window;
        QCOMPARE(window.storeDirectory(), m_store);
        QVERIFY(window.client()->isAvailable());
        auto *view = window.findChild<QTreeView *>(u"passwordsView"_s);
        QCOMPARE(visibleNames(view), (QStringList{u"email"_s, u"email/home"_s, u"email/work"_s, u"bank"_s}));
        QVERIFY(!window.findChild<KMessageWidget *>(u"passwordsMessage"_s)->isVisibleTo(&window));
        window.findChild<QLineEdit *>(u"passwordsFilter"_s)->setText(u"WORK"_s);
        QCOMPARE(visibleNames(view), (QStringList{u"email"_s, u"email/work"_s}));
        window.findChild<QLineEdit *>(u"passwordsFilter"_s)->clear();
        QCOMPARE(visibleNames(view).size(), 4);
    }

    void showsAndCopiesAnEntry()
    {
        PasswordsWindow window;
        window.show();
        QSignalSpy shown(&window, &PasswordsWindow::entryShown);
        window.showEntry(u"email/work"_s);
        QVERIFY(shown.wait(10000));
        QCOMPARE(shown.first().at(0).toString(), u"email/work"_s);
        QVERIFY(shown.first().at(1).toBool());
        QCOMPARE(window.currentName(), u"email/work"_s);
        auto *password = window.findChild<KPasswordLineEdit *>(u"passwordsPassword"_s);
        QCOMPARE(password->password(), u"w0rk pass"_s);
        QCOMPARE(password->lineEdit()->echoMode(), QLineEdit::Password);
        auto *fields = window.findChild<QWidget *>(u"passwordsFields"_s);
        QCOMPARE(fields->findChildren<QLineEdit *>().size(), 2);
        QCOMPARE(window.findChild<QPlainTextEdit *>(u"passwordsNotes"_s)->toPlainText(), u"Desk 4"_s);
        auto *otp = window.findChild<QLabel *>(u"passwordsOneTimePassword"_s);
        QVERIFY(otp->isVisibleTo(&window));
        QCOMPARE(otp->text().size(), 6);

        window.copyPassword();
        QCOMPARE(QGuiApplication::clipboard()->text(), u"w0rk pass"_s);
        QVERIFY(SecretClipboard::isSecret(QGuiApplication::clipboard()->mimeData()));
        QVERIFY(qAbs(SecretClipboard::instance()->secondsRemaining() - 45) <= 1);
        window.copyField(u"login"_s);
        QCOMPARE(QGuiApplication::clipboard()->text(), u"alice"_s);
        window.copyOneTimePassword();
        QCOMPARE(QGuiApplication::clipboard()->text(), otp->text());
        QVERIFY(SecretClipboard::instance()->secondsRemaining() <= 60);
        SecretClipboard::instance()->clear();

        // An entry without fields or a one-time password hides those rows.
        shown.clear();
        window.showEntry(u"bank"_s);
        QVERIFY(shown.wait(10000));
        QVERIFY(!otp->isVisibleTo(&window));
        QVERIFY(fields->findChildren<QLineEdit *>().isEmpty());
        QVERIFY(!window.findChild<QAction *>(u"copy_one_time_password"_s)->isEnabled());

        // Closing forgets the decrypted entry.
        window.close();
        QVERIFY(!window.shownEntry());
        QVERIFY(password->password().isEmpty());
    }

    void revealsWhenConfigured()
    {
        Settings::setPasswordsRevealed(true);
        PasswordsWindow window;
        QSignalSpy shown(&window, &PasswordsWindow::entryShown);
        window.showEntry(u"bank"_s);
        QVERIFY(shown.wait(10000));
        QCOMPARE(window.findChild<KPasswordLineEdit *>(u"passwordsPassword"_s)->lineEdit()->echoMode(), QLineEdit::Normal);
    }

    void reportsDecryptionErrors()
    {
        PasswordsWindow window;
        // The list still names the entry, but pass can't read it any more.
        QVERIFY(QFile::remove(m_store + u"/bank.gpg"_s));
        QSignalSpy shown(&window, &PasswordsWindow::entryShown);
        window.showEntry(u"bank"_s);
        QVERIFY(shown.wait(10000));
        QVERIFY(!shown.first().at(1).toBool());
        QVERIFY(!window.shownEntry());
        QVERIFY(window.findChild<QLabel *>(u"passwordsPlaceholder"_s)->text().contains(u"not in the password store"_s));
        QVERIFY(!window.findChild<QAction *>(u"copy_password"_s)->isEnabled());
    }

    void explainsAMissingProgramOrStore()
    {
        {
            PasswordsWindow window;
            window.client()->setProgram(m_dir.filePath(u"missing"_s));
            window.reload();
            auto *message = window.findChild<KMessageWidget *>(u"passwordsMessage"_s);
            QCOMPARE(message->messageType(), KMessageWidget::Error);
            QVERIFY(message->text().contains(u"pass isn't installed"_s));
            QVERIFY(!window.findChild<QAction *>(u"add_password"_s)->isEnabled());
        }
        QFile::remove(m_store + u"/.gpg-id"_s);
        PasswordsWindow window;
        auto *message = window.findChild<KMessageWidget *>(u"passwordsMessage"_s);
        QCOMPARE(message->messageType(), KMessageWidget::Information);
        QVERIFY(message->actions().contains(window.findChild<QAction *>(u"initialize_passwords"_s)));
        QVERIFY(!window.findChild<QAction *>(u"add_password"_s)->isEnabled());
    }

    void addsEditsRenamesAndRemoves()
    {
        PasswordsWindow window;
        QSignalSpy finished(&window, &PasswordsWindow::commandFinished);
        QSignalSpy shown(&window, &PasswordsWindow::entryShown);
        window.saveEntry(u"social/forum"_s, PasswordStore::compose(u"f0rum"_s, u"login: bob"_s), false);
        QVERIFY(finished.wait(10000));
        QVERIFY2(finished.last().at(0).toBool(), qPrintable(finished.last().at(1).toString()));
        QCOMPARE(readFile(m_store + u"/social/forum.gpg"_s), QByteArray("f0rum\nlogin: bob\n"));
        QTRY_COMPARE(window.currentName(), u"social/forum"_s);
        QTRY_VERIFY(window.shownEntry().has_value());
        QCOMPARE(window.shownEntry()->password, u"f0rum"_s);

        // Saving over an existing entry needs consent.
        window.saveEntry(u"bank"_s, u"other\n"_s, false);
        QVERIFY(finished.wait(10000));
        QVERIFY(!finished.last().at(0).toBool());
        QCOMPARE(readFile(m_store + u"/bank.gpg"_s), QByteArray("b4nk\n"));
        window.saveEntry(u"bank"_s, u"other\n"_s, true);
        QVERIFY(finished.wait(10000));
        QVERIFY(finished.last().at(0).toBool());
        QCOMPARE(readFile(m_store + u"/bank.gpg"_s), QByteArray("other\n"));

        window.moveEntry(u"social/forum"_s, u"archive/forum"_s, false, false);
        QVERIFY(finished.wait(10000));
        QVERIFY(finished.last().at(0).toBool());
        QVERIFY(!QFile::exists(m_store + u"/social/forum.gpg"_s));
        QTRY_COMPARE(window.currentName(), u"archive/forum"_s);
        window.moveEntry(u"archive/forum"_s, u"archive/forum-copy"_s, true, false);
        QVERIFY(finished.wait(10000));
        QCOMPARE(PasswordStore::entries(m_store).filter(u"archive/"_s).size(), 2);

        window.removeEntry(u"archive"_s, true);
        QVERIFY(finished.wait(10000));
        QVERIFY(finished.last().at(0).toBool());
        QVERIFY(PasswordStore::entries(m_store).filter(u"archive/"_s).isEmpty());
        auto *view = window.findChild<QTreeView *>(u"passwordsView"_s);
        QVERIFY(!visibleNames(view).contains(u"archive"_s));

        // Git problems are reported in the window.
        QVERIFY(QDir().mkpath(m_store + u"/.git"_s));
        window.reload();
        QVERIFY(window.findChild<QAction *>(u"pull_passwords"_s)->isVisible());
    }

    void editsEntriesInADialog()
    {
        Settings::setPasswordLength(16);
        Settings::setPasswordSymbols(false);
        PasswordEntryDialog adding(u"email/"_s, {}, PasswordStore::entries(m_store), false);
        auto *name = adding.findChild<QLineEdit *>(u"passwordEntryName"_s);
        auto *save = adding.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save);
        // A new entry starts with a generated password of the configured length.
        QCOMPARE(adding.password().size(), 16);
        QVERIFY(std::all_of(adding.password().cbegin(), adding.password().cend(), [](QChar c) {
            return c.isLetterOrNumber();
        }));
        QVERIFY(!save->isEnabled());
        name->setText(u"email/work"_s);
        QVERIFY(!save->isEnabled());
        name->setText(u"email/.hidden"_s);
        QVERIFY(!save->isEnabled());
        name->setText(u" email/new "_s);
        QVERIFY(save->isEnabled());
        QCOMPARE(adding.name(), u"email/new"_s);
        adding.findChild<QSpinBox *>(u"passwordEntryLength"_s)->setValue(40);
        adding.findChild<QPushButton *>(u"passwordEntryGenerate"_s)->click();
        QCOMPARE(adding.password().size(), 40);
        adding.findChild<QPlainTextEdit *>(u"passwordEntryExtra"_s)->setPlainText(u"login: carol\n"_s);
        QCOMPARE(adding.text(), adding.password() + u"\nlogin: carol\n"_s);

        const PasswordStore::Entry entry = PasswordStore::parse(u"old\nlogin: alice\n"_s);
        PasswordEntryDialog editing(u"email/work"_s, entry, PasswordStore::entries(m_store), true);
        QVERIFY(editing.findChild<QLineEdit *>(u"passwordEntryName"_s)->isReadOnly());
        QVERIFY(editing.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->isEnabled());
        QCOMPARE(editing.password(), u"old"_s);
        QCOMPARE(editing.text(), u"old\nlogin: alice\n"_s);
    }

    void opensStoreFilesFromTheFileManager()
    {
        PasswordsWindow *shared = PasswordsWindow::shared();
        QSignalSpy shown(shared, &PasswordsWindow::entryShown);
        FileOperations::open(KFileItem(QUrl::fromLocalFile(m_store + u"/email/home.gpg"_s)), nullptr);
        QVERIFY(shown.wait(10000));
        QVERIFY(shared->isVisible());
        QCOMPARE(shared->currentName(), u"email/home"_s);
        QCOMPARE(shared->shownEntry()->password, u"h0me"_s);
        shared->close();
    }

private:
    QTemporaryDir m_dir;
    QString m_store;
};

QTEST_MAIN(PasswordsWindowTest)
#include "passwordswindowtest.moc"
