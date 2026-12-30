// SPDX-License-Identifier: GPL-3.0-or-later

// Preferences › Security › Administrator (M42).

#include "settingsdialog.h"

#include "adminauthentication.h"
#include "adminmode.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "symbolicicon.h"

#include <KIO/CommandLauncherJob>
#include <KIO/JobUiDelegateFactory>
#include <KLocalizedString>

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using SettingsWidgets::checkBox;

QWidget *SettingsDialog::createAdministratorPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("administratorSettingsPage"));
    auto *layout = new QVBoxLayout(page);

    auto *actions = new QGroupBox(i18nc("@title:group", "Administrator Actions"));
    actions->setObjectName(QStringLiteral("administratorActionsGroup"));
    auto *actionsLayout = new QVBoxLayout(actions);
    actionsLayout->addWidget(
        checkBox(QStringLiteral("OfferAdministratorRetry"), i18nc("@option:check", "Offer to retry operations as an administrator when access is denied")));
    actionsLayout->addWidget(
        checkBox(QStringLiteral("AdministratorFingerprintHint"), i18nc("@option:check", "Say whether Plasma accepts a fingerprint for administrator actions")));
    auto *note = new QLabel(i18nc("@info",
                                  "Plasma Opus never runs sudo or asks for your password. Administrator actions go through KIO's admin worker, "
                                  "and Plasma's authorization prompt asks you to authenticate, with a fingerprint when the system allows it."));
    note->setWordWrap(true);
    actionsLayout->addWidget(note);
    layout->addWidget(actions);

    auto *authentication = new QGroupBox(i18nc("@title:group", "Authentication"));
    authentication->setObjectName(QStringLiteral("administratorAuthenticationGroup"));
    auto *form = new QFormLayout(authentication);
    auto *worker = new QLabel;
    worker->setObjectName(QStringLiteral("administratorWorkerStatus"));
    worker->setWordWrap(true);
    worker->setTextFormat(Qt::PlainText);
    worker->setText(AdminMode::isAvailable() ? i18nc("@info", "kio-admin is installed, so local folders can be changed as an administrator.")
                                             : i18nc("@info",
                                                     "kio-admin isn't installed, so nothing can be done as an administrator. Install the kio-admin "
                                                     "package with your distribution's package manager."));
    form->addRow(i18nc("@label", "Administrator worker:"), worker);
    auto *fingerprint = new QLabel(AdminAuthentication::statusText({}));
    fingerprint->setObjectName(QStringLiteral("administratorFingerprintStatus"));
    fingerprint->setWordWrap(true);
    fingerprint->setTextFormat(Qt::PlainText);
    form->addRow(i18nc("@label", "Fingerprint:"), fingerprint);
    auto *buttons = new QHBoxLayout;
    auto *setUp = new QPushButton(SymbolicIcon::fromTheme(QStringLiteral("fingerprint")), i18nc("@action:button", "Set Up Fingerprint…"));
    setUp->setObjectName(QStringLiteral("administratorFingerprintSetup"));
    setUp->setToolTip(i18nc("@info:tooltip", "Enroll your fingers in System Settings › Users"));
    SettingsEffect::mark(setUp, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    auto *check = new QPushButton(SymbolicIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("@action:button", "Check Again"));
    check->setObjectName(QStringLiteral("administratorFingerprintCheck"));
    check->setToolTip(i18nc("@info:tooltip", "Read the fingerprint reader and enrolled fingers again"));
    SettingsEffect::mark(check, SettingsEffect::Kind::Immediate);
    buttons->addWidget(setUp);
    buttons->addWidget(check);
    buttons->addStretch();
    form->addRow(buttons);
    layout->addWidget(authentication);
    layout->addStretch();

    auto *reader = new AdminAuthentication::FingerprintReader(page);
    connect(reader, &AdminAuthentication::FingerprintReader::finished, fingerprint, [fingerprint](const AdminAuthentication::FingerprintStatus &status) {
        fingerprint->setText(AdminAuthentication::statusText(status));
    });
    connect(check, &QPushButton::clicked, reader, [reader, fingerprint] {
        fingerprint->setText(AdminAuthentication::statusText({}));
        reader->read();
    });
    connect(setUp, &QPushButton::clicked, page, [page] {
        const QStringList command = AdminAuthentication::fingerprintSetupCommand();
        auto *job = new KIO::CommandLauncherJob(command.first(), command.mid(1), page);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, page->window()));
        job->start();
    });
    reader->read();
    return page;
}
