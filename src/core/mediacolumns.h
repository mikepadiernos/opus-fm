// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <KFileMetaData/Properties>

#include <QList>
#include <QStringList>

namespace MediaColumns
{
enum class FolderType {
    General,
    Audio,
    Video,
    Image
};

struct Column {
    QString key;
    KFileMetaData::Property::Property property;
};

/// Returns the supported embedded metadata columns in their stable order.
const QList<Column> &columns();
/// Returns the default metadata column keys for the folder type.
QStringList defaults(FolderType type);
/// Classifies a folder from the MIME types of its non-directory files.
FolderType classify(const QStringList &mimeTypes);
}
