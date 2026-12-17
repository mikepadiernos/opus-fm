// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "settingsbackup.h"

#include <QDialog>

class QPushButton;

/**
 * Previews restoring a settings backup before it is staged: the groups of
 * the saved settings and layouts it replaces, what it keeps as it is and the
 * shared KDE data it doesn't change. Accepting stages the restore, which
 * applies when Plasma Opus starts again.
 */
class SettingsRestoreDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param fileName the backup's file name, for the title
     * @param preview the backup compared with the saved settings
     * @param changesPending whether Preferences has changes that aren't applied
     */
    SettingsRestoreDialog(const QString &fileName, const SettingsBackup::Preview &preview, bool changesPending, QWidget *parent = nullptr);

    /// The text of the Change column for @p change, such as "3 settings change".
    static QString describe(const SettingsBackup::Change &change);

private:
    QPushButton *m_restore;
};
