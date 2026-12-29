// SPDX-License-Identifier: GPL-3.0-or-later

#include "passwordstore.h"

#include "settings.h"

#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
QString canonical(const QString &path)
{
    const QString resolved = QFileInfo(path).canonicalFilePath();
    return resolved.isEmpty() ? QDir::cleanPath(QFileInfo(path).absoluteFilePath()) : resolved;
}

/// @p path relative to @p directory, both canonical, or nullopt when it is outside.
std::optional<QString> relativeTo(const QString &directory, const QString &path)
{
    const QString root = canonical(directory);
    const QString target = canonical(path);
    if (target == root) {
        return QString();
    }
    const QString prefix = root.endsWith(u'/') ? root : root + u'/';
    if (!target.startsWith(prefix)) {
        return std::nullopt;
    }
    return target.mid(prefix.size());
}

bool hasHiddenPart(const QString &relative)
{
    const QStringList parts = relative.split(u'/', Qt::SkipEmptyParts);
    return std::any_of(parts.cbegin(), parts.cend(), [](const QString &part) {
        return part.startsWith(u'.');
    });
}

void collect(const QString &root, const QString &folder, QStringList *entries, QStringList *folders, QSet<QString> &visited)
{
    if (visited.contains(canonical(folder))) {
        return;
    }
    visited.insert(canonical(folder));
    const QFileInfoList items = QDir(folder).entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &item : items) {
        const QString relative = QDir(root).relativeFilePath(item.absoluteFilePath());
        if (item.isDir()) {
            if (folders) {
                folders->append(relative);
            }
            collect(root, item.absoluteFilePath(), entries, folders, visited);
        } else if (entries && item.fileName().endsWith(PasswordStore::suffix) && item.fileName().size() > PasswordStore::suffix.size()) {
            entries->append(relative.chopped(PasswordStore::suffix.size()));
        }
    }
}
}

namespace PasswordStore
{
QString defaultDirectory()
{
    const QString configured = qEnvironmentVariable("PASSWORD_STORE_DIR");
    if (!configured.isEmpty()) {
        return QDir::cleanPath(QDir::home().absoluteFilePath(configured));
    }
    return QDir::home().filePath(u".password-store"_s);
}

QString directory()
{
    const QUrl configured = Settings::passwordStoreFolder();
    return configured.isLocalFile() && QDir::isAbsolutePath(configured.toLocalFile()) ? QDir::cleanPath(configured.toLocalFile()) : defaultDirectory();
}

bool isInitialized(const QString &directory)
{
    return QFileInfo(QDir(directory).filePath(u".gpg-id"_s)).isFile();
}

QStringList entries(const QString &directory)
{
    QStringList result;
    QSet<QString> visited;
    if (QFileInfo(directory).isDir()) {
        collect(directory, directory, &result, nullptr, visited);
    }
    std::sort(result.begin(), result.end());
    return result;
}

QStringList folders(const QString &directory)
{
    QStringList result;
    QSet<QString> visited;
    if (QFileInfo(directory).isDir()) {
        collect(directory, directory, nullptr, &result, visited);
    }
    std::sort(result.begin(), result.end());
    return result;
}

QString entryForFile(const QString &directory, const QString &path)
{
    if (!path.endsWith(suffix) || !QFileInfo(path).isFile()) {
        return {};
    }
    const std::optional<QString> relative = relativeTo(directory, path);
    if (!relative || relative->isEmpty() || hasHiddenPart(*relative)) {
        return {};
    }
    return relative->chopped(suffix.size());
}

std::optional<QString> folderForPath(const QString &directory, const QString &path)
{
    if (!QFileInfo(path).isDir()) {
        return std::nullopt;
    }
    const std::optional<QString> relative = relativeTo(directory, path);
    if (!relative || hasHiddenPart(*relative)) {
        return std::nullopt;
    }
    return relative;
}

bool contains(const QString &directory, const QString &path)
{
    return relativeTo(directory, path).has_value();
}

QString normalizedName(const QString &name)
{
    QString result = name.trimmed();
    while (result.startsWith(u'/')) {
        result.remove(0, 1);
    }
    while (result.endsWith(u'/')) {
        result.chop(1);
    }
    return result;
}

bool isValidName(const QString &name)
{
    if (name.isEmpty() || name.startsWith(u'-') || name.startsWith(u'/') || name.endsWith(u'/')) {
        return false;
    }
    for (const QChar character : name) {
        if (character.category() == QChar::Other_Control) {
            return false;
        }
    }
    const QStringList parts = name.split(u'/');
    return std::none_of(parts.cbegin(), parts.cend(), [](const QString &part) {
        return part.trimmed().isEmpty() || part.startsWith(u'.');
    });
}

Entry parse(const QString &text)
{
    static const QRegularExpression fieldLine(u"^\\s*([^:\\s][^:]{0,63}?)\\s*:\\s?(.*)$"_s);
    Entry entry;
    QStringList lines = text.split(u'\n');
    for (QString &line : lines) {
        if (line.endsWith(u'\r')) {
            line.chop(1);
        }
    }
    entry.password = lines.value(0);
    lines.removeFirst();
    while (!lines.isEmpty() && lines.constLast().isEmpty()) {
        lines.removeLast();
    }
    entry.extra = lines.join(u'\n');
    QStringList notes;
    for (const QString &line : std::as_const(lines)) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(u"otpauth://"_s, Qt::CaseInsensitive)) {
            if (entry.otpUri.isEmpty()) {
                entry.otpUri = trimmed;
            }
            continue;
        }
        const QRegularExpressionMatch match = fieldLine.match(line);
        // "https://…" is an address, not a field named https.
        if (match.hasMatch() && !match.captured(2).startsWith(u"//"_s)) {
            entry.fields.append({match.captured(1).trimmed(), match.captured(2).trimmed()});
        } else {
            notes.append(line);
        }
    }
    while (!notes.isEmpty() && notes.constFirst().trimmed().isEmpty()) {
        notes.removeFirst();
    }
    entry.notes = notes.join(u'\n').trimmed().isEmpty() ? QString() : notes.join(u'\n');
    return entry;
}

QString compose(const QString &password, const QString &extra)
{
    QString text = password + u'\n';
    QString rest = extra;
    while (rest.endsWith(u'\n')) {
        rest.chop(1);
    }
    if (!rest.isEmpty()) {
        text += rest + u'\n';
    }
    return text;
}

QString generate(int length, bool withSymbols)
{
    static const QString lower = u"abcdefghijklmnopqrstuvwxyz"_s;
    static const QString upper = u"ABCDEFGHIJKLMNOPQRSTUVWXYZ"_s;
    static const QString digits = u"0123456789"_s;
    QStringList classes{lower, upper, digits};
    if (withSymbols) {
        classes.append(QString(symbols));
    }
    const int size = std::clamp(length, minimumLength, maximumLength);
    QRandomGenerator *random = QRandomGenerator::system();
    const QString all = classes.join(QString());
    QString password;
    password.reserve(size);
    for (const QString &characters : std::as_const(classes)) {
        password.append(characters.at(random->bounded(characters.size())));
    }
    while (password.size() < size) {
        password.append(all.at(random->bounded(all.size())));
    }
    for (qsizetype i = password.size() - 1; i > 0; --i) {
        std::swap(password[i], password[random->bounded(i + 1)]);
    }
    return password;
}
}
