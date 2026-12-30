// SPDX-License-Identifier: GPL-3.0-or-later

#include "passwordentrydialog.h"

#include "settings.h"
#include "symbolicicon.h"

#include <KLocalizedString>
#include <KPasswordLineEdit>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

PasswordEntryDialog::PasswordEntryDialog(const QString &name, const PasswordStore::Entry &entry, const QStringList &existing, bool editing, QWidget *parent)
    : QDialog(parent)
    , m_name(new QLineEdit(name, this))
    , m_password(new KPasswordLineEdit(this))
    , m_length(new QSpinBox(this))
    , m_symbols(new QCheckBox(i18nc("@option:check", "Symbols"), this))
    , m_extra(new QPlainTextEdit(entry.extra, this))
    , m_problem(new QLabel(this))
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this))
    , m_existing(existing)
    , m_editing(editing)
{
    setObjectName(u"passwordEntryDialog"_s);
    setWindowTitle(editing ? i18nc("@title:window", "Edit Password") : i18nc("@title:window", "Add Password"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;

    m_name->setObjectName(u"passwordEntryName"_s);
    m_name->setReadOnly(editing);
    m_name->setPlaceholderText(i18nc("@info:placeholder", "folder/name"));
    m_name->setToolTip(i18nc("@info:tooltip", "Slashes put the entry in folders, such as email/work."));
    form->addRow(i18nc("@label:textbox", "&Name:"), m_name);

    m_password->setObjectName(u"passwordEntryPassword"_s);
    m_password->setRevealPasswordMode(KPassword::RevealMode::Always);
    m_password->setPassword(entry.password);
    form->addRow(i18nc("@label:textbox", "&Password:"), m_password);

    auto *generator = new QHBoxLayout;
    m_length->setObjectName(u"passwordEntryLength"_s);
    m_length->setRange(PasswordStore::minimumLength, PasswordStore::maximumLength);
    m_length->setValue(Settings::passwordLength());
    m_length->setSuffix(i18nc("@item:valuesuffix characters", " characters"));
    m_length->setAccessibleName(i18nc("@label:spinbox", "Length"));
    m_symbols->setObjectName(u"passwordEntrySymbols"_s);
    m_symbols->setChecked(Settings::passwordSymbols());
    auto *generate = new QPushButton(SymbolicIcon::fromTheme(u"password-generate"_s), i18nc("@action:button", "&Generate"), this);
    generate->setObjectName(u"passwordEntryGenerate"_s);
    generate->setToolTip(i18nc("@info:tooltip", "Replace the password with a random one of this length"));
    generator->addWidget(m_length);
    generator->addWidget(m_symbols);
    generator->addWidget(generate);
    generator->addStretch();
    form->addRow(QString(), generator);

    m_extra->setObjectName(u"passwordEntryExtra"_s);
    m_extra->setTabChangesFocus(true);
    m_extra->setPlaceholderText(i18nc("@info:placeholder", "login: name\nurl: https://example.com\notpauth://totp/…"));
    form->addRow(i18nc("@label:textbox", "&Other lines:"), m_extra);
    layout->addLayout(form);

    m_problem->setObjectName(u"passwordEntryProblem"_s);
    m_problem->setWordWrap(true);
    m_problem->setVisible(false);
    layout->addWidget(m_problem);
    layout->addWidget(m_buttons);

    connect(generate, &QPushButton::clicked, this, &PasswordEntryDialog::generate);
    connect(m_name, &QLineEdit::textChanged, this, &PasswordEntryDialog::validate);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    if (!editing && entry.password.isEmpty()) {
        this->generate();
    }
    validate();
    if (editing) {
        m_password->setFocus();
    } else {
        m_name->setFocus();
        m_name->end(false);
    }
    resize(520, sizeHint().height());
}

QString PasswordEntryDialog::name() const
{
    return PasswordStore::normalizedName(m_name->text());
}

QString PasswordEntryDialog::text() const
{
    return PasswordStore::compose(m_password->password(), m_extra->toPlainText());
}

QString PasswordEntryDialog::password() const
{
    return m_password->password();
}

void PasswordEntryDialog::generate()
{
    m_password->setPassword(PasswordStore::generate(m_length->value(), m_symbols->isChecked()));
}

void PasswordEntryDialog::validate()
{
    QString problem;
    const QString entry = name();
    if (!m_editing) {
        if (entry.isEmpty() || m_name->text().trimmed().endsWith(u'/')) {
            problem = i18nc("@info", "Enter a name for the entry.");
        } else if (!PasswordStore::isValidName(entry)) {
            problem = i18nc("@info", "Names can't be empty between slashes, start with a dot or a dash, or contain control characters.");
        } else if (m_existing.contains(entry)) {
            problem = i18nc("@info", "An entry with this name already exists. Edit it instead, or choose another name.");
        }
    }
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty() && !m_name->text().isEmpty());
    m_buttons->button(QDialogButtonBox::Save)->setEnabled(problem.isEmpty());
}
