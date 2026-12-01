// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KConfigGroup>

#include <QString>

/**
 * Saved state for items on the main and pane toolbars (#492).
 *
 * Each toolbar keeps its own icon, label and button style for an item. The
 * main toolbar uses the shared "Entries" group of earlier versions; a pane
 * toolbar has its own group and falls back, key by key, to the shared entry,
 * so choices made before toolbars were kept apart still apply.
 *
 * Custom items, the saved commands and scripts a user adds to a toolbar, keep
 * their place when their command is missing, and remember their label so an
 * unavailable item can still be named.
 */
namespace ToolbarItems
{
struct Appearance {
    /// A theme icon name; empty for the action's own icon.
    QString iconName;
    /// The button label; empty for the action's own icon text.
    QString label;
    /// A Qt::ToolButtonStyle; -1 for the toolbar's style.
    int buttonStyle = -1;
};

/// Whether an item is a custom item, kept on its toolbar while unavailable.
bool isCustomItem(const QString &name);

/**
 * Reads an item's appearance.
 * @param own the item's entry for its toolbar
 * @param shared the shared entry used when @p own has no value for a key;
 *        the same group as @p own for the main toolbar
 */
Appearance appearance(const KConfigGroup &own, const KConfigGroup &shared);

/// Sets or, with an empty name, resets the item's icon on its toolbar.
void setIconName(KConfigGroup own, const QString &iconName);
/// Sets or, with an empty label, resets the item's label on its toolbar.
void setLabel(KConfigGroup own, const QString &label);
/// Sets or, with -1, resets the item's button style on its toolbar.
void setButtonStyle(KConfigGroup own, int style);

/// Remembers a custom item's label in the toolbar customization group.
void rememberLabel(KConfigGroup customization, const QString &name, const QString &label);
/// The remembered label of a custom item, or an empty string.
QString rememberedLabel(const KConfigGroup &customization, const QString &name);
}
