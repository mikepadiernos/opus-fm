// SPDX-License-Identifier: GPL-3.0-or-later

#include "selectionmetadata.h"

#include "imagedetails.h"
#include "localizeddates.h"
#include "metadataeditor.h"
#include "settings.h"

#include <KFileMetaData/PropertyInfo>
#include <KIO/Global>
#include <KLocalizedString>

#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMimeDatabase>
#include <QPushButton>
#include <QSet>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>

SelectionMetadata::SelectionMetadata(QWidget *parent)
    : QWidget(parent)
    , m_fields(new QTreeWidget(this))
    , m_filter(new QLineEdit(this))
    , m_edit(new QPushButton(i18nc("@action:button", "Edit Metadata…"), this))
{
    m_fields->setObjectName(QStringLiteral("tagPanelMetadata"));
    m_fields->setAccessibleName(i18nc("@info:accessible", "Selection metadata"));
    m_fields->setColumnCount(2);
    m_fields->setHeaderLabels({i18nc("@title:column", "Field"), i18nc("@title:column", "Value")});
    m_fields->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_fields->header()->setStretchLastSection(true);
    m_fields->setAlternatingRowColors(true);
    m_filter->setObjectName(QStringLiteral("tagPanelMetadataFilter"));
    m_filter->setPlaceholderText(i18nc("@info:placeholder", "Search metadata…"));
    m_filter->setClearButtonEnabled(true);
    m_edit->setObjectName(QStringLiteral("tagPanelMetadataEdit"));
    m_edit->setEnabled(false);
    auto *editInfo = new QLabel(i18nc("@info", "Edit one local JPEG or TIFF (description, artist, copyright) or MP3 (title, artist, album)."), this);
    editInfo->setWordWrap(true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_fields);
    layout->addWidget(m_filter);
    layout->addWidget(m_edit);
    layout->addWidget(editInfo);
    setFocusProxy(m_filter);
    connect(m_filter, &QLineEdit::textChanged, this, &SelectionMetadata::applyFilter);
    connect(m_edit, &QPushButton::clicked, this, [this] {
        Q_EMIT editRequested(m_items.first().url().toLocalFile());
    });
    connect(&m_watcher, &QFutureWatcher<Results>::finished, this, [this] {
        const Results results = m_watcher.result();
        m_reading = false;
        if (m_readingGeneration == m_generation) {
            showEmbedded(results);
            Q_EMIT readFinished();
        }
        if (!m_pending.isEmpty()) {
            startReading();
        }
    });
}

SelectionMetadata::~SelectionMetadata()
{
    if (m_cancelled) {
        m_cancelled->store(true);
    }
}

void SelectionMetadata::setItems(const KFileItemList &items)
{
    m_items = items;
    bool editable = false;
    if (items.size() == 1 && items.first().url().isLocalFile() && !items.first().isLink()) {
        const QFileInfo file(items.first().url().toLocalFile());
        editable = !file.isSymLink() && file.isFile() && MetadataEditor::supports(QMimeDatabase().mimeTypeForFile(file, QMimeDatabase::MatchContent).name());
    }
    m_edit->setEnabled(editable);
    QVariantList signature;
    const QStringList disabled = Settings::disabledEmbeddedMetadataKeys();
    signature.append(disabled);
    for (const KFileItem &item : items) {
        signature.append(QVariantList{item.url(), item.size(), item.isDir(), item.isLink(), item.time(KFileItem::ModificationTime)});
    }
    if (m_hasSelection && signature == m_signature) {
        return;
    }
    m_hasSelection = true;
    m_signature = signature;
    ++m_generation;
    if (m_cancelled) {
        m_cancelled->store(true);
    }
    m_pending.clear();
    m_disabled = disabled;
    m_fields->clear();
    if (items.isEmpty()) {
        return;
    }
    auto *general = new QTreeWidgetItem(m_fields, {i18nc("@title:group file metadata", "General")});
    QStringList names, types, paths, sizes, modified, rawSizes, rawModified;
    for (const KFileItem &item : items) {
        names.append(item.text());
        types.append(item.mimetype());
        paths.append(item.url().toDisplayString(QUrl::PreferLocalFile));
        sizes.append(item.isDir() ? QString() : KIO::convertSize(item.size()));
        modified.append(LocalizedDates::fileTime(item, KFileItem::ModificationTime));
        rawSizes.append(item.isDir() ? QString() : QString::number(item.size()));
        rawModified.append(item.time(KFileItem::ModificationTime).toString(Qt::ISODateWithMs));
        m_pending.append(item.url().isLocalFile() && !item.isDir() && !item.isLink() ? item.url().toLocalFile() : QString());
    }
    addRow(general, i18nc("@label:file metadata", "Name"), names);
    addRow(general, i18nc("@label:file metadata", "MIME type"), types);
    addRow(general, i18nc("@label:file metadata", "Path"), paths);
    addRow(general, i18nc("@label:file metadata", "Size"), sizes, rawSizes);
    addRow(general, i18nc("@label:file metadata", "Modified"), modified, rawModified);
    general->setExpanded(true);
    applyFilter();
    if (!m_reading) {
        startReading();
    }
}

