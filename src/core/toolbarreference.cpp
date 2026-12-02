// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbarreference.h"
#include "textmatch.h"

#include <QCollator>
#include <QSet>

#include <algorithm>

namespace ToolbarReference
{
bool matches(const Entry &entry, const QString &query)
{
    using TextMatch::folded;
    const QStringList terms = TextMatch::terms(query);
    if (terms.isEmpty()) {
        return true;
    }
    const QStringList fields{folded(entry.label), folded(entry.location), folded(entry.shortcut), folded(entry.description), folded(entry.name)};
    return TextMatch::containsAll(fields, terms);
}

QStringList newNames(const QStringList &known, const QStringList &current)
{
    if (known.isEmpty()) {
        return {};
    }
    const QSet<QString> knownSet(known.cbegin(), known.cend());
    QStringList result;
    for (const QString &name : current) {
        if (!knownSet.contains(name) && !result.contains(name)) {
            result.append(name);
        }
    }
    return result;
}

QStringList knownNames(const QStringList &known, const QStringList &current)
{
    QStringList result = known + current;
    result.removeAll(QString());
    result.sort();
    result.removeDuplicates();
    return result;
}

void sort(QList<Entry> &entries)
{
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    std::stable_sort(entries.begin(), entries.end(), [&collator](const Entry &left, const Entry &right) {
        if (left.isNew != right.isNew) {
            return left.isNew;
        }
        return collator.compare(left.label, right.label) < 0;
    });
}
}
