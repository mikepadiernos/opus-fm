// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingseffect.h"
#include "tooltipnote.h"

#include <KLocalizedString>

#include <QAbstractButton>

namespace SettingsEffect
{
QString kindName(Kind kind)
{
    switch (kind) {
    case Kind::Immediate:
        return QStringLiteral("immediate");
    case Kind::Manager:
        return QStringLiteral("manager");
    case Kind::External:
        return QStringLiteral("external");
    case Kind::SavedOnly:
        return QStringLiteral("savedOnly");
    case Kind::AfterClose:
        return QStringLiteral("afterClose");
    }
    return {};
}

QString describe(Kind kind, const QString &owner)
{
    switch (kind) {
    case Kind::Immediate:
        return i18nc("@info:tooltip", "Takes effect at once, without Apply or OK, and Cancel doesn't undo it.");
    case Kind::Manager:
        return i18nc("@info:tooltip", "Changes made in the window it opens take effect at once, and Cancel in Preferences doesn't undo them.");
    case Kind::External:
        return i18nc("@info:tooltip %1 is a window, such as System Settings",
                     "Opens %1, which saves its own changes; Cancel in Preferences doesn't undo them.",
                     owner);
    case Kind::SavedOnly:
        return i18nc("@info:tooltip", "Uses the saved settings, without changes that aren't applied.");
    case Kind::AfterClose:
        return i18nc("@info:tooltip", "Closes Preferences first, asking about changes that aren't applied; the editor saves its own changes.");
    }
    return {};
}

void mark(QAbstractButton *button, Kind kind, const QString &owner, const QString &detail)
{
    if (!button) {
        return;
    }
    button->setProperty("settingsEffect", kindName(kind));
    TooltipNote::set(button, QStringLiteral("settingsEffect"), detail.isEmpty() ? describe(kind, owner) : detail);
}

QString systemSettings()
{
    return i18nc("@info:tooltip the KDE application", "System Settings");
}

QString shortcutsWindow()
{
    return i18nc("@info:tooltip", "the Configure Keyboard Shortcuts window");
}
}
