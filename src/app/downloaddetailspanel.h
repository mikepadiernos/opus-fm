// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>

#include <utility>

class DownloadManager;
class QFormLayout;
class QLabel;
class QProgressBar;
class QScrollArea;

/**
 * The Downloads window's details panel (M44): the selected download's status
 * and progress, its download information and its file on this computer.
 */
class DownloadDetailsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit DownloadDetailsPanel(DownloadManager *manager, QWidget *parent = nullptr);

    /// Shows the download with @p id, or a hint when it is empty.
    void setDownload(const QString &id);
    QString download() const;
    /// Reads the download and its file again.
    void refresh();

private:
    void fill(QFormLayout *form, const QList<std::pair<QString, QString>> &rows);

    QPointer<DownloadManager> m_manager;
    QString m_id;
    QLabel *m_icon;
    QLabel *m_name;
    QLabel *m_summary;
    QProgressBar *m_progress;
    QLabel *m_empty;
    QScrollArea *m_scroll;
    QWidget *m_content;
    QFormLayout *m_downloadForm;
    QFormLayout *m_fileForm;
};
