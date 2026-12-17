// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnailcachewidget.h"

#include "settingseffect.h"
#include "statusreader.h"
#include "symbolicicon.h"
#include "thumbnailcache.h"

#include <KFormat>
#include <KLocalizedString>
#include <KMessageBox>

#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ThumbnailCacheWidget::ThumbnailCacheWidget(QWidget *parent)
    : QWidget(parent)
    , m_folder(ThumbnailCache::path())
    , m_status(new QLabel(this))
    , m_clear(new QPushButton(SymbolicIcon::fromTheme(QStringLiteral("edit-clear-history")), i18nc("@action:button", "Clear Cache…"), this))
    , m_note(new QLabel(this))
    , m_reader(new StatusReader(this))
{
    m_status->setObjectName(QStringLiteral("thumbnailCacheStatus"));
    m_status->setWordWrap(true);
    m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_clear->setObjectName(QStringLiteral("thumbnailCacheClear"));
    m_clear->setEnabled(false);
    m_clear->setToolTip(i18nc("@info:tooltip", "Removes the thumbnails in the shared cache after asking."));
    // Clearing isn't a setting, so Apply and Cancel don't apply to it.
    SettingsEffect::mark(m_clear, SettingsEffect::Kind::Immediate);
    m_note->setObjectName(QStringLiteral("thumbnailCacheNote"));
    m_note->setWordWrap(true);

    auto *row = new QHBoxLayout;
    row->setContentsMargins({});
    row->addWidget(m_status, 1);
    row->addWidget(m_clear, 0, Qt::AlignTop);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addLayout(row);
    layout->addWidget(m_note);

    m_confirm = [this](const QString &question) {
        return KMessageBox::warningContinueCancel(this,
                                                  question,
                                                  i18nc("@title:window", "Clear Thumbnail Cache"),
                                                  KGuiItem(i18nc("@action:button", "Clear Cache"), QStringLiteral("edit-clear-history")),
                                                  KStandardGuiItem::cancel())
            == KMessageBox::Continue;
    };
    connect(m_clear, &QPushButton::clicked, this, &ThumbnailCacheWidget::clearCache);
    showStatus();
}

void ThumbnailCacheWidget::setFolder(const QString &folder)
{
    m_folder = folder;
    m_usage.reset();
    m_cleared.clear();
    refresh();
}

QString ThumbnailCacheWidget::folder() const
{
    return m_folder;
}

void ThumbnailCacheWidget::setConfirmation(std::function<bool(const QString &)> confirm)
{
    m_confirm = std::move(confirm);
}

bool ThumbnailCacheWidget::isBusy() const
{
    return m_reader->isReading();
}

void ThumbnailCacheWidget::refresh()
{
    m_clearing = false;
    showStatus();
    m_reader->read(
        [folder = m_folder] {
            return ThumbnailCache::measure(folder);
        },
        [this](const ThumbnailCache::Usage &usage) {
            m_usage = usage;
            showStatus();
        });
}

void ThumbnailCacheWidget::clearCache()
{
    if (!m_usage || m_usage->files == 0 || m_clearing) {
        return;
    }
    const QString question = i18ncp("@info %2 is a size, such as 12 MB",
                                    "Clear the thumbnail cache? Its thumbnail, %2, is shared with Dolphin and other applications, "
                                    "and is made again when its folder is viewed.",
                                    "Clear the thumbnail cache? Its %1 thumbnails, %2, are shared with Dolphin and other applications, "
                                    "and are made again as folders are viewed, which can take a while for large folders.",
                                    m_usage->files,
                                    KFormat().formatByteSize(double(m_usage->bytes)));
    if (!m_confirm || !m_confirm(question)) {
        return;
    }
    m_clearing = true;
    m_cleared.clear();
    showStatus();
    m_reader->read(
        [folder = m_folder] {
            return ThumbnailCache::clear(folder);
        },
        [this](const ThumbnailCache::Cleared &cleared) {
            m_cleared = cleared.failed > 0 ? i18ncp("@info %2 is a size",
                                                    "Freed %2; one file couldn't be removed.",
                                                    "Freed %2; %1 files couldn't be removed.",
                                                    cleared.failed,
                                                    KFormat().formatByteSize(double(cleared.bytes)))
                                           : i18nc("@info %1 is a size", "Freed %1.", KFormat().formatByteSize(double(cleared.bytes)));
            m_usage.reset();
            refresh();
        });
}

void ThumbnailCacheWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!isBusy()) {
        refresh();
    }
}

void ThumbnailCacheWidget::showStatus()
{
    QString text;
    if (m_clearing) {
        text = i18nc("@info", "Clearing the thumbnail cache…");
    } else if (!m_usage) {
        text = i18nc("@info", "Measuring the thumbnail cache…");
    } else if (m_usage->files == 0) {
        text = i18nc("@info", "The thumbnail cache is empty.");
    } else {
        text = i18ncp("@info %2 is a size, such as 12 MB",
                      "The thumbnail cache uses %2 for one thumbnail.",
                      "The thumbnail cache uses %2 for %1 thumbnails.",
                      m_usage->files,
                      KFormat().formatByteSize(double(m_usage->bytes)));
    }
    if (!m_cleared.isEmpty() && !m_clearing) {
        text = m_cleared + QLatin1Char(' ') + text;
    }
    m_status->setText(text);
    m_clear->setEnabled(!m_clearing && m_usage && m_usage->files > 0);
    m_note->setText(i18nc("@info %1 is a folder",
                          "Plasma Opus, Dolphin and other applications share this cache in %1. Clearing it frees disk space; "
                          "thumbnails are made again as folders are viewed.",
                          QDir::toNativeSeparators(m_folder)));
    Q_EMIT statusChanged();
}
