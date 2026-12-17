// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "settingsimpact.h"

#include <QString>
#include <QVariantMap>

class KCoreConfigSkeleton;
class QWidget;

/**
 * Explains on the controls of Preferences which settings are defaults that
 * something else can take the place of, as SettingsScope describes, and which
 * the active workspace overrides now, and which take effect later or are
 * saved where other applications share them, as SettingsImpact describes,
 * and what settings whose effect isn't obvious do, as SettingsHelp describes.
 */
namespace SettingsScopeNotes
{
/**
 * Adds the contextual help of each setting of @p settings that has some to its
 * control under @p root, and sets the control's "settingsHelp" property to the
 * entry. Call it before the other notes, so the help comes first.
 */
void explainHelp(QWidget *root, const KCoreConfigSkeleton *settings);

/**
 * Adds the precedence of each setting of @p settings that has one to its
 * control under @p root, a widget named kcfg_ and the entry, and sets the
 * control's "settingsScope" property to the entry.
 */
void explain(QWidget *root, const KCoreConfigSkeleton *settings);

/**
 * Adds when each setting of @p settings with an impact takes effect, or where
 * it is saved, to its control under @p root, and sets the control's
 * "settingsImpact" property to the impact.
 */
void explainImpact(QWidget *root, const KCoreConfigSkeleton *settings);

/// Adds @p impact to @p widget, a control for a setting kept outside the settings.
void noteImpact(QWidget *widget, SettingsImpact::Impact impact);

/**
 * Says on the controls under @p root whose entries @p layer holds, and at the
 * top of their tabs, that the active workspace overrides them now and that
 * they show the saved default. @p workspace names the workspace; empty when
 * unknown. An empty @p layer removes what an earlier call added.
 */
void showActive(QWidget *root, const QVariantMap &layer, const QString &workspace);
}
