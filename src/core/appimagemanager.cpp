// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimagemanager.h"

#include "settings.h"

#include <KFileUtils>
#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace AppImageManager
{
QString defaultFolder()
{
    return QDir::home().filePath(u"Applications"_s);
}

QString folder()
{
    const QUrl configured = Settings::appImageFolder();
    return configured.isLocalFile() && QDir::isAbsolutePath(configured.toLocalFile()) ? QDir::cleanPath(configured.toLocalFile()) : defaultFolder();
}

QString integrationTarget(const QString &appImage, const QString &folder)
{
    const QFileInfo info(appImage);
    const QString target = QDir::cleanPath(folder);
    const QString canonicalTarget = QFileInfo(target).canonicalFilePath();
    const QString canonicalParent = QFileInfo(info.absolutePath()).canonicalFilePath();
    if (QDir::cleanPath(info.absolutePath()) == target || (!canonicalTarget.isEmpty() && canonicalTarget == canonicalParent)) {
        return {};
    }
    QString name = info.fileName();
    while (QFileInfo::exists(QDir(target).filePath(name))) {
        name = KFileUtils::makeSuggestedName(name);
    }
    return QDir(target).filePath(name);
}

QString makeExecutable(const QString &path)
{
    QFile file(path);
    if (!file.exists()) {
        return i18nc("@info %1 is a file", "%1 doesn't exist.", path);
    }
    if (file.permissions().testFlag(QFileDevice::ExeOwner)) {
        return {};
    }
    if (!file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ReadOwner)) {
        return i18nc("@info %1 is a file", "Could not make %1 executable.", path);
    }
    return {};
}

QString move(const QString &from, const QString &to)
{
    if (!QDir().mkpath(QFileInfo(to).absolutePath())) {
        return i18nc("@info %1 is a folder", "Could not create the folder %1.", QFileInfo(to).absolutePath());
    }
    if (QFileInfo::exists(to)) {
        return i18nc("@info %1 is a file", "%1 already exists.", to);
    }
    if (QFile::rename(from, to)) {
        return {};
    }
    // rename() can't cross file systems, as from a download folder on another disk.
    if (!QFile::copy(from, to)) {
        QFile::remove(to);
        return i18nc("@info %1 and %2 are files", "Could not move %1 to %2.", from, to);
    }
    QFile::setPermissions(to, QFile::permissions(from));
    if (!QFile::remove(from)) {
        return i18nc("@info %1 is a file", "Copied the AppImage, but could not remove %1.", from);
    }
    return {};
}
}
