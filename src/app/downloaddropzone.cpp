// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloaddropzone.h"

#include "downloaddetails.h"
#include "downloadlinks.h"
#include "downloadmanager.h"
#include "downloadswindow.h"
#include "settings.h"
#include "symbolicicon.h"
#include "uiconventions.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QApplication>
#include <QContextMenuEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QToolButton>
#include <QWindow>

#include <algorithm>
#include <iterator>
#include <optional>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
constexpr QLatin1StringView stateGroup = "DownloadDropZone"_L1;

QPointer<DownloadDropZone> &sharedZone()
{
    static QPointer<DownloadDropZone> zone;
    return zone;
}

/// Whether a drag carries something that may hold download links.
bool mayHoldLinks(const QMimeData *data)
{
    return data && (data->hasUrls() || data->hasText() || data->hasFormat(u"text/x-moz-url"_s));
}

/// The download to describe: the newest running one, otherwise the newest added.
std::optional<DownloadManager::Download> latest(const QList<DownloadManager::Download> &downloads)
{
    const auto newer = [](const DownloadManager::Download &a, const DownloadManager::Download &b) {
        return a.added < b.added;
    };
    QList<DownloadManager::Download> running;
    std::copy_if(downloads.cbegin(), downloads.cend(), std::back_inserter(running), [](const DownloadManager::Download &download) {
        return download.state == State::Running;
    });
    const QList<DownloadManager::Download> &pool = running.isEmpty() ? downloads : running;
    const auto found = std::max_element(pool.cbegin(), pool.cend(), newer);
    return found == pool.cend() ? std::nullopt : std::optional(*found);
}
}

DownloadDropZone::DownloadDropZone(DownloadManager *manager, QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus)
    , m_manager(manager)
    , m_content(new QWidget(this))
    , m_effect(new QGraphicsOpacityEffect(m_content))
    , m_status(new QLabel(m_content))
{
    setObjectName(u"downloadDropZone"_s);
    setWindowTitle(i18nc("@title:window", "Download Drop Zone"));
    setAccessibleName(i18nc("@label", "Download drop zone"));
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAcceptDrops(true);

    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(m_content);
    auto *layout = new QHBoxLayout(m_content);
    layout->setContentsMargins(UiConventions::compactMargins());
    layout->setSpacing(UiConventions::TinySpacing);
    m_status->setObjectName(u"downloadDropZoneStatus"_s);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_status);
    m_add = addButton(u"downloadDropZoneAdd"_s, u"list-add"_s, i18nc("@action:button", "Add Download"), i18nc("@info:tooltip", "Add downloads"));
    m_pauseResume = addButton(u"downloadDropZonePauseResume"_s,
                              u"media-playback-pause"_s,
                              i18nc("@action:button", "Pause All"),
                              i18nc("@info:tooltip", "Pause every running download"));
    m_show =
        addButton(u"downloadDropZoneShow"_s, u"download"_s, i18nc("@action:button", "Show Downloads"), i18nc("@info:tooltip", "Show the Downloads window"));
    layout->addWidget(m_add);
    layout->addWidget(m_pauseResume);
    layout->addWidget(m_show);
    m_content->setGraphicsEffect(m_effect);

    connect(m_add, &QToolButton::clicked, this, [] {
        DownloadsWindow::shared()->showAndAdd(DownloadsWindow::clipboardLinks());
    });
    connect(m_pauseResume, &QToolButton::clicked, this, [this] {
        if (!m_manager) {
            return;
        }
        if (m_manager->activeCount() > 0) {
            m_manager->pauseAll();
        } else {
            m_manager->resumeAll();
        }
    });
    connect(m_show, &QToolButton::clicked, this, [] {
        DownloadsWindow::shared()->present();
    });

    m_refresh.setSingleShot(true);
    m_refresh.setInterval(std::chrono::milliseconds(250));
    connect(&m_refresh, &QTimer::timeout, this, &DownloadDropZone::updateState);
    if (m_manager) {
        for (const auto signal : {&DownloadManager::added, &DownloadManager::removed, &DownloadManager::changed, &DownloadManager::finished}) {
            connect(m_manager, signal, &m_refresh, qOverload<>(&QTimer::start));
        }
    }
    applySettings();
    updateState();
}

