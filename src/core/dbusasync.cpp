// SPDX-License-Identifier: GPL-3.0-or-later

#include "dbusasync.h"

#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QObject>

void DBusAsync::call(const QDBusMessage &message, QObject *context, const Handler &handler, int timeout)
{
    const QDBusPendingCall pending = QDBusConnection::sessionBus().asyncCall(message, timeout);
    // Without a session bus the call fails at once, and QDBusPendingCallWatcher
    // never reports it, so report it from the event loop like any reply.
    if (pending.isFinished()) {
        QMetaObject::invokeMethod(
            context,
            [handler, reply = pending.reply()] {
                if (handler) {
                    handler(reply);
                }
            },
            Qt::QueuedConnection);
        return;
    }
    auto *watcher = new QDBusPendingCallWatcher(pending, context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, handler] {
        watcher->deleteLater();
        if (handler) {
            handler(watcher->reply());
        }
    });
}

bool DBusAsync::hasValue(const QDBusMessage &reply)
{
    return reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty();
}
