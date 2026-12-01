// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbarreference.h"

#include <QCollator>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace
{
QString folded(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_KD);
    QString result;
    result.reserve(decomposed.size());
    for (const QChar character : decomposed) {
        if (character.category() != QChar::Mark_NonSpacing) {
            result.append(character);
        }
    }
    return result.toCaseFolded();
}
}

namespace ToolbarReference
{
bool matches(const Entry &entry, const QString &query)
{
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    const QStringList terms = folded(query).split(whitespace, Qt::SkipEmptyParts);
    if (terms.isEmpty()) {
        return true;
    }
    const QStringList fields{folded(entry.label), folded(entry.location), folded(entry.shortcut), folded(entry.description), folded(entry.name)};
    return std::all_of(terms.cbegin(), terms.cend(), [&fields](const QString &term) {
        return std::any_of(fields.cbegin(), fields.cend(), [&term](const QString &field) {
            return field.contains(term);
        });
    });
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
