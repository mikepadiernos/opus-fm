// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <QUrl>

/**
 * Checks for the drop menu's Move into New Folder action (#740), which
 * creates a folder in the drop target and moves the dropped items into it.
 */
namespace NewFolderDrop
{
/**
 * The name the folder is created with: @p name without surrounding
 * whitespace.
 */
QString folderName(const QString &name);

/**
 * Why @p name cannot name the new folder, or an empty string when it can.
 * Empty names, "." and "..", and names containing a slash or a null
 * character are refused, after surrounding whitespace is removed.
 */
QString nameError(const QString &name);

/**
 * Whether @p sources can be moved into a new folder inside @p destination:
 * there is at least one source, and none of them is @p destination or a
 * folder that contains it.
 */
bool canMoveInto(const QList<QUrl> &sources, const QUrl &destination);

/// The URL of the folder named @p name, after folderName(), in @p destination.
QUrl folderUrl(const QUrl &destination, const QString &name);
}
