// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QUrl>

class KConfigGroup;

/// The download options kept in the [Downloads] group of the configuration (M33).
namespace DownloadSettings
{
constexpr int defaultConcurrency = 3;
constexpr int maximumConcurrency = 20;

struct Values {
    /// Where new downloads are saved when no folder is given; empty for the Downloads folder.
    QUrl folder;
    int concurrency = defaultConcurrency;
    bool categoryFolders = false;
    bool operator==(const Values &other) const = default;
};

/// Reads the options, replacing invalid values with their defaults.
Values read(const KConfigGroup &group);
void write(KConfigGroup &group, const Values &values);
/// The user's Downloads folder, or the home folder when there is none.
QUrl defaultFolder();
/// The folder new downloads are saved in.
QUrl folder(const Values &values);
}
