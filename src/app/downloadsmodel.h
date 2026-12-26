// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadmanager.h"

#include <QAbstractTableModel>
#include <QPointer>

/// The download list's rows, kept in step with a DownloadManager (M33).
class DownloadsModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        NameColumn,
        StatusColumn,
        ProgressColumn,
        SizeColumn,
        SpeedColumn,
        CategoryColumn,
        AddressColumn,
        AddedColumn,
        ColumnCount,
    };
    enum Role {
        IdRole = Qt::UserRole + 1,
        /// The progress in percent, or -1 when the size is unknown.
        PercentRole,
        StateRole,
        CategoryRole,
        SortRole,
    };

    explicit DownloadsModel(DownloadManager *manager, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    DownloadManager::Download download(int row) const;
    int rowOf(const QString &id) const;

private:
    QPointer<DownloadManager> m_manager;
    QList<DownloadManager::Download> m_rows;
};
