// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimageupdater.h"

#include <KIO/FileCopyJob>
#include <KIO/StoredTransferJob>
#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <cstdio>

using namespace Qt::StringLiterals;
using Status = AppImageUpdater::Check::Status;

namespace
{
/// Control files larger than this aren't read.
constexpr qulonglong MaximumControlFile = 64 * 1024 * 1024;

QString partialFile(const QString &appImage)
{
    const QFileInfo info(appImage);
    return info.absoluteDir().filePath(u"."_s + info.fileName() + u".opus-update"_s);
}
}

AppImageUpdater::AppImageUpdater(AppPackages::Locations locations, QObject *parent)
    : QObject(parent)
    , m_locations(std::move(locations))
    , m_api(u"https://api.github.com"_s)
{
}

AppImageUpdater::~AppImageUpdater()
{
    const auto jobs = m_jobs;
    for (const QPointer<KJob> &job : jobs) {
        if (job) {
            job->kill(KJob::Quietly);
        }
    }
}

void AppImageUpdater::setGitHubApi(const QUrl &api)
{
    m_api = api;
}

bool AppImageUpdater::isBusy(const QString &appImage) const
{
    return m_jobs.value(appImage) != nullptr;
}

void AppImageUpdater::cancel(const QString &appImage)
{
    if (QPointer<KJob> job = m_jobs.take(appImage)) {
        job->kill(KJob::Quietly);
    }
    QFile::remove(partialFile(appImage));
}

void AppImageUpdater::track(const QString &appImage, KJob *job)
{
    job->setUiDelegate(nullptr);
    m_jobs.insert(appImage, job);
}

void AppImageUpdater::check(const QString &appImage)
{
    Check check;
    check.information = AppImageUpdate::parseUpdateInformation(AppImageUpdate::readUpdateInformation(appImage));
    switch (check.information.transport) {
    case AppImageUpdate::UpdateInformation::Transport::None:
        check.status = Status::NoUpdateInformation;
        finishCheck(appImage, check);
        return;
    case AppImageUpdate::UpdateInformation::Transport::Unsupported:
        check.status = Status::Unsupported;
        finishCheck(appImage, check);
        return;
    case AppImageUpdate::UpdateInformation::Transport::Zsync:
        fetchControlFile(appImage, check.information.zsyncUrl, check);
        return;
    case AppImageUpdate::UpdateInformation::Transport::GitHubReleases:
        break;
    }
    KIO::StoredTransferJob *job = KIO::storedGet(AppImageUpdate::gitHubReleaseUrl(check.information, m_api), KIO::Reload, KIO::HideProgressInfo);
    job->addMetaData(u"customHTTPHeader"_s, u"Accept: application/vnd.github+json"_s);
    track(appImage, job);
    connect(job, &KJob::result, this, [this, appImage, job, check]() mutable {
        if (m_jobs.value(appImage) != job) {
            return;
        }
        m_jobs.remove(appImage);
        if (job->error()) {
            check.status = Status::Failed;
            check.error = job->errorString();
            finishCheck(appImage, check);
            return;
        }
        const QUrl url = AppImageUpdate::zsyncUrlFromGitHub(job->data(), check.information);
        if (!url.isValid()) {
            check.status = Status::Failed;
            check.error = i18nc("@info %1 is a file name pattern", "The release has no file matching %1.", check.information.pattern);
            finishCheck(appImage, check);
            return;
        }
        fetchControlFile(appImage, url, check);
    });
}

void AppImageUpdater::fetchControlFile(const QString &appImage, const QUrl &url, Check check)
{
    KIO::StoredTransferJob *job = KIO::storedGet(url, KIO::Reload, KIO::HideProgressInfo);
    track(appImage, job);
    connect(job, &KJob::totalAmountChanged, this, [job](KJob *, KJob::Unit unit, qulonglong amount) {
        if (unit == KJob::Bytes && amount > MaximumControlFile) {
            job->kill(KJob::EmitResult);
        }
    });
    connect(job, &KJob::result, this, [this, appImage, job, url, check]() mutable {
        if (m_jobs.value(appImage) != job) {
            return;
        }
        m_jobs.remove(appImage);
        if (job->error()) {
            check.status = Status::Failed;
            check.error = job->error() == KJob::KilledJobError ? i18nc("@info", "The update description is too large.") : job->errorString();
            finishCheck(appImage, check);
            return;
        }
        check.target = AppImageUpdate::parseZsyncHeader(job->data(), url);
        if (!check.target.isValid()) {
            check.status = Status::Failed;
            check.error = i18nc("@info", "The update description is not a valid zsync file.");
            finishCheck(appImage, check);
            return;
        }
        const QByteArray current = AppImageUpdate::fileSha1(appImage);
        if (current.isEmpty()) {
            check.status = Status::Failed;
            check.error = i18nc("@info %1 is a file", "Could not read %1.", appImage);
        } else {
            check.status = current == check.target.sha1 ? Status::UpToDate : Status::Available;
        }
        finishCheck(appImage, check);
    });
}

