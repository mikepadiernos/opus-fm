// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSize>

class QDockWidget;
class QMainWindow;

/**
 * Returns docked panels to the size the user gave them after the window
 * shrinks and grows again, for example when it is maximized and restored or
 * moved between displays. Without this, a docked panel keeps the size it was
 * squeezed to and the panes take all of the regained space.
 *
 * A panel's size is remembered when the window squeezes it and forgotten
 * once the panel has it back, or when the user resizes, moves or floats the
 * panel.
 */
class DockExtentKeeper : public QObject
{
    Q_OBJECT

public:
    explicit DockExtentKeeper(QMainWindow *window);

    /// Tracks @p dock; tracking a dock again has no effect.
    void watch(QDockWidget *dock);
    /// Forgets every remembered size, for example after the sizes were reset.
    void forget();
    /// Whether a size is remembered for @p dock while the window squeezes it.
    bool remembers(const QDockWidget *dock) const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Remembered {
        int extent = 0;
        int window = 0;
    };

    bool horizontal(const QDockWidget *dock) const;
    void recover(Qt::Orientation orientation);

    QMainWindow *m_window;
    QSize m_windowSize;
    bool m_applying = false;
    QHash<QDockWidget *, Remembered> m_remembered;
};
