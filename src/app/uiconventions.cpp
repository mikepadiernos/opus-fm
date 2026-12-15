// SPDX-License-Identifier: GPL-3.0-or-later

#include "uiconventions.h"

#include "shortcuttooltip.h"
#include "symbolicicon.h"

#include <QAction>
#include <QLabel>
#include <QToolButton>

namespace UiConventions
{
QMargins panelMargins()
{
    return {LargeSpacing, LargeSpacing, LargeSpacing, LargeSpacing};
}

QMargins headerMargins()
{
    return {LargeSpacing, 0, LargeSpacing, 0};
}

QMargins compactMargins()
{
    return {TinySpacing, TinySpacing, TinySpacing, TinySpacing};
}

void makeHeading(QLabel *label)
{
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
}

namespace
{
void setupHeaderButton(QToolButton *button, const QString &iconName, const QString &tooltip)
{
    button->setIcon(SymbolicIcon::fromTheme(iconName));
    button->setToolTip(tooltip);
    button->setAccessibleName(tooltip);
    button->setAutoRaise(true);
}
}

void setupPanelOptionsButton(QToolButton *button, const QString &tooltip)
{
    setupHeaderButton(button, QStringLiteral("application-menu"), tooltip);
    button->setPopupMode(QToolButton::InstantPopup);
}

void setupPanelCloseButton(QToolButton *button, const QString &tooltip)
{
    setupHeaderButton(button, QStringLiteral("window-close"), tooltip);
}

void showShortcutInToolTip(QAbstractButton *button, QAction *action, const QString &tooltip)
{
    if (!button || !action) {
        return;
    }
    if (button->accessibleName().isEmpty() && button->text().isEmpty()) {
        button->setAccessibleName(tooltip);
    }
    const auto update = [button, action, tooltip] {
        button->setToolTip(ShortcutToolTip::text(tooltip, action->shortcuts()));
    };
    update();
    QObject::connect(action, &QAction::changed, button, update);
}
}
