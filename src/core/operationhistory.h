// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QUrl>

#include <functional>

#include <KIO/AskUserActionInterface>

class KJob;
class QueuedTransfer;

namespace KIO
{
class CopyJob;
}

/// One file operation that the operations panel lists: a queued transfer,
/// a copy or move started by paste or drag and drop, or a trash or delete
/// job. The record follows its job while it runs and keeps a snapshot once
/// the job has finished or been deleted, for the current session only.
class OperationRecord : public QObject
{
    Q_OBJECT

public:
    enum class Kind {
        Copy,
        Move,
        Link,
        Trash,
        Delete,
    };
    enum class State {
        Waiting,
        Running,
        Paused,
        Completed,
        Failed,
        Canceled,
    };
    /// Sources to run again as one operation of the given kind. Files the
    /// first run already transferred are listed so that the retry can skip
    /// them instead of asking about them.
    struct Retry {
        Kind kind;
        QList<QUrl> sources;
        QUrl destination;
        QList<QUrl> transferred;
    };
    using ExistsFunction = std::function<bool(const QUrl &)>;

    Kind kind() const;
    State state() const;
    bool isFinished() const;
    QString description() const;
    QList<QUrl> sources() const;
    QUrl destination() const;
    QDateTime startedAt() const;
    QDateTime finishedAt() const;
    int percent() const;
    QString errorText() const;
    /// The KIO error code of a failed operation, or 0.
    int errorCode() const;
    /// Files that the job reported as copied, moved or linked.
    int transferredFiles() const;

    /// The sources of a finished operation that were not transferred,
    /// trashed or deleted, or may be incomplete: a file that failed or was
    /// skipped, and a folder when the operation failed, was canceled or
    /// transferred fewer files than it counted. KIO does not report which
    /// item inside a folder was skipped, so the folder is listed instead.
    QList<QUrl> notTransferred() const;
    /// The operations that would run again the sources that were not
    /// transferred, to the original destination. Only sources that @p exists
    /// still finds are included; by default local sources are checked and
    /// remote ones assumed to exist. Links and finished operations without
    /// such sources have none.
    QList<Retry> retryPlan(const ExistsFunction &exists = {}) const;
    bool canRetry(const ExistsFunction &exists = {}) const;
    /// Whether Retry Failed already ran for this record.
    bool isRetried() const;
    void markRetried();

    bool canCancel() const;
    /// Stops the operation; items already transferred are not rolled back.
    bool cancel();

    /// A plain-text summary to show or copy.
    QString report() const;

    static QString stateText(State state);
    static bool localExists(const QUrl &url);

Q_SIGNALS:
    void changed();

private:
    friend class OperationHistory;
    OperationRecord(Kind kind, const QList<QUrl> &sources, const QUrl &destination, QObject *parent);
    void followTransfer(QueuedTransfer *transfer);
    void followJob(KJob *job);
    void followItems(KIO::CopyJob *job);
    void syncTransfer();
    void finishFrom(KJob *job);
    void setState(State state);
    bool sourceComplete(const QUrl &source) const;
    QList<QUrl> transferredUnder(const QUrl &source) const;

    Kind m_kind;
    QString m_description;
    QList<QUrl> m_sources;
    QUrl m_destination;
    QPointer<QueuedTransfer> m_transfer;
    QPointer<KJob> m_job;
    State m_state = State::Running;
    QDateTime m_started;
    QDateTime m_finished;
    int m_percent = 0;
    QString m_error;
    int m_errorCode = 0;
    bool m_retried = false;
    bool m_itemsTracked = false;
    int m_transferredFiles = 0;
    qulonglong m_totalFiles = 0;
    /// Transferred items by source, and their sources by destination.
    QSet<QUrl> m_done;
    QHash<QUrl, QUrl> m_doneFiles;
    QHash<QUrl, QUrl> m_doneByDestination;
    QSet<QUrl> m_doneFolders;
    QSet<QUrl> m_renamed;
};

/// The operations of the current session, newest last. Finished records
/// stay until cleared; beyond the limit the oldest finished ones are dropped.
class OperationHistory : public QObject
{
    Q_OBJECT

public:
    explicit OperationHistory(QObject *parent = nullptr);

    /// Follows a queued copy or move; per-item results come from its copy
    /// job once the transfer starts it.
    OperationRecord *trackTransfer(QueuedTransfer *transfer, OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination);
    /// Follows a copy, move or link job, such as one started by paste or
    /// drag and drop.
    OperationRecord *trackCopyJob(KIO::CopyJob *job);
    /// Follows any other job, such as a trash or delete job.
    OperationRecord *trackJob(KJob *job, OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination = QUrl());

    QList<OperationRecord *> records() const;
    void clearFinished();
    void setFinishedLimit(int limit);
    int finishedLimit() const;

    static QString describe(OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination);

Q_SIGNALS:
    void changed();

private:
    OperationRecord *add(OperationRecord *record);
    void prune();

    QList<OperationRecord *> m_records;
    int m_finishedLimit = 100;
};

/// Stands in for a retried copy or move job's ask-user interface: a file
/// conflict with an item the first run already transferred is answered with
/// Skip, and every other request goes to the job's usual interface, such as
/// KIO's dialogs.
class RetryConflicts : public KIO::AskUserActionInterface
{
    Q_OBJECT

public:
    /// Puts a RetryConflicts in front of @p job's ask-user interface. Without
    /// one, file conflicts with other items are canceled, as KIO does for a
    /// job that cannot ask.
    static RetryConflicts *install(KJob *job, const QList<QUrl> &transferred);
    int skippedCount() const;

    void askUserRename(KJob *job,
                       const QString &title,
                       const QUrl &src,
                       const QUrl &dest,
                       KIO::RenameDialog_Options options,
                       KIO::filesize_t sizeSrc,
                       KIO::filesize_t sizeDest,
                       const QDateTime &ctimeSrc = {},
                       const QDateTime &ctimeDest = {},
                       const QDateTime &mtimeSrc = {},
                       const QDateTime &mtimeDest = {}) override;
    void askUserSkip(KJob *job, KIO::SkipDialog_Options options, const QString &errorText) override;
    void askUserDelete(const QList<QUrl> &urls, DeletionType deletionType, ConfirmationType confirmationType, QWidget *parent = nullptr) override;
    void requestUserMessageBox(MessageDialogType type,
                               const QString &text,
                               const QString &title,
                               const QString &primaryActionText,
                               const QString &secondatyActionText,
                               const QString &primaryActionIconName = {},
                               const QString &secondatyActionIconName = {},
                               const QString &dontAskAgainName = {},
                               const QString &details = {},
                               QWidget *parent = nullptr) override;
    void askIgnoreSslErrors(const QVariantMap &sslErrorData, QWidget *parent) override;

private:
    RetryConflicts(const QList<QUrl> &transferred, KIO::AskUserActionInterface *inner, QObject *parent);

    QSet<QUrl> m_transferred;
    QPointer<KIO::AskUserActionInterface> m_inner;
    int m_skipped = 0;
};
