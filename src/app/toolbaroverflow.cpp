// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbaroverflow.h"

#include <KLocalizedString>

#include <QToolBar>
#include <QToolButton>

namespace ToolbarOverflow
{
QToolButton *button(const QToolBar *toolBar)
{
    // QToolBarLayout creates this button with the toolbar and only shows it when actions overflow.
    return toolBar ? toolBar->findChild<QToolButton *>(QStringLiteral("qt_toolbar_ext_button"), Qt::FindDirectChildrenOnly) : nullptr;
}

void describe(QToolBar *toolBar)
{
    QToolButton *overflow = button(toolBar);
    if (!overflow) {
        return;
    }
    overflow->setToolTip(i18nc("@info:tooltip", "Show the toolbar actions that do not fit"));
    overflow->setAccessibleName(i18nc("@action:button", "More Toolbar Actions"));
}
}
