// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

class QToolBar;
class QToolButton;

/**
 * The button a QToolBar shows when its actions do not fit, as in narrow
 * windows and panes. Qt gives it no tooltip or accessible name.
 */
namespace ToolbarOverflow
{
/// Returns @p toolBar's overflow button, or nullptr if Qt did not create one.
QToolButton *button(const QToolBar *toolBar);

/// Gives @p toolBar's overflow button a tooltip and an accessible name.
void describe(QToolBar *toolBar);
}
