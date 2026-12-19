// SPDX-License-Identifier: GPL-3.0-or-later

#include "mediadirmodel.h"

#include "mediacolumns.h"
#include "settings.h"

#include <KDirLister>
#include <KFileMetaData/ExtractorCollection>
#include <KFileMetaData/PropertyInfo>
#include <KFileMetaData/SimpleExtractionResult>
#include <KFormat>

#include <QFileInfo>
#include <QFutureWatcher>
#include <QPersistentModelIndex>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <utility>

namespace
{
QThreadPool *metadataPool()
{
    static QThreadPool pool;
    pool.setMaxThreadCount(2);
    return &pool;
}

KFileMetaData::PropertyMultiMap extract(const QString &path, const QString &mime)
{
    static thread_local KFileMetaData::ExtractorCollection extractors;
    KFileMetaData::SimpleExtractionResult result(path, mime, KFileMetaData::ExtractionResult::ExtractMetaData);
    for (KFileMetaData::Extractor *extractor : extractors.fetchExtractors(mime)) {
        extractor->extract(&result);
    }
    return result.properties();
}
}

MediaDirModel::MediaDirModel(QObject *parent)
    : KDirModel(parent)
{
    watchLister(dirLister());
}

void MediaDirModel::setDirLister(KDirLister *lister)
{
    KDirModel::setDirLister(lister);
    watchLister(lister);
}

void MediaDirModel::watchLister(KDirLister *lister)
{
    connect(lister, &KDirLister::itemsDeleted, this, &MediaDirModel::forget);
    connect(lister, &KDirLister::refreshItems, this, [this](const QList<std::pair<KFileItem, KFileItem>> &changes) {
        KFileItemList items;
        for (const auto &[before, after] : changes) {
            items << before << after;
        }
        forget(items);
        for (const auto &[before, after] : changes) {
            const QModelIndex name = indexForItem(after);
            if (name.isValid()) {
                Q_EMIT dataChanged(index(name.row(), KDirModel::ColumnCount, name.parent()),
                                   index(name.row(), columnCount(name.parent()) - 1, name.parent()),
                                   {Qt::DisplayRole, Qt::EditRole});
            }
        }
    });
    connect(lister, qOverload<>(&KDirLister::clear), this, [this] {
        ++m_generation;
        m_values.clear();
        m_waiting.clear();
        m_waitingPaths.clear();
        m_overflowParents.clear();
    });
}

void MediaDirModel::forget(const KFileItemList &items)
{
    for (const KFileItem &item : items) {
        m_values.remove(item.localPath());
    }
    ++m_generation;
}

int MediaDirModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid() && parent.column() != 0) {
        return 0;
    }
    return KDirModel::ColumnCount + MediaColumns::columns().size();
}

QModelIndex MediaDirModel::index(int row, int column, const QModelIndex &parent) const
{
    if (column < KDirModel::ColumnCount) {
        return KDirModel::index(row, column, parent);
    }
    if (column >= columnCount(parent) || (parent.isValid() && parent.column() != 0)) {
        return {};
    }
    const QModelIndex name = KDirModel::index(row, 0, parent);
    return name.isValid() ? createIndex(row, column, name.internalPointer()) : QModelIndex();
}

QVariant MediaDirModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.column() < KDirModel::ColumnCount) {
        return KDirModel::data(index, role);
    }
    if (role == Qt::DecorationRole) {
        return {};
    }
    if (role != Qt::DisplayRole && role != Qt::EditRole) {
        return KDirModel::data(index.siblingAtColumn(0), role);
    }
    const auto &columns = MediaColumns::columns();
    const int column = index.column() - KDirModel::ColumnCount;
    if (column < 0 || column >= columns.size()) {
        return {};
    }
    if (Settings::disabledEmbeddedMetadataKeys().contains(KFileMetaData::PropertyInfo(columns[column].property).name())) {
        return {};
    }
    const KFileItem item = itemForIndex(index);
    if (!item.url().isLocalFile() || item.isDir() || item.isLink()) {
        return {};
    }
    const QString path = item.localPath();
    if (!m_values.contains(path)) {
        request(index, item);
        return {};
    }
    const auto values = m_values.value(path).values(columns[column].property);
    if (values.isEmpty()) {
        return {};
    }
    if (role == Qt::DisplayRole && columns[column].property == KFileMetaData::Property::Duration) {
        return KFormat().formatDuration(values.first().toULongLong() * 1000);
    }
    if (values.size() == 1) {
        return values.first();
    }
    QStringList text;
    for (const QVariant &value : values) {
        text.append(value.toString());
    }
    return text.join(QStringLiteral("; "));
}

