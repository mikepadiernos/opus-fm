// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QUrl>

/// Browsing archive files as folders through KIO's archive workers.
namespace Archives
{
enum class TestResult {
    Passed,
    PasswordRequired,
    Failed,
};

/**
 * The URL that lists an archive's contents, such as zip:/home/me/a.zip/.
 * @param file the archive file
 * @param mimeType the file's MIME type
 * @returns an empty URL when no KIO worker handles the MIME type or the
 *          file is not local
 */
QUrl browseUrl(const QUrl &file, const QString &mimeType);

/// How a local file of a MIME type can be browsed as a folder.
enum class BrowseKind {
    None, ///< Not browsable.
    Archive, ///< A KIO archive worker lists it.
    SingleCompressed, ///< Listed as a folder holding its one decompressed file.
};

/**
 * How a local file of @p mimeType is browsed. It depends only on the type, so
 * callers checking many files can look each type up once: browseUrl() is valid
 * for a local file unless this is None, and isSingleCompressed() holds when it
 * is SingleCompressed.
 */
BrowseKind browseKind(const QString &mimeType);

/**
 * Whether @p file is a local single compressed file, such as dump.sql.gz,
 * that no archive worker handles. browseUrl() lists it as a folder holding one
 * file, and it extracts to that one file rather than to a folder.
 */
bool isSingleCompressed(const QUrl &file, const QString &mimeType);

/**
 * The archive's file name without its archive extension, used to name the
 * folder it is extracted to.
 * @param fileName such as photos.tar.gz
 * @returns such as photos; @p fileName when it has no known extension
 */
QString baseName(const QString &fileName);

/**
 * Reads every file in a local archive to check that the archive can be
 * decompressed. ZIP and 7z archives may prompt for a password and are retried
 * when @p password is supplied.
 */
TestResult testIntegrity(const QString &fileName, const QString &password, QString *error = nullptr);

/**
 * Extracts an encrypted local archive into a new local directory. Existing
 * destinations, unsafe paths and archive links are rejected; when extraction
 * fails, the directory it created is removed.
 */
QString extractProtected(const QString &fileName, const QString &destination, const QString &password);
}
