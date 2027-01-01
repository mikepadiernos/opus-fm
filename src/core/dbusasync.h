// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDBusMessage>

#include <functional>

class QObject;

/**
 * D-Bus calls that don't wait for their reply, so a slow or hung service
 * doesn't freeze the window.
 */
namespace DBusAsync
{
using Handler = std::function<void(const QDBusMessage &reply)>;

/**
 * Sends @p message on the session bus and passes its reply, or the error that
 * took its place, to @p handler. The handler always runs later from the event
 * loop, never before this returns, and not at all once @p context is destroyed.
 *
 * @param timeout milliseconds to wait for the reply before it counts as an
 *        error; -1 uses the D-Bus default
 */
void call(const QDBusMessage &message, QObject *context, const Handler &handler, int timeout = -1);

/// Whether @p reply is a successful reply carrying at least one argument.
bool hasValue(const QDBusMessage &reply);
}
