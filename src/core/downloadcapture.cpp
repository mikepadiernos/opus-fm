// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadcapture.h"

#include "downloadcategories.h"
#include "settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace
{
/// Copied text longer than this is not read for links.
constexpr qsizetype maximumClipboardText = 64 * 1024;
}

namespace DownloadCapture
{
QStringList allCategories()
{
    QStringList ids;
    const QList<DownloadCategories::Category> categories = DownloadCategories::all();
    for (const DownloadCategories::Category category : categories) {
        ids.append(DownloadCategories::id(category));
    }
    return ids;
}

Values current()
{
    Values values;
    values.browserTakeover = Settings::browserTakeover();
    const QStringList known = allCategories();
    const QStringList categories = Settings::browserCategories();
    for (const QString &category : categories) {
        if (known.contains(category) && !values.categories.contains(category)) {
            values.categories.append(category);
        }
    }
    values.minimumSizeMiB = Settings::browserMinimumSize();
    const QStringList sites = Settings::browserExcludedSites();
    for (const QString &site : sites) {
        const QString normalized = normalizedSite(site);
        if (!normalized.isEmpty() && !values.excludedSites.contains(normalized)) {
            values.excludedSites.append(normalized);
        }
    }
    values.clipboard = Settings::clipboardCapture();
    values.clipboardFiles = Settings::clipboardFiles();
    values.clipboardMagnets = Settings::clipboardMagnets();
    values.clipboardStreams = Settings::clipboardStreams();
    return values;
}

void apply(const Values &values)
{
    Settings::setBrowserTakeover(values.browserTakeover);
    Settings::setBrowserCategories(values.categories);
    Settings::setBrowserMinimumSize(values.minimumSizeMiB);
    Settings::setBrowserExcludedSites(values.excludedSites);
    Settings::setClipboardCapture(values.clipboard);
    Settings::setClipboardFiles(values.clipboardFiles);
    Settings::setClipboardMagnets(values.clipboardMagnets);
    Settings::setClipboardStreams(values.clipboardStreams);
    Settings::self()->save();
}

QString normalizedSite(const QString &text)
{
    static const QRegularExpression hostName(u"^[a-z0-9]([a-z0-9-]*[a-z0-9])?(\\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)*$"_s);
    QString site = text.trimmed().toLower();
    if (site.contains(u"://"_s)) {
        site = QUrl(site).host();
    } else {
        site = site.section(u'/', 0, 0);
    }
    if (site.startsWith(u"*."_s)) {
        site.remove(0, 2);
    }
    site = QString::fromLatin1(QUrl::toAce(site));
    if (site.startsWith(u"www."_s)) {
        site.remove(0, 4);
    }
    return hostName.match(site).hasMatch() ? site : QString();
}

bool siteMatches(const QString &host, const QString &site)
{
    const QString name = QString::fromLatin1(QUrl::toAce(host.toLower()));
    return !site.isEmpty() && (name == site || name.endsWith(u'.' + site));
}

bool shouldTakeOver(const BrowserRequest &request, const Values &values)
{
    if (!values.browserTakeover || !request.url.isValid()) {
        return false;
    }
    const QString scheme = request.url.scheme().toLower();
    if (scheme != u"http"_s && scheme != u"https"_s && scheme != u"ftp"_s) {
        return false;
    }
    for (const QString &site : values.excludedSites) {
        if (siteMatches(request.url.host(), site) || (request.referrer.isValid() && siteMatches(request.referrer.host(), site))) {
            return false;
        }
    }
    if (values.minimumSizeMiB > 0 && request.size >= 0 && request.size < qint64(values.minimumSizeMiB) * 1024 * 1024) {
        return false;
    }
    const QString name = request.fileName.isEmpty() ? request.url.fileName() : request.fileName;
    return values.categories.contains(DownloadCategories::id(DownloadCategories::categoryFor(name)));
}

QByteArray linksJson(const QList<BrowserRequest> &requests)
{
    QJsonArray links;
    for (const BrowserRequest &request : requests) {
        if (!request.url.isValid()) {
            continue;
        }
        QJsonObject link{{u"url"_s, request.url.toString(QUrl::FullyEncoded)}};
        if (!request.fileName.isEmpty()) {
            link.insert(u"filename"_s, request.fileName);
        }
        if (request.referrer.isValid() && !request.referrer.isEmpty()) {
            link.insert(u"referer"_s, request.referrer.toString(QUrl::FullyEncoded));
        }
        if (!request.cookie.isEmpty()) {
            link.insert(u"cookie"_s, request.cookie);
        }
        if (!request.userAgent.isEmpty()) {
            link.insert(u"user_agent"_s, request.userAgent);
        }
        links.append(link);
    }
    return QJsonDocument(QJsonObject{{u"links"_s, links}}).toJson(QJsonDocument::Compact);
}

QList<DownloadLinks::Link> clipboardLinks(const QString &text, const Values &values)
{
    if (text.size() > maximumClipboardText || text.trimmed().isEmpty()) {
        return {};
    }
    QList<DownloadLinks::Link> links = DownloadLinks::parse(text);
    // A bare info hash looks like a Git commit or a checksum, so only magnet: links count.
    const bool magnetLinks = text.contains(u"magnet:"_s, Qt::CaseInsensitive);
    links.removeIf([&values, magnetLinks](const DownloadLinks::Link &link) {
        switch (link.kind) {
        case DownloadLinks::Kind::Magnet:
            return !values.clipboardMagnets || !magnetLinks;
        case DownloadLinks::Kind::Stream:
            return !values.clipboardStreams;
        case DownloadLinks::Kind::File:
            // A command names its own output or headers; a bare address must look like a file.
            return !values.clipboardFiles || (link.fileName.isEmpty() && link.headers.isEmpty() && !DownloadLinks::looksLikeFile(link.url));
        }
        return true;
    });
    return links;
}
}
