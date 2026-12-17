// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"

#include "columnpresets.h"
#include "detailsview.h"

#include <KDirModel>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QCryptographicHash>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QTimer>

namespace
{
QString layoutKey(const QUrl &url)
{
    const QByteArray folder = url.adjusted(QUrl::RemovePassword | QUrl::StripTrailingSlash).toEncoded();
    return QString::fromLatin1(QCryptographicHash::hash(folder, QCryptographicHash::Sha256).toHex());
}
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
    if (!group.sync()) {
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
    const bool valid =
        !state.isEmpty() && state.size() <= 65536 && header->restoreState(state) && header->count() == count && !header->isSectionHidden(KDirModel::Name);
    if (!valid) {
        header->restoreState(previous);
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
