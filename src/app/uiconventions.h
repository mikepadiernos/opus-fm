// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QMargins>

class QAbstractButton;
class QAction;
class QLabel;
class QString;
class QToolButton;

/**
 * Shared spacing, heading and panel header conventions, so windows, panels
 * and dialogs line up the same way. Spacing follows Kirigami's units, which
 * Plasma applications share; colours, fonts and icons come from the active
 * style, palette and icon theme.
 */
namespace UiConventions
{
/// Half of SmallSpacing, for controls packed into a single line.
inline constexpr int TinySpacing = 2;
/// Kirigami.Units.smallSpacing: between closely related controls.
inline constexpr int SmallSpacing = 4;
/// Kirigami.Units.mediumSpacing: between controls in compact rows.
inline constexpr int MediumSpacing = 6;
/// Kirigami.Units.largeSpacing: panel padding and status bar items.
inline constexpr int LargeSpacing = 8;
/// Gap that separates groups of buttons in a column.
inline constexpr int SectionSpacing = 12;

/// Padding around the contents of a side or bottom panel.
QMargins panelMargins();
/// Horizontal padding of a panel's header or status row.
QMargins headerMargins();
/// Padding of a single-line bar packed below or above a view.
QMargins compactMargins();

/**
 * Marks @p label as a heading for the content below it, using the bold
 * variant of its current font, so it is the same in every panel and dialog.
 */
void makeHeading(QLabel *label);

/**
 * Sets up @p button as a panel header's options menu: the theme's
 * application menu icon, an instant popup and a flat button.
 * @param tooltip the tooltip and accessible name, such as "Terminal panel options"
 */
void setupPanelOptionsButton(QToolButton *button, const QString &tooltip);

/**
 * Sets up @p button as the flat button that hides a panel, using the theme's
 * window close icon.
 * @param tooltip the tooltip and accessible name, such as "Hide terminal panel"
 */
void setupPanelCloseButton(QToolButton *button, const QString &tooltip);

/**
 * Makes @p button's tooltip @p tooltip followed by @p action's shortcut, as
 * toolbar buttons show it, for a button that does what @p action does
 * without being its button. The tooltip follows changes to the shortcut. An
 * icon-only button without an accessible name gets @p tooltip as its name.
 */
void showShortcutInToolTip(QAbstractButton *button, QAction *action, const QString &tooltip);
}
