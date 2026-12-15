// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnailcache.h"

#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace ThumbnailCache
{
namespace
{
template<typename Visit>
void forEachFile(const QString &folder, Visit visit)
{
    if (folder.isEmpty()) {
        return;
    }
    // Symbolic links are listed but not followed, so a link to another folder is removed, not emptied.
    QDirIterator it(folder, QDir::Files | QDir::System | QDir::Hidden | QDir::AllDirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        if (info.isSymLink() || !info.isDir()) {
            visit(info);
        }
    }
}
}

QString path()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/thumbnails");
}

Usage measure(const QString &folder)
{
    Usage usage;
    forEachFile(folder, [&usage](const QFileInfo &info) {
        ++usage.files;
        usage.bytes += info.isSymLink() ? 0 : info.size();
    });
    return usage;
}

Cleared clear(const QString &folder)
{
    Cleared cleared;
    forEachFile(folder, [&cleared](const QFileInfo &info) {
        const qint64 size = info.isSymLink() ? 0 : info.size();
        if (QFile::remove(info.filePath())) {
            ++cleared.files;
            cleared.bytes += size;
        } else {
            ++cleared.failed;
        }
    });
    return cleared;
}
}