void AppImageUpdater::finishCheck(const QString &appImage, Check check)
{
    Q_EMIT checked(appImage, check);
}

void AppImageUpdater::update(const QString &appImage, const Check &check)
{
    if (check.status != Status::Available || !check.target.isValid()) {
        Q_EMIT updated(appImage, {}, i18nc("@info", "No update is available."));
        return;
    }
    const QString temporary = partialFile(appImage);
    QFile::remove(temporary);
    KIO::FileCopyJob *job = KIO::file_copy(check.target.url, QUrl::fromLocalFile(temporary), -1, KIO::Overwrite | KIO::HideProgressInfo);
    track(appImage, job);
    connect(job, &KJob::percentChanged, this, [this, appImage](KJob *, unsigned long percent) {
        Q_EMIT progress(appImage, int(percent));
    });
    connect(job, &KJob::result, this, [this, appImage, check, temporary, job] {
        finishUpdate(appImage, check, temporary, job);
    });
}

void AppImageUpdater::finishUpdate(const QString &appImage, const Check &check, const QString &temporary, KJob *job)
{
    if (m_jobs.value(appImage) != job) {
        return;
    }
    m_jobs.remove(appImage);
    const auto fail = [this, appImage, temporary](const QString &error) {
        QFile::remove(temporary);
        Q_EMIT updated(appImage, {}, error);
    };
    if (job->error()) {
        fail(job->errorString());
        return;
    }
    if (check.target.length >= 0 && QFileInfo(temporary).size() != check.target.length) {
        fail(i18nc("@info", "The downloaded file has the wrong size."));
        return;
    }
    if (AppImageUpdate::fileSha1(temporary) != check.target.sha1) {
        fail(i18nc("@info", "The downloaded file doesn't match its published checksum."));
        return;
    }
    const QFileInfo original(appImage);
    if (!QFile::setPermissions(temporary, original.permissions() | QFileDevice::ExeOwner | QFileDevice::ReadOwner)) {
        fail(i18nc("@info", "Could not make the new version executable."));
        return;
    }
    // A new version keeps its published name when no other file has it.
    QString target = appImage;
    const QString published = check.target.fileName;
    if (!published.isEmpty() && published != original.fileName() && !published.startsWith(u'.')
        && !QFileInfo::exists(original.absoluteDir().filePath(published))) {
        target = original.absoluteDir().filePath(published);
    }
    // rename() replaces the old file in one step, so the AppImage is never missing.
    if (std::rename(QFile::encodeName(temporary).constData(), QFile::encodeName(target).constData()) != 0) {
        fail(i18nc("@info %1 is a file", "Could not replace %1.", target));
        return;
    }
    if (target != appImage) {
        if (const QString error = AppPackages::moveIntegration(appImage, target, m_locations); !error.isEmpty()) {
            Q_EMIT updated(appImage, target, error);
            return;
        }
        QFile::remove(appImage);
    }
    Q_EMIT updated(appImage, target, {});
}

QString AppImageUpdater::statusText(const Check &check)
{
    switch (check.status) {
    case Status::UpToDate:
        return i18nc("@info:status", "Up to date");
    case Status::Available:
        return check.target.fileName.isEmpty() ? i18nc("@info:status", "Update available")
                                               : i18nc("@info:status %1 is a file name", "Update available: %1", check.target.fileName);
    case Status::NoUpdateInformation:
        return i18nc("@info:status", "This AppImage doesn't say where updates are published.");
    case Status::Unsupported:
        return i18nc("@info:status %1 is update information", "Updates from “%1” aren't supported.", check.information.text.section(u'|', 0, 0));
    case Status::Failed:
        break;
    }
    return check.error.isEmpty() ? i18nc("@info:status", "Could not check for updates.") : check.error;
}
