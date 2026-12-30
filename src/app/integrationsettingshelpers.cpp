// SPDX-License-Identifier: GPL-3.0-or-later

#include "integrationsettingshelpers.h"

#include "motioneffects.h"
#include "settingseffect.h"
#include "systemsettingsmodule.h"

#include <KLocalizedString>

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSet>
#include <QVariant>

namespace IntegrationSettings
{
namespace
{
/// Explains on the buttons that act outside Apply, OK and Cancel what they do, by object name.
void explainEffect(QPushButton *button)
{
    using SettingsEffect::Kind;
    static const QSet<QString> immediate{
        QStringLiteral("setDefaultFileManager"),
        QStringLiteral("installFileManagerActivation"),
        QStringLiteral("removeFileManagerActivation"),
        QStringLiteral("installFileChooserPortal"),
        QStringLiteral("restoreFileChooserPortal"),
        QStringLiteral("forgetFileChooserFolders"),
        QStringLiteral("kwinInstall"),
        QStringLiteral("kwinEnable"),
        QStringLiteral("kwinDisable"),
        QStringLiteral("kwinRemove"),
        QStringLiteral("folderGatesProtect"),
        QStringLiteral("folderGatesUnlock"),
        QStringLiteral("folderGatesLock"),
        QStringLiteral("folderGatesLockAll"),
        QStringLiteral("folderGatesChangePassword"),
        QStringLiteral("folderGatesRemove"),
    };
    // Each opens a System Settings module with openSettingsModule().
    static const QSet<QString> systemSettings{
        QStringLiteral("openDefaultApplications"),
        QStringLiteral("openNotificationSettings"),
        QStringLiteral("openShortcutSettings"),
        QStringLiteral("openActivitySettings"),
        QStringLiteral("openKdeConnectSettings"),
        QStringLiteral("openPlasmaSearchSettings"),
        QStringLiteral("openOnlineAccountsSettings"),
        QStringLiteral("openKWinScriptsSettings"),
        QStringLiteral("openKWinRulesSettings"),
        QStringLiteral("openBalooSettings"),
        QStringLiteral("openFileAssociationsSettings"),
        QStringLiteral("openEbookFileAssociationsSettings"),
        QStringLiteral("openDefaultApplicationsSettings"),
        QStringLiteral("openAutostartSettings"),
        QStringLiteral("openCloudSyncAutostartSettings"),
    };
    const QString name = button->objectName();
    if (immediate.contains(name)) {
        SettingsEffect::mark(button, Kind::Immediate);
    } else if (systemSettings.contains(name)) {
        SettingsEffect::mark(button, Kind::External, SettingsEffect::systemSettings());
    } else if (name == QLatin1String("openWalletManager")) {
        SettingsEffect::mark(button, Kind::External, i18nc("@info:tooltip the KDE application", "KDE Wallet Manager"));
    } else if (name == QLatin1String("manageNextcloudAccounts")) {
        SettingsEffect::mark(button, Kind::Manager);
    }
}
}

QObject *serviceOwner(QWidget *parent)
{
    if (!parent) {
        return nullptr;
    }
    if (QObject *owner = parent->property("opusServiceOwner").value<QObject *>()) {
        return owner;
    }
    return parent;
}

QLabel *statusLabel(const QString &name)
{
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}

QPushButton *actionButton(const QString &name, const QString &text)
{
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    explainEffect(button);
    return button;
}

QHBoxLayout *buttonRow(const QList<QPushButton *> &buttons)
{
    auto *row = new QHBoxLayout;
    for (QPushButton *button : buttons) {
        row->addWidget(button);
    }
    row->addStretch();
    return row;
}

KMessageWidget *messageWidget(const QString &name)
{
    auto *message = new KMessageWidget;
    message->setObjectName(name);
    message->setWordWrap(true);
    message->setCloseButtonVisible(true);
    message->hide();
    return message;
}

void report(KMessageWidget *message, KMessageWidget::MessageType type, const QString &text)
{
    message->setMessageType(type);
    message->setText(text);
    MotionEffects::showMessage(message);
}

void openSettingsModule(const QString &module, const QString &missing, KMessageWidget *message, const QString &args)
{
    if (!SystemSettingsModule::isInstalled(module)) {
        report(message, KMessageWidget::Error, missing);
        return;
    }
    const auto launchFailed = [message](const QString &error) {
        report(message, KMessageWidget::Error, i18nc("@info %1 is an error message", "Could not open System Settings: %1", error));
    };
    if (const QString error = SystemSettingsModule::open(module, args, message, launchFailed); !error.isEmpty()) {
        launchFailed(error);
    }
}
}
