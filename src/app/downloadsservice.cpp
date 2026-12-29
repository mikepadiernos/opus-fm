// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadsservice.h"

#include "downloadlinks.h"

#include <QDBusConnection>

using namespace Qt::StringLiterals;

namespace
{
constexpr qsizetype maximumLinks = 1024 * 1024;
}

DownloadsService::DownloadsService(Handler handler, QObject *parent)
    : QObject(parent)
    , m_handler(std::move(handler))
{
}

QString DownloadsService::objectPath()
{
    return u"/Downloads"_s;
}

bool DownloadsService::registerOnBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    return bus.isConnected() && bus.registerObject(objectPath(), this, QDBusConnection::ExportScriptableSlots);
}

bool DownloadsService::Add(const QString &links)
{
    if (links.size() > maximumLinks || DownloadLinks::parseJson(links.toUtf8()).isEmpty()) {
        return false;
    }
    m_handler(links);
    return true;
}
