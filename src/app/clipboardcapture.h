// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>

#include <functional>

class QMimeData;

/**
 * Offers download links copied in other applications (M39). It watches the
 * system clipboard through KDE's KSystemClipboard, which also sees changes
 * while Plasma Opus isn't focused, and shows a notification whose action
 * opens Add Downloads. Secrets, Plasma Opus's own copies and links already
 * offered are skipped. It runs only while Preferences › Tools › Downloads
 * turns it on (M40).
 */
class ClipboardCapture : public QObject
{
    Q_OBJECT

public:
    /// Shows Downloads and asks about the links in @p text.
    using Handler = std::function<void(const QString &text)>;
    /// Starts downloading the links in @p text at once and returns how many it added (M44).
    using Starter = std::function<int(const QString &text)>;

    explicit ClipboardCapture(Handler handler, QObject *parent = nullptr);

    /**
     * Starts copied links at once with @p starter when Preferences says so,
     * and shows the Downloads window with @p show from the notification.
     */
    void setStartHandler(Starter starter, std::function<void()> show);

    bool isActive() const;
    /// Starts or stops watching, as the settings say.
    void followSettings();
    /**
     * Offers the download links in @p data, as when the clipboard changes.
     * @return whether they were offered
     */
    bool consider(const QMimeData *data, bool ownCopy = false);
    /// Opens Add Downloads with the links offered last, as the notification's action does.
    void openOffered();

Q_SIGNALS:
    /// Download links were offered in a notification.
    void offered(const QString &text, int count);
    /// Copied download links started downloading at once (M44).
    void started(const QString &text, int count);

private:
    void clipboardChanged();

    Handler m_handler;
    Starter m_starter;
    std::function<void()> m_show;
    bool m_active = false;
    QString m_offered;
    /// Digests of recently offered texts, so the same copy isn't offered twice.
    QList<QByteArray> m_recent;
};
