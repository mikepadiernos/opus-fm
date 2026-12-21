// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbaritems.h"
#include "commandpalette.h"

#include <Qt>

namespace ToolbarItems
{
namespace
{
constexpr auto IconNameKey = "IconName";
constexpr auto LabelKey = "ButtonText";
constexpr auto ButtonStyleKey = "ButtonStyle";
constexpr auto LabelsGroup = "Labels";

const KConfigGroup &source(const KConfigGroup &own, const KConfigGroup &shared, const char *key)
{
    // An empty value in the toolbar's own entry resets a shared choice.
    return own.hasKey(key) ? own : shared;
}
}

bool isCustomItem(const QString &name)
{
    return CommandPalette::isSavedCommand(name);
}

Appearance appearance(const KConfigGroup &own, const KConfigGroup &shared)
{
    Appearance result;
    result.iconName = source(own, shared, IconNameKey).readEntry(IconNameKey, QString());
    result.label = source(own, shared, LabelKey).readEntry(LabelKey, QString());
    result.buttonStyle = source(own, shared, ButtonStyleKey).readEntry(ButtonStyleKey, -1);
    if (result.buttonStyle < Qt::ToolButtonIconOnly || result.buttonStyle > Qt::ToolButtonTextUnderIcon) {
        result.buttonStyle = -1;
    }
    return result;
}

void setIconName(KConfigGroup own, const QString &iconName)
{
    own.writeEntry(IconNameKey, iconName);
    own.syncNow();
}

void setLabel(KConfigGroup own, const QString &label)
{
    own.writeEntry(LabelKey, label);
    own.syncNow();
}

void setButtonStyle(KConfigGroup own, int style)
{
    own.writeEntry(ButtonStyleKey, style);
    own.syncNow();
}

void rememberLabel(KConfigGroup customization, const QString &name, const QString &label)
{
    if (!isCustomItem(name) || label.isEmpty()) {
        return;
    }
    KConfigGroup labels = customization.group(QLatin1String(LabelsGroup));
    if (labels.readEntry(name, QString()) != label) {
        labels.writeEntry(name, label);
        labels.syncNow();
    }
}

QString rememberedLabel(const KConfigGroup &customization, const QString &name)
{
    return customization.group(QLatin1String(LabelsGroup)).readEntry(name, QString());
}

namespace
{
constexpr const char *AppearanceKeys[] = {IconNameKey, LabelKey, ButtonStyleKey};

// The value of an entry that overrides a shared choice with the action's own.
QString ownValue(const char *key)
{
    return qstrcmp(key, ButtonStyleKey) == 0 ? QString::number(-1) : QString();
}

void captureInto(QMap<QStringList, QMap<QString, QString>> &groups, const KConfigGroup &group, const QStringList &path, const QStringList &excluded)
{
    const QMap<QString, QString> entries = group.entryMap();
    if (!entries.isEmpty()) {
        groups.insert(path, entries);
    }
    for (const QString &name : group.groupList()) {
        if (!excluded.contains(name)) {
            captureInto(groups, group.group(name), path + QStringList{name}, {});
        }
    }
}
}

void keepSharedAppearance(KConfigGroup own, const KConfigGroup &shared, const QMap<QString, QString> &next)
{
    bool changed = false;
    for (const char *key : AppearanceKeys) {
        const QString name = QLatin1String(key);
        if (own.hasKey(key)) {
            continue;
        }
        const bool has = shared.hasKey(key);
        const QString current = shared.readEntry(key, QString());
        if (has == next.contains(name) && (!has || current == next.value(name))) {
            continue;
        }
        own.writeEntry(key, has ? current : ownValue(key));
        changed = true;
    }
    if (changed) {
        own.syncNow();
    }
}

void resetAppearance(KConfigGroup own, const KConfigGroup &shared)
{
    for (const char *key : AppearanceKeys) {
        if (shared.hasKey(key)) {
            own.writeEntry(key, ownValue(key));
        } else {
            own.deleteEntry(key);
        }
    }
    own.syncNow();
}

Snapshot Snapshot::capture(const KConfigGroup &group, const QStringList &excluded)
{
    Snapshot snapshot;
    captureInto(snapshot.m_groups, group, {}, excluded);
    return snapshot;
}

void Snapshot::restore(KConfigGroup group, const QStringList &excluded) const
{
    for (const QString &key : group.keyList()) {
        group.deleteEntry(key);
    }
    for (const QString &name : group.groupList()) {
        if (!excluded.contains(name)) {
            group.group(name).deleteGroup();
        }
    }
    for (auto it = m_groups.cbegin(); it != m_groups.cend(); ++it) {
        KConfigGroup target = group;
        for (const QString &name : it.key()) {
            target = target.group(name);
        }
        for (auto entry = it.value().cbegin(); entry != it.value().cend(); ++entry) {
            target.writeEntry(entry.key(), entry.value());
        }
    }
    group.syncNow();
}

QMap<QString, QString> Snapshot::entries(const QStringList &path) const
{
    return m_groups.value(path);
}
}
