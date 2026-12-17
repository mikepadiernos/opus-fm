// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>
#include <QWidget>

#include <chrono>
#include <functional>

/**
 * Drives a profiled start (#477): marks when the main window is exposed,
 * when it first handles events and when its visible panes have listed
 * their folders, then optionally opens Preferences, marks when its first
 * page is ready, shows each page in turn and quits.
 *
 * Only used when StartupProfile::enabled(); see
 * docs/development/performance.md.
 */
class StartupProfiler : public QObject
{
    Q_OBJECT

public:
    struct Options {
        /// Open Preferences once the panes are ready (OPUSFM_STARTUP_PROFILE_SETTINGS).
        bool settings = false;
        /// Show every page of Preferences after the first (OPUSFM_STARTUP_PROFILE_PAGES).
        bool pages = false;
        /// Quit after the last step (OPUSFM_STARTUP_PROFILE_QUIT).
        bool quit = false;
        /// How long to wait for each step before marking it as timed out.
        std::chrono::milliseconds timeout{30000};
    };

    /// Reads the options from the environment; any value but empty or 0 is on.
    static Options optionsFromEnvironment();

    /**
     * @param window the main window, which should be about to be shown
     * @param openSettings opens Preferences and returns its dialog
     */
    StartupProfiler(QWidget *window, std::function<QWidget *()> openSettings, Options options, QObject *parent = nullptr);

    /// Whether every step has run.
    bool isFinished() const;

Q_SIGNALS:
    /// Every step has run; the profile has been written when quitting.
    void finished();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void windowExposed();
    void checkPanes();
    void openSettings();
    void settingsExposed();
    void showNextPage();
    void finish();
    void watchExposure(QWidget *widget);

    QPointer<QWidget> m_window;
    QPointer<QWidget> m_settings;
    std::function<QWidget *()> m_openSettings;
    Options m_options;
    QStringList m_pages;
    bool m_windowExposed = false;
    bool m_panesReady = false;
    bool m_settingsExposed = false;
    bool m_finished = false;
};
