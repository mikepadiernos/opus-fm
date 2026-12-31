// SPDX-License-Identifier: GPL-3.0-or-later

#include "clipboardcapture.h"

#include "downloadcapture.h"
#include "downloadlinks.h"
#include "secretclipboard.h"
#include "settings.h"

#include <KLocalizedString>
#include <KNotification>
#include <KSystemClipboard>

#include <QClipboard>
#include <QCryptographicHash>
#include <QGuiApplication>
#include <QMimeData>

using namespace Qt::StringLiterals;

namespace
{
constexpr qsizetype recentLimit = 50;
}

ClipboardCapture::ClipboardCapture(Handler handler, QObject *parent)
    : QObject(parent)
    , m_handler(std::move(handler))
{
    connect(Settings::self(), &Settings::configChanged, this, &ClipboardCapture::followSettings);
    followSettings();
}

bool ClipboardCapture::isActive() const
{
    return m_active;
}

void ClipboardCapture::setStartHandler(Starter starter, std::function<void()> show)
{
    m_starter = std::move(starter);
    m_show = std::move(show);
}

void ClipboardCapture::followSettings()
{
    const bool active = Settings::clipboardCapture();
    if (active == m_active) {
        return;
    }
    m_active = active;
    KSystemClipboard *clipboard = KSystemClipboard::instance();
    if (!clipboard) {
        return;
    }
    if (active) {
        connect(clipboard, &KSystemClipboard::changed, this, [this](QClipboard::Mode mode) {
            if (mode == QClipboard::Clipboard) {
                clipboardChanged();
            }
        });
    } else {
        disconnect(clipboard, nullptr, this, nullptr);
    }
}

void ClipboardCapture::clipboardChanged()
{
    KSystemClipboard *clipboard = KSystemClipboard::instance();
    consider(clipboard ? clipboard->mimeData(QClipboard::Clipboard) : nullptr, QGuiApplication::clipboard()->ownsClipboard());
}

bool ClipboardCapture::consider(const QMimeData *data, bool ownCopy)
{
    if (!m_active || !data || ownCopy || SecretClipboard::isSecret(data) || !data->hasText()) {
        return false;
    }
    const QString text = data->text().trimmed();
    const QList<DownloadLinks::Link> links = DownloadCapture::clipboardLinks(text, DownloadCapture::current());
    if (links.isEmpty()) {
        return false;
    }
    const QByteArray digest = QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
    if (m_recent.contains(digest)) {
        return false;
    }
    m_recent.append(digest);
    if (m_recent.size() > recentLimit) {
        m_recent.removeFirst();
    }
    m_offered = text;

    // Started at once, as Preferences can ask (M44); links it can't start are offered instead.
    if (Settings::clipboardStart() && m_starter) {
        if (const int count = m_starter(text); count > 0) {
            auto *notification = new KNotification(u"downloadLinkCopied"_s, KNotification::CloseOnTimeout);
            notification->setTitle(i18ncp("@title", "Downloading the Copied Link", "Downloading the Copied Links", count));
            notification->setText(i18ncp("@info %2 is a file name",
                                         "Started downloading %2.",
                                         "Started %1 downloads, starting with %2.",
                                         count,
                                         DownloadLinks::fileNameFor(links.first())));
            notification->setIconName(u"download"_s);
            if (m_show) {
                KNotificationAction *show = notification->addAction(i18nc("@action:button", "Show Downloads"));
                connect(show, &KNotificationAction::activated, this, [this] {
                    if (m_show) {
                        m_show();
                    }
                });
            }
            notification->sendEvent();
            Q_EMIT started(text, count);
            return true;
        }
    }

    auto *notification = new KNotification(u"downloadLinkCopied"_s, KNotification::CloseOnTimeout);
    notification->setTitle(i18ncp("@title", "Download the Copied Link?", "Download the Copied Links?", int(links.size())));
    notification->setText(i18ncp("@info %2 is a file name",
                                 "You copied a link to %2.",
                                 "You copied %1 download links, starting with %2.",
                                 int(links.size()),
                                 DownloadLinks::fileNameFor(links.first())));
    notification->setIconName(u"download"_s);
    KNotificationAction *download = notification->addAction(i18nc("@action:button", "Download…"));
    connect(download, &KNotificationAction::activated, this, [this, text] {
        m_handler(text);
    });
    notification->sendEvent();
    Q_EMIT offered(text, int(links.size()));
    return true;
}

void ClipboardCapture::openOffered()
{
    if (!m_offered.isEmpty()) {
        m_handler(m_offered);
    }
}
