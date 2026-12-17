// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "filtersummary.h"
#include "namefilter.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QToolButton;

/**
 * A pane's filter bar: the filter text, how many items it shows, a button
 * showing and choosing whether it applies to files, folders or both, and a
 * close button. Escape or closing clears the text and hides the bar, unless
 * Escape is set to keep the filter. Setting a filter with text shows the bar,
 * so a pane never hides items without showing why.
 */
class FilterBar : public QWidget
{
    Q_OBJECT

public:
    explicit FilterBar(QWidget *parent = nullptr);

    NameFilter filter() const;
    /// Sets the filter, showing the bar without focusing it when the filter has text.
    void setFilter(const NameFilter &filter);
    /// Shows how many items the filter shows and what it hides; hidden without filter text.
    void setSummary(const FilterSummary::Input &input);

    /**
     * Shows the bar and focuses its text field.
     * @param typedText characters typed in the view, appended to the text
     */
    void open(const QString &typedText = QString());

    /// Clears the text and hides the bar.
    void close();

    /**
     * Makes Escape in the text field keep a filter that has text, and only
     * ask to give the focus back to the view with leaveRequested(), as Vim
     * leaves a mode. Escape still closes the bar when the text is empty.
     */
    void setEscapeKeepsFilter(bool keep);
    bool escapeKeepsFilter() const;

Q_SIGNALS:
    void filterChanged(const NameFilter &filter);
    /// Enter was pressed in the text field.
    void activateFirstRequested();
    /// The bar closed; focus should go back to the view.
    void closed();
    /// Escape kept the filter; focus should go back to the view. See setEscapeKeepsFilter().
    void leaveRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setScope(NameFilter::Scope scope);
    void updateScopeButton();

    QLineEdit *m_text = nullptr;
    QToolButton *m_scopeButton = nullptr;
    QLabel *m_counts = nullptr;
    NameFilter::Scope m_scope = NameFilter::Scope::Files;
    bool m_escapeKeepsFilter = false;
};
