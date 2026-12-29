// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "appimageupdate.h"
#include "apppackages.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QUrl>

class KJob;

/**
 * Checks for and installs newer versions of AppImages (M35), from the update
 * information embedded in them. A check compares the file's SHA-1 with the
 * published zsync control file; an update downloads the whole new file
 * through KIO, verifies its size and SHA-1, replaces the AppImage and moves
 * its application menu entry along.
 */
class AppImageUpdater : public QObject
{
    Q_OBJECT

public:
    struct Check {
        enum class Status {
            UpToDate,
            Available,
            /// The AppImage has no update information.
            NoUpdateInformation,
            /// The update information names a transport that isn't supported.
            Unsupported,
            Failed,
        };
        Status status = Status::Failed;
        QString error;
        AppImageUpdate::UpdateInformation information;
        AppImageUpdate::ZsyncHeader target;
    };

    explicit AppImageUpdater(AppPackages::Locations locations = AppPackages::Locations::system(), QObject *parent = nullptr);
    ~AppImageUpdater() override;

    /// The GitHub API address, for tests.
    void setGitHubApi(const QUrl &api);

    /// Checks @p appImage; emits checked() when done.
    void check(const QString &appImage);
    /// Installs the version @p check found; emits progress() and updated() when done.
    void update(const QString &appImage, const Check &check);
    /// Stops the work for @p appImage, leaving the original untouched.
    void cancel(const QString &appImage);
    bool isBusy(const QString &appImage) const;

    static QString statusText(const Check &check);

Q_SIGNALS:
    void checked(const QString &appImage, const AppImageUpdater::Check &check);
    void progress(const QString &appImage, int percent);
    /// @param newPath the updated AppImage, which has the published name when it changed; empty on failure
    void updated(const QString &appImage, const QString &newPath, const QString &error);

private:
    void fetchControlFile(const QString &appImage, const QUrl &url, Check check);
    void finishCheck(const QString &appImage, Check check);
    void finishUpdate(const QString &appImage, const Check &check, const QString &temporary, KJob *job);
    void track(const QString &appImage, KJob *job);

    AppPackages::Locations m_locations;
    QUrl m_api;
    QHash<QString, QPointer<KJob>> m_jobs;
};
