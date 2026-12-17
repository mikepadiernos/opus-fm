// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QAction;

/**
 * Explains why an action is unavailable instead of leaving it silently
 * disabled. The reason replaces the tooltip and status bar tip while the action
 * is disabled; the defaults return once it is enabled again.
 */
namespace ActionAvailability
{
/// Enables @p action, or disables it and shows @p reason; an empty reason keeps the default tips.
void set(QAction *action, bool enabled, const QString &reason);

/// The reason for an action that needs a selection.
QString selectItemsFirst();
/// The reason for an action that works on one item at a time.
QString selectOneItem();
/// The reason for an action that works only with files and folders on this computer.
QString localItemsOnly();
}