DownloadDropZone::~DownloadDropZone() = default;

DownloadDropZone *DownloadDropZone::shared()
{
    QPointer<DownloadDropZone> &zone = sharedZone();
    if (!zone) {
        zone = new DownloadDropZone(DownloadsWindow::sharedManager());
    }
    return zone;
}

void DownloadDropZone::followSettings()
{
    static bool following = false;
    if (!following) {
        following = true;
        QObject::connect(Settings::self(), &Settings::configChanged, qApp, &DownloadDropZone::followSettings);
    }
    if (Settings::downloadDropZone()) {
        DownloadDropZone *zone = shared();
        zone->applySettings();
        zone->show();
    } else if (DownloadDropZone *zone = sharedZone()) {
        zone->hide();
    }
}

int DownloadDropZone::takeLinks(const QMimeData *data)
{
    const QString text = DownloadLinks::textFromMimeData(data);
    if (text.isEmpty() || !m_manager) {
        return 0;
    }
    const int started = DownloadsWindow::startDownloads(m_manager, text);
    if (started == 0) {
        // Text without download links, such as a web page's address, goes to Add Downloads to look for some.
        DownloadsWindow::shared()->showAndAdd(text);
    }
    updateState();
    return started;
}

QString DownloadDropZone::latestDownloadText() const
{
    const std::optional<DownloadManager::Download> download = m_manager ? latest(m_manager->downloads()) : std::nullopt;
    if (!download) {
        return i18nc("@info:tooltip", "Drop links from a browser here to download them.");
    }
    return u"<b>%1</b><br/>%2<br/>%3"_s.arg(
        download->fileName.toHtmlEscaped(),
        DownloadDetails::summary(*download).toHtmlEscaped(),
        i18nc("@info:tooltip %1 is a folder", "Saved in %1", download->folder.toDisplayString(QUrl::PreferLocalFile)).toHtmlEscaped());
}

qreal DownloadDropZone::currentOpacity() const
{
    return m_effect->opacity();
}

void DownloadDropZone::applySettings()
{
    setHighlighted(m_hovered, m_dragging);
}

QToolButton *DownloadDropZone::addButton(const QString &name, const QString &icon, const QString &text, const QString &tooltip)
{
    auto *button = new QToolButton(m_content);
    button->setObjectName(name);
    button->setIcon(SymbolicIcon::fromTheme(icon));
    button->setText(text);
    button->setToolTip(tooltip);
    button->setAccessibleName(text);
    button->setAutoRaise(true);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

void DownloadDropZone::setHighlighted(bool hovered, bool dragging)
{
    m_hovered = hovered;
    m_dragging = dragging;
    const qreal resting = std::clamp(Settings::downloadDropZoneOpacity(), 20, 100) / 100.0;
    m_effect->setOpacity(hovered || dragging ? 1.0 : resting);
    update();
}

void DownloadDropZone::updateState()
{
    const QList<DownloadManager::Download> downloads = m_manager ? m_manager->downloads() : QList<DownloadManager::Download>();
    qint64 received = 0;
    qint64 total = 0;
    int active = 0;
    bool sizesKnown = true;
    for (const DownloadManager::Download &download : downloads) {
        if (!download.isActive()) {
            continue;
        }
        ++active;
        if (download.totalBytes > 0) {
            received += download.receivedBytes;
            total += download.totalBytes;
        } else {
            sizesKnown = false;
        }
    }
    if (active > 0 && sizesKnown && total > 0) {
        m_status->setText(i18nc("@info progress of every running download", "%1%", int(received * 100 / total)));
    } else if (active > 0) {
        m_status->setText(QString::number(active));
    } else {
        m_status->clear();
    }
    m_status->setVisible(!m_status->text().isEmpty());
    const bool pause = active > 0;
    m_pauseResume->setIcon(SymbolicIcon::fromTheme(pause ? u"media-playback-pause"_s : u"media-playback-start"_s));
    m_pauseResume->setText(pause ? i18nc("@action:button", "Pause All") : i18nc("@action:button", "Resume All"));
    m_pauseResume->setAccessibleName(m_pauseResume->text());
    m_pauseResume->setToolTip(pause ? i18nc("@info:tooltip", "Pause every running download") : i18nc("@info:tooltip", "Resume every paused download"));
    m_pauseResume->setEnabled(pause || std::any_of(downloads.cbegin(), downloads.cend(), [](const DownloadManager::Download &download) {
                                  return download.state == State::Paused;
                              }));
    const QString text = latestDownloadText();
    setToolTip(text);
    m_status->setToolTip(text);
    adjustSize();
}

void DownloadDropZone::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(m_effect->opacity());
    QColor background = palette().color(QPalette::Window);
    QColor border = palette().color(m_dragging ? QPalette::Highlight : QPalette::Mid);
    QPainterPath path;
    const qreal radius = UiConventions::MediumSpacing;
    path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    painter.fillPath(path, background);
    painter.setPen(QPen(border, m_dragging ? 2 : 1));
    painter.drawPath(path);
}

