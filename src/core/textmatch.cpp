// SPDX-License-Identifier: GPL-3.0-or-later

#include "textmatch.h"

#include <QRegularExpression>

#include <algorithm>

namespace TextMatch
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

QStringList terms(const QString &query)
{
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    return folded(query).split(whitespace, Qt::SkipEmptyParts);
}

bool containsAll(const QStringList &fields, const QStringList &terms)
{
    return std::all_of(terms.cbegin(), terms.cend(), [&fields](const QString &term) {
        return std::any_of(fields.cbegin(), fields.cend(), [&term](const QString &field) {
            return field.contains(term);
        });
    });
}
}
