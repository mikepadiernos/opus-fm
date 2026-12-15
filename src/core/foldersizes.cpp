// SPDX-License-Identifier: GPL-3.0-or-later

#include "foldersizes.h"

#include <KIO/DirectorySizeJob>
#include <KIO/Global>
#include <KIO/ListJob>
#include <KLocalizedString>

#include <QChildEvent>
#include <QEvent>

namespace FolderSizes
{
namespace
{
constexpr int listedFolders = 3;
}

Tracker *Tracker::watch(KIO::DirectorySizeJob *job)
{
    if (!job) {
        return nullptr;
    }
    if (Tracker *existing = of(job)) {
        return existing;
    }
    return new Tracker(job);
}

Tracker *Tracker::of(const KIO::DirectorySizeJob *job)
{
    return job ? job->findChild<Tracker *>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
}

Tracker::Tracker(KIO::DirectorySizeJob *job)
    : QObject(job)
{
    // The size job lists each folder with a recursive list job that it adopts as a subjob, which makes it a child.
    job->installEventFilter(this);
    const QList<KIO::ListJob *> listings = job->findChildren<KIO::ListJob *>(QString(), Qt::FindDirectChildrenOnly);
    for (KIO::ListJob *listing : listings) {
        track(listing);
    }
}

void Tracker::record(const QUrl &url, const QString &error)
{
    const QUrl normalized = url.adjusted(QUrl::StripTrailingSlash);
    for (const Unreadable &known : std::as_const(m_unreadable)) {
        if (known.url == normalized) {
            return;
        }
    }
    m_unreadable.append({normalized, error});
}

void Tracker::track(KIO::ListJob *listing)
{
    if (!listing || listing->property("opusFolderSizesTracked").toBool()) {
        return;
    }
    listing->setProperty("opusFolderSizesTracked", true);
    connect(listing, &KIO::ListJob::subError, this, [this](KIO::ListJob *, KIO::ListJob *subJob) {
        record(subJob->url(), subJob->errorString());
    });
    // A measured item that can't be listed at all; when it is the last one, the size job reports the error itself.
    connect(listing, &KJob::result, this, [this, listing] {
        if (listing->error() && listing->error() != KIO::ERR_USER_CANCELED) {
            record(listing->url(), listing->errorString());
        }
    });
}

QList<Unreadable> Tracker::unreadable() const
{
    return m_unreadable;
}

bool Tracker::incomplete() const
{
    return !m_unreadable.isEmpty();
}

bool Tracker::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ChildAdded && watched == parent()) {
        if (auto *listing = qobject_cast<KIO::ListJob *>(static_cast<QChildEvent *>(event)->child())) {
            track(listing);
        }
    }
    return QObject::eventFilter(watched, event);
}

QString displayText(const QString &size, bool incomplete)
{
    return incomplete ? i18nc("@item:intable folder size that may be larger; %1 is a size", "≥ %1", size) : size;
}

QString toolTip(const QUrl &folder, const QList<Unreadable> &unreadable)
{
    if (unreadable.isEmpty()) {
        return {};
    }
    const QUrl base = folder.adjusted(QUrl::StripTrailingSlash);
    QStringList lines{i18ncp("@info:tooltip",
                             "At least this size: %1 folder could not be read, so its contents are not included.",
                             "At least this size: %1 folders could not be read, so their contents are not included.",
                             unreadable.size())};
    for (qsizetype i = 0; i < unreadable.size() && i < listedFolders; ++i) {
        const QUrl &url = unreadable.at(i).url;
        const QString name =
            base.isParentOf(url) ? url.path().mid(base.path().size() + (base.path().endsWith(u'/') ? 0 : 1)) : url.toDisplayString(QUrl::PreferLocalFile);
        lines.append(i18nc("@info:tooltip list item; %1 is a folder", "• %1", name));
    }
    if (unreadable.size() > listedFolders) {
        lines.append(i18ncp("@info:tooltip", "and %1 more", "and %1 more", unreadable.size() - listedFolders));
    }
    if (const QString error = unreadable.constFirst().error; !error.isEmpty()) {
        lines.append(i18nc("@info:tooltip %1 is an error message", "First error: %1", error));
    }
    return lines.join(u'\n');
}

QString leftOutSentence(int count)
{
    return i18ncp("@info:status", "%1 folder could not be read and is not included.", "%1 folders could not be read and are not included.", count);
}
}
