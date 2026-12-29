// SPDX-License-Identifier: GPL-3.0-or-later

#include "passclient.h"

#include "passwordstore.h"

#include <KLocalizedString>

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

bool PassClient::Result::ok() const
{
    return exitCode == 0 && error.isEmpty();
}

PassClient::PassClient(const QString &directory, QObject *parent)
    : QObject(parent)
    , m_directory(directory)
    , m_program(QStandardPaths::findExecutable(u"pass"_s))
{
}

PassClient::~PassClient()
{
    for (QProcess *process : std::as_const(m_processes)) {
        process->disconnect(this);
        process->kill();
        process->waitForFinished(1000);
    }
}

QString PassClient::directory() const
{
    return m_directory;
}

void PassClient::setDirectory(const QString &directory)
{
    m_directory = directory;
}

QString PassClient::program() const
{
    return m_program;
}

void PassClient::setProgram(const QString &program)
{
    m_program = program;
}

bool PassClient::isAvailable() const
{
    return !m_program.isEmpty() && QFileInfo(m_program).isExecutable();
}

bool PassClient::isBusy() const
{
    return !m_processes.isEmpty();
}

bool PassClient::hasGit() const
{
    return QFileInfo::exists(QDir(m_directory).filePath(u".git"_s));
}

bool PassClient::refuseExisting(const QString &name, const Callback &done)
{
    if (!QFileInfo::exists(QDir(m_directory).filePath(name + PasswordStore::suffix))) {
        return false;
    }
    Result result;
    result.error = i18nc("@info %1 is an entry", "“%1” already exists.", name);
    finishLater(result, done);
    return true;
}

void PassClient::finishLater(const Result &result, const Callback &done)
{
    // Results always arrive after the call returns, as they do from pass.
    QMetaObject::invokeMethod(
        this,
        [result, done] {
            done(result);
        },
        Qt::QueuedConnection);
}

void PassClient::show(const QString &name, Callback done)
{
    run(m_program, {u"show"_s, u"--"_s, name}, {}, false, std::move(done));
}

void PassClient::insert(const QString &name, const QString &text, bool overwrite, Callback done)
{
    // Without --force, pass asks on standard input whether to replace the entry, and would read the entry's first line as the answer.
    if (!overwrite && refuseExisting(name, done)) {
        return;
    }
    QStringList arguments{u"insert"_s, u"--multiline"_s};
    if (overwrite) {
        arguments.append(u"--force"_s);
    }
    arguments += {u"--"_s, name};
    run(m_program, arguments, text.toUtf8(), true, std::move(done));
}

void PassClient::move(const QString &from, const QString &to, bool overwrite, Callback done)
{
    if (!overwrite && refuseExisting(to, done)) {
        return;
    }
    QStringList arguments{u"mv"_s};
    if (overwrite) {
        arguments.append(u"--force"_s);
    }
    arguments += {u"--"_s, from, to};
    run(m_program, arguments, {}, true, std::move(done));
}

void PassClient::copy(const QString &from, const QString &to, bool overwrite, Callback done)
{
    if (!overwrite && refuseExisting(to, done)) {
        return;
    }
    QStringList arguments{u"cp"_s};
    if (overwrite) {
        arguments.append(u"--force"_s);
    }
    arguments += {u"--"_s, from, to};
    run(m_program, arguments, {}, true, std::move(done));
}

void PassClient::remove(const QString &name, bool recursive, Callback done)
{
    QStringList arguments{u"rm"_s, u"--force"_s};
    if (recursive) {
        arguments.append(u"--recursive"_s);
    }
    arguments += {u"--"_s, name};
    run(m_program, arguments, {}, true, std::move(done));
}

void PassClient::init(const QStringList &keys, const QString &folder, Callback done)
{
    QStringList arguments{u"init"_s};
    if (!folder.isEmpty()) {
        arguments.append(u"--path="_s + folder);
    }
    arguments.append(u"--"_s);
    arguments += keys;
    run(m_program, arguments, {}, true, std::move(done));
}

