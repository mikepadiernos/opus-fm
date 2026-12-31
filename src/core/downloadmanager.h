// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadcategories.h"
#include "downloadfolders.h"
#include "downloadlinks.h"

#include <KSharedConfig>

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QUrl>

#include <functional>
#include <optional>

class KJob;
class QueuedTransfer;
class TransferQueue;
namespace KIO
{
class Job;
}

/**
 * The download list (M33): adds, queues, pauses, resumes and restores downloads.
 *
 * Files download through KIO, which resumes from the partial file it leaves
 * behind. Streams download with yt-dlp, and magnet links open in the user's
 * BitTorrent client. The list is kept in the state configuration, without
 * request headers, cookies or passwords.
 */
class DownloadManager : public QObject
{
    Q_OBJECT

public:
    enum class State {
        Queued,
        Running,
        Paused,
        Completed,
        Failed,
        /// A magnet link that was opened in the BitTorrent client.
        HandedOff,
    };

    struct Download {
        QString id;
        DownloadLinks::Link link;
        /// The folder the file is saved in, including any category subfolder.
        QUrl folder;
        QString fileName;
        DownloadCategories::Category category = DownloadCategories::Category::Other;
        State state = State::Queued;
        qint64 totalBytes = -1;
        qint64 receivedBytes = 0;
        unsigned long speed = 0;
        QString error;
        QDateTime added;
        QDateTime finished;

        QUrl destination() const;
        /// Where the file is written until it is complete: the destination with a .part suffix.
        QUrl partialDestination() const;
        bool isActive() const;
    };

    struct Options {
        /// Save each file type in its own folder (M44), with the given folder as the fallback; takes precedence over categoryFolders.
        /// First, so that designated initializers that end with start name every member after it.
        std::optional<DownloadFolders::Values> typeFolders;
        /// Save in a subfolder named after the download's category; local folders only.
        bool categoryFolders = false;
        bool start = true;
    };

    /// Opens a magnet link elsewhere; returns an error message, or an empty string on success.
    using HandOff = std::function<QString(const QUrl &)>;

    /// @param state the configuration the list is saved in, usually the state configuration
    explicit DownloadManager(KSharedConfig::Ptr state, QObject *parent = nullptr);
    ~DownloadManager() override;

    QList<Download> downloads() const;
    /// The download, or one with an empty id when there is none.
    Download download(const QString &id) const;
    /// @returns the new download's id, or an empty string when the link can't be added
    QString add(const DownloadLinks::Link &link, const QUrl &folder, const Options &options);
    bool pause(const QString &id);
    /// Resumes a paused download, or retries a failed one.
    bool resume(const QString &id);
    /// Removes a download from the list. Its partial file is deleted only when @p deletePartial is set; saved files are kept.
    bool remove(const QString &id, bool deletePartial);
    /// Replaces an expired address and restarts the download from its partial file.
    bool changeAddress(const QString &id, const QUrl &url);
    void pauseAll();
    void resumeAll();
    void clearCompleted();
    void setConcurrency(int concurrency);
    int concurrency() const;
    /// The downloads that are queued or running.
    int activeCount() const;

    void setHandOff(HandOff handOff);
    /// The yt-dlp executable; empty to look it up when a stream starts.
    void setStreamProgram(const QString &program);
    /// Writes the list now rather than after the usual short delay.
    void save();

    static QString stateText(State state);
    /// Passes a link's request headers to KIO's HTTP worker.
    static void addRequestMetaData(KIO::Job *job, const QList<DownloadLinks::Header> &headers);
    /// Opens a link with the application the user chose for its scheme.
    static QString openWithPreferredApplication(const QUrl &url);

Q_SIGNALS:
    void added(const QString &id);
    void removed(const QString &id);
    void changed(const QString &id);
    /// Emitted when a download completes, fails or is handed off.
    void finished(const QString &id);

private:
    Download *find(const QString &id);
    void load();
    void scheduleSave();
    void enqueue(Download &download);
    KJob *createJob(const QString &id);
    void handOff(Download &download);
    void attach(const QString &id, KJob *job);
    void transferFinished(const QString &id, QueuedTransfer *transfer);
    QString uniqueName(const QUrl &folder, const QString &name, const QString &exceptId) const;
    void updateFromPartialFile(Download &download) const;

    KSharedConfig::Ptr m_state;
    TransferQueue *m_queue;
    QList<Download> m_downloads;
    QHash<QString, QPointer<QueuedTransfer>> m_transfers;
    QHash<QString, QPointer<KJob>> m_jobs;
    /// Downloads whose current attempt saves to a file that didn't exist before it.
    QSet<QString> m_newDestinations;
    HandOff m_handOff;
    QString m_streamProgram;
    QTimer m_saveTimer;
};
