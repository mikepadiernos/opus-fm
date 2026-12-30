// SPDX-License-Identifier: GPL-3.0-or-later

// Preferences › Tools › Passwords (M38).

#include "settingsdialog.h"

#include "passwordstore.h"
#include "settingswidgets.h"

#include <KLocalizedString>
#include <KUrlRequester>

#include <QCheckBox>
#include <QDir>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>

using SettingsWidgets::checkBox;

QWidget *SettingsDialog::createPasswordsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("passwordsSettingsPage"));
    auto *form = new QFormLayout(page);
    auto *folder = new KUrlRequester(page);
    folder->setObjectName(QStringLiteral("kcfg_PasswordStoreFolder"));
    folder->setMode(KFile::Directory | KFile::LocalOnly);
    folder->setPlaceholderText(QDir::toNativeSeparators(PasswordStore::defaultDirectory()));
    form->addRow(i18nc("@label:chooser", "Password store:"), folder);

    auto *seconds = new QSpinBox(page);
    seconds->setObjectName(QStringLiteral("kcfg_PasswordClipboardSeconds"));
    seconds->setRange(5, 600);
    seconds->setSuffix(i18nc("@item:valuesuffix", " seconds"));
    form->addRow(i18nc("@label:spinbox", "Clear copied passwords after:"), seconds);
    auto *length = new QSpinBox(page);
    length->setObjectName(QStringLiteral("kcfg_PasswordLength"));
    length->setRange(PasswordStore::minimumLength, PasswordStore::maximumLength);
    length->setSuffix(i18nc("@item:valuesuffix", " characters"));
    form->addRow(i18nc("@label:spinbox", "Generated password length:"), length);
    form->addRow(QString(), checkBox(QStringLiteral("PasswordSymbols"), i18nc("@option:check", "Include symbols in generated passwords")));
    form->addRow(QString(), checkBox(QStringLiteral("PasswordsRevealed"), i18nc("@option:check", "Show passwords without revealing them first")));

    auto *notice = new QLabel(i18nc("@info",
                                    "Leave the store empty to use PASSWORD_STORE_DIR, or .password-store in your home folder, as pass does. "
                                    "Passwords are read and saved with the pass program and your GnuPG keys. Copied passwords are hidden from "
                                    "Klipper's history and cleared when Plasma Opus quits. Changes apply to the Passwords window at once."),
                              page);
    notice->setObjectName(QStringLiteral("passwordsSettingsNotice"));
    notice->setWordWrap(true);
    form->addRow(notice);
    return page;
}
