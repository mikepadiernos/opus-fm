// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "settingssearch.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <optional>

class KPageWidget;
class KPageWidgetItem;
class QAbstractItemView;
class QLabel;
class QLineEdit;
class QTabWidget;
class QWidget;

/**
 * The search field above the Preferences sidebar. KDE Frameworks puts a
 * search field there that matches only the text of labels, buttons and
 * choices; this takes it over to search Preferences by name and
 * description (see SettingsSearch), ignoring case and accents.
 *
 * As a search is typed, the sidebar lists only the pages with matches, the
 * best match's page and tab are shown, and the matching controls and the
 * tabs that hold them are highlighted. Return focuses the best match on the
 * page shown, Down moves to the page list, Escape clears the search and
 * clearing it lists every page again, leaving the page shown. Nothing is
 * changed in the settings.
 */
class SettingsSearchField : public QObject
{
    Q_OBJECT

public:
    /// A sidebar page, and its tab widget or nullptr.
    struct Page {
        KPageWidgetItem *item = nullptr;
        QTabWidget *tabs = nullptr;
    };

    /// Object name of each highlight drawn over a match.
    static constexpr auto HighlightName = "settingsSearchMatch";
    /// Object name of the note shown in the sidebar when nothing matches.
    static constexpr auto NoMatchName = "settingsSearchNoMatch";

    /**
     * Takes over the search field of @p pageWidget. When KDE Frameworks has
     * none, lineEdit() is nullptr and the search does nothing.
     */
    SettingsSearchField(KPageWidget *pageWidget, const QList<Page> &pages, QObject *parent);

    /// The search field, or nullptr.
    QLineEdit *lineEdit() const;
    /// Focuses the search field and selects its text.
    void focusField();
    /// Lists the matching pages again after KDE Frameworks replaced the sidebar's view.
    void refresh();
    /// Focuses the best match on the page shown, or the best match overall; false without one.
    bool focusBestMatch();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /// Something a search can find, and the widget that shows it.
    struct Target {
        int page = -1;
        /// The tab that holds the widget, or -1 for the page itself or a page without tabs.
        int tab = -1;
        /// The control or note, the tab's widget for a tab, or nullptr for a page.
        QPointer<QWidget> widget;
    };

    QAbstractItemView *sidebar() const;
    /// Lists the pages, tabs, controls and notes as they are now.
    void buildIndex();
    /// Whether @p target can be shown: it isn't hidden, except by its tab not being shown.
    bool reachable(const Target &target) const;
    /// Searches for the field's text and shows the result.
    void search();
    /// Lists every page again and removes the highlights.
    void clear();
    void showPages();
    void highlight();
    /// Shows @p target's page and tab, and scrolls to and focuses it when @p focus.
    void open(const Target &target, bool focus);
    /// The best match on page @p page, or -1.
    int bestOn(int page) const;
    void positionNote();
    void announce();

    QPointer<KPageWidget> m_pageWidget;
    QPointer<QLineEdit> m_field;
    QList<Page> m_pages;
    QList<Target> m_targets;
    std::optional<SettingsSearch::Index> m_index;
    /// The matches of the current search that can be shown, best first.
    QList<SettingsSearch::Match> m_matches;
    QList<QPointer<QWidget>> m_highlights;
    QPointer<QLabel> m_note;
    QPointer<QAbstractItemView> m_watchedView;
    QTimer m_announcement;
    bool m_opening = false;
};
