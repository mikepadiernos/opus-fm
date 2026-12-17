// SPDX-License-Identifier: GPL-3.0-or-later

#include "startupprofiler.h"

#include "folderview.h"
#include "opusfm_version.h"
#include "settingsdialog.h"
#include "startupprofile.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QEvent>
#include <QGuiApplication>
#include <QJsonObject>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QWindow>

namespace
{
bool environmentFlag(const char *name)
{
    const QByteArray value = qgetenv(name).trimmed();
    return !value.isEmpty() && value != "0";
}

QJsonObject runDetails(const StartupProfiler::Options &options)
{
    return {
        {QStringLiteral("label"), qEnvironmentVariable("OPUSFM_STARTUP_PROFILE_LABEL")},
        {QStringLiteral("version"), QStringLiteral(OPUSFM_VERSION_STRING)},
        {QStringLiteral("qt"), QString::fromLatin1(qVersion())},
#ifdef QT_DEBUG
        {QStringLiteral("build"), QStringLiteral("debug")},
#else
        {QStringLiteral("build"), QStringLiteral("release")},
#endif
        {QStringLiteral("platform"), QGuiApplication::platformName()},
        {QStringLiteral("desktop"), qEnvironmentVariable("XDG_CURRENT_DESKTOP")},
        {QStringLiteral("kernel"), QSysInfo::kernelVersion()},
        {QStringLiteral("arch"), QSysInfo::currentCpuArchitecture()},
        {QStringLiteral("cpus"), QThread::idealThreadCount()},
        {QStringLiteral("settings"), options.settings},
        {QStringLiteral("pages"), options.pages},
        {QStringLiteral("time"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
    };
}
}

StartupProfiler::Options StartupProfiler::optionsFromEnvironment()
{
    Options options;
    options.settings = environmentFlag("OPUSFM_STARTUP_PROFILE_SETTINGS");
    options.pages = options.settings && environmentFlag("OPUSFM_STARTUP_PROFILE_PAGES");
    options.quit = environmentFlag("OPUSFM_STARTUP_PROFILE_QUIT");
    return options;
}

StartupProfiler::StartupProfiler(QWidget *window, std::function<QWidget *()> openSettings, Options options, QObject *parent)
    : QObject(parent)
    , m_window(window)
    , m_openSettings(std::move(openSettings))
    , m_options(options)
{
    if (QCoreApplication *application = QCoreApplication::instance()) {
        // Written when the app quits before the steps are done, too.
        connect(application, &QCoreApplication::aboutToQuit, this, [this] {
            StartupProfile::finish(runDetails(m_options));
        });
    }
    watchExposure(window);
}

bool StartupProfiler::isFinished() const
{
    return m_finished;
}

void StartupProfiler::watchExposure(QWidget *widget)
{
    if (!widget) {
        return;
    }
    if (QWindow *handle = widget->windowHandle(); handle && handle->isExposed()) {
        // Already on screen, such as a dialog shown again.
        QTimer::singleShot(0, this, widget == m_window ? &StartupProfiler::windowExposed : &StartupProfiler::settingsExposed);
        return;
    }
    widget->installEventFilter(this);
    if (QWindow *handle = widget->windowHandle()) {
        handle->installEventFilter(this);
    }
}

bool StartupProfiler::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show && watched->isWidgetType()) {
        // The native window exists once the widget is shown.
        if (QWindow *handle = static_cast<QWidget *>(watched)->windowHandle()) {
            handle->installEventFilter(this);
        }
    } else if (event->type() == QEvent::Expose) {
        auto *handle = qobject_cast<QWindow *>(watched);
        if (handle && handle->isExposed()) {
            handle->removeEventFilter(this);
            const bool main = m_window && handle == m_window->windowHandle();
            const bool settings = m_settings && handle == m_settings->windowHandle();
            if (main) {
                m_window->removeEventFilter(this);
                // Marked after the expose is handled, when the frame has been drawn.
                QTimer::singleShot(0, this, &StartupProfiler::windowExposed);
            } else if (settings) {
                m_settings->removeEventFilter(this);
                QTimer::singleShot(0, this, &StartupProfiler::settingsExposed);
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void StartupProfiler::windowExposed()
{
    if (m_windowExposed) {
        return;
    }
    m_windowExposed = true;
    StartupProfile::mark(QStringLiteral("window-exposed"));
    QTimer::singleShot(0, this, [this] {
        StartupProfile::mark(QStringLiteral("window-interactive"));
        if (m_window) {
            for (FolderView *view : m_window->findChildren<FolderView *>()) {
                connect(view, &FolderView::loadingChanged, this, &StartupProfiler::checkPanes);
                connect(view, &FolderView::listingFailed, this, &StartupProfiler::checkPanes);
            }
        }
        QTimer::singleShot(m_options.timeout, this, [this] {
            if (!m_panesReady) {
                StartupProfile::mark(QStringLiteral("panes-timeout"));
                m_panesReady = true;
                openSettings();
            }
        });
        checkPanes();
    });
}

void StartupProfiler::checkPanes()
{
    if (m_panesReady || !m_window) {
        return;
    }
    const QList<FolderView *> views = m_window->findChildren<FolderView *>();
    const bool loading = std::any_of(views.cbegin(), views.cend(), [](const FolderView *view) {
        return view->isVisible() && view->isLoading();
    });
    if (loading) {
        return;
    }
    m_panesReady = true;
    StartupProfile::mark(QStringLiteral("panes-ready"));
    QTimer::singleShot(0, this, &StartupProfiler::openSettings);
}

void StartupProfiler::openSettings()
{
    if (!m_options.settings || !m_openSettings) {
        finish();
        return;
    }
    StartupProfile::mark(QStringLiteral("settings-requested"));
    m_settings = m_openSettings();
    StartupProfile::mark(QStringLiteral("settings-constructed"));
    if (!m_settings) {
        finish();
        return;
    }
    watchExposure(m_settings);
    QTimer::singleShot(m_options.timeout, this, [this] {
        if (!m_settingsExposed && !m_finished) {
            StartupProfile::mark(QStringLiteral("settings-timeout"));
            finish();
        }
    });
}

void StartupProfiler::settingsExposed()
{
    if (m_settingsExposed || m_finished) {
        return;
    }
    m_settingsExposed = true;
    StartupProfile::mark(QStringLiteral("settings-exposed"));
    QTimer::singleShot(0, this, [this] {
        StartupProfile::mark(QStringLiteral("settings-ready"));
        auto *dialog = qobject_cast<SettingsDialog *>(m_settings.data());
        if (m_options.pages && dialog) {
            m_pages = dialog->pageIds();
            showNextPage();
        } else {
            finish();
        }
    });
}

void StartupProfiler::showNextPage()
{
    auto *dialog = qobject_cast<SettingsDialog *>(m_settings.data());
    if (!dialog || m_pages.isEmpty()) {
        finish();
        return;
    }
    const QString page = m_pages.takeFirst();
    dialog->showPage(page, 0);
    // Layout requests and the tab's status reads are handled first, then the
    // page is drawn, so the mark includes what a user waits for.
    QTimer::singleShot(0, this, [this, page] {
        if (m_settings) {
            m_settings->repaint();
        }
        StartupProfile::mark(QStringLiteral("page:") + page);
        showNextPage();
    });
}

void StartupProfiler::finish()
{
    if (m_finished) {
        return;
    }
    m_finished = true;
    StartupProfile::mark(QStringLiteral("done"));
    if (m_options.quit) {
        StartupProfile::finish(runDetails(m_options));
        QCoreApplication::quit();
    }
    Q_EMIT finished();
}
