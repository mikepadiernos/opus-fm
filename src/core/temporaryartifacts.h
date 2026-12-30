// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

/**
 * Names of the temporary files and folders that Plasma Opus stages content in,
 * such as mail attachments and previews of remote files.
 *
 * Every artifact lives in the system's temporary folder and starts with
 * "opus-file-manager-" and its purpose, so it can be told apart from other
 * applications' files and is never reported as recently used. The lifecycle
 * policy is the same for each:
 *
 * - Create it with QTemporaryDir or QTemporaryFile from one of these
 *   templates, and report an error if it is not valid or does not open.
 * - The object that needs the content owns it and removes it when it is
 *   destroyed, which QTemporaryDir and QTemporaryFile do by default. Share the
 *   ownership when an asynchronous job still writes to it.
 * - Cancelling or failing an operation drops the owner, which removes what it
 *   staged; nothing is left for a later cleanup.
 */
namespace TemporaryArtifacts
{
/// The QTemporaryDir template of a folder for @p purpose, such as "mail".
QString folderTemplate(const QString &purpose);

/**
 * The QTemporaryFile template of a file for @p purpose with @p suffix, which
 * viewers that go by the extension need. A suffix that isn't 1 to 12 letters
 * and digits is replaced by "tmp".
 */
QString fileTemplate(const QString &purpose, const QString &suffix);
}