void PassClient::git(const QStringList &arguments, Callback done)
{
    // pass git exits with 0 even when Git fails, so only init, which also sets up
    // the GnuPG diff driver, goes through pass; Git runs in the store otherwise.
    if (arguments.value(0) == u"init"_s) {
        run(m_program, QStringList{u"git"_s} + arguments, {}, true, std::move(done));
        return;
    }
    run(QStandardPaths::findExecutable(u"git"_s), QStringList{u"-C"_s, m_directory} + arguments, {}, true, std::move(done));
}

void PassClient::encryptionKeys(KeysCallback done)
{
    const QString gpg = FileEncryption::findExecutable(FileEncryption::Tool::GnuPG);
    if (gpg.isEmpty()) {
        QMetaObject::invokeMethod(
            this,
            [done = std::move(done)] {
                done({}, FileEncryption::missingText(FileEncryption::Tool::GnuPG));
            },
            Qt::QueuedConnection);
        return;
    }
    run(gpg, FileEncryption::listKeysArguments(false), {}, false, [done = std::move(done)](const Result &result) {
        QList<FileEncryption::Key> keys = result.ok() ? FileEncryption::parseKeys(result.output) : QList<FileEncryption::Key>();
        keys.removeIf([](const FileEncryption::Key &key) {
            return key.unusable || !key.canEncrypt;
        });
        done(keys, result.error);
    });
}

void PassClient::run(const QString &program, const QStringList &arguments, const QByteArray &input, bool changes, Callback done)
{
    if (program.isEmpty() || !QFileInfo(program).isExecutable()) {
        Result result;
        if (program.isEmpty() && program != m_program) {
            result.error = i18nc("@info", "Git isn't installed.");
        } else {
            result.error = program == m_program ? i18nc("@info", "pass isn't installed. Install the pass package to manage the password store.")
                                                : i18nc("@info %1 is a program", "%1 isn't installed.", program);
        }
        finishLater(result, done);
        return;
    }
    auto *process = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"PASSWORD_STORE_DIR"_s, m_directory);
    // Git and SSH must not wait for answers on a terminal nobody sees.
    environment.insert(u"GIT_TERMINAL_PROMPT"_s, u"0"_s);
    process->setProcessEnvironment(environment);
    process->setWorkingDirectory(QFileInfo(m_directory).isDir() ? m_directory : QDir::homePath());
    process->setProgram(program);
    process->setArguments(arguments);
    m_processes.append(process);
    const auto finish = [this, process, changes, done](Result result) {
        m_processes.removeOne(process);
        process->deleteLater();
        if (changes) {
            Q_EMIT storeChanged();
        }
        done(result);
    };
    connect(process, &QProcess::errorOccurred, this, [process, finish](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) {
            return;
        }
        Result result;
        result.error = i18nc("@info %1 is a program, %2 an error", "%1 couldn't be started: %2", process->program(), process->errorString());
        finish(result);
    });
    connect(process, &QProcess::finished, this, [process, finish](int exitCode, QProcess::ExitStatus status) {
        Result result;
        result.exitCode = status == QProcess::NormalExit ? exitCode : -1;
        result.output = process->readAllStandardOutput();
        if (result.exitCode != 0) {
            result.error = QString::fromUtf8(process->readAllStandardError()).trimmed();
            if (result.error.isEmpty()) {
                result.error = status == QProcess::NormalExit
                    ? i18nc("@info %1 is a program, %2 a number", "%1 stopped with exit code %2.", QFileInfo(process->program()).fileName(), exitCode)
                    : i18nc("@info %1 is a program", "%1 stopped unexpectedly.", QFileInfo(process->program()).fileName());
            }
        }
        finish(result);
    });
    process->start();
    if (!input.isEmpty()) {
        process->write(input);
    }
    process->closeWriteChannel();
}
