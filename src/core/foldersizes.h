// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

namespace KIO
{
class DirectorySizeJob;
class ListJob;
}

/**
 * Recursive folder sizes that may be incomplete. KIO::DirectorySizeJob
 * reports success when a subfolder can't be listed and leaves its contents
 * out of the total; these record those folders, so a partial total can be
 * marked instead of passing for the final size.
 */
namespace FolderSizes
{
/// A folder whose contents were left out of a total, and why.
struct Unreadable {
    QUrl url;
    QString error;
};

/**
 * Records the folders a KIO::DirectorySizeJob couldn't list, including the
 * measured items themselves when one of several fails. It is a child of the
 * job, so it lives as long as the job does; read it in the job's result
 * handler.
 */
class Tracker : public QObject
{
    Q_OBJECT

public:
    /// Starts recording for @p job; call it before the event loop runs again.
    static Tracker *watch(KIO::DirectorySizeJob *job);
    /// The tracker of @p job, or null when it isn't watched.
    static Tracker *of(const KIO::DirectorySizeJob *job);

    explicit Tracker(KIO::DirectorySizeJob *job);

    /// Records @p url as left out, as a listing error does.
    void record(const QUrl &url, const QString &error);
    /// Records the failures of @p listing and its sub-listings.
    void track(KIO::ListJob *listing);

    QList<Unreadable> unreadable() const;
    bool incomplete() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QList<Unreadable> m_unreadable;
};

/// @p size, marked with “≥” when @p incomplete, for a size the folder has at least.
QString displayText(const QString &size, bool incomplete);

/**
 * A tooltip explaining why the size of @p folder is only partial: how many
 * folders couldn't be read, and the first few of them with their errors,
 * named relative to @p folder. Empty when nothing was left out.
 */
QString toolTip(const QUrl &folder, const QList<Unreadable> &unreadable);

/// A sentence for a status message saying that @p count folders were left out of a total.
QString leftOutSentence(int count);
}
