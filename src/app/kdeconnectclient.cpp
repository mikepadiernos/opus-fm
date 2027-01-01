// SPDX-License-Identifier: GPL-3.0-or-later

#include "kdeconnectclient.h"
#include "dbusasync.h"

#include <KLocalizedString>

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

#include <memory>

namespace
{
const QString Service = QStringLiteral("org.kde.kdeconnect");
const QString DaemonPath = QStringLiteral("/modules/kdeconnect");
const QString DaemonInterface = QStringLiteral("org.kde.kdeconnect.daemon");
const QString DeviceInterface = QStringLiteral("org.kde.kdeconnect.device");
const QString ShareInterface = QStringLiteral("org.kde.kdeconnect.device.share");
const QString SharePlugin = QStringLiteral("kdeconnect_share");
constexpr int Timeout = 2000;

QString devicePath(const QString &id)
{
    return DaemonPath + QStringLiteral("/devices/") + id;
}

QVariantMap propertiesFrom(const QDBusMessage &reply)
{
    return DBusAsync::hasValue(reply) ? qdbus_cast<QVariantMap>(reply.arguments().constFirst()) : QVariantMap();
}

/// The devices of one refresh, filled in as KDE Connect answers for each.
struct PendingDevices {
    QList<KdeConnectShare::Device> devices;
    QList<bool> sharePlugin;
    int waiting = 0;
};
}

DBusKdeConnectClient::DBusKdeConnectClient(QObject *parent)
    : KdeConnectClient(parent)
    , m_watcher(new QDBusServiceWatcher(Service, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this))
{
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &DBusKdeConnectClient::refresh);
    // QtDBus follows the service's owner, so the signal survives a daemon restart.
    QDBusConnection::sessionBus().connect(Service, DaemonPath, DaemonInterface, QStringLiteral("deviceListChanged"), this, SLOT(refresh()));
}

bool DBusKdeConnectClient::isAvailable() const
{
    QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    return bus && bus->isServiceRegistered(Service);
}

QList<KdeConnectShare::Device> DBusKdeConnectClient::devices() const
{
    return m_devices;
}

bool DBusKdeConnectClient::isRefreshing() const
{
    return m_refreshing;
}

void DBusKdeConnectClient::refresh()
{
    const quint64 generation = ++m_generation;
    if (!isAvailable()) {
        m_refreshing = false;
        m_devices.clear();
        Q_EMIT changed();
        return;
    }
    m_refreshing = true;
    QDBusMessage message = QDBusMessage::createMethodCall(Service, DaemonPath, DaemonInterface, QStringLiteral("devices"));
    message << false << true;
    DBusAsync::call(
        message,
        this,
        [this, generation](const QDBusMessage &reply) {
            if (generation != m_generation) {
                return;
            }
            readDevices(DBusAsync::hasValue(reply) ? reply.arguments().constFirst().toStringList() : QStringList(), generation);
        },
        Timeout);
}

void DBusKdeConnectClient::readDevices(const QStringList &ids, quint64 generation)
{
    auto pending = std::make_shared<PendingDevices>();
    const auto finish = [this, pending, generation] {
        if (--pending->waiting > 0 || generation != m_generation) {
            return;
        }
        for (qsizetype i = 0; i < pending->devices.size(); ++i) {
            pending->devices[i].canShare = pending->devices.at(i).reachable && pending->sharePlugin.at(i);
        }
        m_devices = pending->devices;
        m_refreshing = false;
        Q_EMIT changed();
    };
    if (ids.isEmpty()) {
        pending->waiting = 1;
        finish();
        return;
    }
    pending->waiting = 2 * ids.size();
    for (const QString &id : ids) {
        const qsizetype index = pending->devices.size();
        KdeConnectShare::Device device;
        device.id = id;
        device.name = id;
        pending->devices.append(device);
        pending->sharePlugin.append(false);

        QDBusMessage properties =
            QDBusMessage::createMethodCall(Service, devicePath(id), QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
        properties << DeviceInterface;
        DBusAsync::call(
            properties,
            this,
            [pending, index, finish](const QDBusMessage &reply) {
                const QVariantMap values = propertiesFrom(reply);
                KdeConnectShare::Device &device = pending->devices[index];
                device.name = values.value(QStringLiteral("name"), device.id).toString();
                device.reachable = values.value(QStringLiteral("isReachable")).toBool();
                // KDE Connect before 24.02 called pairing "trusted".
                device.paired = values.contains(QStringLiteral("isPaired")) ? values.value(QStringLiteral("isPaired")).toBool()
                                                                            : values.value(QStringLiteral("isTrusted"), true).toBool();
                finish();
            },
            Timeout);

        QDBusMessage plugin = QDBusMessage::createMethodCall(Service, devicePath(id), DeviceInterface, QStringLiteral("hasPlugin"));
        plugin << SharePlugin;
        DBusAsync::call(
            plugin,
            this,
            [pending, index, finish](const QDBusMessage &reply) {
                pending->sharePlugin[index] = DBusAsync::hasValue(reply) && reply.arguments().constFirst().toBool();
                finish();
            },
            Timeout);
    }
}

void DBusKdeConnectClient::share(const QString &deviceId, const QList<QUrl> &files, const ShareCallback &done)
{
    if (!isAvailable()) {
        done(i18nc("@info", "KDE Connect is not running."));
        return;
    }
    QStringList urls;
    for (const QUrl &file : files) {
        urls.append(file.toString(QUrl::FullyEncoded));
    }
    QDBusMessage message =
        QDBusMessage::createMethodCall(Service, devicePath(deviceId) + QStringLiteral("/share"), ShareInterface, QStringLiteral("shareUrls"));
    message << urls;
    DBusAsync::call(
        message,
        this,
        [done](const QDBusMessage &reply) {
            if (reply.type() == QDBusMessage::ErrorMessage) {
                done(reply.errorMessage().isEmpty() ? reply.errorName() : reply.errorMessage());
                return;
            }
            done({});
        },
        Timeout);
}
