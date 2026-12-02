// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

/**
 * Shows file names that are hard to read as they are: names with characters
 * that change the text direction, control or invisible characters, spaces at
 * either end or letters of scripts that look alike. The actual name is never
 * changed; these only produce text to display.
 */
namespace FileNameDisplay
{
/// Whether visible() shows @p name differently from the name itself.
bool needsVisibleForm(const QString &name);

/**
 * @p name with each character that would hide or reorder part of it shown as
 * a visible mark: control characters as control pictures such as “␊”,
 * direction and invisible characters as their code point, such as
 * “[U+202E]”, and spaces at either end as “␣”. Other names are returned
 * unchanged.
 */
QString visible(const QString &name);

/**
 * visible(), isolated from the text around it, so a right-to-left name
 * doesn't reorder the sentence it is placed in.
 */
QString inText(const QString &name);

/// Sentences explaining why @p name is shown differently or could be mistaken for another; empty for most names.
QStringList notes(const QString &name);

/**
 * A tooltip for @p name: its visible form, followed by notes() when it has
 * any. Empty when the name needs no explanation.
 */
QString toolTip(const QString &name);

/**
 * A tooltip for a full @p path: its visible form, followed by the notes() of
 * its file name when it has any.
 */
QString pathToolTip(const QString &path);
}
