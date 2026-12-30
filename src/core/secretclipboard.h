// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QObject>
#include <QTimer>

class QMimeData;

/**
 * Copies passwords and other secrets to the clipboard (M37). The data carries
 * KDE's password manager hint, so Klipper and other clipboard managers that
 * honour it don't keep a history of it, and it is cleared after a delay and
 * when Plasma Opus quits, unless something else was copied meanwhile.
 */
class SecretClipboard : public QObject
{
    Q_OBJECT

public:
    /// The MIME type of KDE's password manager hint, and its value for secrets.
    static constexpr QLatin1StringView hintFormat{"x-kde-passwordManagerHint"};
    static constexpr QLatin1StringView hintSecret{"secret"};

    static SecretClipboard *instance();

    /// Copies @p text and clears it after @p seconds; 0 or less keeps it until something else is copied or Plasma Opus quits.
    void copy(const QString &text, int seconds);
    /// Clears the clipboard if it still holds the copied secret.
    void clear();
    /// Whether the clipboard still holds the copied secret.
    bool holdsSecret() const;
    /// The seconds left before the secret is cleared, or 0 when none is waiting.
    int secondsRemaining() const;

    /// Clipboard data for @p text marked as a secret.
    static QMimeData *mimeData(const QString &text);
    /// Whether @p data is marked as a secret, by Plasma Opus or another password manager.
    static bool isSecret(const QMimeData *data);

Q_SIGNALS:
    void copied();
    void cleared();

private:
    explicit SecretClipboard(QObject *parent = nullptr);

    QTimer m_timer;
    /// A digest of the copied secret, so that the secret itself isn't kept.
    QByteArray m_digest;
};
