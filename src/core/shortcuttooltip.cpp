// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcuttooltip.h"

#include <KLocalizedString>

namespace ShortcutToolTip
{
QString text(const QString &toolTip, const QList<QKeySequence> &shortcuts)
{
    for (const QKeySequence &shortcut : shortcuts) {
        if (!shortcut.isEmpty()) {
            return text(toolTip, shortcut);
        }
    }
    return toolTip;
}

QString text(const QString &toolTip, const QKeySequence &shortcut)
{
    if (shortcut.isEmpty()) {
        return toolTip;
    }
    const QString keys = shortcut.toString(QKeySequence::NativeText);
    if (toolTip.isEmpty()) {
        return keys;
    }

    return i18nc("@info:tooltip %1 is a tooltip, %2 a keyboard shortcut", "%1 (%2)", toolTip, keys);
}
}
