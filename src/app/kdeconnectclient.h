// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "kdeconnectshare.h"

#include <QList>
#include <QObject>
#include <QUrl>

#include <functional>

class QDBusServiceWatcher;

/// The KDE Connect daemon, as far as sending files needs it.
class KdeConnectClient : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Reports why sharing failed, or an empty string when KDE Connect accepted it.
    using ShareCallback = std::function<void(const QString &error)>;

    /// Whether the KDE Connect daemon is running on the session bus.
    virtual bool isAvailable() const = 0;
    /// The paired devices, reachable or not, as last read.
    virtual QList<KdeConnectShare::Device> devices() const = 0;
    /// Whether a refresh is still waiting for KDE Connect to answer.
    virtual bool isRefreshing() const
    {
        return false;
    }
    /// Asks KDE Connect to send @p files to @p deviceId, then calls @p done.
    /// Success means KDE Connect accepted the request, not that the transfer
    /// finished. @p done may run before this returns.
    virtual void share(const QString &deviceId, const QList<QUrl> &files, const ShareCallback &done) = 0;

public Q_SLOTS:
    /// Reads the devices again; changed() follows once they have been read.
    /// Clients that read them at once need not override it.
    virtual void refresh()
    {
    }

Q_SIGNALS:
    /// The daemon started or stopped, or its devices changed or were read again.
    void changed();
};

/// Talks to the KDE Connect daemon over D-Bus without waiting for its replies,
/// so a slow or hung daemon doesn't freeze the window. It reads devices and
/// calls the share plugin only; it never pairs devices or changes plugin settings.
class DBusKdeConnectClient : public KdeConnectClient
{
    Q_OBJECT

public:
    explicit DBusKdeConnectClient(QObject *parent = nullptr);

    bool isAvailable() const override;
    QList<KdeConnectShare::Device> devices() const override;
    bool isRefreshing() const override;
    void share(const QString &deviceId, const QList<QUrl> &files, const ShareCallback &done) override;

public Q_SLOTS:
    void refresh() override;

private:
    void readDevices(const QStringList &ids, quint64 generation);

    QDBusServiceWatcher *m_watcher;
    QList<KdeConnectShare::Device> m_devices;
    /// Counts refreshes, so the replies of a superseded one are dropped.
    quint64 m_generation = 0;
    bool m_refreshing = false;
};
