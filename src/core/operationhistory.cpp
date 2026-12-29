// SPDX-License-Identifier: GPL-3.0-or-later

#include "operationhistory.h"

#include "transferqueue.h"

#include <KIO/CopyJob>
#include <KIO/JobUiDelegateFactory>
#include <KJobUiDelegate>
#include <KLocalizedString>

#include <QFileInfo>
#include <QLocale>

namespace
{
QUrl normalized(const QUrl &url)
{
    return url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

QUrl childUrl(const QUrl &folder, const QString &name)
{
    QUrl url = normalized(folder);
    url.setPath(url.path() + (url.path().endsWith(u'/') ? QString() : QStringLiteral("/")) + name);
    return url;
}

QString displayed(const QUrl &url)
{
    return url.toDisplayString(QUrl::PreferLocalFile);
}

QString displayedTime(const QDateTime &time)
{
    return QLocale().toString(time, QLocale::ShortFormat);
}
}

OperationRecord::OperationRecord(Kind kind, const QList<QUrl> &sources, const QUrl &destination, QObject *parent)
    : QObject(parent)
    , m_kind(kind)
    , m_description(OperationHistory::describe(kind, sources, destination))
    , m_sources(sources)
    , m_destination(destination)
    , m_started(QDateTime::currentDateTime())
{
}

OperationRecord::Kind OperationRecord::kind() const
{
    return m_kind;
}

OperationRecord::State OperationRecord::state() const
{
    return m_state;
}

bool OperationRecord::isFinished() const
{
    return m_state == State::Completed || m_state == State::Failed || m_state == State::Canceled;
}

QString OperationRecord::description() const
{
    return m_description;
}

QList<QUrl> OperationRecord::sources() const
{
    return m_sources;
}

QUrl OperationRecord::destination() const
{
    return m_destination;
}

QDateTime OperationRecord::startedAt() const
{
    return m_started;
}

QDateTime OperationRecord::finishedAt() const
{
    return m_finished;
}

int OperationRecord::percent() const
{
    return m_percent;
}

QString OperationRecord::errorText() const
{
    return m_error;
}

int OperationRecord::errorCode() const
{
    return m_errorCode;
}

int OperationRecord::transferredFiles() const
{
    return m_transferredFiles;
}

bool OperationRecord::sourceComplete(const QUrl &source) const
{
    if (!m_itemsTracked) {
        return m_state == State::Completed;
    }
    QUrl key = normalized(source);
    if (!m_done.contains(key)) {
        // KIO can report a source by its local path, such as a desktop:/ or
        // search result, so also match the item it was meant to create.
        key = m_doneByDestination.value(childUrl(m_destination, key.fileName()));
        if (!key.isValid()) {
            return false;
        }
    }
    if (m_renamed.contains(key) || !m_doneFolders.contains(key)) {
        return true;
    }
    // A folder is reported when it is created, before its contents, and KIO
    // does not report skipped items, so a folder is only known to be complete
    // when the operation succeeded and transferred every file it counted.
    return m_state == State::Completed && qulonglong(m_transferredFiles) >= m_totalFiles;
}

QList<QUrl> OperationRecord::notTransferred() const
{
    if (!isFinished()) {
        return {};
    }
    if (m_kind == Kind::Trash || m_kind == Kind::Delete) {
        return m_state == State::Completed ? QList<QUrl>() : m_sources;
    }
    QList<QUrl> result;
    for (const QUrl &source : m_sources) {
        const QUrl item = normalized(source);
        if (!sourceComplete(item) && !result.contains(item)) {
            result.append(item);
        }
    }
    return result;
}

QList<QUrl> OperationRecord::transferredUnder(const QUrl &source) const
{
    QList<QUrl> result;
    for (auto it = m_doneFiles.cbegin(); it != m_doneFiles.cend(); ++it) {
        if (it.key() == source || source.isParentOf(it.key())) {
            result.append(it.value());
        }
    }
    return result;
}

QList<OperationRecord::Retry> OperationRecord::retryPlan(const ExistsFunction &exists) const
{
    if (!isFinished() || m_kind == Kind::Link) {
        return {};
    }
    const ExistsFunction check = exists ? exists : &OperationRecord::localExists;
    Retry retry{m_kind, {}, m_kind == Kind::Copy || m_kind == Kind::Move ? m_destination : QUrl(), {}};
    const QList<QUrl> items = notTransferred();
    for (const QUrl &item : items) {
        if (check(item)) {
            retry.sources.append(item);
            retry.transferred.append(transferredUnder(item));
        }
    }
    return retry.sources.isEmpty() ? QList<Retry>() : QList<Retry>{retry};
}

bool OperationRecord::canRetry(const ExistsFunction &exists) const
{
    return !m_retried && !retryPlan(exists).isEmpty();
}

bool OperationRecord::isRetried() const
{
    return m_retried;
}

void OperationRecord::markRetried()
{
    if (!m_retried) {
        m_retried = true;
        Q_EMIT changed();
    }
}

bool OperationRecord::canCancel() const
{
    if (isFinished()) {
        return false;
    }
    if (m_transfer) {
        return m_transfer->capabilities().testFlag(KJob::Killable);
    }
    return m_job && m_job->capabilities().testFlag(KJob::Killable);
}

bool OperationRecord::cancel()
{
    if (!canCancel()) {
        return false;
    }
    if (m_transfer) {
        return m_transfer->kill(KJob::EmitResult);
    }
    return m_job->kill(KJob::EmitResult);
}

QString OperationRecord::report() const
{
    QStringList lines{m_description};
    const QList<QUrl> missing = notTransferred();
    QString status = stateText(m_state);
    if (m_state == State::Completed && !missing.isEmpty()) {
        status = i18ncp("@info %2 is a status", "%2, one item not fully transferred", "%2, %1 items not fully transferred", missing.size(), status);
    }
    lines.append(i18nc("@info %1 is a status such as Completed", "Status: %1", status));
    lines.append(i18nc("@info %1 is a date and time", "Started: %1", displayedTime(m_started)));
    if (m_finished.isValid()) {
        lines.append(i18nc("@info %1 is a date and time", "Finished: %1", displayedTime(m_finished)));
    }
    if (m_destination.isValid()) {
        lines.append(i18nc("@info %1 is a folder", "Destination: %1", displayed(m_destination)));
    }
    if (m_itemsTracked) {
        lines.append(i18nc("@info", "Files transferred: %1", m_transferredFiles));
    }
    if (!m_error.isEmpty()) {
        lines.append(i18nc("@info %1 is an error message", "Error: %1", m_error));
    }
    lines.append(i18ncp("@info", "Source (%1):", "Sources (%1):", m_sources.size()));
    for (const QUrl &source : m_sources) {
        lines.append(QStringLiteral("  ") + displayed(source));
    }
    if (!missing.isEmpty()) {
        lines.append(m_kind == Kind::Trash || m_kind == Kind::Delete
                         ? i18ncp("@info", "May remain (%1):", "May remain (%1):", missing.size())
                         : i18ncp("@info", "Not fully transferred (%1):", "Not fully transferred (%1):", missing.size()));
        for (const QUrl &item : missing) {
            lines.append(QStringLiteral("  ") + displayed(item));
        }
    }
    if (m_retried) {
        lines.append(i18nc("@info", "Retry Failed was run for this operation."));
    }
    return lines.join(u'\n');
}

QString OperationRecord::stateText(State state)
{
    switch (state) {
    case State::Waiting:
        return i18nc("@info:status", "Waiting");
    case State::Running:
        return i18nc("@info:status", "Running");
    case State::Paused:
        return i18nc("@info:status", "Paused");
    case State::Completed:
        return i18nc("@info:status", "Completed");
    case State::Failed:
        return i18nc("@info:status", "Failed");
    case State::Canceled:
        return i18nc("@info:status", "Canceled");
    }
    return {};
}

bool OperationRecord::localExists(const QUrl &url)
{
    if (!url.isLocalFile()) {
        return true;
    }
    const QFileInfo info(url.toLocalFile());
    return info.exists() || info.isSymLink();
}

void OperationRecord::setState(State state)
{
    if (state == m_state) {
        return;
    }
    const bool wasFinished = isFinished();
    m_state = state;
    if (!wasFinished && isFinished()) {
        m_finished = QDateTime::currentDateTime();
    }
}

void OperationRecord::followTransfer(QueuedTransfer *transfer)
{
    m_transfer = transfer;
    connect(transfer->queue(), &TransferQueue::changed, this, &OperationRecord::syncTransfer);
    connect(transfer, &KJob::finished, this, &OperationRecord::syncTransfer);
    connect(transfer, &QueuedTransfer::jobStarted, this, [this](KJob *job) {
        if (auto *copyJob = qobject_cast<KIO::CopyJob *>(job)) {
            followItems(copyJob);
        }
    });
    syncTransfer();
}

void OperationRecord::syncTransfer()
{
    if (!m_transfer || isFinished()) {
        return;
    }
    State state = m_state;
    switch (m_transfer->state()) {
    case QueuedTransfer::State::Waiting:
        state = State::Waiting;
        break;
    case QueuedTransfer::State::Running:
        state = State::Running;
        break;
    case QueuedTransfer::State::Paused:
        state = State::Paused;
        break;
    case QueuedTransfer::State::Completed:
        state = State::Completed;
        break;
    case QueuedTransfer::State::Failed:
        state = State::Failed;
        break;
    case QueuedTransfer::State::Canceled:
        state = State::Canceled;
        break;
    }
    const int percent = state == State::Completed ? 100 : int(m_transfer->percent());
    const QString error = m_transfer->failure();
    if (state == m_state && percent == m_percent && error == m_error) {
        return;
    }
    setState(state);
    m_percent = percent;
    m_error = error;
    m_errorCode = state == State::Failed ? m_transfer->error() : 0;
    if (isFinished()) {
        disconnect(m_transfer->queue(), nullptr, this, nullptr);
    }
    Q_EMIT changed();
}

void OperationRecord::followJob(KJob *job)
{
    m_job = job;
    connect(job, &KJob::percentChanged, this, [this](KJob *, unsigned long value) {
        if (!isFinished() && int(value) != m_percent) {
            m_percent = int(value);
            Q_EMIT changed();
        }
    });
    connect(job, &KJob::suspended, this, [this] {
        if (!isFinished()) {
            setState(State::Paused);
            Q_EMIT changed();
        }
    });
    connect(job, &KJob::resumed, this, [this] {
        if (!isFinished()) {
            setState(State::Running);
            Q_EMIT changed();
        }
    });
    connect(job, &KJob::finished, this, &OperationRecord::finishFrom);
}

void OperationRecord::finishFrom(KJob *job)
{
    if (isFinished()) {
        return;
    }
    if (job->error() == KJob::KilledJobError) {
        setState(State::Canceled);
    } else if (job->error()) {
        m_error = job->errorString();
        m_errorCode = job->error();
        setState(State::Failed);
    } else {
        m_percent = 100;
        setState(State::Completed);
    }
    Q_EMIT changed();
}

void OperationRecord::followItems(KIO::CopyJob *job)
{
    m_itemsTracked = true;
    connect(job, &KJob::totalAmountChanged, this, [this](KJob *, KJob::Unit unit, qulonglong amount) {
        if (unit == KJob::Files) {
            m_totalFiles = amount;
        }
    });
    const auto done = [this](const QUrl &from, const QUrl &to, bool file) {
        const QUrl key = normalized(from);
        m_done.insert(key);
        m_doneByDestination.insert(normalized(to), key);
        if (file) {
            m_doneFiles.insert(key, normalized(to));
            ++m_transferredFiles;
        }
    };
    connect(job, &KIO::CopyJob::copyingDone, this, [this, done](KIO::Job *, const QUrl &from, const QUrl &to, const QDateTime &, bool directory, bool renamed) {
        // KIO counts each source it renames as one file, folder or not.
        done(from, to, renamed || !directory);
        if (renamed) {
            m_renamed.insert(normalized(from));
        } else if (directory) {
            m_doneFolders.insert(normalized(from));
        }
    });
    connect(job, &KIO::CopyJob::copyingLinkDone, this, [done](KIO::Job *, const QUrl &from, const QString &, const QUrl &to) {
        done(from, to, true);
    });
}

OperationHistory::OperationHistory(QObject *parent)
    : QObject(parent)
{
}

OperationRecord *OperationHistory::trackTransfer(QueuedTransfer *transfer, OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination)
{
    if (!transfer) {
        return nullptr;
    }
    auto *record = new OperationRecord(kind, sources, destination, this);
    record->m_description = transfer->description();
    record->followTransfer(transfer);
    return add(record);
}

OperationRecord *OperationHistory::trackCopyJob(KIO::CopyJob *job)
{
    if (!job) {
        return nullptr;
    }
    OperationRecord::Kind kind = OperationRecord::Kind::Copy;
    if (job->operationMode() == KIO::CopyJob::Move) {
        kind = job->destUrl().scheme() == QLatin1String("trash") ? OperationRecord::Kind::Trash : OperationRecord::Kind::Move;
    } else if (job->operationMode() == KIO::CopyJob::Link) {
        kind = OperationRecord::Kind::Link;
    }
    auto *record = new OperationRecord(kind, job->srcUrls(), kind == OperationRecord::Kind::Trash ? QUrl() : job->destUrl(), this);
    record->followJob(job);
    if (kind != OperationRecord::Kind::Trash) {
        record->followItems(job);
    }
    return add(record);
}

OperationRecord *OperationHistory::trackJob(KJob *job, OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination)
{
    if (!job) {
        return nullptr;
    }
    auto *record = new OperationRecord(kind, sources, destination, this);
    record->followJob(job);
    return add(record);
}

OperationRecord *OperationHistory::add(OperationRecord *record)
{
    m_records.append(record);
    connect(record, &OperationRecord::changed, this, [this, record] {
        if (record->isFinished()) {
            prune();
        }
        Q_EMIT changed();
    });
    prune();
    Q_EMIT changed();
    return record;
}

QList<OperationRecord *> OperationHistory::records() const
{
    return m_records;
}

void OperationHistory::clearFinished()
{
    bool removed = false;
    for (auto it = m_records.begin(); it != m_records.end();) {
        if ((*it)->isFinished()) {
            (*it)->disconnect(this);
            (*it)->deleteLater();
            it = m_records.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (removed) {
        Q_EMIT changed();
    }
}

void OperationHistory::setFinishedLimit(int limit)
{
    m_finishedLimit = qMax(0, limit);
    prune();
}

int OperationHistory::finishedLimit() const
{
    return m_finishedLimit;
}

void OperationHistory::prune()
{
    qsizetype finished = std::count_if(m_records.cbegin(), m_records.cend(), [](const OperationRecord *record) {
        return record->isFinished();
    });
    for (auto it = m_records.begin(); it != m_records.end() && finished > m_finishedLimit;) {
        if ((*it)->isFinished()) {
            (*it)->disconnect(this);
            (*it)->deleteLater();
            it = m_records.erase(it);
            --finished;
        } else {
            ++it;
        }
    }
}

QString OperationHistory::describe(OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination)
{
    const int count = int(sources.size());
    switch (kind) {
    case OperationRecord::Kind::Copy:
        return i18np("Copy one item to %2", "Copy %1 items to %2", count, displayed(destination));
    case OperationRecord::Kind::Move:
        return i18np("Move one item to %2", "Move %1 items to %2", count, displayed(destination));
    case OperationRecord::Kind::Link:
        return i18np("Link one item in %2", "Link %1 items in %2", count, displayed(destination));
    case OperationRecord::Kind::Trash:
        return i18np("Move one item to the Trash", "Move %1 items to the Trash", count);
    case OperationRecord::Kind::Delete:
        return i18np("Delete one item permanently", "Delete %1 items permanently", count);
    }
    return {};
}

RetryConflicts::RetryConflicts(const QList<QUrl> &transferred, KIO::AskUserActionInterface *inner, QObject *parent)
    : KIO::AskUserActionInterface(parent)
    , m_inner(inner)
{
    for (const QUrl &url : transferred) {
        m_transferred.insert(normalized(url));
    }
    if (inner) {
        connect(inner, &KIO::AskUserActionInterface::askUserRenameResult, this, &KIO::AskUserActionInterface::askUserRenameResult);
        connect(inner, &KIO::AskUserActionInterface::askUserSkipResult, this, &KIO::AskUserActionInterface::askUserSkipResult);
        connect(inner, &KIO::AskUserActionInterface::askUserDeleteResult, this, &KIO::AskUserActionInterface::askUserDeleteResult);
        connect(inner, &KIO::AskUserActionInterface::messageBoxResult, this, &KIO::AskUserActionInterface::messageBoxResult);
        connect(inner, &KIO::AskUserActionInterface::askIgnoreSslErrorsResult, this, &KIO::AskUserActionInterface::askIgnoreSslErrorsResult);
    }
}

RetryConflicts *RetryConflicts::install(KJob *job, const QList<QUrl> &transferred)
{
    if (!job) {
        return nullptr;
    }
    KJobUiDelegate *delegate = job->uiDelegate();
    if (!delegate) {
        delegate = new KJobUiDelegate;
        job->setUiDelegate(delegate);
    }
    // KIO uses the first direct child of the delegate that implements the
    // interface, so the usual one moves under its stand-in.
    auto *inner = KIO::delegateExtension<KIO::AskUserActionInterface *>(job);
    auto *conflicts = new RetryConflicts(transferred, inner, delegate);
    if (inner) {
        inner->setParent(conflicts);
    }
    return conflicts;
}

int RetryConflicts::skippedCount() const
{
    return m_skipped;
}

void RetryConflicts::askUserRename(KJob *job,
                                   const QString &title,
                                   const QUrl &src,
                                   const QUrl &dest,
                                   KIO::RenameDialog_Options options,
                                   KIO::filesize_t sizeSrc,
                                   KIO::filesize_t sizeDest,
                                   const QDateTime &ctimeSrc,
                                   const QDateTime &ctimeDest,
                                   const QDateTime &mtimeSrc,
                                   const QDateTime &mtimeDest)
{
    const bool transferred = !options.testFlag(KIO::RenameDialog_DestIsDirectory) && m_transferred.contains(normalized(dest));
    if (transferred || !m_inner) {
        if (transferred) {
            ++m_skipped;
        }
        const KIO::RenameDialog_Result result = transferred ? KIO::Result_Skip : KIO::Result_Cancel;
        QMetaObject::invokeMethod(
            this,
            [this, job, result] {
                Q_EMIT askUserRenameResult(result, QUrl(), job);
            },
            Qt::QueuedConnection);
        return;
    }
    m_inner->askUserRename(job, title, src, dest, options, sizeSrc, sizeDest, ctimeSrc, ctimeDest, mtimeSrc, mtimeDest);
}

void RetryConflicts::askUserSkip(KJob *job, KIO::SkipDialog_Options options, const QString &errorText)
{
    if (!m_inner) {
        QMetaObject::invokeMethod(
            this,
            [this, job] {
                Q_EMIT askUserSkipResult(KIO::Result_Cancel, job);
            },
            Qt::QueuedConnection);
        return;
    }
    m_inner->askUserSkip(job, options, errorText);
}

void RetryConflicts::askUserDelete(const QList<QUrl> &urls, DeletionType deletionType, ConfirmationType confirmationType, QWidget *parent)
{
    if (m_inner) {
        m_inner->askUserDelete(urls, deletionType, confirmationType, parent);
    }
}

void RetryConflicts::requestUserMessageBox(MessageDialogType type,
                                           const QString &text,
                                           const QString &title,
                                           const QString &primaryActionText,
                                           const QString &secondatyActionText,
                                           const QString &primaryActionIconName,
                                           const QString &secondatyActionIconName,
                                           const QString &dontAskAgainName,
                                           const QString &details,
                                           QWidget *parent)
{
    if (m_inner) {
        m_inner->requestUserMessageBox(type,
                                       text,
                                       title,
                                       primaryActionText,
                                       secondatyActionText,
                                       primaryActionIconName,
                                       secondatyActionIconName,
                                       dontAskAgainName,
                                       details,
                                       parent);
    }
}

void RetryConflicts::askIgnoreSslErrors(const QVariantMap &sslErrorData, QWidget *parent)
{
    if (m_inner) {
        m_inner->askIgnoreSslErrors(sslErrorData, parent);
    }
}
