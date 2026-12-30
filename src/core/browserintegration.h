// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadcapture.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>
#include <optional>

/**
 * The browser side of download capture (M39): the native messaging host that
 * the Plasma Opus browser extension talks to, the host manifests that tell
 * Firefox and Chromium-based browsers where it is, and the messages it reads
 * and answers.
 */
namespace BrowserIntegration
{
/// The native messaging host's name, which the extension connects to.
inline constexpr QLatin1StringView hostName{"org.kde.opusfilemanager.downloads"};
/// The host program, installed next to opus-fm.
inline constexpr QLatin1StringView hostProgram{"opus-fm-browser-host"};
/// The extension's id in Firefox, set in its manifest.
inline constexpr QLatin1StringView firefoxExtensionId{"opus-fm-downloads@mikepadiernos.github.io"};
/// The extension's id in Chromium-based browsers, which follows from the key in its manifest.
inline constexpr QLatin1StringView chromiumExtensionId{"hlmdomiichgjongbhgpmmegmjclebfdc"};
/// The largest message the host reads; a browser sends at most 4 GiB, but downloads need far less.
inline constexpr quint32 maximumMessage = 1024 * 1024;

enum class Family {
    Firefox,
    Chromium,
};

struct Browser {
    QString id;
    QString name;
    Family family;
    /// The browser's configuration folder relative to the home folder, which shows that it is used.
    QString configFolder;
    /// The folder of its native messaging host manifests, relative to the home folder.
    QString manifestFolder;
};

/// Firefox, LibreWolf, Chrome, Chromium, Brave, Vivaldi and Edge.
QList<Browser> browsers();
/// The browsers whose configuration folder exists in @p home.
QList<Browser> detected(const QString &home);
/// The host manifest for @p family, naming @p hostPath.
QByteArray manifest(Family family, const QString &hostPath);
/// The manifest's path for @p browser in @p home.
QString manifestPath(const Browser &browser, const QString &home);
/// Whether @p browser in @p home has a manifest naming @p hostPath.
bool isInstalled(const Browser &browser, const QString &home, const QString &hostPath);
/**
 * Writes the host manifest for every browser used in @p home.
 * @param installed set to the names of the browsers it was written for
 * @return an error message, or an empty string
 */
QString install(const QString &home, const QString &hostPath, QStringList *installed = nullptr);
/// Removes the manifests Plasma Opus wrote; returns an error message, or an empty string.
QString uninstall(const QString &home);
/// The installed host program, next to the running program or in PATH; an empty string when missing.
QString hostPath();
/// The folder of the installed browser extension, to load it in a browser; an empty string when missing.
QString extensionFolder();

/// A native message: its length in native byte order, then its JSON.
QByteArray encodeMessage(const QJsonObject &message);
/**
 * Takes the first complete message from @p buffer.
 * @return the message, or nullopt when it is incomplete or invalid
 * @param error set when the message is too long or not a JSON object; the buffer is then cleared
 */
std::optional<QJsonObject> takeMessage(QByteArray &buffer, QString *error = nullptr);

/// Sends JSON links to Plasma Opus's Downloads; returns an error message, or an empty string.
using Deliver = std::function<QString(const QByteArray &linksJson)>;
/**
 * Answers one message from the extension:
 * - {"type": "ping"} with the version;
 * - {"type": "shouldTakeOver", "url", "filename", "mime", "size", "referrer"}
 *   with whether the options take the download over;
 * - {"type": "download", "links": [{"url", "filename", "referrer", "cookie", "userAgent"}]}
 *   by delivering the links to Downloads, which asks which to download.
 */
QJsonObject handle(const QJsonObject &message, const DownloadCapture::Values &values, const Deliver &deliver, const QString &version);
}
