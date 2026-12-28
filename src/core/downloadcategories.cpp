// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadcategories.h"

#include <KLocalizedString>

#include <QMimeDatabase>

using namespace Qt::StringLiterals;

namespace DownloadCategories
{
QList<Category> all()
{
    return {Category::Video, Category::Audio, Category::Image, Category::Document, Category::Archive, Category::Program, Category::Torrent, Category::Other};
}

Category categoryFor(const QString &fileName)
{
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(fileName, QMimeDatabase::MatchExtension);
    const auto is = [&mime](const QString &name) {
        return mime.inherits(name);
    };
    const QString type = mime.name();
    if (is(u"application/x-bittorrent"_s)) {
        return Category::Torrent;
    }
    if (type.startsWith("video/"_L1) || is(u"application/vnd.apple.mpegurl"_s) || is(u"application/dash+xml"_s)) {
        return Category::Video;
    }
    if (type.startsWith("audio/"_L1)) {
        return Category::Audio;
    }
    if (type.startsWith("image/"_L1) && !is(u"application/x-cd-image"_s)) {
        return Category::Image;
    }
    static const QStringList programs = {u"application/x-executable"_s,
                                         u"application/x-sharedlib"_s,
                                         u"application/vnd.appimage"_s,
                                         u"application/x-iso9660-appimage"_s,
                                         u"application/x-rpm"_s,
                                         u"application/vnd.debian.binary-package"_s,
                                         u"application/vnd.flatpak.ref"_s,
                                         u"application/vnd.flatpak"_s,
                                         u"application/x-msdownload"_s,
                                         u"application/x-ms-dos-executable"_s,
                                         u"application/x-msi"_s,
                                         u"application/x-cd-image"_s,
                                         u"application/vnd.efi.iso"_s,
                                         u"application/x-shellscript"_s};
    for (const QString &program : programs) {
        if (is(program)) {
            return Category::Program;
        }
    }
    static const QStringList archives = {u"application/zip"_s,
                                         u"application/x-tar"_s,
                                         u"application/x-compressed-tar"_s,
                                         u"application/x-bzip2-compressed-tar"_s,
                                         u"application/x-xz-compressed-tar"_s,
                                         u"application/x-zstd-compressed-tar"_s,
                                         u"application/x-7z-compressed"_s,
                                         u"application/vnd.rar"_s,
                                         u"application/x-rar"_s,
                                         u"application/gzip"_s,
                                         u"application/x-bzip2"_s,
                                         u"application/x-xz"_s,
                                         u"application/zstd"_s,
                                         u"application/x-lzma"_s};
    for (const QString &archive : archives) {
        if (is(archive)) {
            return Category::Archive;
        }
    }
    static const QStringList documents = {u"application/pdf"_s,
                                          u"application/epub+zip"_s,
                                          u"application/msword"_s,
                                          u"application/rtf"_s,
                                          u"application/vnd.oasis.opendocument.text"_s,
                                          u"application/vnd.oasis.opendocument.spreadsheet"_s,
                                          u"application/vnd.oasis.opendocument.presentation"_s,
                                          u"application/vnd.openxmlformats-officedocument.wordprocessingml.document"_s,
                                          u"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"_s,
                                          u"application/vnd.openxmlformats-officedocument.presentationml.presentation"_s,
                                          u"application/vnd.ms-excel"_s,
                                          u"application/vnd.ms-powerpoint"_s,
                                          u"text/plain"_s,
                                          u"text/markdown"_s,
                                          u"text/csv"_s};
    for (const QString &document : documents) {
        if (is(document)) {
            return Category::Document;
        }
    }
    return Category::Other;
}

QString id(Category category)
{
    switch (category) {
    case Category::Video:
        return u"video"_s;
    case Category::Audio:
        return u"audio"_s;
    case Category::Image:
        return u"image"_s;
    case Category::Document:
        return u"document"_s;
    case Category::Archive:
        return u"archive"_s;
    case Category::Program:
        return u"program"_s;
    case Category::Torrent:
        return u"torrent"_s;
    case Category::Other:
        break;
    }
    return u"other"_s;
}

Category fromId(const QString &value)
{
    for (const Category category : all()) {
        if (id(category) == value) {
            return category;
        }
    }
    return Category::Other;
}

QString name(Category category)
{
    switch (category) {
    case Category::Video:
        return i18nc("@item download category and folder name", "Videos");
    case Category::Audio:
        return i18nc("@item download category and folder name", "Music");
    case Category::Image:
        return i18nc("@item download category and folder name", "Pictures");
    case Category::Document:
        return i18nc("@item download category and folder name", "Documents");
    case Category::Archive:
        return i18nc("@item download category and folder name", "Archives");
    case Category::Program:
        return i18nc("@item download category and folder name", "Programs");
    case Category::Torrent:
        return i18nc("@item download category and folder name", "Torrents");
    case Category::Other:
        break;
    }
    return i18nc("@item download category and folder name", "Other");
}

QString iconName(Category category)
{
    switch (category) {
    case Category::Video:
        return u"video-x-generic"_s;
    case Category::Audio:
        return u"audio-x-generic"_s;
    case Category::Image:
        return u"image-x-generic"_s;
    case Category::Document:
        return u"x-office-document"_s;
    case Category::Archive:
        return u"package-x-generic"_s;
    case Category::Program:
        return u"application-x-executable"_s;
    case Category::Torrent:
        return u"application-x-bittorrent"_s;
    case Category::Other:
        break;
    }
    return u"unknown"_s;
}
}
