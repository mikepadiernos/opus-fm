// SPDX-License-Identifier: GPL-3.0-or-later

#include "activitylock.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QStandardPaths>

#include <algorithm>

namespace
{
QDBusMessage call(const QString &method)
{
    return QDBusMessage::createMethodCall(ActivityLock::serviceName(), QStringLiteral("/Workspaces"), ActivityLock::serviceName(), method);
}
}

QString ActivityLock::serviceName()
{
    return QStringLiteral("io.github.mikepadiernos.PlasmaWorkspaces");
}

ActivityLock::ActivityLock(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(serviceName(),
                QStringLiteral("/Workspaces"),
                serviceName(),
                QStringLiteral("LockedActivitiesChanged"),
                this,
                SLOT(lockedActivitiesChanged(QStringList)));
    QDBusMessage message = call(QStringLiteral("LockedActivities"));
    message.setAutoStartService(false);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<QStringList> reply = *watcher;
        if (!reply.isError() && !m_locked) {
            m_locked = reply.value();
        }
    });
}

bool ActivityLock::isInstalled()
{
    return !QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("dbus-1/services/%1.service").arg(serviceName())).isEmpty();
}

void ActivityLock::lockCurrent()
{
    QDBusConnection::sessionBus().asyncCall(call(QStringLiteral("LockCurrent")));
}

void ActivityLock::lockedActivitiesChanged(const QStringList &activities)
{
    // Without an earlier state, any locked Activity counts as newly locked
    const QStringList before = m_locked.value_or(QStringList());
    m_locked = activities;
    if (std::any_of(activities.cbegin(), activities.cend(), [&before](const QString &id) {
            return !before.contains(id);
        })) {
        Q_EMIT locked();
    }
}
