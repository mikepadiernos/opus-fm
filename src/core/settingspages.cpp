// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingspages.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QRegularExpression>
#include <QStringList>

namespace
{
const char *const FavoritesKey = "Favorites";
const char *const TitlesKey = "FavoriteTitles";
const char *const LastPageKey = "LastPage";
constexpr qsizetype MaxKeyLength = 64;
constexpr qsizetype MaxTitleLength = 200;
}

namespace SettingsPages
{
bool isValidKey(const QString &key)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9.-]*$"));
    return key.size() <= MaxKeyLength && pattern.match(key).hasMatch();
}

bool PageRef::isValid() const
{
    return isValidKey(page) && isValidKey(tab);
}

QString PageRef::toString() const
{
    return page + QLatin1Char('/') + tab;
}

std::optional<PageRef> PageRef::parse(const QString &text)
{
    const QStringList parts = text.split(QLatin1Char('/'));
    if (parts.size() != 2) {
        return std::nullopt;
    }
    const PageRef ref{parts.at(0), parts.at(1)};
    if (!ref.isValid()) {
        return std::nullopt;
    }
    return ref;
}

KConfigGroup stateGroup()
{
    return KSharedConfig::openStateConfig()->group(QStringLiteral("PreferencesPages"));
}

QList<PageRef> favorites(const KConfigGroup &group)
{
    QList<PageRef> result;
    const QStringList stored = group.readEntry(FavoritesKey, QStringList());
    for (const QString &text : stored) {
        const std::optional<PageRef> ref = PageRef::parse(text);
        if (ref && !result.contains(*ref)) {
            result.append(*ref);
            if (result.size() == MaxFavorites) {
                break;
            }
        }
    }
    return result;
}

void setFavorites(KConfigGroup &group, const QList<PageRef> &favorites)
{
    QStringList stored;
    for (const PageRef &ref : favorites) {
        if (ref.isValid() && !stored.contains(ref.toString())) {
            stored.append(ref.toString());
            if (stored.size() == MaxFavorites) {
                break;
            }
        }
    }
    if (stored.isEmpty()) {
        group.deleteEntry(FavoritesKey);
    } else {
        group.writeEntry(FavoritesKey, stored);
    }
    // Titles of pages that are no longer favourites aren't needed.
    setTitles(group, titles(group));
}

QList<PageRef> toggled(const QList<PageRef> &favorites, const PageRef &page)
{
    QList<PageRef> result = favorites;
    if (!result.removeAll(page) && page.isValid()) {
        result.append(page);
    }
    return result;
}

QList<PageRef> available(const QList<PageRef> &favorites, const QList<PageRef> &known)
{
    QList<PageRef> result;
    for (const PageRef &ref : favorites) {
        if (known.contains(ref)) {
            result.append(ref);
        }
    }
    return result;
}

QHash<QString, QString> titles(const KConfigGroup &group)
{
    QHash<QString, QString> result;
    const KConfigGroup stored = group.group(QLatin1String(TitlesKey));
    const QStringList keys = stored.keyList();
    for (const QString &key : keys) {
        const QString title = stored.readEntry(key, QString()).trimmed();
        if (PageRef::parse(key) && !title.isEmpty() && title.size() <= MaxTitleLength) {
            result.insert(key, title);
        }
    }
    return result;
}

void setTitles(KConfigGroup &group, const QHash<QString, QString> &titles)
{
    QStringList kept;
    for (const PageRef &ref : favorites(group)) {
        kept.append(ref.toString());
    }
    KConfigGroup stored = group.group(QLatin1String(TitlesKey));
    stored.deleteGroup();
    for (auto it = titles.cbegin(); it != titles.cend(); ++it) {
        const QString title = it.value().trimmed();
        if (kept.contains(it.key()) && !title.isEmpty() && title.size() <= MaxTitleLength) {
            stored.writeEntry(it.key(), title);
        }
    }
}

std::optional<PageRef> lastPage(const KConfigGroup &group)
{
    return PageRef::parse(group.readEntry(LastPageKey, QString()));
}

void setLastPage(KConfigGroup &group, const PageRef &page)
{
    if (page.isValid()) {
        group.writeEntry(LastPageKey, page.toString());
    } else {
        group.deleteEntry(LastPageKey);
    }
}
}
