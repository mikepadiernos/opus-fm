// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

/**
 * AppImage update information (M35): where an AppImage says its newer
 * versions are published, and the zsync control files that describe them,
 * as the AppImage specification defines.
 */
namespace AppImageUpdate
{
struct UpdateInformation {
    enum class Transport {
        /// The AppImage has no update information.
        None,
        /// zsync|https://…/App-latest-x86_64.AppImage.zsync
        Zsync,
        /// gh-releases-zsync|owner|repository|release|asset pattern
        GitHubReleases,
        /// Another transport, such as pling-v1-zsync, which isn't supported.
        Unsupported,
    };
    Transport transport = Transport::None;
    /// The control file's address, for zsync.
    QUrl zsyncUrl;
    QString owner;
    QString repository;
    /// latest, latest-pre, latest-all or a release tag.
    QString release;
    /// The control file's asset name, with * and ? wildcards.
    QString pattern;
    /// The information as the AppImage stores it.
    QString text;
};

/// The control file of a newer version: its name, size, SHA-1 and address.
struct ZsyncHeader {
    QString fileName;
    qint64 length = -1;
    /// The new file's SHA-1, in lower-case hexadecimal.
    QByteArray sha1;
    /// The new file's address, resolved against the control file's.
    QUrl url;

    bool isValid() const
    {
        return url.isValid() && !url.isEmpty() && sha1.size() == 40;
    }
};

/// The update information stored in an AppImage: the .upd_info section of a type 2 AppImage, or the ISO 9660 field of a type 1.
QString readUpdateInformation(const QString &appImage);
UpdateInformation parseUpdateInformation(const QString &text);

/// The GitHub API address that describes the release the information names.
QUrl gitHubReleaseUrl(const UpdateInformation &information, const QUrl &api = QUrl(QStringLiteral("https://api.github.com")));
/**
 * The address of the control file in a GitHub API response: the asset whose
 * name matches the pattern, in the release itself or, for latest-pre and
 * latest-all, in the newest release that has one.
 */
QUrl zsyncUrlFromGitHub(const QByteArray &json, const UpdateInformation &information);

/// Reads the header of a zsync control file fetched from @p zsyncUrl.
ZsyncHeader parseZsyncHeader(const QByteArray &data, const QUrl &zsyncUrl);

/// The file's SHA-1 in lower-case hexadecimal, or an empty array when it can't be read.
QByteArray fileSha1(const QString &path);
}
