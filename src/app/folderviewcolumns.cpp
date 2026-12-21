// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"

#include "columnpresets.h"
#include "detailsview.h"
#include "mediacolumns.h"
#include "settings.h"

#include <KDirLister>
#include <KDirModel>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QCryptographicHash>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QStandardItemModel>
#include <QTimer>

namespace
{
QString layoutKey(const QUrl &url)
{
    const QByteArray folder = url.adjusted(QUrl::RemovePassword | QUrl::StripTrailingSlash).toEncoded();
    return QString::fromLatin1(QCryptographicHash::hash(folder, QCryptographicHash::Sha256).toHex());
}
}

void FolderView::refreshMediaFolderDefaults()
{
    if (!m_folder.isLocalFile() || m_flat || hasFolderFormat() || m_gateBlocked) {
        return;
    }
    m_mediaDefaultsPending = true;
    if (m_lister->isFinished() && m_lister->url().adjusted(QUrl::StripTrailingSlash) == m_folder.adjusted(QUrl::StripTrailingSlash)) {
        applyMediaFolderDefaults();
    }
}

void FolderView::applyMediaFolderDefaults()
{
    if (!m_mediaDefaultsPending || hasFolderFormat() || m_flat) {
        return;
    }
    m_mediaDefaultsPending = false;
    QStringList mimeTypes;
    for (const KFileItem &item : m_lister->itemsForDir(m_folder, KDirLister::AllItems)) {
        if (!item.isDir()) {
            mimeTypes.append(item.mimetype());
        }
    }
    QStringList selected;
    switch (MediaColumns::classify(mimeTypes)) {
    case MediaColumns::FolderType::Audio:
        selected = Settings::audioFolderColumns();
        break;
    case MediaColumns::FolderType::Video:
        selected = Settings::videoFolderColumns();
        break;
    case MediaColumns::FolderType::Image:
        selected = Settings::imageFolderColumns();
        break;
    case MediaColumns::FolderType::General:
        break;
    }
    if (m_mediaDefaultsApplied && selected == m_appliedMediaColumns) {
        return;
    }
    m_mediaDefaultsApplied = true;
    m_appliedMediaColumns = selected;
    const bool applying = m_applyingFolderFormat;
    m_applyingFolderFormat = true;
    int visual = KDirModel::ColumnCount;
    const auto &columns = MediaColumns::columns();
    for (int i = 0; i < columns.size(); ++i) {
        m_details->setColumnHidden(KDirModel::ColumnCount + i, true);
    }
    for (const QString &key : selected) {
        for (int i = 0; i < columns.size(); ++i) {
            if (columns[i].key == key) {
                const int column = KDirModel::ColumnCount + i;
                m_details->setColumnHidden(column, false);
                m_details->header()->moveSection(m_details->header()->visualIndex(column), visual++);
                break;
            }
        }
    }
    m_applyingFolderFormat = applying;
}

void FolderView::saveColumnLayout()
{
    m_columnLayoutSaveTimer->stop();
    if (m_applyingFolderFormat || m_formatLocked || !m_folder.isValid() || m_folder.isEmpty()) {
        return;
    }
    const QString key = layoutKey(m_folder);
    KConfigGroup group = KSharedConfig::openStateConfig()->group(QStringLiteral("DetailsColumnLayouts"));
    group.writeEntry(key, m_details->header()->saveState());
    group.writeEntry(key + QStringLiteral("Rating"), ratingColumn());
    if (!group.syncNow()) {
        Q_EMIT operationFailed(i18nc("@info", "Could not save the column layout."));
    }
}

void FolderView::restoreColumnLayout()
{
    if (!m_folder.isValid() || m_folder.isEmpty()) {
        return;
    }
    const QString key = layoutKey(m_folder);
    const KConfigGroup group = KSharedConfig::openStateConfig()->group(QStringLiteral("DetailsColumnLayouts"));
    if (!group.hasKey(key)) {
        return;
    }
    QHeaderView *header = m_details->header();
    QList<int> order;
    QList<bool> hidden;
    const bool rating = ratingColumn();
    if (m_folder.isLocalFile()) {
        for (int visual = 0; visual < header->count(); ++visual) {
            order.append(header->logicalIndex(visual));
        }
        for (int column = 0; column < header->count(); ++column) {
            hidden.append(header->isSectionHidden(column));
        }
    }
    if (!applyColumnLayout(group.readEntry(key, QByteArray()), group.readEntry(key + QStringLiteral("Rating"), false))) {
        return;
    }
    for (int visual = 0; visual < order.size(); ++visual) {
        header->moveSection(header->visualIndex(order.at(visual)), visual);
    }
    for (int column = 0; column < hidden.size(); ++column) {
        header->setSectionHidden(column, hidden.at(column));
    }
    if (m_folder.isLocalFile()) {
        setRatingColumn(rating);
    }
}

void FolderView::scheduleColumnLayoutSave()
{
    if (!m_applyingFolderFormat && !m_formatLocked && m_folder.isValid() && !m_folder.isEmpty()) {
        m_columnLayoutSaveTimer->start();
    }
}

