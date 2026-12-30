// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimageintegrator.h"

#include "packagetools.h"
#include "temporaryartifacts.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QTemporaryDir>

AppImageIntegrator::AppImageIntegrator(PackageTools *tools, AppPackages::Locations locations, QObject *parent)
    : QObject(parent)
    , m_tools(tools)
    , m_locations(std::move(locations))
{
}

AppImageIntegrator::~AppImageIntegrator() = default;

bool AppImageIntegrator::isBusy() const
{
    return static_cast<bool>(m_done);
}

void AppImageIntegrator::integrate(const QString &appImage, bool readDetails, std::function<void(const Result &)> done)
{
    m_appImage = appImage;
    m_readDetails = readDetails;
    m_done = std::move(done);
    m_extractFolder = std::make_unique<QTemporaryDir>(TemporaryArtifacts::folderTemplate(QStringLiteral("appimage")));
    if (!readDetails || !m_tools || !m_extractFolder->isValid()) {
        finish();
        return;
    }
    extract(0);
}

void AppImageIntegrator::extract(int step)
{
    const QString root = m_extractFolder->filePath(QStringLiteral("squashfs-root"));
    QString pattern;
    if (step == 0) {
        pattern = QStringLiteral("*.desktop");
    } else if (step == 1) {
        pattern = QStringLiteral(".DirIcon");
    } else if (step == 2) {
        // .DirIcon is usually a link to the icon, which is extracted separately.
        const QFileInfo dirIcon(root + QStringLiteral("/.DirIcon"));
        if (dirIcon.isSymLink() && !dirIcon.exists()) {
            pattern = QDir(root).relativeFilePath(dirIcon.symLinkTarget());
        }
    }
    if (pattern.isEmpty() || pattern.startsWith(QLatin1String("..")) || !m_tools) {
        finish();
        return;
    }
    m_tools->run(AppPackages::extractCommand(m_appImage, pattern), m_extractFolder->path(), this, [this, step](const PackageTools::Result &) {
        // Missing files leave the defaults in place, so failures are not errors here.
        extract(step + 1);
    });
}

void AppImageIntegrator::finish()
{
    QString desktopFile;
    QString icon;
    if (m_readDetails && m_extractFolder && m_extractFolder->isValid()) {
        const QString root = m_extractFolder->filePath(QStringLiteral("squashfs-root"));
        const QStringList topLevel = QDir(root).entryList({QStringLiteral("*.desktop")}, QDir::Files, QDir::Name);
        if (!topLevel.isEmpty()) {
            desktopFile = QDir(root).filePath(topLevel.first());
        } else {
            QDirIterator it(root, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories);
            if (it.hasNext()) {
                desktopFile = it.next();
            }
        }
        const QFileInfo dirIcon(root + QStringLiteral("/.DirIcon"));
        const QString resolved = dirIcon.canonicalFilePath();
        // Only icons inside the extracted image are copied.
        if (!resolved.isEmpty() && resolved.startsWith(QFileInfo(root).canonicalFilePath() + QLatin1Char('/'))
            && QMimeDatabase().mimeTypeForFile(resolved).name().startsWith(QLatin1String("image/"))) {
            icon = resolved;
        }
    }
    Result result;
    result.error = AppPackages::writeIntegration(m_appImage, desktopFile, icon, m_locations);
    result.detailsRead = !desktopFile.isEmpty();
    m_extractFolder.reset();
    const auto done = std::exchange(m_done, {});
    if (done) {
        done(result);
    }
}
