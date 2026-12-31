// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

class QMimeData;

/// Recognizing download addresses in pasted text, commands, JSON and web pages (M33).
namespace DownloadLinks
{
enum class Kind {
    /// A file downloaded through KIO, such as HTTP, HTTPS, FTP, FTPS, SFTP or WebDAV.
    File,
    /// A magnet link, handed to the user's BitTorrent client.
    Magnet,
    /// An HLS (M3U8) or DASH (MPD) stream, downloaded with yt-dlp.
    Stream,
};

struct Header {
    QString name;
    QString value;
    bool operator==(const Header &other) const = default;
};

struct Link {
    QUrl url;
    Kind kind = Kind::File;
    /// The file name the source suggested, such as curl's -o; empty to derive it from the address.
    QString fileName;
    /// Extra request headers, including Cookie, Referer and User-Agent. They are never saved.
    QList<Header> headers;
    bool operator==(const Link &other) const = default;
};

/// Whether KIO downloads addresses with this scheme.
bool isDownloadScheme(const QString &scheme);

/**
 * Decodes a Thunder, FlashGet or QQDL alias to the address it wraps.
 * @returns the decoded address, or an empty URL when @p address isn't a valid alias.
 */
QUrl decodeAlias(const QString &address);

/// Whether @p text is a BitTorrent info hash in hexadecimal or base32.
bool isInfoHash(const QString &text);

/// The kind of download for an address.
Kind kindFor(const QUrl &url);

/**
 * The links in pasted text: addresses separated by white space or lines,
 * aliases, magnet links and info hashes, curl, wget, aria2c and axel
 * commands, and JSON. Duplicates and unsupported addresses are skipped.
 */
QList<Link> parse(const QString &text);

/// Splits a shell command line into arguments, honouring quotes and backslashes.
QStringList splitArguments(const QString &command);

/// The links and request options of a curl, wget, aria2c or axel command.
QList<Link> parseCommand(const QString &command);

/**
 * The links in JSON: an address string, an object with "url" or "urls" and
 * optional "filename", "headers", "cookie", "referer" and "user_agent", or
 * an array of these, possibly under "links" or "tasks".
 * @param error set when @p json isn't valid JSON
 */
QList<Link> parseJson(const QByteArray &json, QString *error = nullptr);

/// The downloadable links and media sources of a web page, resolved against its address.
QList<Link> extractFromHtml(const QString &html, const QUrl &pageUrl);

/// Whether an address names a file rather than a web page, by its extension.
bool looksLikeFile(const QUrl &url);

/// The file name to save a link as: the suggested name, a magnet's display name or the address's last segment.
QString fileNameFor(const Link &link);

/**
 * The text of links dragged or pasted from another application (M44), one
 * address a line, for parse(): the address list that Plasma Opus Browser,
 * Chromium and file managers offer, Firefox's text/x-moz-url, or plain text.
 * Local files are left out; they are already on this computer.
 */
QString textFromMimeData(const QMimeData *data);
}
