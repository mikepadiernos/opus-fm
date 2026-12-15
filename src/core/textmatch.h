// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

/**
 * Matching typed words against interface text, shared by the searches of
 * Preferences and the toolbar reference.
 */
namespace TextMatch
{
/// @p text without case or accents, so that "Ä" matches "a".
QString folded(const QString &text);

/// The folded words of @p query, in order; empty when it has none.
QStringList terms(const QString &query);

/**
 * Whether every one of @p terms, as terms() returns them, appears in at
 * least one of the folded @p fields. Every field matches empty @p terms.
 */
bool containsAll(const QStringList &fields, const QStringList &terms);
}
