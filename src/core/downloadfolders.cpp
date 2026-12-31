// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadfolders.h"

#include <QMimeDatabase>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
QUrl standardFolder(QStandardPaths::StandardLocation location)
{
    const QString path = QStandardPaths::writableLocation(location);
    return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
}

bool validFolder(const QUrl &folder)
{
    return folder.isValid() && !folder.scheme().isEmpty() && !folder.path().isEmpty();
}

bool isMimePattern(const QString &pattern)
{
    return pattern.contains(u'/');
}
}

namespace DownloadFolders
{
QUrl defaultFolder(DownloadCategories::Category category)
{
    using DownloadCategories::Category;
    switch (category) {
    case Category::Video:
        return standardFolder(QStandardPaths::MoviesLocation);
    case Category::Audio:
        return standardFolder(QStandardPaths::MusicLocation);
    case Category::Image:
        return standardFolder(QStandardPaths::PicturesLocation);
    case Category::Document:
        return standardFolder(QStandardPaths::DocumentsLocation);
    case Category::Archive:
    case Category::Program:
    case Category::Torrent:
    case Category::Other:
        break;
    }
    return {};
}

QUrl categoryFolder(DownloadCategories::Category category, const Values &values)
{
    const QUrl chosen = values.folders.value(category);
    return validFolder(chosen) ? chosen : defaultFolder(category);
}

bool isValidPattern(const QString &pattern)
{
    if (pattern.isEmpty() || pattern != pattern.trimmed() || pattern.contains(u'=') || pattern.contains(u' ')) {
        return false;
    }
    if (isMimePattern(pattern)) {
        // A type and a subtype, or a whole group such as image/*.
        static const QRegularExpression mime(u"^[a-z0-9][a-z0-9!#$&^_.+-]*/([a-z0-9][a-z0-9!#$&^_.+-]*|\\*)$"_s, QRegularExpression::CaseInsensitiveOption);
        return mime.match(pattern).hasMatch();
    }
    // A file name pattern needs a wildcard or a dot, such as *.iso or setup-*.
    return pattern.contains(u'*') || pattern.contains(u'?') || pattern.contains(u'.');
}

bool matches(const QString &pattern, const QString &fileName, const QMimeType &mimeType)
{
    if (!isValidPattern(pattern)) {
        return false;
    }
    if (!isMimePattern(pattern)) {
        const QRegularExpression glob(QRegularExpression::wildcardToRegularExpression(pattern), QRegularExpression::CaseInsensitiveOption);
        return glob.match(fileName).hasMatch();
    }
    if (!mimeType.isValid()) {
        return false;
    }
    if (pattern.endsWith(u"/*"_s)) {
        const QString group = pattern.chopped(1).toLower();
        if (mimeType.name().startsWith(group)) {
            return true;
        }
        const QStringList ancestors = mimeType.allAncestors();
        return std::any_of(ancestors.cbegin(), ancestors.cend(), [&group](const QString &ancestor) {
            return ancestor.startsWith(group);
        });
    }
    return mimeType.inherits(pattern.toLower());
}

QUrl destination(const QString &fileName, DownloadCategories::Category category, const QUrl &downloadFolder, const Values &values)
{
    if (!values.rules.isEmpty()) {
        const QMimeType mimeType = QMimeDatabase().mimeTypeForFile(fileName, QMimeDatabase::MatchExtension);
        for (const Rule &rule : values.rules) {
            if (validFolder(rule.folder) && matches(rule.pattern, fileName, mimeType)) {
                return rule.folder;
            }
        }
    }
    const QUrl folder = categoryFolder(category, values);
    return validFolder(folder) ? folder : downloadFolder;
}

QStringList folderEntries(const QMap<DownloadCategories::Category, QUrl> &folders)
{
    QStringList entries;
    for (auto it = folders.cbegin(); it != folders.cend(); ++it) {
        if (validFolder(it.value())) {
            entries.append(DownloadCategories::id(it.key()) + u'=' + it.value().toString());
        }
    }
    return entries;
}

QMap<DownloadCategories::Category, QUrl> foldersFromEntries(const QStringList &entries)
{
    QMap<DownloadCategories::Category, QUrl> folders;
    for (const QString &entry : entries) {
        const qsizetype separator = entry.indexOf(u'=');
        if (separator <= 0) {
            continue;
        }
        const QString id = entry.left(separator);
        const QUrl folder(entry.mid(separator + 1));
        const DownloadCategories::Category category = DownloadCategories::fromId(id);
        if (DownloadCategories::id(category) == id && validFolder(folder)) {
            folders.insert(category, folder);
        }
    }
    return folders;
}

QStringList ruleEntries(const QList<Rule> &rules)
{
    QStringList entries;
    for (const Rule &rule : rules) {
        if (isValidPattern(rule.pattern) && validFolder(rule.folder)) {
            entries.append(rule.pattern + u'=' + rule.folder.toString());
        }
    }
    return entries;
}

QList<Rule> rulesFromEntries(const QStringList &entries)
{
    QList<Rule> rules;
    for (const QString &entry : entries) {
        const qsizetype separator = entry.indexOf(u'=');
        if (separator <= 0) {
            continue;
        }
        const Rule rule{entry.left(separator), QUrl(entry.mid(separator + 1))};
        if (isValidPattern(rule.pattern) && validFolder(rule.folder)) {
            rules.append(rule);
        }
    }
    return rules;
}
}
