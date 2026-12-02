// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QUrl>

/**
 * Checks of values typed into Preferences, so a field can say what's wrong
 * beside it before the value is applied.
 */
namespace SettingsValidation
{
struct Problem {
    enum class Severity {
        None,
        /// Shown beside the field; the value can still be applied.
        Warning,
        /// Shown beside the field; Apply and OK stay disabled until it's corrected.
        Error,
    };
    Severity severity = Severity::None;
    QString message;

    bool isError() const
    {
        return severity == Severity::Error;
    }
    explicit operator bool() const
    {
        return severity != Severity::None;
    }
};

Problem error(const QString &message);
Problem warning(const QString &message);

/// A custom Qt date format; empty uses the default. It must show part of the date.
Problem dateFormat(const QString &format);
/// A custom Qt time format; empty uses the default. It must show part of the time.
Problem timeFormat(const QString &format);
/// Text appended to a file name; empty uses the default.
Problem fileNameSuffix(const QString &suffix);
/// A file name, without a folder.
Problem fileName(const QString &name);

struct FolderRules {
    /// Whether an empty value is valid, for example to use a default folder.
    bool emptyAllowed = false;
    /// Whether a missing folder is created when it's first needed.
    bool createdWhenNeeded = false;
};
/// A folder; only local folders are checked for existence.
Problem folder(const QUrl &url, FolderRules rules = {});
/// A local folder typed as a path.
Problem folderPath(const QString &path, FolderRules rules = {});
}
