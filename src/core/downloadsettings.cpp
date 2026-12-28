// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadsettings.h"

#include <KConfigGroup>

#include <QDir>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace DownloadSettings
{
Values read(const KConfigGroup &group)
{
    Values values;
    const QUrl folder(group.readEntry("Folder", QString()), QUrl::StrictMode);
    if (folder.isValid() && !folder.scheme().isEmpty() && !folder.path().isEmpty()) {
        values.folder = folder;
    }
    const int concurrency = group.readEntry("Concurrency", defaultConcurrency);
    values.concurrency = concurrency >= 1 && concurrency <= maximumConcurrency ? concurrency : defaultConcurrency;
    values.categoryFolders = group.readEntry("CategoryFolders", false);
    return values;
}

void write(KConfigGroup &group, const Values &values)
{
    const Values defaults;
    if (values.folder.isEmpty()) {
        group.deleteEntry("Folder");
    } else {
        group.writeEntry("Folder", values.folder.toString(QUrl::FullyEncoded));
    }
    if (values.concurrency == defaults.concurrency) {
        group.deleteEntry("Concurrency");
    } else {
        group.writeEntry("Concurrency", std::clamp(values.concurrency, 1, maximumConcurrency));
    }
    if (values.categoryFolders == defaults.categoryFolders) {
        group.deleteEntry("CategoryFolders");
    } else {
        group.writeEntry("CategoryFolders", values.categoryFolders);
    }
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
}
