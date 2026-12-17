// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "thumbnailcache.h"

#include <QWidget>

#include <functional>
#include <optional>

class QLabel;
class QPushButton;
class StatusReader;

/**
 * Shows the size of the shared thumbnail cache and clears it after
 * confirmation (#749). The cache is measured off the GUI thread each time the
 * widget is shown, and cleared off it too, so a large cache doesn't stall
 * Preferences.
 */
class ThumbnailCacheWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ThumbnailCacheWidget(QWidget *parent = nullptr);

    /// The cache folder, ThumbnailCache::path() by default; for tests.
    void setFolder(const QString &folder);
    QString folder() const;

    /// Replaces the confirmation asked before clearing; for tests.
    void setConfirmation(std::function<bool(const QString &question)> confirm);

    /// Measures the cache again.
    void refresh();
    /// Asks for confirmation, then clears the cache.
    void clearCache();
    /// Whether the cache is being measured or cleared.
    bool isBusy() const;

Q_SIGNALS:
    /// The size shown changed, after measuring or clearing.
    void statusChanged();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void showStatus();

    QString m_folder;
    QLabel *m_status = nullptr;
    QPushButton *m_clear = nullptr;
    QLabel *m_note = nullptr;
    StatusReader *m_reader = nullptr;
    std::function<bool(const QString &)> m_confirm;
    /// The last measurement, kept while measuring again; empty before the first.
    std::optional<ThumbnailCache::Usage> m_usage;
    /// What the last clearing freed, shown before the size.
    QString m_cleared;
    bool m_clearing = false;
};
