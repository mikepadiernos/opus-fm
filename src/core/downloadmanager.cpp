// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadmanager.h"

#include "streamdownloadjob.h"
#include "transferqueue.h"

#include <KApplicationTrader>
#include <KConfigGroup>
#include <KFileUtils>
#include <KIO/ApplicationLauncherJob>
#include <KIO/DeleteJob>
#include <KIO/FileCopyJob>
#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

using namespace Qt::StringLiterals;

namespace
{
constexpr QLatin1StringView groupName = "Downloads"_L1;
constexpr QLatin1StringView entriesKey = "Entries"_L1;

QString kindId(DownloadLinks::Kind kind)
{
    switch (kind) {
    case DownloadLinks::Kind::Magnet:
        return u"magnet"_s;
    case DownloadLinks::Kind::Stream:
        return u"stream"_s;
    case DownloadLinks::Kind::File:
        break;
    }
    return u"file"_s;
}

DownloadLinks::Kind kindFromId(const QString &id)
{
    if (id == "magnet"_L1) {
        return DownloadLinks::Kind::Magnet;
    }
    if (id == "stream"_L1) {
        return DownloadLinks::Kind::Stream;
    }
    return DownloadLinks::Kind::File;
}

QString stateId(DownloadManager::State state)
{
    switch (state) {
    case DownloadManager::State::Queued:
        return u"queued"_s;
    case DownloadManager::State::Running:
        return u"running"_s;
    case DownloadManager::State::Paused:
        return u"paused"_s;
    case DownloadManager::State::Completed:
        return u"completed"_s;
    case DownloadManager::State::Failed:
        return u"failed"_s;
    case DownloadManager::State::HandedOff:
        return u"handed-off"_s;
    }
    return u"paused"_s;
}

DownloadManager::State stateFromId(const QString &id)
{
    if (id == "completed"_L1) {
        return DownloadManager::State::Completed;
    }
    if (id == "failed"_L1) {
        return DownloadManager::State::Failed;
    }
    if (id == "handed-off"_L1) {
        return DownloadManager::State::HandedOff;
    }
    // Downloads that were queued or running when Plasma Opus quit wait to be resumed.
    return DownloadManager::State::Paused;
}

QUrl normalizedFolder(const QUrl &folder)
{
    return folder.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

QUrl partialFile(const QUrl &destination)
{
    QUrl partial = destination;
    partial.setPath(destination.path() + u".part"_s);
    return partial;
}
}

void DownloadManager::addRequestMetaData(KIO::Job *job, const QList<DownloadLinks::Header> &headers)
{
    QStringList custom;
    for (const DownloadLinks::Header &header : headers) {
        if (header.name.compare("User-Agent"_L1, Qt::CaseInsensitive) == 0) {
            job->addMetaData(u"UserAgent"_s, header.value);
        } else if (header.name.compare("Referer"_L1, Qt::CaseInsensitive) == 0) {
            job->addMetaData(u"referrer"_s, header.value);
        } else {
            custom.append(header.name + u": "_s + header.value);
        }
    }
    if (!custom.isEmpty()) {
        job->addMetaData(u"customHTTPHeader"_s, custom.join("\r\n"_L1));
    }
}

QUrl DownloadManager::Download::destination() const
{
    QUrl url = folder;
    QString path = url.path();
    if (!path.endsWith(u'/')) {
        path += u'/';
    }
    url.setPath(path + fileName);
    return url;
}

QUrl DownloadManager::Download::partialDestination() const
{
    return partialFile(destination());
}

bool DownloadManager::Download::isActive() const
{
    return state == State::Queued || state == State::Running;
}

DownloadManager::DownloadManager(KSharedConfig::Ptr state, QObject *parent)
    : QObject(parent)
    , m_state(std::move(state))
    , m_queue(new TransferQueue(this))
    , m_handOff(&DownloadManager::openWithPreferredApplication)
{
    m_queue->setConcurrency(3);
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(std::chrono::milliseconds(500));
    connect(&m_saveTimer, &QTimer::timeout, this, &DownloadManager::save);
    load();
}

DownloadManager::~DownloadManager()
{
    save();
    for (const QPointer<QueuedTransfer> &transfer : std::as_const(m_transfers)) {
        if (transfer) {
            transfer->disconnect(this);
        }
    }
}

QList<DownloadManager::Download> DownloadManager::downloads() const
{
    return m_downloads;
}

DownloadManager::Download DownloadManager::download(const QString &id) const
{
    for (const Download &download : m_downloads) {
        if (download.id == id) {
            return download;
        }
    }
    return {};
}

DownloadManager::Download *DownloadManager::find(const QString &id)
{
    for (Download &download : m_downloads) {
        if (download.id == id) {
            return &download;
        }
    }
    return nullptr;
}

QString DownloadManager::add(const DownloadLinks::Link &link, const QUrl &folder, const Options &options)
{
    if (!link.url.isValid() || link.url.isEmpty() || !folder.isValid() || folder.isEmpty()) {
        return {};
    }
    Download download;
    download.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    download.link = link;
    download.added = QDateTime::currentDateTimeUtc();
    QString name = DownloadLinks::fileNameFor(link);
    switch (link.kind) {
    case DownloadLinks::Kind::Magnet:
        download.category = DownloadCategories::Category::Torrent;
        break;
    case DownloadLinks::Kind::Stream: {
        // yt-dlp adds the extension of the container it saves.
        const QString suffix = QFileInfo(name).suffix().toLower();
        if (suffix == "m3u8"_L1 || suffix == "mpd"_L1) {
            name.chop(suffix.size() + 1);
        }
        if (name.isEmpty()) {
            name = i18nc("@item file name for a stream download without a name", "stream");
        }
        download.category = DownloadCategories::Category::Video;
        break;
    }
    case DownloadLinks::Kind::File:
        download.category = DownloadCategories::categoryFor(name);
        break;
    }
    QUrl target = normalizedFolder(folder);
    if (options.typeFolders && link.kind != DownloadLinks::Kind::Magnet) {
        target = normalizedFolder(DownloadFolders::destination(name, download.category, target, *options.typeFolders));
    } else if (options.categoryFolders && target.isLocalFile() && link.kind != DownloadLinks::Kind::Magnet) {
        target = QUrl::fromLocalFile(QDir(target.toLocalFile()).filePath(DownloadCategories::name(download.category)));
    }
    download.folder = target;
    download.fileName = link.kind == DownloadLinks::Kind::Magnet ? name : uniqueName(target, name, {});
    download.state = State::Paused;
    const QString id = download.id;
    m_downloads.append(download);
    Q_EMIT added(id);
    if (options.start) {
        Download &stored = *find(id);
        if (link.kind == DownloadLinks::Kind::Magnet) {
            handOff(stored);
        } else {
            enqueue(stored);
        }
    }
    scheduleSave();
    return id;
}

QString DownloadManager::uniqueName(const QUrl &folder, const QString &name, const QString &exceptId) const
{
    const QUrl normalized = normalizedFolder(folder);
    QString candidate = name;
    for (int attempt = 0; attempt < 10000; ++attempt) {
        bool taken = false;
        for (const Download &other : m_downloads) {
            if (other.id != exceptId && other.fileName == candidate && normalizedFolder(other.folder) == normalized) {
                taken = true;
                break;
            }
        }
        if (!taken && normalized.isLocalFile()) {
            const QDir dir(normalized.toLocalFile());
            const QString path = dir.filePath(candidate);
            taken = QFileInfo::exists(path) || QFileInfo::exists(path + u".part"_s);
            // A stream's extension is only known once it is saved.
            if (!taken && !candidate.contains(u'.')) {
                taken = !dir.entryList({candidate + u".*"_s}, QDir::Files | QDir::Hidden).isEmpty();
            }
        }
        if (!taken) {
            return candidate;
        }
        candidate = KFileUtils::makeSuggestedName(candidate);
    }
    return candidate;
}

bool DownloadManager::pause(const QString &id)
{
    Download *download = find(id);
    if (!download || download->link.kind == DownloadLinks::Kind::Magnet || !download->isActive()) {
        return false;
    }
    if (QPointer<QueuedTransfer> transfer = m_transfers.take(id)) {
        transfer->disconnect(this);
        transfer->kill(KJob::Quietly);
    }
    m_jobs.remove(id);
    download = find(id);
    download->state = State::Paused;
    download->speed = 0;
    updateFromPartialFile(*download);
    QTimer::singleShot(0, m_queue, &TransferQueue::clearFinished);
    Q_EMIT changed(id);
    scheduleSave();
    return true;
}

bool DownloadManager::resume(const QString &id)
{
    Download *download = find(id);
    if (!download) {
        return false;
    }
    if (download->link.kind == DownloadLinks::Kind::Magnet) {
        handOff(*download);
        return true;
    }
    if (download->state != State::Paused && download->state != State::Failed) {
        return false;
    }
    enqueue(*download);
    scheduleSave();
    return true;
}

bool DownloadManager::remove(const QString &id, bool deletePartial)
{
    const auto it = std::find_if(m_downloads.begin(), m_downloads.end(), [&id](const Download &download) {
        return download.id == id;
    });
    if (it == m_downloads.end()) {
        return false;
    }
    if (QPointer<QueuedTransfer> transfer = m_transfers.take(id)) {
        transfer->disconnect(this);
        transfer->kill(KJob::Quietly);
        QTimer::singleShot(0, m_queue, &TransferQueue::clearFinished);
    }
    m_jobs.remove(id);
    const Download download = *it;
    m_downloads.erase(it);
    if (deletePartial && download.state != State::Completed && download.link.kind == DownloadLinks::Kind::File) {
        const QUrl partial = partialFile(download.destination());
        if (partial.isLocalFile()) {
            QFile::remove(partial.toLocalFile());
        } else {
            KIO::del(partial, KIO::HideProgressInfo);
        }
    }
    Q_EMIT removed(id);
    scheduleSave();
    return true;
}

bool DownloadManager::changeAddress(const QString &id, const QUrl &url)
{
    Download *download = find(id);
    if (!download || !url.isValid() || download->state == State::Completed) {
        return false;
    }
    const bool magnet = DownloadLinks::kindFor(url) == DownloadLinks::Kind::Magnet;
    if (magnet != (download->link.kind == DownloadLinks::Kind::Magnet)) {
        return false;
    }
    if (download->isActive()) {
        pause(id);
        download = find(id);
    }
    download->link.url = url;
    download->error.clear();
    Q_EMIT changed(id);
    return resume(id);
}

void DownloadManager::pauseAll()
{
    const auto all = m_downloads;
    for (const Download &download : all) {
        if (download.isActive()) {
            pause(download.id);
        }
    }
}

void DownloadManager::resumeAll()
{
    const auto all = m_downloads;
    for (const Download &download : all) {
        if (download.state == State::Paused) {
            resume(download.id);
        }
    }
}

void DownloadManager::clearCompleted()
{
    const auto all = m_downloads;
    for (const Download &download : all) {
        if (download.state == State::Completed || download.state == State::HandedOff) {
            remove(download.id, false);
        }
    }
}

void DownloadManager::setConcurrency(int concurrency)
{
    m_queue->setConcurrency(qMax(0, concurrency));
}

int DownloadManager::concurrency() const
{
    return m_queue->concurrency();
}

int DownloadManager::activeCount() const
{
    return int(std::count_if(m_downloads.cbegin(), m_downloads.cend(), [](const Download &download) {
        return download.isActive();
    }));
}

void DownloadManager::setHandOff(HandOff handOff)
{
    m_handOff = std::move(handOff);
}

void DownloadManager::setStreamProgram(const QString &program)
{
    m_streamProgram = program;
}

void DownloadManager::enqueue(Download &download)
{
    download.state = State::Queued;
    download.error.clear();
    download.speed = 0;
    const QString id = download.id;
    QueuedTransfer *transfer = m_queue->enqueue(download.fileName, [this, id]() -> KJob * {
        return createJob(id);
    });
    m_transfers.insert(id, transfer);
    connect(transfer, &QueuedTransfer::jobStarted, this, [this, id](KJob *job) {
        attach(id, job);
    });
    connect(transfer, &KJob::result, this, [this, id, transfer] {
        transferFinished(id, transfer);
    });
    Q_EMIT changed(id);
}

KJob *DownloadManager::createJob(const QString &id)
{
    Download *download = find(id);
    if (!download) {
        return QueuedTransfer::failedJob(i18nc("@info", "The download was removed from the list."));
    }
    download->state = State::Running;
    Q_EMIT changed(id);
    if (download->folder.isLocalFile() && !QDir().mkpath(download->folder.toLocalFile())) {
        return QueuedTransfer::failedJob(i18nc("@info %1 is a folder", "Could not create the folder %1.", download->folder.toLocalFile()));
    }
    if (download->link.kind == DownloadLinks::Kind::Stream) {
        if (!download->folder.isLocalFile()) {
            return QueuedTransfer::failedJob(i18nc("@info", "Streams can only be saved in local folders."));
        }
        const QString program = m_streamProgram.isEmpty() ? StreamDownloadJob::findProgram() : m_streamProgram;
        auto *stream = new StreamDownloadJob(program, download->link, download->folder.toLocalFile(), download->fileName);
        // Unlike KIO jobs, it doesn't start on its own, and the queue doesn't start the jobs it runs.
        QTimer::singleShot(0, stream, &StreamDownloadJob::start);
        return stream;
    }
    if (const QUrl destination = download->destination(); destination.isLocalFile() && !QFileInfo::exists(destination.toLocalFile())) {
        m_newDestinations.insert(id);
    } else {
        m_newDestinations.remove(id);
    }
    // KIO's file worker offers the partial file it left behind; FileCopyJob
    // then asks the source for the rest, and starts over when the server
    // ignores the range. KIO::Resume would append without asking the source.
    KIO::FileCopyJob *job = KIO::file_copy(download->link.url, download->destination(), -1, KIO::HideProgressInfo);
    // Without an interface delegate, KIO resumes instead of asking whether to.
    job->setUiDelegate(nullptr);
    addRequestMetaData(job, download->link.headers);
    return job;
}

void DownloadManager::attach(const QString &id, KJob *job)
{
    m_jobs.insert(id, job);
    connect(job, &KJob::totalAmountChanged, this, [this, id](KJob *, KJob::Unit unit, qulonglong amount) {
        if (Download *download = find(id); download && unit == KJob::Bytes) {
            download->totalBytes = qint64(amount);
            Q_EMIT changed(id);
        }
    });
    connect(job, &KJob::processedAmountChanged, this, [this, id](KJob *, KJob::Unit unit, qulonglong amount) {
        if (Download *download = find(id); download && unit == KJob::Bytes) {
            download->receivedBytes = qint64(amount);
            Q_EMIT changed(id);
        }
    });
    connect(job, &KJob::speed, this, [this, id](KJob *, unsigned long speed) {
        if (Download *download = find(id)) {
            download->speed = speed;
            Q_EMIT changed(id);
        }
    });
}

void DownloadManager::transferFinished(const QString &id, QueuedTransfer *transfer)
{
    if (m_transfers.value(id) == transfer) {
        m_transfers.remove(id);
    }
    const QPointer<KJob> job = m_jobs.take(id);
    const bool newDestination = m_newDestinations.remove(id);
    QTimer::singleShot(0, m_queue, &TransferQueue::clearFinished);
    Download *download = find(id);
    if (!download) {
        return;
    }
    download->speed = 0;
    if (transfer->error()) {
        download->state = State::Failed;
        download->error = transfer->failure().isEmpty() ? transfer->errorString() : transfer->failure();
        // KIO can leave an empty file behind when the source fails before sending data, which would block a retry.
        if (const QUrl destination = download->destination(); newDestination && destination.isLocalFile()) {
            if (const QFileInfo info(destination.toLocalFile()); info.isFile() && info.size() == 0) {
                QFile::remove(info.filePath());
            }
        }
        updateFromPartialFile(*download);
    } else {
        download->state = State::Completed;
        download->finished = QDateTime::currentDateTimeUtc();
        download->error.clear();
        if (auto *stream = qobject_cast<StreamDownloadJob *>(job.data()); stream && !stream->filePath().isEmpty()) {
            download->fileName = QFileInfo(stream->filePath()).fileName();
        }
        if (const QUrl destination = download->destination(); destination.isLocalFile() && QFileInfo::exists(destination.toLocalFile())) {
            download->totalBytes = QFileInfo(destination.toLocalFile()).size();
        }
        if (download->totalBytes >= 0) {
            download->receivedBytes = download->totalBytes;
        }
    }
    Q_EMIT changed(id);
    Q_EMIT finished(id);
    scheduleSave();
}

void DownloadManager::handOff(Download &download)
{
    const QString id = download.id;
    const QString error = m_handOff ? m_handOff(download.link.url) : QString();
    Download *current = find(id);
    if (!current) {
        return;
    }
    current->state = error.isEmpty() ? State::HandedOff : State::Failed;
    current->error = error;
    current->finished = QDateTime::currentDateTimeUtc();
    Q_EMIT changed(id);
    Q_EMIT finished(id);
    scheduleSave();
}

void DownloadManager::updateFromPartialFile(Download &download) const
{
    if (download.link.kind != DownloadLinks::Kind::File) {
        return;
    }
    const QUrl partial = partialFile(download.destination());
    if (partial.isLocalFile()) {
        const QFileInfo info(partial.toLocalFile());
        if (info.exists()) {
            download.receivedBytes = info.size();
        }
    }
}

void DownloadManager::load()
{
    const QByteArray json = KConfigGroup(m_state, groupName).readEntry(entriesKey, QByteArray());
    const QJsonArray entries = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &value : entries) {
        const QJsonObject object = value.toObject();
        Download download;
        download.id = object.value("id"_L1).toString();
        download.link.url = QUrl(object.value("url"_L1).toString(), QUrl::StrictMode);
        download.folder = QUrl(object.value("folder"_L1).toString(), QUrl::StrictMode);
        download.fileName = object.value("fileName"_L1).toString();
        if (download.id.isEmpty() || !download.link.url.isValid() || !download.folder.isValid() || download.fileName.isEmpty()
            || download.fileName.contains(u'/') || find(download.id)) {
            continue;
        }
        download.link.kind = kindFromId(object.value("kind"_L1).toString());
        download.category = DownloadCategories::fromId(object.value("category"_L1).toString());
        download.state = stateFromId(object.value("state"_L1).toString());
        download.totalBytes = object.value("totalBytes"_L1).toInteger(-1);
        download.receivedBytes = object.value("receivedBytes"_L1).toInteger(0);
        download.error = object.value("error"_L1).toString();
        download.added = QDateTime::fromString(object.value("added"_L1).toString(), Qt::ISODate);
        download.finished = QDateTime::fromString(object.value("finished"_L1).toString(), Qt::ISODate);
        if (download.state == State::Paused) {
            updateFromPartialFile(download);
        }
        m_downloads.append(download);
    }
}

