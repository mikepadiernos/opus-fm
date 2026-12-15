// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KSharedConfig>

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

class KConfig;
class KCoreConfigSkeleton;

/**
 * Checks that settings reach their files and finds changes made to those
 * files by something other than this process, such as a text editor or a
 * file sync tool, while settings are being edited.
 */
namespace SettingsPersistence
{
/// Each item's entry by item name: its text, or nothing when the entry is absent.
using Entries = QHash<QString, std::optional<QString>>;

/// The file @p config saves to.
QString filePath(const KConfig &config);

/// The entries of the items of @p skeleton as its file holds them now, read afresh.
Entries stored(const KCoreConfigSkeleton &skeleton);

/// The entries of the items of @p skeleton as this process holds them, saved or not.
Entries held(const KCoreConfigSkeleton &skeleton);

/**
 * The names of the items whose stored entry changed from @p before to
 * @p now and differs from what this process holds in @p held, that is
 * which something else changed. Sorted by name.
 */
QStringList changedElsewhere(const Entries &before, const Entries &now, const Entries &held);

/**
 * Saves each of @p configs and returns the files of those that couldn't be
 * written, whose unsaved entries stay in memory to be saved by a later sync.
 */
QStringList sync(const QList<KSharedConfigPtr> &configs);
}