QVariant MediaDirModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    const auto &columns = MediaColumns::columns();
    const int column = section - KDirModel::ColumnCount;
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole && column >= 0 && column < columns.size()) {
        return KFileMetaData::PropertyInfo(columns[column].property).displayName();
    }
    return KDirModel::headerData(section, orientation, role);
}

void MediaDirModel::request(const QModelIndex &index, const KFileItem &item) const
{
    const QString path = item.localPath();
    if (path.isEmpty() || m_pending.contains(path) || m_waitingPaths.contains(path)) {
        return;
    }
    if (m_pending.size() >= 16) {
        if (m_waiting.size() < 256) {
            m_waiting.enqueue({path, QPersistentModelIndex(index.siblingAtColumn(0))});
            m_waitingPaths.insert(path);
        } else {
            m_overflowParents.insert(QPersistentModelIndex(index.parent()));
        }
        return;
    }
    m_pending.insert(path);
    const quint64 generation = m_generation;
    const QPersistentModelIndex persistent(index.siblingAtColumn(0));
    const QFileInfo original(path);
    const qint64 size = original.size();
    const QDateTime modified = original.lastModified();
    auto *watcher = new QFutureWatcher<KFileMetaData::PropertyMultiMap>(const_cast<MediaDirModel *>(this));
    connect(watcher, &QFutureWatcher<KFileMetaData::PropertyMultiMap>::finished, this, [this, watcher, persistent, path, generation, size, modified] {
        const auto values = watcher->result();
        watcher->deleteLater();
        m_pending.remove(path);
        const QFileInfo current(path);
        if (generation == m_generation && persistent.isValid() && current.isFile() && !current.isSymLink() && current.size() == size
            && current.lastModified() == modified) {
            m_values.insert(path, values);
        }
        if (persistent.isValid()) {
            const QModelIndex parent = persistent.parent();
            Q_EMIT const_cast<MediaDirModel *>(this)->dataChanged(this->index(persistent.row(), KDirModel::ColumnCount, parent),
                                                                  this->index(persistent.row(), columnCount(parent) - 1, parent),
                                                                  {Qt::DisplayRole, Qt::EditRole});
        }
        startWaitingRequests();
    });
    watcher->setFuture(QtConcurrent::run(metadataPool(), extract, path, item.mimetype()));
}

void MediaDirModel::startWaitingRequests() const
{
    while (m_pending.size() < 16 && !m_waiting.isEmpty()) {
        const auto [path, index] = m_waiting.dequeue();
        m_waitingPaths.remove(path);
        if (!index.isValid() || m_values.contains(path)) {
            continue;
        }
        const KFileItem item = itemForIndex(index);
        if (item.localPath() == path && item.url().isLocalFile() && !item.isDir() && !item.isLink()) {
            request(index, item);
        }
    }
    if (m_pending.isEmpty() && m_waiting.isEmpty() && !m_overflowParents.isEmpty()) {
        const auto parents = std::exchange(m_overflowParents, {});
        for (const QPersistentModelIndex &parent : parents) {
            if (const int rows = rowCount(parent); rows > 0) {
                Q_EMIT const_cast<MediaDirModel *>(this)->dataChanged(index(0, KDirModel::ColumnCount, parent),
                                                                      index(rows - 1, columnCount(parent) - 1, parent),
                                                                      {Qt::DisplayRole, Qt::EditRole});
            }
        }
    }
}
