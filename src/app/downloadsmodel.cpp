// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadsmodel.h"

#include <KIO/Global>
#include <KLocalizedString>

#include <QIcon>
#include <QLocale>
#include <QMimeDatabase>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
int percentOf(const DownloadManager::Download &download)
{
    if (download.state == DownloadManager::State::Completed) {
        return 100;
    }
    if (download.totalBytes <= 0) {
        return -1;
    }
    return int(std::clamp<qint64>(download.receivedBytes * 100 / download.totalBytes, 0, 100));
}

QString sizeText(const DownloadManager::Download &download)
{
    if (download.link.kind == DownloadLinks::Kind::Magnet) {
        return {};
    }
    if (download.totalBytes > 0 && download.state != DownloadManager::State::Completed) {
        return i18nc("@item:intable downloaded of total size", "%1 of %2", KIO::convertSize(download.receivedBytes), KIO::convertSize(download.totalBytes));
    }
    if (download.totalBytes > 0) {
        return KIO::convertSize(download.totalBytes);
    }
    return download.receivedBytes > 0 ? KIO::convertSize(download.receivedBytes) : QString();
}
}

DownloadsModel::DownloadsModel(DownloadManager *manager, QObject *parent)
    : QAbstractTableModel(parent)
    , m_manager(manager)
    , m_rows(manager->downloads())
{
    connect(manager, &DownloadManager::added, this, [this](const QString &id) {
        const int row = int(m_rows.size());
        beginInsertRows({}, row, row);
        m_rows.append(m_manager->download(id));
        endInsertRows();
    });
    connect(manager, &DownloadManager::removed, this, [this](const QString &id) {
        const int row = rowOf(id);
        if (row < 0) {
            return;
        }
        beginRemoveRows({}, row, row);
        m_rows.removeAt(row);
        endRemoveRows();
    });
    connect(manager, &DownloadManager::changed, this, [this](const QString &id) {
        const int row = rowOf(id);
        if (row < 0) {
            return;
        }
        m_rows[row] = m_manager->download(id);
        Q_EMIT dataChanged(index(row, 0), index(row, ColumnCount - 1));
    });
}

int DownloadsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

int DownloadsModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

DownloadManager::Download DownloadsModel::download(int row) const
{
    return row >= 0 && row < m_rows.size() ? m_rows.at(row) : DownloadManager::Download();
}

int DownloadsModel::rowOf(const QString &id) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).id == id) {
            return row;
        }
    }
    return -1;
}

QVariant DownloadsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size()) {
        return {};
    }
    const DownloadManager::Download &download = m_rows.at(index.row());
    switch (role) {
    case IdRole:
        return download.id;
    case PercentRole:
        return percentOf(download);
    case StateRole:
        return int(download.state);
    case CategoryRole:
        return DownloadCategories::id(download.category);
    case Qt::DecorationRole:
        if (index.column() == NameColumn) {
            const QString iconName = download.link.kind == DownloadLinks::Kind::Magnet
                ? DownloadCategories::iconName(download.category)
                : QMimeDatabase().mimeTypeForFile(download.fileName, QMimeDatabase::MatchExtension).iconName();
            return QIcon::fromTheme(iconName, QIcon::fromTheme(DownloadCategories::iconName(download.category)));
        }
        return {};
    case Qt::ToolTipRole:
        if (index.column() == StatusColumn && !download.error.isEmpty()) {
            return download.error;
        }
        if (index.column() == NameColumn) {
            return download.destination().toDisplayString(QUrl::PreferLocalFile);
        }
        if (index.column() == AddressColumn) {
            return download.link.url.toDisplayString(QUrl::RemovePassword);
        }
        return {};
    case Qt::TextAlignmentRole:
        if (index.column() == SizeColumn || index.column() == SpeedColumn) {
            return QVariant(Qt::AlignTrailing | Qt::AlignVCenter);
        }
        return {};
    case SortRole:
        switch (index.column()) {
        case ProgressColumn:
            return percentOf(download);
        case SizeColumn:
            return download.totalBytes;
        case SpeedColumn:
            return qulonglong(download.speed);
        case AddedColumn:
            return download.added;
        case StatusColumn:
            return int(download.state);
        default:
            return data(index, Qt::DisplayRole);
        }
    case Qt::DisplayRole:
        break;
    default:
        return {};
    }
    switch (index.column()) {
    case NameColumn:
        return download.fileName;
    case StatusColumn:
        if (download.state == DownloadManager::State::Failed && !download.error.isEmpty()) {
            return i18nc("@item:intable %1 is an error message", "Failed: %1", download.error);
        }
        return DownloadManager::stateText(download.state);
    case ProgressColumn: {
        const int percent = percentOf(download);
        return percent < 0 ? QString() : i18nc("@item:intable progress", "%1%", percent);
    }
    case SizeColumn:
        return sizeText(download);
    case SpeedColumn:
        return download.state == DownloadManager::State::Running && download.speed > 0
            ? i18nc("@item:intable transfer speed", "%1/s", KIO::convertSize(download.speed))
            : QString();
    case CategoryColumn:
        return DownloadCategories::name(download.category);
    case AddressColumn:
        return download.link.url.toDisplayString(QUrl::RemovePassword);
    case AddedColumn:
        return QLocale().toString(download.added.toLocalTime(), QLocale::ShortFormat);
    default:
        return {};
    }
}

QVariant DownloadsModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }
    switch (section) {
    case NameColumn:
        return i18nc("@title:column", "Name");
    case StatusColumn:
        return i18nc("@title:column", "Status");
    case ProgressColumn:
        return i18nc("@title:column", "Progress");
    case SizeColumn:
        return i18nc("@title:column", "Size");
    case SpeedColumn:
        return i18nc("@title:column", "Speed");
    case CategoryColumn:
        return i18nc("@title:column", "Category");
    case AddressColumn:
        return i18nc("@title:column", "Address");
    case AddedColumn:
        return i18nc("@title:column", "Added");
    default:
        return {};
    }
}
