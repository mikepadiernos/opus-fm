// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include <functional>

class QObject;

/// Opening System Settings modules, such as kcm_filetypes, from Plasma Opus.
namespace SystemSettingsModule
{
/// Whether the System Settings module @p module is installed, as a QML or a QWidgets module.
bool isInstalled(const QString &module);

/**
 * Opens @p module in kcmshell6, or in System Settings when kcmshell6 is missing.
 * @param module the module's plugin id, such as kcm_filetypes
 * @param args passed to the module, as with kcmshell6 --args; empty for none
 * @param context while it exists, @p failed reports a launch that fails after starting
 * @param failed called with the error text of such a launch; may be empty
 * @returns an empty string when the launch started, otherwise why it could not
 */
QString open(const QString &module, const QString &args = {}, QObject *context = nullptr, const std::function<void(const QString &error)> &failed = {});
}
