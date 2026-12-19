// SPDX-License-Identifier: GPL-3.0-or-later

#include "systemsettingsmodule.h"

#include <KIO/CommandLauncherJob>
#include <KLocalizedString>
#include <KPluginMetaData>

#include <QStandardPaths>

bool SystemSettingsModule::isInstalled(const QString &module)
{
    // QWidgets modules, such as KDE Connect's, are installed apart from the QML ones.
    return KPluginMetaData::findPluginById(QStringLiteral("plasma/kcms/systemsettings"), module).isValid()
        || KPluginMetaData::findPluginById(QStringLiteral("plasma/kcms/systemsettings_qwidgets"), module).isValid();
}

QString SystemSettingsModule::open(const QString &module, const QString &args, QObject *context, const std::function<void(const QString &error)> &failed)
{
    QString program = QStandardPaths::findExecutable(QStringLiteral("kcmshell6"));
    if (program.isEmpty()) {
        program = QStandardPaths::findExecutable(QStringLiteral("systemsettings"));
    }
    if (program.isEmpty()) {
        return i18nc("@info", "Neither kcmshell6 nor System Settings is installed.");
    }
    QStringList arguments{module};
    if (!args.isEmpty()) {
        arguments << QStringLiteral("--args") << args;
    }
    auto *job = new KIO::CommandLauncherJob(program, arguments);
    if (context && failed) {
        QObject::connect(job, &KJob::result, context, [failed](KJob *job) {
            if (job->error()) {
                failed(job->errorString());
            }
        });
    }
    job->start();
    return {};
}
