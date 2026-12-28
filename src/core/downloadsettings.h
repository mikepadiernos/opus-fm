// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QUrl>

/// The download options of M34, kept in the [Downloads] group through Settings.
namespace DownloadSettings
{
/// The default, and the range Settings accepts, for the number of simultaneous downloads.
constexpr int defaultConcurrency = 3;
constexpr int maximumConcurrency = 20;

struct Values {
    /// Where new downloads are saved when no folder is given; empty for the Downloads folder.
    QUrl folder;
    int concurrency = defaultConcurrency;
    bool categoryFolders = false;
    bool operator==(const Values &other) const = default;
};

/// The current options, with a folder that isn't a valid address replaced by the default.
Values current();
/// Saves the options; Settings::configChanged() tells open windows and the download list.
void apply(const Values &values);
/// The user's Downloads folder, or the home folder when there is none.
QUrl defaultFolder();
/// The folder new downloads are saved in.
QUrl folder(const Values &values);
}
