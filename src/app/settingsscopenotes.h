// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QVariantMap>

class KCoreConfigSkeleton;
class QWidget;

/**
 * Explains on the controls of Preferences which settings are defaults that
 * something else can take the place of, as SettingsScope describes, and which
 * the active workspace overrides now.
 */
namespace SettingsScopeNotes
{
/**
 * Adds the precedence of each setting of @p settings that has one to its
 * control under @p root, a widget named kcfg_ and the entry, and sets the
 * control's "settingsScope" property to the entry.
 */
void explain(QWidget *root, const KCoreConfigSkeleton *settings);

/**
 * Says on the controls under @p root whose entries @p layer holds, and at the
 * top of their tabs, that the active workspace overrides them now and that
 * they show the saved default. @p workspace names the workspace; empty when
 * unknown. An empty @p layer removes what an earlier call added.
 */
void showActive(QWidget *root, const QVariantMap &layer, const QString &workspace);
}
