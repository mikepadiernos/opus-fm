// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "apppackages.h"

#include <QObject>
#include <QPointer>

#include <functional>
#include <memory>

class PackageTools;
class QTemporaryDir;

/**
 * Adds an AppImage to the application menu, reading its own desktop file and
 * icon by running its runtime with --appimage-extract when asked to. Shared
 * by Application Package and opening AppImages (M35).
 */
class AppImageIntegrator : public QObject
{
    Q_OBJECT

public:
    struct Result {
        /// An error message, or an empty string on success.
        QString error;
        /// Whether the AppImage's own name and icon were read.
        bool detailsRead = false;
    };

    /// @param tools runs the AppImage's runtime; stays owned by the caller
    AppImageIntegrator(PackageTools *tools, AppPackages::Locations locations, QObject *parent = nullptr);
    ~AppImageIntegrator() override;

    /**
     * Adds @p appImage to the application menu; @p done receives the result.
     * @param readDetails whether to run the AppImage to read its name, icon and categories
     */
    void integrate(const QString &appImage, bool readDetails, std::function<void(const Result &)> done);
    bool isBusy() const;

private:
    void extract(int step);
    void finish();

    QPointer<PackageTools> m_tools;
    AppPackages::Locations m_locations;
    QString m_appImage;
    bool m_readDetails = false;
    std::function<void(const Result &)> m_done;
    std::unique_ptr<QTemporaryDir> m_extractFolder;
};
