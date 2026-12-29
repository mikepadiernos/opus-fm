// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimageupdate.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QtEndian>

using namespace Qt::StringLiterals;

namespace
{
/// Type 1 AppImages keep the information in the ISO 9660 application use field.
constexpr qint64 Type1Offset = 33651;
constexpr qint64 Type1Length = 512;
/// Larger sections aren't update information.
constexpr quint64 MaximumSection = 64 * 1024;

quint64 number(const QByteArray &data, qsizetype offset, int size, bool bigEndian)
{
    if (offset < 0 || offset + size > data.size()) {
        return 0;
    }
    const auto *bytes = reinterpret_cast<const uchar *>(data.constData() + offset);
    switch (size) {
    case 2:
        return bigEndian ? qFromBigEndian<quint16>(bytes) : qFromLittleEndian<quint16>(bytes);
    case 4:
        return bigEndian ? qFromBigEndian<quint32>(bytes) : qFromLittleEndian<quint32>(bytes);
    default:
        return bigEndian ? qFromBigEndian<quint64>(bytes) : qFromLittleEndian<quint64>(bytes);
    }
}

QByteArray readAt(QFile &file, quint64 offset, quint64 size)
{
    if (offset > quint64(file.size()) || size > quint64(file.size()) - offset || !file.seek(qint64(offset))) {
        return {};
    }
    return file.read(qint64(size));
}

QString textUntilNul(const QByteArray &data)
{
    const qsizetype end = data.indexOf('\0');
    return QString::fromUtf8(end < 0 ? data : data.left(end)).trimmed();
}

/// The contents of the ELF section named @p name, or an empty array.
QByteArray elfSection(QFile &file, const QByteArray &name)
{
    const QByteArray header = readAt(file, 0, 64);
    if (header.size() < 52
        || !header.startsWith("\x7f"
                              "ELF")) {
        return {};
    }
    const bool is64 = header.at(4) == 2;
    const bool bigEndian = header.at(5) == 2;
    const quint64 sectionOffset = is64 ? number(header, 0x28, 8, bigEndian) : number(header, 0x20, 4, bigEndian);
    const quint64 entrySize = number(header, is64 ? 0x3A : 0x2E, 2, bigEndian);
    const quint64 count = number(header, is64 ? 0x3C : 0x30, 2, bigEndian);
    const quint64 namesIndex = number(header, is64 ? 0x3E : 0x32, 2, bigEndian);
    if (entrySize < (is64 ? 64u : 40u) || count == 0 || count > 4096 || namesIndex >= count) {
        return {};
    }
    const QByteArray sections = readAt(file, sectionOffset, entrySize * count);
    if (quint64(sections.size()) != entrySize * count) {
        return {};
    }
    const auto offsetOf = [&](quint64 index) {
        return is64 ? number(sections, qsizetype(index * entrySize + 24), 8, bigEndian) : number(sections, qsizetype(index * entrySize + 16), 4, bigEndian);
    };
    const auto sizeOf = [&](quint64 index) {
        return is64 ? number(sections, qsizetype(index * entrySize + 32), 8, bigEndian) : number(sections, qsizetype(index * entrySize + 20), 4, bigEndian);
    };
    const quint64 namesSize = sizeOf(namesIndex);
    if (namesSize > 1024 * 1024) {
        return {};
    }
    const QByteArray names = readAt(file, offsetOf(namesIndex), namesSize);
    for (quint64 index = 0; index < count; ++index) {
        const quint64 nameOffset = number(sections, qsizetype(index * entrySize), 4, bigEndian);
        if (nameOffset >= quint64(names.size())) {
            continue;
        }
        const qsizetype end = names.indexOf('\0', qsizetype(nameOffset));
        if (names.mid(qsizetype(nameOffset), end < 0 ? -1 : end - qsizetype(nameOffset)) == name) {
            const quint64 size = sizeOf(index);
            return size > MaximumSection ? QByteArray() : readAt(file, offsetOf(index), size);
        }
    }
    return {};
}

bool matches(const QString &name, const QString &pattern)
{
    const QRegularExpression expression(QRegularExpression::wildcardToRegularExpression(pattern, QRegularExpression::NonPathWildcardConversion));
    return expression.match(name).hasMatch();
}

QUrl assetIn(const QJsonObject &release, const QString &pattern)
{
    const QJsonArray assets = release.value("assets"_L1).toArray();
    for (const QJsonValue &asset : assets) {
        const QJsonObject object = asset.toObject();
        if (matches(object.value("name"_L1).toString(), pattern)) {
            const QUrl url(object.value("browser_download_url"_L1).toString(), QUrl::StrictMode);
            if (url.isValid() && url.scheme() == "https"_L1) {
                return url;
            }
        }
    }
    return {};
}
}

