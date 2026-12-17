// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QAbstractButton;

/**
 * Says on a Preferences button, before it is pressed, that it acts outside
 * Apply, OK and Cancel. The explanation follows the button's tooltip, also
 * when the tooltip changes later, and is part of its What's This text and
 * accessible description.
 */
namespace SettingsEffect
{
enum class Kind {
    /// Changes something at once; Cancel doesn't undo it.
    Immediate,
    /// Opens a dialog whose changes take effect at once.
    Manager,
    /// Opens a window owned by another component, which saves its own changes.
    External,
    /// Uses the saved settings, without changes that aren't applied.
    SavedOnly,
    /// Closes Preferences, asking about changes that aren't applied, then opens an editor.
    AfterClose,
};

/// The name of @p kind stored in the button's "settingsEffect" property.
QString kindName(Kind kind);
/**
 * The explanation for @p kind. @p owner names the window an External button
 * opens, such as System Settings.
 */
QString describe(Kind kind, const QString &owner = {});
/**
 * Explains on @p button that it acts as @p kind does. @p detail, when given,
 * replaces the standard explanation, for buttons that act partly at once.
 */
void mark(QAbstractButton *button, Kind kind, const QString &owner = {}, const QString &detail = {});
/// System Settings, as the owner of an External button.
QString systemSettings();
/// KXmlGui's shortcuts window, as the owner of an External button.
QString shortcutsWindow();
}
