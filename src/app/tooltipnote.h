// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QWidget;

/**
 * Notes that follow a widget's tooltip, whichever tooltip it shows, and are
 * part of its What's This text and accessible description. Each note has a
 * name, so features can add, replace and remove their own notes without
 * touching the others. Notes follow the tooltip in the order they were first
 * set, on lines of their own; in a rich-text tooltip they are escaped and
 * separated by line breaks.
 */
namespace TooltipNote
{
/// Sets the note called @p name on @p widget, or removes it when @p note is empty.
void set(QWidget *widget, const QString &name, const QString &note);

/// The note called @p name on @p widget; empty when there is none.
QString note(const QWidget *widget, const QString &name);

/// @p widget's tooltip without its notes.
QString baseToolTip(const QWidget *widget);
}