void DownloadManager::scheduleSave()
{
    m_saveTimer.start();
}

void DownloadManager::save()
{
    m_saveTimer.stop();
    QJsonArray entries;
    for (const Download &download : std::as_const(m_downloads)) {
        // Headers and cookies stay in memory, and passwords are never written.
        entries.append(QJsonObject{
            {u"id"_s, download.id},
            {u"url"_s, download.link.url.adjusted(QUrl::RemovePassword).toString(QUrl::FullyEncoded)},
            {u"kind"_s, kindId(download.link.kind)},
            {u"folder"_s, download.folder.adjusted(QUrl::RemovePassword).toString(QUrl::FullyEncoded)},
            {u"fileName"_s, download.fileName},
            {u"category"_s, DownloadCategories::id(download.category)},
            {u"state"_s, stateId(download.state)},
            {u"totalBytes"_s, download.totalBytes},
            {u"receivedBytes"_s, download.receivedBytes},
            {u"error"_s, download.error},
            {u"added"_s, download.added.toString(Qt::ISODate)},
            {u"finished"_s, download.finished.toString(Qt::ISODate)},
        });
    }
    KConfigGroup group(m_state, groupName);
    if (entries.isEmpty()) {
        group.deleteEntry(entriesKey);
    } else {
        group.writeEntry(entriesKey, QJsonDocument(entries).toJson(QJsonDocument::Compact));
    }
    m_state->syncNow();
}

QString DownloadManager::stateText(State state)
{
    switch (state) {
    case State::Queued:
        return i18nc("@info:status download", "Queued");
    case State::Running:
        return i18nc("@info:status download", "Downloading");
    case State::Paused:
        return i18nc("@info:status download", "Paused");
    case State::Completed:
        return i18nc("@info:status download", "Completed");
    case State::Failed:
        return i18nc("@info:status download", "Failed");
    case State::HandedOff:
        return i18nc("@info:status download", "Opened in BitTorrent Client");
    }
    return {};
}

QString DownloadManager::openWithPreferredApplication(const QUrl &url)
{
    const KService::Ptr service = KApplicationTrader::preferredService(u"x-scheme-handler/"_s + url.scheme().toLower());
    if (!service) {
        return i18nc("@info %1 is a link scheme such as magnet",
                     "No application is set to open %1 links. Install a BitTorrent client, such as KTorrent or qBittorrent, and try again.",
                     url.scheme());
    }
    auto *job = new KIO::ApplicationLauncherJob(service);
    job->setUrls({url});
    job->start();
    return {};
}
