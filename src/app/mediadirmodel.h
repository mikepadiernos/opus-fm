// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KDirModel>
#include <KFileMetaData/Properties>

#include <QPersistentModelIndex>
#include <QQueue>

class KDirLister;

/// Adds asynchronously read local media metadata columns to a KDE directory model.
class MediaDirModel : public KDirModel
{
    Q_OBJECT

public:
    explicit MediaDirModel(QObject *parent = nullptr);
    /// Replaces the lister and tracks changes to its files.
    void setDirLister(KDirLister *lister);
    int columnCount(const QModelIndex &parent = {}) const override;
    QModelIndex index(int row, int column, const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    void watchLister(KDirLister *lister);
    void forget(const KFileItemList &items);
    void request(const QModelIndex &index, const KFileItem &item) const;
    void startWaitingRequests() const;
    mutable QHash<QString, KFileMetaData::PropertyMultiMap> m_values;
    mutable QSet<QString> m_pending;
    mutable QQueue<QPair<QString, QPersistentModelIndex>> m_waiting;
    mutable QSet<QString> m_waitingPaths;
    mutable QSet<QPersistentModelIndex> m_overflowParents;
    mutable quint64 m_generation = 0;
};
