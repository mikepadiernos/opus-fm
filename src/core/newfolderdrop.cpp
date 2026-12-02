// SPDX-License-Identifier: GPL-3.0-or-later

#include "newfolderdrop.h"

#include <KLocalizedString>

#include <algorithm>

QString NewFolderDrop::folderName(const QString &name)
{
    return name.trimmed();
}

QString NewFolderDrop::nameError(const QString &name)
{
    const QString folder = folderName(name);
    if (folder.isEmpty()) {
        return i18nc("@info", "Enter a name for the new folder.");
    }
    if (folder == QLatin1String(".") || folder == QLatin1String("..")) {
        return i18nc("@info", "“%1” cannot be used as a folder name.", folder);
    }
    if (folder.contains(QLatin1Char('/'))) {
        return i18nc("@info", "A folder name cannot contain a slash (/).");
    }
    if (folder.contains(QChar::Null)) {
        return i18nc("@info", "The folder name contains an invalid character.");
    }
    return {};
}

bool NewFolderDrop::canMoveInto(const QList<QUrl> &sources, const QUrl &destination)
{
    if (sources.isEmpty() || !destination.isValid()) {
        return false;
    }
    const QUrl target = destination.adjusted(QUrl::StripTrailingSlash);
    return std::none_of(sources.cbegin(), sources.cend(), [&target](const QUrl &source) {
        const QUrl item = source.adjusted(QUrl::StripTrailingSlash);
        return item == target || item.isParentOf(target);
    });
}

QUrl NewFolderDrop::folderUrl(const QUrl &destination, const QString &name)
{
    QUrl url = destination.adjusted(QUrl::StripTrailingSlash);
    QString path = url.path();
    if (!path.endsWith(QLatin1Char('/'))) {
        path += QLatin1Char('/');
    }
    url.setPath(path + folderName(name));
    return url;
}
