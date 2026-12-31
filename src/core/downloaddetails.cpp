// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloaddetails.h"

#include <KFormat>
#include <KIO/Global>
#include <KLocalizedString>

#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>

#include <algorithm>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
QString dateTime(const QDateTime &value)
{
    return value.isValid() ? QLocale().toString(value.toLocalTime(), QLocale::LongFormat) : QString();
}

QString kindText(DownloadLinks::Kind kind)
{
    switch (kind) {
    case DownloadLinks::Kind::File:
        return i18nc("@item download kind", "File");
    case DownloadLinks::Kind::Stream:
        return i18nc("@item download kind", "Stream, saved with yt-dlp");
    case DownloadLinks::Kind::Magnet:
        return i18nc("@item download kind", "Magnet link, opened in the BitTorrent client");
    }
    return {};
}

QString bytes(qint64 size)
{
    return size < 0 ? i18nc("@item size", "Unknown")
                    : i18nc("@item %1 is a size, %2 a number of bytes", "%1 (%2 bytes)", KIO::convertSize(size), QLocale().toString(size));
}
}

namespace DownloadDetails
{
int percent(const DownloadManager::Download &download)
{
    if (download.state == State::Completed) {
        return 100;
    }
    if (download.totalBytes <= 0) {
        return -1;
    }
    return int(std::clamp<qint64>(download.receivedBytes * 100 / download.totalBytes, 0, 100));
}

qint64 secondsLeft(const DownloadManager::Download &download)
{
    if (download.state != State::Running || download.speed == 0 || download.totalBytes <= 0 || download.receivedBytes > download.totalBytes) {
        return -1;
    }
    const qint64 remaining = download.totalBytes - download.receivedBytes;
    return (remaining + qint64(download.speed) - 1) / qint64(download.speed);
}

QString summary(const DownloadManager::Download &download)
{
    QStringList parts{DownloadManager::stateText(download.state)};
    if (download.state == State::Failed && !download.error.isEmpty()) {
        parts = {i18nc("@info %1 is an error message", "Failed: %1", download.error)};
    }
    const int done = percent(download);
    if (done >= 0 && download.state != State::Completed) {
        parts.append(i18nc("@info progress", "%1%", done));
    }
    if (download.state == State::Running && download.speed > 0) {
        parts.append(i18nc("@info transfer speed", "%1/s", KIO::convertSize(download.speed)));
    }
    if (const qint64 left = secondsLeft(download); left >= 0) {
        parts.append(i18nc("@info %1 is a duration", "%1 left", KFormat().formatSpelloutDuration(quint64(left) * 1000)));
    }
    return parts.join(i18nc("@info list separator", ", "));
}

QList<Row> downloadRows(const DownloadManager::Download &download)
{
    QList<Row> rows;
    rows.append({i18nc("@label", "Status:"), summary(download)});
    rows.append({i18nc("@label", "Address:"), download.link.url.toDisplayString(QUrl::RemovePassword)});
    rows.append({i18nc("@label", "Kind:"), kindText(download.link.kind)});
    rows.append({i18nc("@label", "Category:"), DownloadCategories::name(download.category)});
    if (download.link.kind != DownloadLinks::Kind::Magnet) {
        rows.append({i18nc("@label", "Size:"), bytes(download.totalBytes)});
        rows.append({i18nc("@label", "Received:"), bytes(download.receivedBytes)});
    }
    if (download.state == State::Running) {
        rows.append({i18nc("@label", "Speed:"),
                     download.speed > 0 ? i18nc("@info transfer speed", "%1/s", KIO::convertSize(download.speed)) : i18nc("@info", "Waiting for data")});
        const qint64 left = secondsLeft(download);
        rows.append({i18nc("@label", "Time left:"), left >= 0 ? KFormat().formatSpelloutDuration(quint64(left) * 1000) : i18nc("@info time left", "Unknown")});
    }
    rows.append({i18nc("@label", "Added:"), dateTime(download.added)});
    if (download.finished.isValid()) {
        rows.append({i18nc("@label", "Finished:"), dateTime(download.finished)});
    }
    if (!download.error.isEmpty()) {
        rows.append({i18nc("@label", "Error:"), download.error});
    }
    if (!download.link.headers.isEmpty()) {
        rows.append(
            {i18nc("@label", "Request headers:"),
             i18ncp("@info", "%1 header, kept until Plasma Opus quits", "%1 headers, kept until Plasma Opus quits", int(download.link.headers.size()))});
    }
    return rows;
}

QList<Row> fileRows(const DownloadManager::Download &download)
{
    QList<Row> rows;
    if (download.link.kind == DownloadLinks::Kind::Magnet) {
        rows.append({i18nc("@label", "File:"), i18nc("@info", "The BitTorrent client saves this download.")});
        return rows;
    }
    const QUrl destination = download.destination();
    rows.append({i18nc("@label", "Name:"), download.fileName});
    rows.append({i18nc("@label", "Folder:"), download.folder.toDisplayString(QUrl::PreferLocalFile | QUrl::RemovePassword)});
    if (!destination.isLocalFile()) {
        rows.append({i18nc("@label", "File:"), i18nc("@info", "Saved in a remote folder, which isn't checked here.")});
        return rows;
    }
    const QFileInfo file(destination.toLocalFile());
    const QFileInfo partial(download.partialDestination().toLocalFile());
    const QFileInfo &present = file.exists() ? file : partial;
    if (file.exists()) {
        rows.append({i18nc("@label", "File:"), i18nc("@info", "Saved")});
    } else if (partial.exists()) {
        rows.append({i18nc("@label", "File:"), i18nc("@info %1 is a file name", "Partly downloaded, as %1", partial.fileName())});
    } else {
        rows.append({i18nc("@label", "File:"),
                     download.state == State::Completed ? i18nc("@info", "Moved or deleted since it was downloaded") : i18nc("@info", "Not created yet")});
        return rows;
    }
    rows.append({i18nc("@label", "Size on disk:"), bytes(present.size())});
    const QMimeType type = QMimeDatabase().mimeTypeForFile(file.exists() ? file.absoluteFilePath() : destination.toLocalFile(),
                                                           file.exists() ? QMimeDatabase::MatchDefault : QMimeDatabase::MatchExtension);
    rows.append({i18nc("@label", "Type:"), i18nc("@info %1 is a file type, %2 its MIME type", "%1 (%2)", type.comment(), type.name())});
    rows.append({i18nc("@label", "Modified:"), dateTime(present.lastModified())});
    return rows;
}
}