namespace AppImageUpdate
{
QString readUpdateInformation(const QString &appImage)
{
    QFile file(appImage);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray header = readAt(file, 0, 11);
    if (header.size() == 11 && header.at(8) == 'A' && header.at(9) == 'I' && header.at(10) == 1) {
        return textUntilNul(readAt(file, Type1Offset, Type1Length));
    }
    return textUntilNul(elfSection(file, ".upd_info"));
}

UpdateInformation parseUpdateInformation(const QString &text)
{
    UpdateInformation information;
    information.text = text.trimmed();
    if (information.text.isEmpty()) {
        return information;
    }
    const QStringList fields = information.text.split(u'|');
    const QString transport = fields.first();
    if (transport == "zsync"_L1 && fields.size() == 2) {
        const QUrl url(fields.at(1), QUrl::StrictMode);
        if (url.isValid() && (url.scheme() == "https"_L1 || url.scheme() == "http"_L1) && !url.host().isEmpty()) {
            information.transport = UpdateInformation::Transport::Zsync;
            information.zsyncUrl = url;
            return information;
        }
    } else if (transport == "gh-releases-zsync"_L1 && fields.size() == 5) {
        static const QRegularExpression name(u"^[A-Za-z0-9_.-]+$"_s);
        if (name.match(fields.at(1)).hasMatch() && name.match(fields.at(2)).hasMatch() && !fields.at(3).isEmpty() && !fields.at(4).isEmpty()
            && !fields.at(3).contains(u'/')) {
            information.transport = UpdateInformation::Transport::GitHubReleases;
            information.owner = fields.at(1);
            information.repository = fields.at(2);
            information.release = fields.at(3);
            information.pattern = fields.at(4);
            return information;
        }
    }
    information.transport = UpdateInformation::Transport::Unsupported;
    return information;
}

QUrl gitHubReleaseUrl(const UpdateInformation &information, const QUrl &api)
{
    if (information.transport != UpdateInformation::Transport::GitHubReleases) {
        return {};
    }
    QUrl url = api;
    QString path = url.path();
    if (path.endsWith(u'/')) {
        path.chop(1);
    }
    path += u"/repos/"_s + information.owner + u'/' + information.repository + u"/releases"_s;
    if (information.release == "latest"_L1) {
        path += u"/latest"_s;
    } else if (information.release != "latest-pre"_L1 && information.release != "latest-all"_L1) {
        path += u"/tags/"_s + information.release;
    }
    url.setPath(path);
    return url;
}

QUrl zsyncUrlFromGitHub(const QByteArray &json, const UpdateInformation &information)
{
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (document.isObject()) {
        return assetIn(document.object(), information.pattern);
    }
    const QJsonArray releases = document.array();
    for (const QJsonValue &value : releases) {
        const QJsonObject release = value.toObject();
        if (release.value("draft"_L1).toBool()) {
            continue;
        }
        if (information.release == "latest-pre"_L1 && !release.value("prerelease"_L1).toBool()) {
            continue;
        }
        if (const QUrl url = assetIn(release, information.pattern); url.isValid()) {
            return url;
        }
    }
    return {};
}

ZsyncHeader parseZsyncHeader(const QByteArray &data, const QUrl &zsyncUrl)
{
    ZsyncHeader header;
    const qsizetype end = data.indexOf("\n\n");
    const QByteArray text = end < 0 ? data.left(8192) : data.left(end);
    const QList<QByteArray> lines = text.split('\n');
    for (const QByteArray &line : lines) {
        const qsizetype colon = line.indexOf(':');
        if (colon <= 0) {
            continue;
        }
        const QByteArray key = line.left(colon).trimmed();
        const QString value = QString::fromUtf8(line.mid(colon + 1)).trimmed();
        if (key == "Filename") {
            header.fileName = value.section(u'/', -1);
        } else if (key == "Length") {
            bool ok = false;
            const qint64 length = value.toLongLong(&ok);
            header.length = ok && length >= 0 ? length : -1;
        } else if (key == "SHA-1") {
            const QByteArray sha1 = value.toLatin1().toLower();
            static const QRegularExpression hex(u"^[0-9a-f]{40}$"_s);
            if (hex.match(QString::fromLatin1(sha1)).hasMatch()) {
                header.sha1 = sha1;
            }
        } else if (key == "URL" && !header.url.isValid()) {
            const QUrl url = zsyncUrl.resolved(QUrl(value));
            if (url.scheme() == "https"_L1 || url.scheme() == "http"_L1) {
                header.url = url;
            }
        }
    }
    return header;
}

QByteArray fileSha1(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha1);
    if (!hash.addData(&file)) {
        return {};
    }
    return hash.result().toHex();
}
}
