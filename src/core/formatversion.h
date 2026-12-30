// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

class QJsonValue;

/**
 * The "version" member of the JSON files that Plasma Opus exports and reads
 * back, such as theme profiles, keymaps and tag libraries. Each file names its
 * own format and keeps its own messages; this only classifies the version.
 */
namespace FormatVersion
{
enum class Check {
    /// A whole number from 1 to the newest version this build reads.
    Supported,
    /// Missing, not a number, fractional or below 1.
    Invalid,
    /// A valid version above the newest this build reads, written by a newer Plasma Opus.
    Newer,
};

/// Classifies @p version against @p newest, the newest format version this build reads.
[[nodiscard]] Check check(const QJsonValue &version, int newest);
}
