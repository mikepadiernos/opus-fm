// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "passwordstore.h"

#include <QDialog>

class KPasswordLineEdit;
class QCheckBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

/**
 * Adds or edits a password store entry (M37): its name, its password, which
 * can be generated, and its other lines, such as login: and url: fields.
 */
class PasswordEntryDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param name the entry to edit, or the folder to add it in followed by a slash
     * @param entry the decrypted entry to edit; empty when adding
     * @param existing the store's entries, so that adding doesn't replace one
     * @param editing whether an entry is edited; its name can't change here
     */
    PasswordEntryDialog(const QString &name, const PasswordStore::Entry &entry, const QStringList &existing, bool editing, QWidget *parent = nullptr);

    QString name() const;
    /// The entry's text as pass stores it.
    QString text() const;
    QString password() const;
    /// Replaces the password with a generated one of the chosen length and characters.
    void generate();

private:
    void validate();

    QLineEdit *m_name;
    KPasswordLineEdit *m_password;
    QSpinBox *m_length;
    QCheckBox *m_symbols;
    QPlainTextEdit *m_extra;
    QLabel *m_problem;
    QDialogButtonBox *m_buttons;
    QStringList m_existing;
    bool m_editing;
};
