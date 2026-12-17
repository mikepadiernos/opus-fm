// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>

#include <memory>

class KCoreConfigSkeleton;
class QWidget;

/**
 * Reads and writes the values shown by "kcfg_<Entry>" widgets the way
 * KConfigDialog does, for part of a dialog, such as the tab shown.
 */
class SettingsWidgetValues
{
public:
    explicit SettingsWidgetValues(KCoreConfigSkeleton *settings);
    ~SettingsWidgetValues();

    /// The widgets under @p scope that are bound to an entry of the settings.
    QList<QWidget *> bound(const QWidget *scope) const;
    /// Whether @p widget shows a value other than its entry's current one.
    bool isEdited(QWidget *widget) const;
    /// Shows the default value of @p widget's entry; nothing is saved.
    void showDefault(QWidget *widget) const;

private:
    class Access;
    KCoreConfigSkeleton *m_settings;
    std::unique_ptr<QWidget> m_owner;
    std::unique_ptr<Access> m_access;
};
