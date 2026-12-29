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

    explicit ClipboardCapture(Handler handler, QObject *parent = nullptr);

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

private:
    void clipboardChanged();

    Handler m_handler;
    bool m_active = false;
    QString m_offered;
    /// Digests of recently offered texts, so the same copy isn't offered twice.
    QList<QByteArray> m_recent;
};
