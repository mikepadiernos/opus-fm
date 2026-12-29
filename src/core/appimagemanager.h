// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

/// Where integrated AppImages are kept, and moving them there (M35), as AppImageLauncher does.
namespace AppImageManager
{
/// Applications in the home folder, where AppImageLauncher keeps AppImages too.
QString defaultFolder();
/// The AppImages folder from Settings::appImageFolder(), or the default.
QString folder();

/**
 * Where integrating moves @p appImage: a free name in @p folder, or an empty
 * string when it is already there.
 */
QString integrationTarget(const QString &appImage, const QString &folder);

/// Adds the execute permission for the owner; returns an error message or an empty string.
QString makeExecutable(const QString &path);

/// Moves @p from to @p to, also across file systems; returns an error message or an empty string.
QString move(const QString &from, const QString &to);
}
