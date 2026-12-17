// SPDX-License-Identifier: GPL-3.0-or-later

#include "dockextentkeeper.h"

#include "panelextent.h"

#include <QDockWidget>
#include <QEvent>
#include <QMainWindow>
#include <QResizeEvent>
#include <QTimer>

DockExtentKeeper::DockExtentKeeper(QMainWindow *window)
    : QObject(window)
    , m_window(window)
    , m_windowSize(window->size())
{
    window->installEventFilter(this);
    for (QDockWidget *dock : window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly)) {
        watch(dock);
    }
}

void DockExtentKeeper::watch(QDockWidget *dock)
{
    if (!dock || dock->property("opusDockExtentKeeper").toBool()) {
        return;
    }
    dock->setProperty("opusDockExtentKeeper", true);
    dock->installEventFilter(this);
    const auto forgetDock = [this, dock] {
        m_remembered.remove(dock);
    };
    connect(dock, &QDockWidget::dockLocationChanged, this, forgetDock);
    connect(dock, &QDockWidget::topLevelChanged, this, forgetDock);
    connect(dock, &QObject::destroyed, this, [this, dock] {
        m_remembered.remove(dock);
    });
}

void DockExtentKeeper::forget()
{
    m_remembered.clear();
}

bool DockExtentKeeper::remembers(const QDockWidget *dock) const
{
    return m_remembered.contains(const_cast<QDockWidget *>(dock));
}

bool DockExtentKeeper::horizontal(const QDockWidget *dock) const
{
    const Qt::DockWidgetArea area = m_window->dockWidgetArea(const_cast<QDockWidget *>(dock));
    return area == Qt::LeftDockWidgetArea || area == Qt::RightDockWidgetArea;
}

bool DockExtentKeeper::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Resize) {
        return QObject::eventFilter(watched, event);
    }
    auto *resize = static_cast<QResizeEvent *>(event);
    if (watched == m_window) {
        // The main window lays out its docks before its event filters see the resize.
        const QSize previous = m_windowSize;
        m_windowSize = resize->size();
        if (m_window->isVisible() && previous.isValid()) {
            if (resize->size().width() > previous.width()) {
                recover(Qt::Horizontal);
            }
            if (resize->size().height() > previous.height()) {
                recover(Qt::Vertical);
            }
        }
        return QObject::eventFilter(watched, event);
    }
    auto *dock = qobject_cast<QDockWidget *>(watched);
    if (!dock || dock->isFloating() || !m_window->isVisible() || m_applying) {
        return QObject::eventFilter(watched, event);
    }
    const bool across = horizontal(dock);
    const int oldExtent = across ? resize->oldSize().width() : resize->oldSize().height();
    const int newExtent = across ? resize->size().width() : resize->size().height();
    if (m_window->size() != m_windowSize) {
        // The window is being resized and has squeezed the panel: remember the
        // size it had first, until the panel has it back.
        const int oldWindow = across ? m_windowSize.width() : m_windowSize.height();
        if (newExtent < oldExtent && oldExtent > 0 && oldWindow > 0 && !m_remembered.contains(dock)) {
            m_remembered.insert(dock, {oldExtent, oldWindow});
        }
    } else if (newExtent != oldExtent) {
        // The user, or a restored layout, chose a new size.
        m_remembered.remove(dock);
    }
    return QObject::eventFilter(watched, event);
}

void DockExtentKeeper::recover(Qt::Orientation orientation)
{
    QList<QDockWidget *> docks;
    QList<int> extents;
    const int window = orientation == Qt::Horizontal ? m_windowSize.width() : m_windowSize.height();
    for (auto it = m_remembered.begin(); it != m_remembered.end();) {
        QDockWidget *dock = it.key();
        if (dock->isFloating() || (orientation == Qt::Horizontal) != horizontal(dock)) {
            ++it;
            continue;
        }
        const int current = orientation == Qt::Horizontal ? dock->width() : dock->height();
        if (current >= it->extent) {
            it = m_remembered.erase(it);
            continue;
        }
        const int target = PanelExtent::recovered(it->extent, it->window, current, window);
        if (dock->isVisible() && target > current) {
            docks.append(dock);
            extents.append(target);
        }
        ++it;
    }
    if (docks.isEmpty()) {
        return;
    }
    // The new sizes are laid out later; the resizes that follow are not the user's.
    m_applying = true;
    m_window->resizeDocks(docks, extents, orientation);
    QTimer::singleShot(0, this, [this, orientation] {
        m_applying = false;
        // Forget the panels that have their size back.
        for (auto it = m_remembered.begin(); it != m_remembered.end();) {
            const int current = orientation == Qt::Horizontal ? it.key()->width() : it.key()->height();
            if ((orientation == Qt::Horizontal) == horizontal(it.key()) && current >= it->extent) {
                it = m_remembered.erase(it);
            } else {
                ++it;
            }
        }
    });
}
