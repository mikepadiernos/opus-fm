// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "passwordstore.h"

#include <QMainWindow>
#include <QPointer>
#include <QTimer>

#include <optional>

class KMessageWidget;
class KPasswordLineEdit;
class PassClient;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSortFilterProxyModel;
class QStackedWidget;
class QStandardItem;
class QStandardItemModel;
class QToolButton;
class QTreeView;

/**
 * The Passwords window (M37), which manages a pass password store. It opens
 * from Tools › Passwords… in a file manager window, on its own with
 * opus-fm --passwords, and from .gpg files inside the store. Entries are
 * decrypted only while shown and are forgotten when another entry is
 * selected or the window is closed.
 */
class PasswordsWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Role {
        /// The entry or folder name relative to the store.
        NameRole = Qt::UserRole + 1,
        IsFolderRole,
    };

    explicit PasswordsWindow(QWidget *parent = nullptr);
    ~PasswordsWindow() override;

    /// The Passwords window of this process, created on first use.
    static PasswordsWindow *shared();

    PassClient *client() const;
    QString storeDirectory() const;
    /// Shows, raises and activates the window.
    void present();
    /// Presents the window with @p name selected and shown.
    void showEntry(const QString &name);
    /// Presents the window with the folder @p name selected; empty for the store.
    void showFolder(const QString &name);
    /// Lists the store again, keeping the selection.
    void reload();

    /// The selected entry or folder name, or an empty string.
    QString currentName() const;
    bool currentIsFolder() const;
    /// The entry shown, once decrypted.
    std::optional<PasswordStore::Entry> shownEntry() const;

    /// Saves @p text as @p name, then selects it.
    void saveEntry(const QString &name, const QString &text, bool overwrite);
    /// Renames or moves an entry or folder, or copies it when @p keep.
    void moveEntry(const QString &from, const QString &to, bool keep, bool overwrite);
    void removeEntry(const QString &name, bool folder);

    /// Copies the shown entry's password, a field or the current one-time password as a secret.
    void copyPassword();
    void copyField(const QString &name);
    void copyOneTimePassword();

Q_SIGNALS:
    /// An entry was decrypted and shown, or failed to.
    void entryShown(const QString &name, bool ok);
    /// A command that changes the store finished.
    void commandFinished(bool ok, const QString &message);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QAction *createAction(const QString &name, const QString &icon, const QString &text, const QString &toolTip);
    void updateActions();
    void updateStoreMessage();
    void selectName(const QString &name);
    QStandardItem *itemFor(const QString &name) const;
    void currentChanged();
    void decrypt(const QString &name);
    void showDetails();
    void clearDetails();
    void updateOneTimePassword();
    void reportCommand(bool ok, const QString &message);

    void addEntry();
    void editEntry();
    void renameOrCopy(bool keep);
    void removeSelected();
    void initializeStore();
    void runGit(const QStringList &arguments, const QString &doing, const QString &done);

    PassClient *m_client;
    QStandardItemModel *m_model;
    QSortFilterProxyModel *m_proxy;
    QTreeView *m_view;
    QLineEdit *m_filter;
    KMessageWidget *m_message;
    QStackedWidget *m_details;
    QLabel *m_placeholder;
    QLabel *m_title;
    KPasswordLineEdit *m_password;
    QWidget *m_otpRow;
    QLabel *m_otp;
    QLabel *m_otpRemaining;
    QWidget *m_fields;
    QFormLayout *m_fieldsLayout;
    QPlainTextEdit *m_notes;
    QFormLayout *m_form = nullptr;
    QTimer m_otpTimer;

    QAction *m_add = nullptr;
    QAction *m_edit = nullptr;
    QAction *m_rename = nullptr;
    QAction *m_duplicate = nullptr;
    QAction *m_remove = nullptr;
    QAction *m_copyPassword = nullptr;
    QAction *m_copyOtp = nullptr;
    QAction *m_pull = nullptr;
    QAction *m_push = nullptr;
    QAction *m_initialize = nullptr;

    QString m_shownName;
    std::optional<PasswordStore::Entry> m_entry;
    /// The entry being decrypted, so that a late answer for another entry is ignored.
    QString m_decrypting;
    QString m_directory;
};
