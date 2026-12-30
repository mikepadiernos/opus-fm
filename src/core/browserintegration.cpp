// SPDX-License-Identifier: GPL-3.0-or-later

#include "browserintegration.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

#include <cstring>

using namespace Qt::StringLiterals;

namespace
{
DownloadCapture::BrowserRequest requestFrom(const QJsonObject &object)
{
    DownloadCapture::BrowserRequest request;
    request.url = QUrl(object.value(u"url"_s).toString());
    request.fileName = QFileInfo(object.value(u"filename"_s).toString()).fileName();
    request.mimeType = object.value(u"mime"_s).toString();
    const QJsonValue size = object.value(u"size"_s);
    request.size = size.isDouble() && size.toDouble() >= 0 ? qint64(size.toDouble()) : -1;
    request.referrer = QUrl(object.value(u"referrer"_s).toString());
    request.cookie = object.value(u"cookie"_s).toString();
    request.userAgent = object.value(u"userAgent"_s).toString();
    return request;
}

QJsonObject failure(const QString &error)
{
    return {{u"ok"_s, false}, {u"error"_s, error}};
}
}

namespace BrowserIntegration
{
QList<Browser> browsers()
{
    const auto chromium = [](const QString &id, const QString &name, const QString &folder) {
        return Browser{id, name, Family::Chromium, folder, folder + u"/NativeMessagingHosts"_s};
    };
    return {
        Browser{u"firefox"_s, u"Firefox"_s, Family::Firefox, u".mozilla"_s, u".mozilla/native-messaging-hosts"_s},
        Browser{u"librewolf"_s, u"LibreWolf"_s, Family::Firefox, u".librewolf"_s, u".librewolf/native-messaging-hosts"_s},
        chromium(u"chrome"_s, u"Google Chrome"_s, u".config/google-chrome"_s),
        chromium(u"chromium"_s, u"Chromium"_s, u".config/chromium"_s),
        chromium(u"brave"_s, u"Brave"_s, u".config/BraveSoftware/Brave-Browser"_s),
        chromium(u"vivaldi"_s, u"Vivaldi"_s, u".config/vivaldi"_s),
        chromium(u"edge"_s, u"Microsoft Edge"_s, u".config/microsoft-edge"_s),
    };
}

QList<Browser> detected(const QString &home)
{
    QList<Browser> found;
    const QList<Browser> all = browsers();
    for (const Browser &browser : all) {
        if (QFileInfo(QDir(home).filePath(browser.configFolder)).isDir()) {
            found.append(browser);
        }
    }
    return found;
}

QByteArray manifest(Family family, const QString &hostPath)
{
    QJsonObject object{
        {u"name"_s, QString(hostName)},
        {u"description"_s, u"Plasma Opus Downloads"_s},
        {u"path"_s, hostPath},
        {u"type"_s, u"stdio"_s},
    };
    if (family == Family::Firefox) {
        object.insert(u"allowed_extensions"_s, QJsonArray{QString(firefoxExtensionId)});
    } else {
        object.insert(u"allowed_origins"_s, QJsonArray{QString(u"chrome-extension://"_s + chromiumExtensionId + u'/')});
    }
    return QJsonDocument(object).toJson(QJsonDocument::Indented);
}

QString manifestPath(const Browser &browser, const QString &home)
{
    return QDir(QDir(home).filePath(browser.manifestFolder)).filePath(QString(hostName) + u".json"_s);
}

bool isInstalled(const Browser &browser, const QString &home, const QString &hostPath)
{
    QFile file(manifestPath(browser, home));
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
    return object.value(u"name"_s).toString() == hostName && object.value(u"path"_s).toString() == hostPath;
}

QString install(const QString &home, const QString &hostPath, QStringList *installed)
{
    if (hostPath.isEmpty() || !QFileInfo(hostPath).isExecutable()) {
        return i18nc("@info", "The browser host program %1 isn't installed. Reinstall Plasma Opus to add it.", QString(hostProgram));
    }
    const QList<Browser> browsers = detected(home);
    if (browsers.isEmpty()) {
        return i18nc("@info", "No supported browser was found. Start Firefox, Chrome, Chromium, Brave, Vivaldi or Edge once, then try again.");
    }
    QStringList names;
    for (const Browser &browser : browsers) {
        const QString path = manifestPath(browser, home);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(manifest(browser.family, hostPath)) < 0 || !file.commit()) {
            return i18nc("@info %1 is a browser, %2 a file, %3 an error",
                         "The host for %1 couldn't be written to %2: %3",
                         browser.name,
                         path,
                         file.errorString());
        }
        names.append(browser.name);
    }
    if (installed) {
        *installed = names;
    }
    return {};
}

