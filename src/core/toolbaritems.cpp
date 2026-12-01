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
    own.sync();
}

void setLabel(KConfigGroup own, const QString &label)
{
    own.writeEntry(LabelKey, label);
    own.sync();
}

void setButtonStyle(KConfigGroup own, int style)
{
    own.writeEntry(ButtonStyleKey, style);
    own.sync();
}

void rememberLabel(KConfigGroup customization, const QString &name, const QString &label)
{
    if (!isCustomItem(name) || label.isEmpty()) {
        return;
    }
    KConfigGroup labels = customization.group(QLatin1String(LabelsGroup));
    if (labels.readEntry(name, QString()) != label) {
        labels.writeEntry(name, label);
        labels.sync();
    }
}

QString rememberedLabel(const KConfigGroup &customization, const QString &name)
{
    return customization.group(QLatin1String(LabelsGroup)).readEntry(name, QString());
}
}
