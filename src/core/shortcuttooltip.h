// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QKeySequence>
#include <QList>
#include <QString>

/**
 * Tooltips for icon-only controls that do what a window action does, so the
 * tooltip names the keyboard shortcut as KDE's toolbars do: "Open a new tab
 * (Ctrl+T)".
 */
namespace ShortcutToolTip
{
/**
 * @p toolTip followed by the first non-empty shortcut of @p shortcuts as
 * Plasma shows it, or @p toolTip unchanged without one. Pass the tooltip
 * without a shortcut, so a changed shortcut replaces the old one.
 */
QString text(const QString &toolTip, const QList<QKeySequence> &shortcuts);
QString text(const QString &toolTip, const QKeySequence &shortcut);
}
