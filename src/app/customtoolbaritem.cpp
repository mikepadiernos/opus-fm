// SPDX-License-Identifier: GPL-3.0-or-later

#include "customtoolbaritem.h"
#include "symbolicicon.h"

#include <KLocalizedString>

#include <QApplication>
#include <QMessageBox>

CustomToolbarItem::CustomToolbarItem(const QString &name, const QString &label, QObject *parent)
    : QAction(parent)
    , m_label(label.isEmpty() ? name : label)
{
    setObjectName(name);
    connect(this, &QAction::triggered, this, [this] {
        if (m_source) {
            m_source->trigger();
        } else {
            explainUnavailable();
        }
    });
    update();
}

void CustomToolbarItem::setSource(QAction *source)
{
    if (source == m_source && (source || !isAvailable())) {
        return;
    }
    disconnect(m_changed);
    disconnect(m_destroyed);
    m_source = source;
    if (source) {
        m_changed = connect(source, &QAction::changed, this, &CustomToolbarItem::update);
        // The source is gone by the time this runs, so the item shows as unavailable.
        m_destroyed = connect(source, &QObject::destroyed, this, &CustomToolbarItem::update);
    }
    update();
}

QAction *CustomToolbarItem::source() const
{
    return m_source;
}

bool CustomToolbarItem::isAvailable() const
{
    return m_source;
}

QString CustomToolbarItem::label() const
{
    return m_label;
}

QString CustomToolbarItem::unavailableLabel(const QString &label)
{
    return i18nc("@action:intoolbar %1 is a toolbar item's name", "%1 (Unavailable)", label);
}

void CustomToolbarItem::update()
{
    if (m_source) {
        if (!m_source->iconText().isEmpty()) {
            m_label = m_source->iconText();
        }
        setIcon(m_source->icon());
        setText(m_source->text());
        setIconText(m_source->iconText());
        setToolTip(m_source->toolTip());
        setEnabled(m_source->isEnabled());
        return;
    }
    QIcon icon = SymbolicIcon::fromTheme(QStringLiteral("action-unavailable"));
    if (icon.isNull()) {
        icon = SymbolicIcon::fromTheme(QStringLiteral("dialog-warning"));
    }
    setIcon(icon);
    const QString text = unavailableLabel(m_label);
    setText(text);
    setIconText(text);
    setToolTip(i18nc("@info:tooltip %1 is a toolbar item's name", "“%1” is unavailable. Click for details.", m_label));
    // Kept enabled so it can still be clicked for details, moved and removed.
    setEnabled(true);
}

void CustomToolbarItem::explainUnavailable() const
{
    QMessageBox::information(QApplication::activeWindow(),
                             i18nc("@title:window", "Toolbar Item Unavailable"),
                             xi18nc("@info %1 is a toolbar item's name",
                                    "<para>“%1” is not available. Its saved command or script may have been deleted or renamed.</para>"
                                    "<para>The item keeps its place on the toolbar and works again when a command with the same name is saved. "
                                    "To remove it, customize the toolbar, then drag the item away or right-click it and choose "
                                    "<interface>Remove from Toolbar</interface>.</para>",
                                    m_label));
}
