// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadmanager.h"

#include <QDateTime>
#include <QList>
#include <QString>

/**
 * What the Downloads window's details panel shows about one download (M44):
 * its download information and the file it saves to on this computer.
 */
namespace DownloadDetails
{
struct Row {
    /// The field, such as "Address", for the label beside the value.
    QString label;
    QString value;
    bool operator==(const Row &other) const = default;
};

/// The progress in percent, or -1 while the size is unknown.
int percent(const DownloadManager::Download &download);
/// The time left at the current speed, in seconds, or -1 when it can't be estimated.
qint64 secondsLeft(const DownloadManager::Download &download);
/// A short status, such as "Downloading, 42%, 1.2 MiB/s, 3 minutes left".
QString summary(const DownloadManager::Download &download);
/// The download information: address, kind, category, size, received, speed, time left, added, finished and error.
QList<Row> downloadRows(const DownloadManager::Download &download);
/// The local file: where it is saved, whether it is there, its size, type and modification time.
QList<Row> fileRows(const DownloadManager::Download &download);
}