void DownloadDropZone::enterEvent(QEnterEvent *event)
{
    QWidget::enterEvent(event);
    setHighlighted(true, m_dragging);
}

void DownloadDropZone::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    setHighlighted(false, m_dragging);
}

void DownloadDropZone::dragEnterEvent(QDragEnterEvent *event)
{
    if (mayHoldLinks(event->mimeData())) {
        event->acceptProposedAction();
        setHighlighted(m_hovered, true);
    }
}

void DownloadDropZone::dragLeaveEvent(QDragLeaveEvent *event)
{
    QWidget::dragLeaveEvent(event);
    setHighlighted(m_hovered, false);
}

void DownloadDropZone::dropEvent(QDropEvent *event)
{
    setHighlighted(m_hovered, false);
    if (!mayHoldLinks(event->mimeData())) {
        return;
    }
    event->acceptProposedAction();
    takeLinks(event->mimeData());
}

void DownloadDropZone::mousePressEvent(QMouseEvent *event)
{
    // Dragging the background, between and around the buttons, moves the drop zone.
    if (event->button() == Qt::LeftButton && windowHandle() && windowHandle()->startSystemMove()) {
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void DownloadDropZone::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *show = menu.addAction(SymbolicIcon::fromTheme(u"download"_s), i18nc("@action:inmenu", "Show Downloads"));
    connect(show, &QAction::triggered, this, [] {
        DownloadsWindow::shared()->present();
    });
    QAction *add = menu.addAction(SymbolicIcon::fromTheme(u"list-add"_s), i18nc("@action:inmenu", "Add Download…"));
    connect(add, &QAction::triggered, m_add, &QToolButton::click);
    menu.addSeparator();
    QAction *hide = menu.addAction(SymbolicIcon::fromTheme(u"window-close"_s), i18nc("@action:inmenu", "Hide Drop Zone"));
    hide->setObjectName(u"downloadDropZoneHide"_s);
    connect(hide, &QAction::triggered, this, [] {
        Settings::setDownloadDropZone(false);
        Settings::self()->save();
    });
    menu.exec(event->globalPos());
}

void DownloadDropZone::moveEvent(QMoveEvent *event)
{
    QWidget::moveEvent(event);
    // Only X11 lets windows place themselves; elsewhere the position is the compositor's.
    if (m_placed && isVisible() && QGuiApplication::platformName() == "xcb"_L1) {
        KConfigGroup state = KSharedConfig::openStateConfig()->group(stateGroup);
        state.writeEntry("Position", pos());
    }
}

void DownloadDropZone::showEvent(QShowEvent *event)
{
    if (!m_placed) {
        adjustSize();
        const KConfigGroup state = KSharedConfig::openStateConfig()->group(stateGroup);
        const QPoint saved = state.readEntry("Position", QPoint(-1, -1));
        QScreen *screen = QGuiApplication::screenAt(saved);
        if (screen && saved.x() >= 0) {
            move(saved);
        } else if (QScreen *primary = QGuiApplication::primaryScreen()) {
            const QRect area = primary->availableGeometry();
            const int margin = UiConventions::SectionSpacing;
            move(area.right() - width() - margin, area.bottom() - height() - margin);
        }
        m_placed = true;
    }
    QWidget::showEvent(event);
}
