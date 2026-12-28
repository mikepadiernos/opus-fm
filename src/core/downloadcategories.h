// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>

/// Download categories by file type, which can also sort downloads into subfolders (M33).
namespace DownloadCategories
{
enum class Category {
    Video,
    Audio,
    Image,
    Document,
    Archive,
    Program,
    Torrent,
    Other,
};

QList<Category> all();
/// The category of a file, from the MIME type its name suggests.
Category categoryFor(const QString &fileName);
/// A stable identifier, for saving.
QString id(Category category);
Category fromId(const QString &id);
/// The localized name, which also names the category's subfolder.
QString name(Category category);
QString iconName(Category category);
}
