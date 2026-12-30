// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadlinks.h"
#include "downloadmanager.h"

#include <QDialog>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QUrl>

class KJob;
class KUrlRequester;
class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;

/**
 * Collects downloads (M33): addresses, aliases, magnet links, curl, wget,
 * aria2c and axel commands or JSON, or the links found on a web page.
 */
class AddDownloadDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param text addresses to start with
     * @param folder the folder to save in
     * @param categoryFolders whether to sort downloads into category subfolders at first
     */
    AddDownloadDialog(const QString &text, const QUrl &folder, bool categoryFolders, QWidget *parent = nullptr);
    ~AddDownloadDialog() override;

    /// The links the user kept checked.
    QList<DownloadLinks::Link> links() const;
    QUrl folder() const;
    DownloadManager::Options options() const;
    /// Checks Save each file type in its own folder, as Preferences says at first (M44).
    void setTypeFolders(bool on);

private:
    void parse();
    void showLinks(const QList<DownloadLinks::Link> &links, bool preselectFiles);
    void findLinksOnPage();
    void updateState();

    QPlainTextEdit *m_text;
    QTreeWidget *m_list;
    QPushButton *m_findLinks;
    KUrlRequester *m_folder;
    QCheckBox *m_categoryFolders;
    QCheckBox *m_typeFolders;
    QCheckBox *m_start;
    QLabel *m_status;
    QPushButton *m_accept;
    QTimer m_parseTimer;
    QList<DownloadLinks::Link> m_links;
    QSet<QUrl> m_unchecked;
    QPointer<KJob> m_pageJob;
    /// Whether the list shows the links found on a page rather than the text's.
    bool m_showingPage = false;
};