void SelectionMetadata::refresh(const QString &path)
{
    KFileItemList items = m_items;
    bool found = false;
    for (KFileItem &item : items) {
        if (item.url().isLocalFile() && item.url().toLocalFile() == path) {
            item.refresh();
            found = true;
        }
    }
    if (found) {
        m_hasSelection = false;
        setItems(items);
    }
}

void SelectionMetadata::startReading()
{
    const QStringList paths = std::exchange(m_pending, {});
    const QStringList disabled = m_disabled;
    m_readingGeneration = m_generation;
    m_reading = true;
    m_cancelled = std::make_shared<std::atomic_bool>(false);
    const auto cancelled = m_cancelled;
    m_watcher.setFuture(QtConcurrent::run([paths, disabled, cancelled] {
        Results results;
        for (const QString &path : paths) {
            if (cancelled->load()) {
                break;
            }
            Properties values;
            const QFileInfo file(path);
            if (!path.isEmpty() && !file.isSymLink() && file.isFile()) {
                const QString mime = QMimeDatabase().mimeTypeForFile(file).name();
                const auto properties = ImageDetails::extractMetadata(file.absoluteFilePath(), mime);
                for (auto it = properties.cbegin(); it != properties.cend(); ++it) {
                    const KFileMetaData::PropertyInfo property(it.key());
                    if (disabled.contains(property.name())) {
                        continue;
                    }
                    const QString value = property.formatAsDisplayString(it.value());
                    if (!value.isEmpty()) {
                        Value &joined = values[int(it.key())];
                        joined.display = joined.display.isEmpty() ? value : joined.display + QStringLiteral("; ") + value;
                        joined.raw.append(it.value());
                    }
                }
            }
            results.append(values);
        }
        return results;
    }));
}

void SelectionMetadata::showEmbedded(const Results &results)
{
    QSet<int> keys;
    for (const Properties &values : results) {
        for (auto it = values.cbegin(); it != values.cend(); ++it) {
            keys.insert(it.key());
        }
    }
    if (keys.isEmpty()) {
        return;
    }
    QList<int> sorted(keys.cbegin(), keys.cend());
    std::sort(sorted.begin(), sorted.end(), [](int left, int right) {
        return KFileMetaData::PropertyInfo(static_cast<KFileMetaData::Property::Property>(left))
                   .displayName()
                   .localeAwareCompare(KFileMetaData::PropertyInfo(static_cast<KFileMetaData::Property::Property>(right)).displayName())
            < 0;
    });
    auto *advanced = new QTreeWidgetItem(m_fields, {i18nc("@title:group file metadata", "Embedded Metadata")});
    for (int key : std::as_const(sorted)) {
        QStringList values;
        for (const Properties &file : results) {
            values.append(file.value(key).display);
        }
        const QVariantList first = results.first().value(key).raw;
        const bool varies = std::any_of(results.cbegin(), results.cend(), [key, &first](const Properties &file) {
            return file.value(key).raw != first;
        });
        const KFileMetaData::PropertyInfo property(static_cast<KFileMetaData::Property::Property>(key));
        addRow(advanced, property.displayName(), values, {}, varies);
    }
    advanced->setExpanded(true);
    applyFilter();
}

void SelectionMetadata::addRow(QTreeWidgetItem *group, const QString &name, const QStringList &values, const QStringList &comparison, bool forceVaries)
{
    if (values.isEmpty()) {
        return;
    }
    const QStringList &observed = comparison.isEmpty() ? values : comparison;
    const QString first = observed.first();
    const bool varies = forceVaries || std::any_of(observed.cbegin(), observed.cend(), [&first](const QString &value) {
                            return value != first;
                        });
    new QTreeWidgetItem(group, {name, varies ? i18nc("@info file metadata values differ", "Varies") : values.first()});
}

void SelectionMetadata::applyFilter()
{
    const QString filter = m_filter->text().trimmed();
    for (int i = 0; i < m_fields->topLevelItemCount(); ++i) {
        QTreeWidgetItem *group = m_fields->topLevelItem(i);
        bool visible = false;
        for (int j = 0; j < group->childCount(); ++j) {
            QTreeWidgetItem *row = group->child(j);
            const bool match = row->text(0).contains(filter, Qt::CaseInsensitive) || row->text(1).contains(filter, Qt::CaseInsensitive);
            row->setHidden(!match);
            visible |= match;
        }
        group->setHidden(!visible);
    }
}
