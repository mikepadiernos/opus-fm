// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QMessageBox>

class KGuiItem;
class QString;
class QWidget;

namespace ConfirmPrompt
{
/**
 * Asks before a destructive or irreversible action. The action button shows
 * @p action instead of a generic Yes, the other button is Cancel, and Cancel
 * is the default, so pressing Return doesn't confirm. The text is plain, so
 * file names are shown as they are.
 *
 * The buttons keep the QMessageBox::Yes and QMessageBox::No roles, so tests
 * can answer by role. Returns true when the action was chosen.
 */
bool ask(QWidget *parent, QMessageBox::Icon icon, const QString &title, const QString &text, const KGuiItem &action);

/**
 * Appends @p suffix to @p path when it has none of @p accepted (or @p suffix
 * itself). The file dialog only asks about replacing the name that was
 * typed, so when the completed name already exists this asks again. Returns
 * false when the user keeps the existing file.
 */
bool completeSavePath(QWidget *parent, QString &path, const QString &suffix, const QStringList &accepted = {});
}
