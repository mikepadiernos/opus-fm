// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QPointer>

class KPageWidget;
class QAbstractItemDelegate;
class QAbstractItemView;
class QScrollArea;

/**
 * Collapses the Preferences page list to its icons while the page shown
 * doesn't fit beside it, and expands it again once the page fits beside the
 * full list. Page names stay in the model, so search and screen readers
 * still read them, and show as tooltips while the list is collapsed.
 */
class SettingsSidebar : public QObject
{
    Q_OBJECT

public:
    SettingsSidebar(KPageWidget *pages, QObject *parent = nullptr);

    /// Whether the page list shows only icons.
    bool isCompact() const;

    /// Checks again whether the page shown fits, such as after the page list is rebuilt.
    void update();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QAbstractItemView *view() const;
    /// The scroll area of the page shown, which scrolls sideways when the page doesn't fit.
    QScrollArea *pageArea() const;
    void scheduleUpdate();
    void setCompact(QAbstractItemView *view, bool compact);
    /// Sets the collapsed list's width again after KDE Frameworks resets it.
    void keepCompactWidth();

    QPointer<KPageWidget> m_pages;
    QPointer<QAbstractItemView> m_view;
    QPointer<QAbstractItemDelegate> m_iconDelegate;
    /// The delegate KDE Frameworks gave the list, restored when it expands.
    QPointer<QAbstractItemDelegate> m_fullDelegate;
    QPointer<QScrollArea> m_watchedArea;
    int m_fullWidth = 0;
    bool m_compact = false;
    bool m_scheduled = false;
};
