// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>

#include <functional>

/**
 * The org.kde.opusfilemanager.Downloads1 D-Bus interface (M39), exported at
 * /Downloads under the application's own name. The browser extension's host
 * calls Add with JSON links, which may carry cookies, so that they never
 * appear on a command line. Downloads asks which links to download, so
 * nothing is downloaded without the user's consent.
 */
class DownloadsService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.opusfilemanager.Downloads1")

public:
    /// Shows Downloads and asks about the links in @p text.
    using Handler = std::function<void(const QString &text)>;

    explicit DownloadsService(Handler handler, QObject *parent = nullptr);

    static QString objectPath();
    /// Exports the interface on the session bus.
    bool registerOnBus();

public Q_SLOTS:
    /// Asks which of @p links, JSON as DownloadLinks::parseJson() reads it, to download; false when there are none.
    Q_SCRIPTABLE bool Add(const QString &links);

private:
    Handler m_handler;
};
