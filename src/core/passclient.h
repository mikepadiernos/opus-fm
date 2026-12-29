// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "fileencryption.h"

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

class QProcess;

/**
 * Runs the pass program for a password store (M37). Entry text is written to
 * pass on standard input and read from its output, never passed as an
 * argument. Standard input is closed otherwise, so pass never waits for an
 * answer; callers confirm overwriting and removal first. GnuPG asks for key
 * passphrases with its own pinentry.
 */
class PassClient : public QObject
{
    Q_OBJECT

public:
    struct Result {
        int exitCode = -1;
        QByteArray output;
        /// pass's or the system's error message, or an empty string on success.
        QString error;
        bool ok() const;
    };
    using Callback = std::function<void(const Result &result)>;
    using KeysCallback = std::function<void(const QList<FileEncryption::Key> &keys, const QString &error)>;

    explicit PassClient(const QString &directory, QObject *parent = nullptr);
    ~PassClient() override;

    QString directory() const;
    void setDirectory(const QString &directory);
    /// The pass program; found in PATH by default.
    QString program() const;
    void setProgram(const QString &program);
    /// Whether the pass program was found.
    bool isAvailable() const;
    /// Whether a command is still running.
    bool isBusy() const;

    void show(const QString &name, Callback done);
    /// Saves @p text, which holds the password on its first line, as @p name; @p overwrite replaces an existing entry.
    void insert(const QString &name, const QString &text, bool overwrite, Callback done);
    void move(const QString &from, const QString &to, bool overwrite, Callback done);
    void copy(const QString &from, const QString &to, bool overwrite, Callback done);
    /// Removes an entry, or a folder with everything in it when @p recursive.
    void remove(const QString &name, bool recursive, Callback done);
    /// Initializes the store, or @p folder in it, for @p keys, re-encrypting existing entries.
    void init(const QStringList &keys, const QString &folder, Callback done);
    /// Runs git in the store, such as {"pull"} or {"push"}; {"init"} goes through pass git init.
    void git(const QStringList &arguments, Callback done);
    /// Whether the store is kept in a Git repository.
    bool hasGit() const;

    /// The usable GnuPG keys that can encrypt, which a store can be initialized for.
    void encryptionKeys(KeysCallback done);

Q_SIGNALS:
    /// A command changed the store's entries.
    void storeChanged();

private:
    /// Reports that @p name exists, so that pass isn't asked to replace it; false when it doesn't exist.
    bool refuseExisting(const QString &name, const Callback &done);
    void finishLater(const Result &result, const Callback &done);
    void run(const QString &program, const QStringList &arguments, const QByteArray &input, bool changes, Callback done);

    QString m_directory;
    QString m_program;
    QList<QProcess *> m_processes;
};
