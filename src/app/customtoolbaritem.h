// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QAction>
#include <QPointer>

/**
 * A custom item, such as a saved command or script, on a toolbar (#492).
 *
 * The item triggers its source action, the window action for the command,
 * and follows its text, icon and state. Without a source, for example after
 * the command was deleted or before it is loaded, the item stays on the
 * toolbar as unavailable under its remembered label: triggering it explains
 * why instead of running anything, so a saved toolbar keeps its place.
 */
class CustomToolbarItem : public QAction
{
    Q_OBJECT

public:
    /**
     * @param name the source action's object name, saved with the toolbar
     * @param label the label shown while the item is unavailable; the name
     *        when empty
     */
    CustomToolbarItem(const QString &name, const QString &label, QObject *parent = nullptr);

    /// Connects the item to its source action, or marks it unavailable.
    void setSource(QAction *source);
    QAction *source() const;
    bool isAvailable() const;
    /// The source's label, or the remembered one while unavailable.
    QString label() const;
    /// The button label of an unavailable item named @p label.
    static QString unavailableLabel(const QString &label);
    /**
     * Binds the item to a pane's toolbar (#493). A bound item emits
     * aboutToRun() before it triggers its source, so the pane can become the
     * active one and the command uses that pane's folder and selection. It
     * stays enabled, since its source's state follows the active pane, and
     * emits notRunnable() instead when the source is disabled for its pane.
     */
    void setPaneBound(bool bound);
    bool isPaneBound() const;

Q_SIGNALS:
    void aboutToRun();
    void notRunnable(const QString &message);

private:
    void run();
    void update();
    void explainUnavailable() const;

    QPointer<QAction> m_source;
    QString m_label;
    bool m_paneBound = false;
    QMetaObject::Connection m_changed;
    QMetaObject::Connection m_destroyed;
};
