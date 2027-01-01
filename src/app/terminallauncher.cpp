// SPDX-License-Identifier: GPL-3.0-or-later

#include "terminallauncher.h"

#include "dbusasync.h"
#include "fileoperations.h"
#include "foldergates.h"

#include <KIO/CommandLauncherJob>
#include <KLocalizedString>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusMessage>
#include <QDeadlineTimer>
#include <QTimer>
#include <QUrl>
#include <QWidget>

#include <memory>

using TerminalProviders::Provider;

namespace
{
enum class Attempt {
    Done,
    Retry,
};

bool isNotReady(const QDBusError &error)
{
    switch (error.type()) {
    case QDBusError::ServiceUnknown:
    case QDBusError::UnknownObject:
    case QDBusError::UnknownInterface:
    case QDBusError::UnknownMethod:
        return true;
    default:
        return false;
    }
}

// Yakuake registers its service before its session object, so a Yakuake that
// is still starting can answer that the object is unknown. The calls don't
// wait for Yakuake, so a hung Yakuake doesn't freeze the window.
using AttemptDone = std::function<void(Attempt)>;
constexpr int YakuakeTimeout = 5000;

QDBusMessage yakuakeCall(const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message =
        QDBusMessage::createMethodCall(TerminalProviders::yakuakeService(), QStringLiteral("/yakuake/sessions"), QStringLiteral("org.kde.yakuake"), method);
    message.setArguments(arguments);
    return message;
}

void runInYakuakeSession(const QString &directory, int sessionId, QObject *context, const TerminalLauncher::Report &report, const AttemptDone &done)
{
    DBusAsync::call(
        yakuakeCall(QStringLiteral("terminalIdsForSessionId"), {sessionId}),
        context,
        [directory, context, report, done](const QDBusMessage &terminals) {
            const int terminal = DBusAsync::hasValue(terminals) ? TerminalProviders::firstYakuakeTerminalId(terminals.arguments().constFirst().toString()) : -1;
            // Without the new session's terminal, the command isn't typed into another
            // one, such as Yakuake's active terminal, which could be running a program.
            if (terminal < 0) {
                report(i18nc("@info:status", "Yakuake opened a session but did not report its terminal, so it starts in Yakuake's default folder."));
                done(Attempt::Done);
                return;
            }
            DBusAsync::call(
                yakuakeCall(QStringLiteral("runCommandInTerminal"), {terminal, TerminalProviders::yakuakeChangeDirectoryCommand(directory)}),
                context,
                [directory, report, done](const QDBusMessage &ran) {
                    if (ran.type() == QDBusMessage::ErrorMessage) {
                        report(i18nc("@info:status %1 is the reason", "Yakuake opened a session but could not change its folder: %1", ran.errorMessage()));
                    } else {
                        report(i18nc("@info:status %1 is a folder",
                                     "Opened a Yakuake session in %1. Use Yakuake's shortcut to show it if it is hidden.",
                                     directory));
                    }
                    done(Attempt::Done);
                },
                YakuakeTimeout);
        },
        YakuakeTimeout);
}

void addYakuakeSession(const QString &directory, bool retryWhenNotReady, QObject *context, const TerminalLauncher::Report &report, const AttemptDone &done)
{
    DBusAsync::call(
        yakuakeCall(QStringLiteral("addSession")),
        context,
        [directory, retryWhenNotReady, context, report, done](const QDBusMessage &session) {
            if (!DBusAsync::hasValue(session)) {
                const QDBusError error(session);
                if (retryWhenNotReady && isNotReady(error)) {
                    done(Attempt::Retry);
                    return;
                }
                report(i18nc("@info:status %1 is the reason", "Could not open a Yakuake session: %1", error.message()));
                done(Attempt::Done);
                return;
            }
            runInYakuakeSession(directory, session.arguments().constFirst().toInt(), context, report, done);
        },
        YakuakeTimeout);
}

void openYakuake(const QString &directory, QObject *context, const TerminalLauncher::Report &report)
{
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    if (!bus) {
        report(i18nc("@info:status", "Yakuake cannot be reached because the D-Bus session bus is unavailable."));
        return;
    }
    if (bus->isServiceRegistered(TerminalProviders::yakuakeService())) {
        addYakuakeSession(directory, false, context, report, [](Attempt) { });
        return;
    }
    auto *poll = new QTimer(context);
    auto finish = [poll] {
        poll->stop();
        poll->deleteLater();
    };
    const QDeadlineTimer deadline(TerminalLauncher::yakuakeStartTimeoutMs);
    poll->setInterval(250);
    // Set while an attempt waits for Yakuake, so polls don't start another.
    auto attempting = std::make_shared<bool>(false);
    QObject::connect(poll, &QTimer::timeout, poll, [directory, report, deadline, finish, poll, attempting] {
        if (*attempting) {
            return;
        }
        const bool lastAttempt = deadline.hasExpired();
        QDBusConnectionInterface *interface = QDBusConnection::sessionBus().interface();
        if (interface && interface->isServiceRegistered(TerminalProviders::yakuakeService())) {
            *attempting = true;
            addYakuakeSession(directory, !lastAttempt, poll, report, [finish, attempting](Attempt attempt) {
                *attempting = false;
                if (attempt == Attempt::Done) {
                    finish();
                }
            });
            return;
        }
        if (lastAttempt) {
            report(i18nc("@info:status %1 is a number of seconds", "Yakuake did not start within %1 seconds.", TerminalLauncher::yakuakeStartTimeoutMs / 1000));
            finish();
        }
    });
    auto *job = new KIO::CommandLauncherJob(TerminalProviders::executable(Provider::Yakuake), {}, context);
    job->setDesktopName(TerminalProviders::desktopName(Provider::Yakuake));
    QObject::connect(job, &KJob::result, poll, [report, finish](KJob *finished) {
        if (finished->error()) {
            report(i18nc("@info:status %1 is the reason", "Could not start Yakuake: %1", finished->errorString()));
            finish();
        }
    });
    poll->start();
    job->start();
}
}

