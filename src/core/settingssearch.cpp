// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingssearch.h"
#include "textmatch.h"

#include <algorithm>

namespace
{
// How much a word of the search scores in each place, from the strongest.
constexpr int NameWordStart = 12;
constexpr int NameAnywhere = 8;
constexpr int InGroup = 5;
constexpr int InTab = 4;
constexpr int InPage = 3;
constexpr int DescriptionWordStart = 2;
constexpr int DescriptionAnywhere = 1;
// A name that starts with the whole search.
constexpr int NamePrefix = 6;
// For each word of a search of several words found together, in order, in the name or description: a phrase someone
// remembers should beat the same words scattered over a long note and its group.
constexpr int PhrasePerWord = 12;

// Whether term starts a word of text somewhere, rather than only continuing one.
bool startsWord(const QString &text, const QString &term)
{
    for (qsizetype at = text.indexOf(term); at >= 0; at = text.indexOf(term, at + 1)) {
        if (at == 0 || !text.at(at - 1).isLetterOrNumber()) {
            return true;
        }
    }
    return false;
}
}

namespace SettingsSearch
{
Index::Index(const QList<Entry> &entries)
{
    m_entries.reserve(entries.size());
    for (const Entry &entry : entries) {
        using TextMatch::folded;
        m_entries.append({folded(entry.page), folded(entry.tab), folded(entry.group), folded(entry.name), folded(entry.description)});
    }
}

QList<Match> Index::search(const QString &query) const
{
    const QStringList terms = TextMatch::terms(query);
    if (terms.isEmpty()) {
        return {};
    }
    const QString phrase = terms.join(QLatin1Char(' '));
    QList<Match> matches;
    for (qsizetype index = 0; index < m_entries.size(); ++index) {
        const Folded &entry = m_entries.at(index);
        int score = 0;
        bool all = true;
        bool direct = false;
        for (const QString &term : terms) {
            int best = 0;
            if (startsWord(entry.name, term)) {
                best = NameWordStart;
            } else if (entry.name.contains(term)) {
                best = NameAnywhere;
            } else if (entry.group.contains(term)) {
                best = InGroup;
            } else if (entry.tab.contains(term)) {
                best = InTab;
            } else if (entry.page.contains(term)) {
                best = InPage;
            } else if (startsWord(entry.description, term)) {
                best = DescriptionWordStart;
            } else if (entry.description.contains(term)) {
                best = DescriptionAnywhere;
            }
            if (best == 0) {
                all = false;
                break;
            }
            direct = direct || best >= NameAnywhere || best <= DescriptionWordStart;
            score += best;
        }
        if (!all) {
            continue;
        }
        if (entry.name.startsWith(phrase)) {
            score += NamePrefix;
        }
        if (terms.size() > 1 && (entry.name.contains(phrase) || entry.description.contains(phrase))) {
            score += PhrasePerWord * int(terms.size());
        }
        matches.append({int(index), score, direct});
    }
    std::stable_sort(matches.begin(), matches.end(), [](const Match &left, const Match &right) {
        return left.score > right.score;
    });
    return matches;
}

qsizetype Index::size() const
{
    return m_entries.size();
}
}
