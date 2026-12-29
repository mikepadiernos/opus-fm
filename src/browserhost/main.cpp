// SPDX-License-Identifier: GPL-3.0-or-later

// The native messaging host of the Plasma Opus browser extension (M39).
// Browsers start it and speak to it on stdin and stdout, each message a
// native-endian length followed by JSON, so nothing else may be written to
// stdout. Downloads reach Plasma Opus over D-Bus, never on a command line,
// because they can carry cookies.

#include "appidentity.h"
#include "browserintegration.h"
#include "downloadcapture.h"
#include "opusfm_version.h"
#include "settings.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDeadlineTimer>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QThread>

#include <cstdio>
#include <cstring>

namespace
{
QString fileManagerExecutable()
{
    const QString sibling = QDir(QCoreApplication::applicationDirPath()).filePath(AppIdentity::componentName());
    if (QFileInfo(sibling).isExecutable()) {
        return sibling;
    }
    return QStandardPaths::findExecutable(AppIdentity::componentName());
}

/// Hands links to Plasma Opus's Downloads, starting Downloads when Plasma Opus isn't running.
QString deliver(const QByteArray &linksJson)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return i18nc("@info", "Plasma Opus can't be reached because there is no session bus.");
    }
    const QString service = AppIdentity::dbusServiceName();
    if (!bus.interface()->isServiceRegistered(service)) {
        const QString program = fileManagerExecutable();
        if (program.isEmpty() || !QProcess::startDetached(program, {QStringLiteral("--downloads")})) {
            return i18nc("@info", "Plasma Opus couldn't be started.");
        }
    }
    // A Plasma Opus that has just started registers its name before the Downloads object.
    const QDeadlineTimer deadline(std::chrono::seconds(30));
    QString error;
    do {
        QDBusMessage call =
            QDBusMessage::createMethodCall(service, QStringLiteral("/Downloads"), QStringLiteral("org.kde.opusfilemanager.Downloads1"), QStringLiteral("Add"));
        call << QString::fromUtf8(linksJson);
        const QDBusMessage reply = bus.call(call, QDBus::Block, 10000);
        if (reply.type() == QDBusMessage::ReplyMessage) {
            return reply.arguments().value(0).toBool() ? QString() : i18nc("@info", "Plasma Opus found nothing it can download.");
        }
        error = reply.errorMessage();
        QThread::msleep(250);
    } while (!deadline.hasExpired());
    return i18nc("@info %1 is an error", "Plasma Opus didn't take the download: %1", error);
}

bool readExactly(char *data, size_t size)
{
    return std::fread(data, 1, size, stdin) == size;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    // Settings are read from Plasma Opus's own configuration.
    QCoreApplication::setApplicationName(AppIdentity::componentName());
    QCoreApplication::setApplicationVersion(QStringLiteral(OPUSFM_VERSION_STRING));
    KLocalizedString::setApplicationDomain("opus-file-manager");

    // Browsers also pass the extension's origin as an argument; it isn't needed.
    while (true) {
        quint32 length = 0;
        if (!readExactly(reinterpret_cast<char *>(&length), sizeof(length)) || length > BrowserIntegration::maximumMessage) {
            break;
        }
        QByteArray buffer(sizeof(length) + length, '\0');
        std::memcpy(buffer.data(), &length, sizeof(length));
        if (length > 0 && !readExactly(buffer.data() + sizeof(length), length)) {
            break;
        }
        QString error;
        const std::optional<QJsonObject> message = BrowserIntegration::takeMessage(buffer, &error);
        QJsonObject answer;
        if (message) {
            Settings::self()->load();
            answer = BrowserIntegration::handle(*message, DownloadCapture::current(), deliver, QCoreApplication::applicationVersion());
        } else {
            answer = {{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}};
        }
        const QByteArray encoded = BrowserIntegration::encodeMessage(answer);
        std::fwrite(encoded.constData(), 1, size_t(encoded.size()), stdout);
        std::fflush(stdout);
    }
    return 0;
}
