// SPDX-License-Identifier: GPL-3.0-or-later

#include "mediacolumns.h"

#include <KFileMetaData/PropertyInfo>

#include <array>

namespace
{
namespace Property = KFileMetaData::Property;

QString keyFor(Property::Property property)
{
    if (property == Property::PhotoGpsLatitude) {
        return QStringLiteral("meta:gpsLatitude");
    }
    if (property == Property::PhotoGpsLongitude) {
        return QStringLiteral("meta:gpsLongitude");
    }
    return QStringLiteral("meta:") + KFileMetaData::PropertyInfo(property).name();
}
}

const QList<MediaColumns::Column> &MediaColumns::columns()
{
    static const QList<Property::Property> properties{
        Property::Title,         Property::Artist,       Property::Album,       Property::AlbumArtist,      Property::Genre,
        Property::Composer,      Property::Conductor,    Property::Lyricist,    Property::Author,           Property::Publisher,
        Property::Copyright,     Property::Comment,      Property::Description, Property::Keywords,         Property::Language,
        Property::ReleaseYear,   Property::TrackNumber,  Property::DiscNumber,  Property::Duration,         Property::BitRate,
        Property::SampleRate,    Property::Channels,     Property::Width,       Property::Height,           Property::AspectRatio,
        Property::FrameRate,     Property::VideoCodec,   Property::AudioCodec,  Property::PhotoGpsLatitude, Property::PhotoGpsLongitude,
        Property::ImageDateTime, Property::CreationDate, Property::Lyrics,
    };
    static const QList<Column> result = [] {
        QList<Column> values;
        values.reserve(properties.size());
        for (const Property::Property property : properties) {
            values.append({keyFor(property), property});
        }
        return values;
    }();
    return result;
}

QStringList MediaColumns::defaults(FolderType type)
{
    QList<Property::Property> properties;
    switch (type) {
    case FolderType::Audio:
        properties = {Property::Artist, Property::Album, Property::TrackNumber, Property::Duration};
        break;
    case FolderType::Video:
        properties = {Property::Duration, Property::Width, Property::Height, Property::FrameRate};
        break;
    case FolderType::Image:
        properties = {Property::Width, Property::Height, Property::ImageDateTime};
        break;
    case FolderType::General:
        break;
    }
    QStringList result;
    for (const Property::Property property : properties) {
        result.append(keyFor(property));
    }
    return result;
}

MediaColumns::FolderType MediaColumns::classify(const QStringList &mimeTypes)
{
    if (mimeTypes.isEmpty()) {
        return FolderType::General;
    }
    std::array<qsizetype, 3> counts{};
    for (const QString &mime : mimeTypes) {
        if (mime.startsWith(QLatin1String("audio/"))) {
            ++counts[0];
        } else if (mime.startsWith(QLatin1String("video/"))) {
            ++counts[1];
        } else if (mime.startsWith(QLatin1String("image/"))) {
            ++counts[2];
        }
    }
    const std::array types{FolderType::Audio, FolderType::Video, FolderType::Image};
    for (size_t i = 0; i < counts.size(); ++i) {
        if (counts[i] * 5 >= mimeTypes.size() * 4) {
            return types[i];
        }
    }
    return FolderType::General;
}
