// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QString>

class KCoreConfigSkeleton;

/**
 * Short contextual help for settings whose effect their label and options
 * don't make obvious: what they apply to, what they leave alone, or how they
 * interact with other settings. Each text describes what the code does.
 */
namespace SettingsHelp
{
/// Every entry of @p settings with contextual help, and its help, as a sentence.
QHash<QString, QString> help(const KCoreConfigSkeleton *settings);

/// The help for @p entry; empty when its label and options say enough.
QString helpFor(const KCoreConfigSkeleton *settings, const QString &entry);
}
