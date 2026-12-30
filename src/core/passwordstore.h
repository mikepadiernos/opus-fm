// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

/**
 * Reading a pass (https://www.passwordstore.org/) password store (M37): its
 * folder, entries and the text of a decrypted entry. Entries are decrypted
 * and written by the pass program through PassClient, so the store stays
 * compatible with pass and its Git history.
 */
namespace PasswordStore
{
/// The suffix of an entry's encrypted file.
inline constexpr QLatin1StringView suffix{".gpg"};

/// The folder pass uses: PASSWORD_STORE_DIR, or .password-store in the home folder.
QString defaultDirectory();
/// The configured store folder (M38), or defaultDirectory() when none is set.
QString directory();
/// Whether @p directory holds a store, which pass marks with a .gpg-id file.
bool isInitialized(const QString &directory);

/// The entries in @p directory, as sorted paths relative to it without the suffix. Hidden folders, such as .git, are skipped.
QStringList entries(const QString &directory);
/// The folders in @p directory that hold entries or other folders, as sorted relative paths.
QStringList folders(const QString &directory);

/// The entry that @p path, an encrypted file inside @p directory, holds; an empty string for other files.
QString entryForFile(const QString &directory, const QString &path);
/// The folder of the store that @p path names, relative to @p directory and empty for the store itself, or nullopt outside it.
std::optional<QString> folderForPath(const QString &directory, const QString &path);
/// Whether @p path is @p directory or inside it, after resolving symbolic links.
bool contains(const QString &directory, const QString &path);

/// Whether @p name can name an entry or folder: relative, without empty, "." or ".." parts, hidden parts or a leading dash.
bool isValidName(const QString &name);
/// @p name with surrounding white space and slashes removed.
QString normalizedName(const QString &name);

struct Field {
    QString name;
    QString value;
    bool operator==(const Field &other) const = default;
};

/// A decrypted entry, laid out as pass expects: the password on the first line, anything else below it.
struct Entry {
    QString password;
    /// Lines of the form "name: value", such as login: or url:, except otpauth:// addresses.
    QList<Field> fields;
    /// The first otpauth:// address, for one-time passwords.
    QString otpUri;
    /// Every line after the password, as written.
    QString extra;
    /// The lines after the password that are neither fields nor otpauth:// addresses.
    QString notes;
    bool operator==(const Entry &other) const = default;
};

Entry parse(const QString &text);
/// The text pass stores for @p password and @p extra lines, ending with a newline.
QString compose(const QString &password, const QString &extra);

/// The range and default of generated password lengths (M38).
inline constexpr int minimumLength = 8;
inline constexpr int maximumLength = 128;
inline constexpr int defaultLength = 25;
/// The symbols generated passwords may contain.
inline constexpr QLatin1StringView symbols{"!#$%&()*+,-./:;<=>?@[]^_{|}~"};

/**
 * A random password from the system's secure random generator, with at least
 * one lower-case letter, upper-case letter, digit and, when @p withSymbols,
 * symbol. @p length is limited to the allowed range.
 */
QString generate(int length, bool withSymbols);
}
