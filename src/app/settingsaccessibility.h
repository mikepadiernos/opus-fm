// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QWidget;

/**
 * Screen-reader support shared by the pages of Preferences.
 *
 * Qt names a control after the label whose buddy it is. Parts of composite
 * fields, such as the text field and button of a KUrlRequester, and fields
 * placed in a nested layout of a form row have no such label, so a screen
 * reader reads nothing for them.
 */
namespace SettingsAccessibility
{
/**
 * Names the unnamed controls under @p root. A form label whose field is a
 * nested layout becomes the buddy of the layout's first control, and a
 * control inside a named field, group or list takes that name. A button
 * inside a field adds its tooltip, as in "Home folder, Open file dialog". A
 * text field with only a placeholder is named after it. Call it again after
 * adding controls; named controls are left as they are.
 */
void nameControls(QWidget *root);

/// The name a screen reader reads for @p widget, without accelerator markers.
QString name(const QWidget *widget);

/**
 * Whether @p widget is a control a user operates, rather than a part that
 * Qt manages for it, such as a scroll bar, a header or the popup list of a
 * combo box.
 */
bool isControl(const QWidget *widget);

/**
 * Sets the accessible description of @p widget and of its focus proxies,
 * such as the text field of a KUrlRequester, since a screen reader reads the
 * control that has focus.
 */
void setDescription(QWidget *widget, const QString &description);

/**
 * Asks a screen reader to read @p message, such as a new validation error,
 * without moving focus. @p assertive interrupts what is being read.
 */
void announce(QWidget *widget, const QString &message, bool assertive = false);
}