bool FolderView::applyColumnLayout(const QByteArray &state, bool rating)
{
    QHeaderView *header = m_details->header();
    const QByteArray previous = header->saveState();
    const int count = header->count();
    const int sortColumn = header->sortIndicatorSection();
    const Qt::SortOrder sortOrder = header->sortIndicatorOrder();
    const bool applying = m_applyingFolderFormat;
    m_applyingFolderFormat = true;
    QStandardItemModel savedModel(0, KDirModel::ColumnCount);
    QHeaderView saved(Qt::Horizontal);
    saved.setModel(&savedModel);
    const bool decoded = !state.isEmpty() && state.size() <= 65536 && saved.restoreState(state);
    const int savedCount = saved.count();
    const bool valid = decoded && savedCount >= KDirModel::ColumnCount && savedCount <= count && !saved.isSectionHidden(KDirModel::Name)
        && header->restoreState(state) && header->count() == count && !header->isSectionHidden(KDirModel::Name);
    if (!valid) {
        header->restoreState(previous);
    } else {
        for (int column = savedCount; column < count; ++column) {
            header->setSectionHidden(column, true);
        }
    }
    header->setSortIndicator(sortColumn, sortOrder);
    if (valid) {
        setRatingColumn(rating);
    }
    m_applyingFolderFormat = applying;
    if (!valid) {
        Q_EMIT operationFailed(i18nc("@info", "The saved column layout is invalid."));
    }
    return valid;
}

void FolderView::addColumnPresetMenu(QMenu *menu)
{
    QMenu *presetsMenu = menu->addMenu(i18nc("@menu", "Column Presets"));
    presetsMenu->setObjectName(QStringLiteral("columnPresetsMenu"));
    QAction *save = presetsMenu->addAction(i18nc("@action:inmenu", "Save Current Layout…"));
    save->setObjectName(QStringLiteral("saveColumnPreset"));
    QMenu *apply = presetsMenu->addMenu(i18nc("@menu", "Apply Preset"));
    apply->setObjectName(QStringLiteral("applyColumnPresetMenu"));
    QMenu *remove = presetsMenu->addMenu(i18nc("@menu", "Delete Preset"));
    remove->setObjectName(QStringLiteral("deleteColumnPresetMenu"));
    KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("DetailsColumnPresets"));
    QString error;
    const QList<ColumnPresets::Preset> presets = ColumnPresets::load(group, &error);
    if (!error.isEmpty()) {
        Q_EMIT operationFailed(error);
        save->setEnabled(false);
    }
    apply->setEnabled(!presets.isEmpty());
    remove->setEnabled(!presets.isEmpty());
    connect(save, &QAction::triggered, this, [this, group] {
        bool accepted = false;
        const QString name = QInputDialog::getText(this,
                                                   i18nc("@title:window", "Save Column Preset"),
                                                   i18nc("@label:textbox", "Preset name:"),
                                                   QLineEdit::Normal,
                                                   QString(),
                                                   &accepted);
        if (!accepted) {
            return;
        }
        QString error;
        QList<ColumnPresets::Preset> current = ColumnPresets::load(group, &error);
        if (error.isEmpty()) {
            current.append({name, m_details->header()->saveState(), ratingColumn()});
            ColumnPresets::save(group, current, &error);
        }
        if (!error.isEmpty()) {
            Q_EMIT operationFailed(error);
        }
    });
    for (const ColumnPresets::Preset &preset : presets) {
        QAction *applyAction = apply->addAction(preset.name);
        applyAction->setObjectName(preset.name);
        connect(applyAction, &QAction::triggered, this, [this, preset] {
            if (applyColumnLayout(preset.header, preset.rating)) {
                saveFolderFormat();
                scheduleColumnLayoutSave();
            }
        });
        QAction *deleteAction = remove->addAction(preset.name);
        deleteAction->setObjectName(preset.name);
        connect(deleteAction, &QAction::triggered, this, [this, group, preset] {
            QMessageBox confirmation(QMessageBox::Question,
                                     i18nc("@title:window", "Delete Column Preset"),
                                     i18nc("@info %1 is a preset name", "Delete the column preset “%1”?", preset.name),
                                     QMessageBox::Yes | QMessageBox::No,
                                     this);
            confirmation.setTextFormat(Qt::PlainText);
            confirmation.setDefaultButton(QMessageBox::No);
            if (confirmation.exec() != QMessageBox::Yes) {
                return;
            }
            QString error;
            QList<ColumnPresets::Preset> current = ColumnPresets::load(group, &error);
            if (error.isEmpty()) {
                if (current.removeAll(preset) == 0) {
                    error = i18nc("@info", "The column preset changed; open the menu again.");
                } else {
                    ColumnPresets::save(group, current, &error);
                }
            }
            if (!error.isEmpty()) {
                Q_EMIT operationFailed(error);
            }
        });
    }
}
