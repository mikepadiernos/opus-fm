// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsvalidation.h"

#include <KLocalizedString>

#include <QDir>
#include <QFileInfo>

namespace
{
/// Whether @p format has a field from @p fields outside quoted text.
bool hasField(const QString &format, QStringView fields)
{
    bool quoted = false;
    for (const QChar character : format) {
        if (character == QLatin1Char('\'')) {
            // '' is a literal quote, which toggles twice and leaves the state unchanged.
            quoted = !quoted;
        } else if (!quoted && fields.contains(character)) {
            return true;
        }
    }
    return false;
}
}

namespace SettingsValidation
{
Problem error(const QString &message)
{
    return {Problem::Severity::Error, message};
}

Problem warning(const QString &message)
{
    return {Problem::Severity::Warning, message};
}

Problem dateFormat(const QString &format)
{
    if (format.isEmpty() || hasField(format, u"dMy")) {
        return {};
    }
    return error(i18nc("@info", "Include part of the date, such as d, M or yyyy. Text in single quotes is shown as it is."));
}

Problem timeFormat(const QString &format)
{
    if (format.isEmpty() || hasField(format, u"hHms")) {
        return {};
    }
    return error(i18nc("@info", "Include part of the time, such as HH, mm or ss. Text in single quotes is shown as it is."));
}

Problem fileNameSuffix(const QString &suffix)
{
    if (suffix.contains(QLatin1Char('/')) || suffix.contains(QChar::Null)) {
        return error(i18nc("@info", "Remove the slash. The suffix becomes part of a file name."));
    }
    return {};
}

Problem fileName(const QString &name)
{
    if (name.isEmpty()) {
        return error(i18nc("@info", "Enter a file name."));
    }
    if (name.contains(QLatin1Char('/')) || name.contains(QChar::Null)) {
        return error(i18nc("@info", "Enter a file name without a slash."));
    }
    if (name == QLatin1String(".") || name == QLatin1String("..")) {
        return error(i18nc("@info", "Enter a file name other than . or .."));
    }
    return {};
}

Problem folder(const QUrl &url, FolderRules rules)
{
    if (url.isEmpty()) {
        return rules.emptyAllowed ? Problem{} : error(i18nc("@info", "Choose a folder."));
    }
    if (!url.isValid()) {
        return error(i18nc("@info", "Enter a folder path or address."));
    }
    if (!url.isLocalFile()) {
        // Remote folders can be slow or offline, so they're checked when opened.
        return {};
    }
    const QString path = url.toLocalFile();
    if (!QDir::isAbsolutePath(path)) {
        return error(i18nc("@info", "Enter a full path, starting with /."));
    }
    const QFileInfo info(path);
    if (!info.exists()) {
        return warning(rules.createdWhenNeeded ? i18nc("@info", "This folder doesn't exist yet. It's created when it's first needed.")
                                               : i18nc("@info", "This folder doesn't exist."));
    }
    if (!info.isDir()) {
        return error(i18nc("@info", "This is a file. Choose a folder."));
    }
    return {};
}

Problem folderPath(const QString &path, FolderRules rules)
{
    if (path.isEmpty()) {
        return folder(QUrl(), rules);
    }
    if (!QDir::isAbsolutePath(path)) {
        return error(i18nc("@info", "Enter a full path, starting with /."));
    }
    return folder(QUrl::fromLocalFile(path), rules);
}
}
