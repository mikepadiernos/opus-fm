// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadsettings.h"

#include "settings.h"

#include <QDir>
#include <QStandardPaths>

#include <algorithm>

namespace DownloadSettings
{
Values current()
{
    Values values;
    const QUrl folder = Settings::downloadFolder();
    if (folder.isValid() && !folder.scheme().isEmpty() && !folder.path().isEmpty()) {
        values.folder = folder;
    }
    values.concurrency = std::clamp(Settings::downloadConcurrency(), 1, maximumConcurrency);
    values.categoryFolders = Settings::downloadCategoryFolders();
    values.typeFolders = Settings::downloadTypeFolders();
    values.folders.folders = DownloadFolders::foldersFromEntries(Settings::downloadTypeFolderList());
    values.folders.rules = DownloadFolders::rulesFromEntries(Settings::downloadTypeRules());
    return values;
}

void apply(const Values &values)
{
    Settings::setDownloadFolder(values.folder);
    Settings::setDownloadConcurrency(std::clamp(values.concurrency, 1, maximumConcurrency));
    Settings::setDownloadCategoryFolders(values.categoryFolders);
    Settings::setDownloadTypeFolders(values.typeFolders);
    Settings::setDownloadTypeFolderList(DownloadFolders::folderEntries(values.folders.folders));
    Settings::setDownloadTypeRules(DownloadFolders::ruleEntries(values.folders.rules));
    Settings::self()->save();
}

QUrl defaultFolder()
{
    const QString downloads = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return QUrl::fromLocalFile(downloads.isEmpty() ? QDir::homePath() : downloads);
}

QUrl folder(const Values &values)
{
    return values.folder.isEmpty() ? defaultFolder() : values.folder;
}

DownloadManager::Options addOptions(const Values &values, bool start)
{
    DownloadManager::Options options;
    options.categoryFolders = values.categoryFolders;
    options.start = start;
    if (values.typeFolders) {
        options.typeFolders = values.folders;
    }
    return options;
}
}
