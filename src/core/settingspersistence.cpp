// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingspersistence.h"

#include <KConfig>
#include <KConfigGroup>
#include <KCoreConfigSkeleton>

#include <QDir>
#include <QStandardPaths>

namespace SettingsPersistence
{
namespace
{
Entries entries(const KCoreConfigSkeleton &skeleton, KConfig *config)
{
    Entries result;
    const auto items = skeleton.items();
    for (const KConfigSkeletonItem *item : items) {
        const KConfigGroup group = item->configGroup(config);
        result.insert(item->name(), group.hasKey(item->key()) ? std::optional<QString>(group.readEntry(item->key(), QString())) : std::nullopt);
    }
    return result;
}
}

QString filePath(const KConfig &config)
{
    const QString name = config.name();
    if (QDir::isAbsolutePath(name)) {
        return name;
    }
    return QStandardPaths::writableLocation(config.locationType()) + QLatin1Char('/') + name;
}

Entries stored(const KCoreConfigSkeleton &skeleton)
{
    // Only the user's file, without the system-wide files it cascades from.
    KConfig file(filePath(*skeleton.config()), KConfig::SimpleConfig);
    return entries(skeleton, &file);
}

Entries held(const KCoreConfigSkeleton &skeleton)
{
    return entries(skeleton, skeleton.sharedConfig().data());
}

QStringList changedElsewhere(const Entries &before, const Entries &now, const Entries &held)
{
    QStringList changed;
    for (auto it = now.cbegin(); it != now.cend(); ++it) {
        const auto previous = before.constFind(it.key());
        if (previous == before.cend() || previous.value() == it.value()) {
            continue;
        }
        if (held.value(it.key()) != it.value()) {
            changed.append(it.key());
        }
    }
    changed.sort();
    return changed;
}

QStringList sync(const QList<KSharedConfigPtr> &configs)
{
    QStringList failed;
    for (const KSharedConfigPtr &config : configs) {
        if (config && !config->syncNow()) {
            failed.append(filePath(*config));
        }
    }
    return failed;
}
}
