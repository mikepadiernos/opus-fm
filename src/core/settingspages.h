// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QList>
#include <QString>

#include <optional>

class KConfigGroup;

/**
 * Stable references to Preferences pages and their tabs, the pages a user
 * marks as favourites and the page shown last. They are session state, kept
 * apart from the settings, so marking a page or opening it never changes a
 * setting's value.
 */
namespace SettingsPages
{
/// The most favourite pages kept; more are ignored.
inline constexpr int MaxFavorites = 24;

/**
 * A page and one of its tabs, by keys that don't change with the language or
 * the order of the pages and tabs: the page's id and the tab's key, each of
 * lower-case letters, digits, dots and hyphens, starting with a letter
 * or digit.
 */
struct PageRef {
    QString page;
    QString tab;

    bool isValid() const;
    /// The reference as "page/tab", as it is stored.
    QString toString() const;
    /// The reference stored as @p text; none when it isn't one.
    static std::optional<PageRef> parse(const QString &text);

    bool operator==(const PageRef &other) const = default;
};

/// Whether @p key can be a page id or tab key.
bool isValidKey(const QString &key);

/// The group that keeps the favourites and the last page, in Plasma Opus's state.
KConfigGroup stateGroup();

/// The favourites stored in @p group, in order, without invalid or repeated ones.
QList<PageRef> favorites(const KConfigGroup &group);
/// Stores @p favorites in @p group, keeping the first MaxFavorites valid ones.
void setFavorites(KConfigGroup &group, const QList<PageRef> &favorites);
/// @p favorites with @p page added at the end, or removed when it is there.
QList<PageRef> toggled(const QList<PageRef> &favorites, const PageRef &page);
/// The favourites that are among @p known, in their order, so pages that don't exist aren't offered.
QList<PageRef> available(const QList<PageRef> &favorites, const QList<PageRef> &known);

/// The titles last seen for the favourites, by reference, so they can be listed without opening Preferences.
QHash<QString, QString> titles(const KConfigGroup &group);
/// Stores @p titles in @p group, for the stored favourites only.
void setTitles(KConfigGroup &group, const QHash<QString, QString> &titles);

/// The page shown when Preferences last closed; none when it wasn't stored or isn't valid.
std::optional<PageRef> lastPage(const KConfigGroup &group);
void setLastPage(KConfigGroup &group, const PageRef &page);
}
