// SPDX-License-Identifier: GPL-3.0-or-later

#include "secretclipboard.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QGuiApplication>
#include <QMimeData>
#include <QPointer>

namespace
{
QByteArray digest(const QString &text)
{
    return QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
}
}

SecretClipboard::SecretClipboard(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &SecretClipboard::clear);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &SecretClipboard::clear);
}

SecretClipboard *SecretClipboard::instance()
{
    static QPointer<SecretClipboard> clipboard;
    if (!clipboard) {
        clipboard = new SecretClipboard(qApp);
    }
    return clipboard;
}

void SecretClipboard::copy(const QString &text, int seconds)
{
    m_digest = digest(text);
    QGuiApplication::clipboard()->setMimeData(mimeData(text));
    if (seconds > 0) {
        m_timer.start(std::chrono::seconds(seconds));
    } else {
        m_timer.stop();
    }
    Q_EMIT copied();
}

void SecretClipboard::clear()
{
    m_timer.stop();
    if (m_digest.isEmpty()) {
        return;
    }
    if (holdsSecret()) {
        QGuiApplication::clipboard()->clear();
    }
    m_digest.clear();
    Q_EMIT cleared();
}

bool SecretClipboard::holdsSecret() const
{
    const QMimeData *data = QGuiApplication::clipboard()->mimeData();
    return !m_digest.isEmpty() && data && data->hasText() && digest(data->text()) == m_digest;
}

int SecretClipboard::secondsRemaining() const
{
    return m_timer.isActive() ? (m_timer.remainingTime() + 999) / 1000 : 0;
}

QMimeData *SecretClipboard::mimeData(const QString &text)
{
    auto *data = new QMimeData;
    data->setText(text);
    data->setData(QString(hintFormat), QByteArray(hintSecret.data(), hintSecret.size()));
    return data;
}

bool SecretClipboard::isSecret(const QMimeData *data)
{
    return data && data->data(QString(hintFormat)) == QByteArray(hintSecret.data(), hintSecret.size());
}
