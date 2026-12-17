// SPDX-License-Identifier: GPL-3.0-or-later

#include "confirmprompt.h"

#include <KGuiItem>
#include <KLocalizedString>
#include <KStandardGuiItem>

#include <QFileInfo>
#include <QPushButton>

namespace ConfirmPrompt
{
bool ask(QWidget *parent, QMessageBox::Icon icon, const QString &title, const QString &text, const KGuiItem &action)
{
    QMessageBox box(icon, title, text, QMessageBox::Yes | QMessageBox::No, parent);
    box.setTextFormat(Qt::PlainText);
    KGuiItem::assign(qobject_cast<QPushButton *>(box.button(QMessageBox::Yes)), action);
    KGuiItem::assign(qobject_cast<QPushButton *>(box.button(QMessageBox::No)), KStandardGuiItem::cancel());
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

bool completeSavePath(QWidget *parent, QString &path, const QString &suffix, const QStringList &accepted)
{
    QStringList suffixes = accepted;
    suffixes.append(suffix);
    for (const QString &candidate : std::as_const(suffixes)) {
        if (path.endsWith(candidate, Qt::CaseInsensitive)) {
            return true;
        }
    }
    path += suffix;
    if (!QFileInfo::exists(path)) {
        return true;
    }
    const QFileInfo info(path);
    return ask(parent,
               QMessageBox::Warning,
               i18nc("@title:window", "Replace File"),
               i18nc("@info %1 is a file name, %2 its folder",
                     "%1 already exists in %2. Replacing it overwrites its contents. Replace it?",
                     info.fileName(),
                     info.absolutePath()),
               KStandardGuiItem::overwrite());
}
}
