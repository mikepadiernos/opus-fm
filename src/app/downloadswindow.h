// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadmanager.h"

#include <QMainWindow>
#include <QPointer>
#include <QTimer>
#include <QUrl>

#include <functional>

class AddDownloadDialog;
class DownloadDetailsPanel;
class DownloadsModel;
class QComboBox;
class QLabel;
class QLineEdit;
class QSortFilterProxyModel;
class QSpinBox;
class QSplitter;
class QToolBar;
class QTreeView;

/**
 * The Downloads window (M33), opened from Tools › Downloads in a file manager
 * window or on its own with opus-fm --downloads.
 */
class DownloadsWindow : public QMainWindow
{
    Q_OBJECT

public:
    /// Shows a folder in a file manager window and selects the given items in it.
    using RevealHandler = std::function<void(const QUrl &folder, const QList<QUrl> &items)>;

    explicit DownloadsWindow(DownloadManager *manager, QWidget *parent = nullptr);
    ~DownloadsWindow() override;

    /// The download list shared by every window of this process, created on first use.
    static DownloadManager *sharedManager();
    /// The Downloads window of this process, created on first use.
    static DownloadsWindow *shared();
    /// The clipboard's text when it contains download addresses, otherwise an empty string.
    static QString clipboardLinks();
    /**
     * Starts downloading the links in @p text at once, saved as Add Downloads
     * would save them: in the download folder, by type or in category folders
     * as Preferences says (M44).
     * @return the number of downloads added
     */
    static int startDownloads(DownloadManager *manager, const QString &text);

    DownloadManager *manager() const;
    void setRevealHandler(RevealHandler handler);
    /// Shows, raises and activates the window.
    void present();
    /**
     * Shows the window and asks which of the addresses in @p text to download.
     * @param folder the folder to save in; empty for the configured download folder
     */
    AddDownloadDialog *showAndAdd(const QString &text, const QUrl &folder = {});

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QAction *createAction(const QString &name, const QString &icon, const QString &text, const QString &toolTip);
    QList<DownloadManager::Download> selectedDownloads() const;
    void updateActions();
    void updateStatus();
    void openSelected();
    void revealSelected();
    void changeAddress();
    void copyAddresses();
    void removeSelected();
    void saveState();
    /// Shows the toolbar's labels and the details panel as Preferences says.
    void applyViewSettings();
    void showToolbarMenu(const QPoint &position);

    DownloadManager *m_manager;
    DownloadsModel *m_model;
    QSortFilterProxyModel *m_proxy;
    QTreeView *m_view;
    QComboBox *m_category;
    QLineEdit *m_filter;
    QSpinBox *m_concurrency;
    QLabel *m_status;
    QToolBar *m_toolbar = nullptr;
    QSplitter *m_splitter = nullptr;
    DownloadDetailsPanel *m_details = nullptr;
    QTimer m_refresh;
    RevealHandler m_reveal;
};
