// SPDX-License-Identifier: GPL-3.0-or-later

#include "columnpresets.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

namespace
{
bool validPreset(const ColumnPresets::Preset &preset, QSet<QString> &names)
{
    const QString name = preset.name.trimmed();
    const QString key = name.toCaseFolded();
    if (name.isEmpty() || name.size() > 100 || names.contains(key) || preset.header.isEmpty() || preset.header.size() > 65536) {
        return false;
    }
    for (QChar character : name) {
        if (!character.isPrint()) {
            return false;
        }
    }
    names.insert(key);
    return true;
}
}

QList<ColumnPresets::Preset> ColumnPresets::load(const KConfigGroup &group, QString *error)
{
    if (error) {
        error->clear();
    }
    const QByteArray json = group.readEntry("Presets", QByteArray());
    if (json.isEmpty()) {
        return {};
    }
    if (json.size() > 9000000) {
        if (error) {
            *error = i18nc("@info", "Saved column presets are too large to load.");
        }
        return {};
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    const QJsonObject root = document.object();
    const QJsonArray entries = root.value(QStringLiteral("presets")).toArray();
    bool valid = parseError.error == QJsonParseError::NoError && document.isObject() && root.value(QStringLiteral("version")) == 1
        && root.value(QStringLiteral("presets")).isArray() && entries.size() <= 100;
    QList<Preset> presets;
    QSet<QString> names;
    for (const QJsonValue &entry : entries) {
        const QJsonObject object = entry.toObject();
        const auto decoded =
            QByteArray::fromBase64Encoding(object.value(QStringLiteral("header")).toString().toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
        const Preset preset{object.value(QStringLiteral("name")).toString(), decoded.decoded, object.value(QStringLiteral("rating")).toBool()};
        if (!entry.isObject() || !object.value(QStringLiteral("name")).isString() || !object.value(QStringLiteral("header")).isString()
            || !object.value(QStringLiteral("rating")).isBool() || !decoded || !validPreset(preset, names)) {
            valid = false;
            break;
        }
        presets.append(preset);
    }
    if (!valid) {
        if (error) {
            *error = i18nc("@info", "Saved column presets are invalid and could not be loaded.");
        }
        return {};
    }
    return presets;
}

bool ColumnPresets::save(KConfigGroup group, const QList<Preset> &presets, QString *error)
{
    if (error) {
        error->clear();
    }
    QString existingError;
    load(group, &existingError);
    if (!existingError.isEmpty()) {
        if (error) {
            *error = existingError;
        }
        return false;
    }
    QSet<QString> names;
    QJsonArray entries;
    if (presets.size() <= 100) {
        for (const Preset &preset : presets) {
            if (!validPreset(preset, names)) {
                break;
            }
            entries.append(QJsonObject{{QStringLiteral("name"), preset.name.trimmed()},
                                       {QStringLiteral("header"), QString::fromLatin1(preset.header.toBase64())},
                                       {QStringLiteral("rating"), preset.rating}});
        }
    }
    if (entries.size() != presets.size()) {
        if (error) {
            *error = i18nc("@info", "Column preset names must be unique and each preset must have a valid layout.");
        }
        return false;
    }
    const QByteArray previous = group.readEntry("Presets", QByteArray());
    const QJsonObject root{{QStringLiteral("version"), 1}, {QStringLiteral("presets"), entries}};
    group.writeEntry("Presets", QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!group.syncNow()) {
        group.writeEntry("Presets", previous);
        if (error) {
            *error = i18nc("@info", "Could not save column presets to configuration.");
        }
        return false;
    }
    return true;
}
