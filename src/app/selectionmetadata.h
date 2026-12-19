// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KFileItem>

#include <QFutureWatcher>
#include <QMap>
#include <QWidget>

#include <atomic>
#include <memory>

class QLineEdit;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

/** Searchable file and embedded metadata for the current selection. */
class SelectionMetadata : public QWidget
{
    Q_OBJECT

public:
    explicit SelectionMetadata(QWidget *parent = nullptr);
    ~SelectionMetadata() override;

    /// Shows the metadata of @p items, reading supported local files in the background.
    void setItems(const KFileItemList &items);
    /// Reloads the selection if it contains @p path.
    void refresh(const QString &path);

Q_SIGNALS:
    /// Requests editing the selected local file at @p path.
    void editRequested(const QString &path);
    /// The current selection's embedded metadata has been read.
    void readFinished();

private:
    struct Value {
        QString display;
        QVariantList raw;
    };
    using Properties = QMap<int, Value>;
    using Results = QList<Properties>;
    void startReading();
    void showEmbedded(const Results &results);
    void applyFilter();
    void addRow(QTreeWidgetItem *group, const QString &name, const QStringList &values, const QStringList &comparison = {}, bool forceVaries = false);

    QTreeWidget *m_fields;
    QLineEdit *m_filter;
    QPushButton *m_edit;
    KFileItemList m_items;
    QStringList m_pending;
    QStringList m_disabled;
    QVariantList m_signature;
    bool m_hasSelection = false;
    QFutureWatcher<Results> m_watcher;
    std::shared_ptr<std::atomic_bool> m_cancelled;
    bool m_reading = false;
    quint64 m_generation = 0;
    quint64 m_readingGeneration = 0;
};
