// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "listfilter.h"

#include <QLineEdit>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QTimer>

class QAbstractItemView;
class QLabel;

/**
 * A filter field for a long list, table or tree in Preferences.
 *
 * As a filter is typed, the view shows only the rows that match it (see
 * ListFilter), expanding the headings that hold matches, or says that
 * nothing matches. Down and Return move to the first match, Escape clears
 * the filter and clearing it shows every row again. Only whether rows are
 * shown changes: their values, checks and choices, and the current row,
 * stay as they are.
 *
 * The field owns which rows of the view are hidden. An owner that hides rows
 * of its own does so with setExcluded() and refilter(), not by hiding them
 * itself; rows hidden before the field was added stay hidden.
 */
class ListFilterField : public QLineEdit
{
    Q_OBJECT

public:
    /// The object name of the note shown in the view when nothing matches.
    static constexpr const char *NoMatchName = "listFilterNoMatch";

    /**
     * Filters @p view. @p label names the field for screen readers, and
     * @p placeholder shows in it while it's empty. The field is named after
     * the view, with Filter appended.
     */
    ListFilterField(QAbstractItemView *view, const QString &label, const QString &placeholder, QWidget *parent = nullptr);

    /// Rows @p excluded returns true for stay hidden, whatever the filter.
    void setExcluded(ListFilter::Excluded excluded);
    /// Applies the filter again; the view's model changing does so too.
    void refilter();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setRowHidden(const QModelIndex &index, bool hidden);
    void showNote(bool shown);
    void positionNote();
    void announce();
    /// Moves focus to the view, onto the first match when the current row is hidden.
    void focusView();

    QPointer<QAbstractItemView> m_view;
    ListFilter::Excluded m_excluded;
    QList<QPersistentModelIndex> m_hidden;
    QPersistentModelIndex m_firstMatch;
    int m_matches = 0;
    QPointer<QLabel> m_note;
    QTimer m_refilter;
    QTimer m_announcement;
};
