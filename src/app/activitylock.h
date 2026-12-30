// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QStringList>

#include <optional>

/**
 * Follows the optional service that locks Plasma Activities with a password or
 * fingerprint, provided by the Plasma Workspaces widget.
 *
 * It never starts the service on its own, and does nothing while the service
 * is missing. It is told which Activities are locked, not how to open them.
 */
class ActivityLock : public QObject
{
    Q_OBJECT

public:
    /// The service's bus name, which is also its interface.
    static QString serviceName();

    explicit ActivityLock(QObject *parent = nullptr);

    /// Whether the service is installed, so that lockCurrent() can start it.
    static bool isInstalled();

    /// Locks the current Activity, protecting it first when it is not protected yet.
    static void lockCurrent();

Q_SIGNALS:
    /// At least one more Activity was locked.
    void locked();

private Q_SLOTS:
    void lockedActivitiesChanged(const QStringList &activities);

private:
    /// The Activities locked when last seen; empty until the service has answered.
    std::optional<QStringList> m_locked;
};
