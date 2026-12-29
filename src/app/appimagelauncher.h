// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "apppackages.h"

#include <QObject>
#include <QPointer>

#include <functional>

class AppImageIntegrator;
class PackageTools;
class QWidget;

/**
 * Opens AppImages as AppImageLauncher does (M35): an AppImage in the
 * application menu runs at once; any other asks whether to integrate and run
 * it, moving it to the AppImages folder and adding it to the menu, or to run
 * it once, unless Preferences › Applications › Packages chose one.
 *
 * A launcher handles one AppImage and deletes itself when it is done.
 */
class AppImageLauncher : public QObject
{
    Q_OBJECT

public:
    enum class Choice {
        IntegrateAndRun,
        RunOnce,
        Cancel,
    };
    /// Asks what to do with an AppImage, for tests; @p remember is set when the answer should become the default.
    using Question = std::function<Choice(const QString &name, const QString &folder, bool *remember)>;

    /**
     * @param tools runs and launches the AppImage; null to use the system's.
     *        It stays owned by the caller.
     */
    explicit AppImageLauncher(PackageTools *tools = nullptr, AppPackages::Locations locations = AppPackages::Locations::system(), QObject *parent = nullptr);
    ~AppImageLauncher() override;

    /// Whether Plasma Opus opens @p path as an AppImage: AppImage actions are on and it is one.
    static bool handles(const QString &path, const QString &mimeType);

    void setQuestion(Question question);
    /// Opens @p appImage; finished() reports the outcome.
    void open(const QString &appImage, QWidget *window);

Q_SIGNALS:
    /**
     * @param path the AppImage that was started, which integrating may have moved; empty when nothing was started
     * @param error why it couldn't be started, or an empty string
     */
    void finished(const QString &path, const QString &error);

private:
    Choice ask(const QString &name, bool *remember);
    void integrateAndRun();
    void run(const QString &path);
    void finish(const QString &path, const QString &error);

    PackageTools *m_tools;
    AppPackages::Locations m_locations;
    AppImageIntegrator *m_integrator;
    Question m_question;
    QPointer<QWidget> m_window;
    QString m_appImage;
};
