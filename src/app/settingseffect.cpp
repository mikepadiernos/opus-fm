// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingseffect.h"

#include <KLocalizedString>

#include <QAbstractButton>
#include <QEvent>
#include <QTextDocument>

namespace
{
/// Keeps the explanation after the button's tooltip, whichever tooltip it shows.
class EffectNote : public QObject
{
public:
    EffectNote(QAbstractButton *button, const QString &note)
        : QObject(button)
        , m_note(note)
    {
        setObjectName(name());
        button->installEventFilter(this);
        refresh(button);
    }

    static QString name()
    {
        return QStringLiteral("settingsEffectNote");
    }

    /// Removes the explanation from @p button's tooltip.
    void detach(QAbstractButton *button)
    {
        button->removeEventFilter(this);
        QString tip = button->toolTip();
        const QString suffix = separator(tip) + noteFor(tip);
        if (tip.endsWith(suffix)) {
            tip.chop(suffix.size());
        } else if (tip == m_note) {
            tip.clear();
        }
        button->setToolTip(tip);
        button->setWhatsThis(tip);
        button->setAccessibleDescription(tip);
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ToolTipChange && !m_updating) {
            refresh(static_cast<QAbstractButton *>(watched));
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static bool isRich(const QString &tip)
    {
        return Qt::mightBeRichText(tip);
    }

    static QString separator(const QString &tip)
    {
        return isRich(tip) ? QStringLiteral("<br/>") : QStringLiteral("\n");
    }

    QString noteFor(const QString &tip) const
    {
        return isRich(tip) ? m_note.toHtmlEscaped() : m_note;
    }

    void refresh(QAbstractButton *button)
    {
        const QString tip = button->toolTip();
        QString full = tip;
        if (tip.isEmpty()) {
            full = m_note;
        } else if (tip != m_note && !tip.endsWith(noteFor(tip))) {
            full = tip + separator(tip) + noteFor(tip);
        }
        if (full != tip) {
            m_updating = true;
            button->setToolTip(full);
            m_updating = false;
        }
        button->setWhatsThis(full);
        button->setAccessibleDescription(full);
    }

    QString m_note;
    bool m_updating = false;
};
}

namespace SettingsEffect
{
QString kindName(Kind kind)
{
    switch (kind) {
    case Kind::Immediate:
        return QStringLiteral("immediate");
    case Kind::Manager:
        return QStringLiteral("manager");
    case Kind::External:
        return QStringLiteral("external");
    case Kind::SavedOnly:
        return QStringLiteral("savedOnly");
    case Kind::AfterClose:
        return QStringLiteral("afterClose");
    }
    return {};
}

QString describe(Kind kind, const QString &owner)
{
    switch (kind) {
    case Kind::Immediate:
        return i18nc("@info:tooltip", "Takes effect at once, without Apply or OK, and Cancel doesn't undo it.");
    case Kind::Manager:
        return i18nc("@info:tooltip", "Changes made in the window it opens take effect at once, and Cancel in Preferences doesn't undo them.");
    case Kind::External:
        return i18nc("@info:tooltip %1 is a window, such as System Settings",
                     "Opens %1, which saves its own changes; Cancel in Preferences doesn't undo them.",
                     owner);
    case Kind::SavedOnly:
        return i18nc("@info:tooltip", "Uses the saved settings, without changes that aren't applied.");
    case Kind::AfterClose:
        return i18nc("@info:tooltip", "Closes Preferences first, asking about changes that aren't applied; the editor saves its own changes.");
    }
    return {};
}

void mark(QAbstractButton *button, Kind kind, const QString &owner, const QString &detail)
{
    if (!button) {
        return;
    }
    if (auto *old = static_cast<EffectNote *>(button->findChild<QObject *>(EffectNote::name(), Qt::FindDirectChildrenOnly))) {
        old->detach(button);
        delete old;
    }
    button->setProperty("settingsEffect", kindName(kind));
    new EffectNote(button, detail.isEmpty() ? describe(kind, owner) : detail);
}

QString systemSettings()
{
    return i18nc("@info:tooltip the KDE application", "System Settings");
}

QString shortcutsWindow()
{
    return i18nc("@info:tooltip", "the Configure Keyboard Shortcuts window");
}
}
