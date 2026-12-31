// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadcategories.h"

#include <QList>
#include <QMap>
#include <QMimeType>
#include <QString>
#include <QStringList>
#include <QUrl>

/**
 * Folders by file type (M44): where a download is saved when each type has its
 * own folder. Rules for MIME types or file name patterns are checked first,
 * then the folder of the download's category, then the download folder.
 */
namespace DownloadFolders
{
/// A MIME type, such as application/pdf, a MIME type group, such as image/*,
/// or a file name pattern, such as *.iso, and the folder it saves to.
struct Rule {
    QString pattern;
    QUrl folder;
    bool operator==(const Rule &other) const = default;
};

struct Values {
    /// Folders chosen for categories; a category that isn't here uses defaultFolder().
    QMap<DownloadCategories::Category, QUrl> folders{};
    QList<Rule> rules{};
    bool operator==(const Values &other) const = default;
};

/**
 * The folder a category saves to unless the user chooses another: Videos,
 * Music, Pictures and Documents for those categories, and an empty address,
 * which means the download folder, for the others.
 */
QUrl defaultFolder(DownloadCategories::Category category);
/// The folder @p category saves to: the user's choice, its default, or an empty address for the download folder.
QUrl categoryFolder(DownloadCategories::Category category, const Values &values);

/// Whether @p pattern is a MIME type, a MIME type group or a file name pattern a rule can use.
bool isValidPattern(const QString &pattern);
/// Whether @p pattern matches a file called @p fileName of type @p mimeType, or a type it inherits from.
bool matches(const QString &pattern, const QString &fileName, const QMimeType &mimeType);

/**
 * The folder a download is saved in: the folder of the first rule that
 * matches, otherwise its category's folder, otherwise @p downloadFolder.
 * The type is guessed from the file name, since the file isn't there yet.
 */
QUrl destination(const QString &fileName, DownloadCategories::Category category, const QUrl &downloadFolder, const Values &values);

/// Category folders as saved: "category=address" entries.
QStringList folderEntries(const QMap<DownloadCategories::Category, QUrl> &folders);
/// The category folders in @p entries, skipping unknown categories and invalid addresses.
QMap<DownloadCategories::Category, QUrl> foldersFromEntries(const QStringList &entries);
/// Rules as saved: "pattern=address" entries, in order.
QStringList ruleEntries(const QList<Rule> &rules);
/// The rules in @p entries, in order, skipping invalid patterns and addresses.
QList<Rule> rulesFromEntries(const QStringList &entries);
}