QString uninstall(const QString &home)
{
    const QList<Browser> all = browsers();
    for (const Browser &browser : all) {
        const QString path = manifestPath(browser, home);
        if (QFileInfo::exists(path) && !QFile::remove(path)) {
            return i18nc("@info %1 is a file", "%1 couldn't be removed.", path);
        }
    }
    return {};
}

QString hostPath()
{
    const QString beside = QDir(QCoreApplication::applicationDirPath()).filePath(QString(hostProgram));
    if (QFileInfo(beside).isExecutable()) {
        return beside;
    }
    return QStandardPaths::findExecutable(QString(hostProgram));
}

QString extensionFolder()
{
    return QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"opus-file-manager/browser-extension"_s, QStandardPaths::LocateDirectory);
}

QByteArray encodeMessage(const QJsonObject &message)
{
    const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
    const quint32 length = quint32(json.size());
    QByteArray encoded(sizeof(length), '\0');
    std::memcpy(encoded.data(), &length, sizeof(length));
    return encoded + json;
}

std::optional<QJsonObject> takeMessage(QByteArray &buffer, QString *error)
{
    quint32 length = 0;
    if (buffer.size() < qsizetype(sizeof(length))) {
        return std::nullopt;
    }
    std::memcpy(&length, buffer.constData(), sizeof(length));
    if (length > maximumMessage) {
        buffer.clear();
        if (error) {
            *error = i18nc("@info", "The browser sent a message that is too long.");
        }
        return std::nullopt;
    }
    if (buffer.size() < qsizetype(sizeof(length) + length)) {
        return std::nullopt;
    }
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(buffer.mid(sizeof(length), length), &parse);
    buffer.remove(0, qsizetype(sizeof(length) + length));
    if (parse.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) {
            *error = i18nc("@info", "The browser sent a message that isn't a JSON object.");
        }
        return std::nullopt;
    }
    return document.object();
}

QJsonObject handle(const QJsonObject &message, const DownloadCapture::Values &values, const Deliver &deliver, const QString &version)
{
    const QString type = message.value(u"type"_s).toString();
    if (type == u"ping"_s) {
        return {{u"ok"_s, true}, {u"version"_s, version}};
    }
    if (type == u"shouldTakeOver"_s) {
        return {{u"ok"_s, true}, {u"takeOver"_s, DownloadCapture::shouldTakeOver(requestFrom(message), values)}};
    }
    if (type == u"download"_s) {
        QList<DownloadCapture::BrowserRequest> requests;
        const QJsonArray links = message.value(u"links"_s).toArray();
        for (const QJsonValue &link : links) {
            const DownloadCapture::BrowserRequest request = requestFrom(link.toObject());
            const QString scheme = request.url.scheme().toLower();
            if (request.url.isValid() && (scheme == u"http"_s || scheme == u"https"_s || scheme == u"ftp"_s || scheme == u"magnet"_s)) {
                requests.append(request);
            }
        }
        if (requests.isEmpty()) {
            return failure(i18nc("@info", "There is nothing Plasma Opus can download."));
        }
        const QString error = deliver(DownloadCapture::linksJson(requests));
        return error.isEmpty() ? QJsonObject{{u"ok"_s, true}} : failure(error);
    }
    return failure(i18nc("@info %1 is a message type", "Unknown request “%1”.", type));
}
}