void TerminalLauncher::open(Provider provider, const QUrl &folder, QWidget *window, const Report &report)
{
    const QString directory = TerminalProviders::localDirectory(folder);
    if (directory.isEmpty()) {
        report(i18nc("@info:status", "Terminals can only start in an existing local folder."));
        return;
    }
    if (FolderGates::instance()->isLocked(folder) || FolderGates::instance()->isLocked(QUrl::fromLocalFile(directory))) {
        report(i18nc("@info:status", "Terminals cannot start in a folder that is protected with a password until it is unlocked."));
        return;
    }
    // Yakuake types a cd command into its shell, and Konsole replaces
    // environment variables in a session's folder, so either could act on a
    // crafted folder name rather than open it.
    if (provider == Provider::Yakuake && TerminalProviders::hasControlCharacters(directory)) {
        report(i18nc("@info:status", "Yakuake cannot open a folder whose path contains control characters, such as a line break."));
        return;
    }
    if (provider != Provider::Yakuake && TerminalProviders::konsoleReplaces(directory)) {
        report(i18nc("@info:status %1 is a folder",
                     "Terminals cannot start in %1 because its path contains a $ followed by the name of an environment variable, which the terminal "
                     "would replace.",
                     directory));
        return;
    }
    if (provider == Provider::SystemDefault) {
        FileOperations::openTerminal(QUrl::fromLocalFile(directory), window);
        return;
    }
    const QString unavailable = TerminalProviders::unavailableReason(provider);
    if (!unavailable.isEmpty()) {
        report(unavailable);
        return;
    }
    QObject *context = window ? static_cast<QObject *>(window) : QCoreApplication::instance();
    if (provider == Provider::Yakuake) {
        openYakuake(directory, context, report);
        return;
    }
    auto *job = new KIO::CommandLauncherJob(TerminalProviders::executable(provider), TerminalProviders::launchArguments(provider, directory), context);
    job->setDesktopName(TerminalProviders::desktopName(provider));
    job->setWorkingDirectory(directory);
    QObject::connect(job, &KJob::result, context, [provider, report](KJob *finished) {
        if (finished->error()) {
            report(i18nc("@info:status %1 is a terminal application, %2 the reason",
                         "Could not start %1: %2",
                         TerminalProviders::name(provider),
                         finished->errorString()));
        }
    });
    job->start();
}
