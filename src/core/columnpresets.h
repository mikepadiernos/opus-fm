// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KConfigGroup>

#include <QByteArray>
#include <QList>
#include <QString>

namespace ColumnPresets
{
struct Preset {
    QString name;
    QByteArray header;
    bool rating = false;
    bool operator==(const Preset &) const = default;
};

/// Loads validated presets from @p group, reporting malformed data in @p error.
QList<Preset> load(const KConfigGroup &group, QString *error);
/// Saves @p presets in @p group, reporting invalid input or write failures in @p error.
bool save(KConfigGroup group, const QList<Preset> &presets, QString *error);
}
