// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadlinks.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

/**
 * Taking downloads over from web browsers and the clipboard (M39), with the
 * options of M40 in the [Downloads] group through Settings.
 */
namespace DownloadCapture
{
/// A download the browser extension hands over or asks about.
struct BrowserRequest {
    QUrl url;
    /// The name the browser would save the file as, without folders; may be empty.
    QString fileName;
    QString mimeType;
    /// The size in bytes, or -1 when the browser doesn't know it yet.
    qint64 size = -1;
    QUrl referrer;
    /// The Cookie header value for the address, which is never saved.
    QString cookie;
    QString userAgent;
    bool operator==(const BrowserRequest &other) const = default;
};

struct Values {
    /// Whether the extension takes over the browser's own downloads.
    bool browserTakeover = false;
    /// The download category ids it takes over; every category by default.
    QStringList categories;
    /// The smallest download it takes over, in MiB; 0 takes over any size.
    int minimumSizeMiB = 0;
    /// Sites whose downloads stay in the browser, such as example.org, which also covers its subdomains.
    QStringList excludedSites;
    /// Whether copied download links are offered while Plasma Opus runs.
    bool clipboard = false;
    bool clipboardFiles = true;
    bool clipboardMagnets = true;
    bool clipboardStreams = true;
    bool operator==(const Values &other) const = default;
};

/// The current options, with unknown categories and invalid sites dropped.
Values current();
void apply(const Values &values);
/// The id of every download category, the default for Values::categories.
QStringList allCategories();

/// Whether @p host is @p site or one of its subdomains.
bool siteMatches(const QString &host, const QString &site);
/// @p text as a site name, such as example.org from https://www.example.org/x, or an empty string when it isn't one.
QString normalizedSite(const QString &text);

/// Whether the extension should take @p request over from the browser.
bool shouldTakeOver(const BrowserRequest &request, const Values &values);

/// JSON for Downloads with the links of @p requests and their headers, as DownloadLinks::parseJson() reads it.
QByteArray linksJson(const QList<BrowserRequest> &requests);

/**
 * The links in copied @p text that are worth offering: addresses of files,
 * magnet links and streams, as @p values allows, and download commands.
 * Addresses of web pages aren't offered, so copying an ordinary link doesn't
 * ask about downloading it.
 */
QList<DownloadLinks::Link> clipboardLinks(const QString &text, const Values &values);
}
