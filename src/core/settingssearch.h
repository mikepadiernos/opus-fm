// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>

/**
 * Searching Preferences by name and description. The dialog lists what can
 * be found, such as its pages, tabs, controls and notes; this decides which
 * match a search and in what order. Nothing here shows or opens a page.
 */
namespace SettingsSearch
{
/// Something Preferences can show for a search.
struct Entry {
    /// The page title, as the sidebar shows it.
    QString page;
    /// The tab title, or empty for the page itself or a page without tabs.
    QString tab;
    /// The title of the group or section around it, or empty.
    QString group;
    /// The name of the control, or the title of the page or tab the entry stands for; empty for a note.
    QString name;
    /// Its tooltip, What's This text, choices or, for a note, its text.
    QString description;

    bool operator==(const Entry &other) const = default;
};

/// An entry that matches a search, and how well.
struct Match {
    /// The entry's index in the list given to Index.
    int entry = -1;
    int score = 0;
    /// Whether a word matched the entry's own name or description, not only the group, tab or page around it.
    bool direct = false;

    bool operator==(const Match &other) const = default;
};

/// Entries prepared for searching repeatedly as a search is typed.
class Index
{
public:
    explicit Index(const QList<Entry> &entries = {});

    /**
     * The entries in which every word of @p query appears, ignoring case and
     * accents, best first. A word scores most at the start of a word of the
     * name, then anywhere in the name, then in the group, tab, page and
     * description, in that order; a name that starts with the whole query
     * scores more. Entries that score the same keep their order. An empty
     * query matches nothing.
     */
    QList<Match> search(const QString &query) const;

    qsizetype size() const;

private:
    struct Folded {
        QString page;
        QString tab;
        QString group;
        QString name;
        QString description;
    };
    QList<Folded> m_entries;
};
}
