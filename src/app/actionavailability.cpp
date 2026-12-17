// SPDX-License-Identifier: GPL-3.0-or-later

#include "actionavailability.h"

#include <KLocalizedString>

#include <QAction>

namespace ActionAvailability
{
void set(QAction *action, bool enabled, const QString &reason)
{
    // Shared with the Nextcloud permission tooltips in MainWindow.
    static const char *const defaultToolTip = "opusDefaultToolTip";
    static const char *const defaultStatusTip = "opusDefaultStatusTip";
    if (!action->property(defaultToolTip).isValid()) {
        action->setProperty(defaultToolTip, action->toolTip());
    }
    if (!action->property(defaultStatusTip).isValid()) {
        action->setProperty(defaultStatusTip, action->statusTip());
    }
    action->setEnabled(enabled);
    const bool explain = !enabled && !reason.isEmpty();
    action->setToolTip(explain ? reason : action->property(defaultToolTip).toString());
    action->setStatusTip(explain ? reason : action->property(defaultStatusTip).toString());
}

QString selectItemsFirst()
{
    return i18nc("@info:tooltip", "Select one or more items first.");
}

QString selectOneItem()
{
    return i18nc("@info:tooltip", "Select a single item first.");
}

QString localItemsOnly()
{
    return i18nc("@info:tooltip", "Available only for files and folders on this computer.");
}
}
