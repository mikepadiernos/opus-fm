// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingssearchfield.h"
#include "settingsaccessibility.h"
#include "shortcuttooltip.h"
#include "textmatch.h"

#include <KLocalizedString>
#include <KPageWidget>
#include <KPageWidgetModel>
#include <KStandardShortcut>

#include <QAbstractButton>
#include <QComboBox>
#include <QEvent>
#include <QGroupBox>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QScrollArea>
#include <QSet>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocumentFragment>
#include <QTimer>

namespace
{
/**
 * A frame drawn over a match, or over the tab that holds one, which follows
 * its size and lets the pointer through.
 */
class MatchHighlight : public QWidget
{
public:
    MatchHighlight(QWidget *parent, QTabBar *tabBar = nullptr, int tab = -1)
        : QWidget(parent)
        , m_tabBar(tabBar)
        , m_tab(tab)
    {
        setObjectName(QLatin1String(SettingsSearchField::HighlightName));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        parent->installEventFilter(this);
        follow();
        show();
        raise();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == parentWidget() && (event->type() == QEvent::Resize || event->type() == QEvent::Show || event->type() == QEvent::LayoutRequest)) {
            QTimer::singleShot(0, this, [this] {
                follow();
            });
        }
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        QColor colour = palette().color(QPalette::Active, QPalette::Highlight);
        painter.setPen(QPen(colour, 2));
        colour.setAlpha(48);
        painter.setBrush(colour);
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -1));
    }

private:
    void follow()
    {
        const QRect area = m_tabBar ? m_tabBar->tabRect(m_tab) : parentWidget()->rect();
        if (geometry() != area) {
            setGeometry(area);
        }
        raise();
    }

    QTabBar *m_tabBar;
    int m_tab;
};

// Interface text as plain text, without accelerator markers or markup.
QString plain(const QString &text)
{
    QString result = Qt::mightBeRichText(text) ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
    return KLocalizedString::removeAcceleratorMarker(result).simplified();
}

// What describes control beyond its name: its tooltip, help and choices.
QString describe(const QWidget *control)
{
    QStringList parts{plain(control->toolTip()), plain(control->whatsThis()), control->accessibleDescription()};
    if (const auto *combo = qobject_cast<const QComboBox *>(control)) {
        for (int index = 0; index < combo->count(); ++index) {
            parts.append(plain(combo->itemText(index)));
        }
    } else if (const auto *edit = qobject_cast<const QLineEdit *>(control)) {
        parts.append(edit->placeholderText());
    }
    parts.removeAll(QString());
    return parts.join(QLatin1Char('\n'));
}

// Whether widget is inside a control, such as the label of a composite field.
bool insideControl(const QWidget *widget, const QWidget *root)
{
    for (const QWidget *parent = widget->parentWidget(); parent && parent != root; parent = parent->parentWidget()) {
        if (SettingsAccessibility::isControl(parent)) {
            return true;
        }
    }
    return false;
}

// The title of the nearest group around widget, below root.
QString groupOf(const QWidget *widget, const QWidget *root)
{
    for (const QWidget *parent = widget->parentWidget(); parent && parent != root; parent = parent->parentWidget()) {
        if (const auto *group = qobject_cast<const QGroupBox *>(parent)) {
            return plain(group->title());
        }
    }
    return {};
}

// The tab of tabs that holds widget, or -1.
int tabOf(QWidget *widget, const QTabWidget *tabs)
{
    if (!tabs) {
        return -1;
    }
    for (QWidget *parent = widget; parent; parent = parent->parentWidget()) {
        if (const int index = tabs->indexOf(parent); index >= 0) {
            return index;
        }
    }
    return -1;
}

// The control to focus for a note or group, which takes no focus itself: its first control, or the next one after it.
QWidget *focusableFor(QWidget *widget, QWidget *root)
{
    if (widget->focusPolicy() & Qt::TabFocus) {
        return widget;
    }
    const auto children = widget->findChildren<QWidget *>();
    for (QWidget *child : children) {
        if (SettingsAccessibility::isControl(child) && (child->focusPolicy() & Qt::TabFocus) && child->isVisibleTo(root) && child->isEnabled()) {
            return child;
        }
    }
    for (QWidget *next = widget->nextInFocusChain(); next && next != widget && root->isAncestorOf(next); next = next->nextInFocusChain()) {
        if ((next->focusPolicy() & Qt::TabFocus) && next->isVisibleTo(root) && next->isEnabled()) {
            return next;
        }
    }
    return nullptr;
}
}

SettingsSearchField::SettingsSearchField(KPageWidget *pageWidget, const QList<Page> &pages, QObject *parent)
    : QObject(parent)
    , m_pageWidget(pageWidget)
    , m_pages(pages)
{
    if (QWidget *container = pageWidget->findChild<QWidget *>(QStringLiteral("KPageView::Search"))) {
        m_field = container->findChild<QLineEdit *>();
    }
    if (!m_field) {
        return;
    }
    // KDE Frameworks searches the text of labels, buttons and choices shortly
    // after each change and hides the other pages; this search replaces it.
    disconnect(m_field, &QLineEdit::textChanged, nullptr, nullptr);
    m_field->setPlaceholderText(i18nc("@info:placeholder", "Search settings…"));
    m_field->setAccessibleName(i18nc("@label accessible name", "Search settings"));
    m_field->setToolTip(ShortcutToolTip::text(i18nc("@info:tooltip", "Find settings by name or description"), KStandardShortcut::find()));
    m_field->installEventFilter(this);
    connect(m_field, &QLineEdit::textChanged, this, &SettingsSearchField::search);
    connect(pageWidget, &KPageWidget::currentPageChanged, this, [this](KPageWidgetItem *current) {
        if (m_opening || m_matches.isEmpty()) {
            return;
        }
        // A page chosen from the matching pages shows the tab of its best match.
        for (int page = 0; page < m_pages.size(); ++page) {
            if (m_pages.at(page).item == current) {
                if (const int best = bestOn(page); best >= 0) {
                    open(m_targets.at(m_matches.at(best).entry), false);
                }
                return;
            }
        }
    });
    m_announcement.setSingleShot(true);
    m_announcement.setInterval(700);
    m_announcement.callOnTimeout(this, &SettingsSearchField::announce);
    refresh();
}

QLineEdit *SettingsSearchField::lineEdit() const
{
    return m_field;
}

void SettingsSearchField::focusField()
{
    if (m_field && m_field->isEnabled()) {
        m_field->setFocus(Qt::ShortcutFocusReason);
        m_field->selectAll();
    }
}

QAbstractItemView *SettingsSearchField::sidebar() const
{
    if (!m_pageWidget) {
        return nullptr;
    }
    const auto views = m_pageWidget->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
    return views.isEmpty() ? nullptr : views.first();
}

void SettingsSearchField::refresh()
{
    QAbstractItemView *view = sidebar();
    if (view != m_watchedView) {
        m_watchedView = view;
        if (view) {
            view->viewport()->installEventFilter(this);
        }
    }
    showPages();
}

void SettingsSearchField::buildIndex()
{
    QList<SettingsSearch::Entry> entries;
    m_targets.clear();
    for (int pageIndex = 0; pageIndex < m_pages.size(); ++pageIndex) {
        const Page &page = m_pages.at(pageIndex);
        QWidget *root = page.item->widget();
        const QString pageName = plain(page.item->name());
        entries.append({pageName, {}, {}, pageName, plain(page.item->header())});
        m_targets.append({pageIndex, -1, nullptr});
        QStringList tabTitles;
        if (page.tabs) {
            for (int tab = 0; tab < page.tabs->count(); ++tab) {
                tabTitles.append(plain(page.tabs->tabText(tab)));
                entries.append({pageName, tabTitles.last(), {}, tabTitles.last(), plain(page.tabs->tabToolTip(tab))});
                m_targets.append({pageIndex, tab, page.tabs->widget(tab)});
            }
        }
        const auto widgets = root->findChildren<QWidget *>();
        for (QWidget *widget : widgets) {
            SettingsSearch::Entry entry;
            if (SettingsAccessibility::isControl(widget)) {
                // Sample controls, such as those of the colour preview, take no focus and aren't settings.
                if (!(widget->focusPolicy() & Qt::TabFocus)) {
                    continue;
                }
                entry.name = SettingsAccessibility::name(widget);
                entry.description = describe(widget);
            } else if (auto *group = qobject_cast<QGroupBox *>(widget)) {
                entry.name = plain(group->title());
                entry.description = plain(group->toolTip());
            } else if (auto *label = qobject_cast<QLabel *>(widget); label && !label->buddy() && !insideControl(label, root)) {
                // A note: a label that doesn't name a control.
                entry.description = plain(label->text());
            } else {
                continue;
            }
            if (entry.name.isEmpty() && entry.description.isEmpty()) {
                continue;
            }
            const int tab = tabOf(widget, page.tabs);
            entry.page = pageName;
            entry.tab = tab >= 0 ? tabTitles.value(tab) : QString();
            entry.group = groupOf(widget, root);
            entries.append(entry);
            m_targets.append({pageIndex, tab, widget});
        }
    }
    m_index.emplace(entries);
}

bool SettingsSearchField::reachable(const Target &target) const
{
    if (target.page < 0 || target.page >= m_pages.size()) {
        return false;
    }
    const Page &page = m_pages.at(target.page);
    if (!page.item->isEnabled()) {
        return false;
    }
    if (target.tab >= 0 && page.tabs && (!page.tabs->isTabVisible(target.tab) || !page.tabs->isTabEnabled(target.tab))) {
        return false;
    }
    if (target.widget.isNull()) {
        // The page itself, unless its widget is gone.
        return target.tab < 0;
    }
    const QWidget *root = page.item->widget();
    for (const QWidget *widget = target.widget; widget && widget != root; widget = widget->parentWidget()) {
        // Tab widgets hide the tabs that aren't shown; anything else hidden stays hidden.
        const QWidget *parent = widget->parentWidget();
        const bool hiddenByTabs = qobject_cast<const QStackedWidget *>(parent) && qobject_cast<const QTabWidget *>(parent->parentWidget());
        if (widget->isHidden() && !hiddenByTabs) {
            return false;
        }
    }
    return true;
}

void SettingsSearchField::search()
{
    const QString text = m_field->text();
    if (TextMatch::terms(text).isEmpty()) {
        clear();
        return;
    }
    if (!m_index) {
        buildIndex();
    }
    m_matches.clear();
    const auto matches = m_index->search(text);
    for (const SettingsSearch::Match &match : matches) {
        if (reachable(m_targets.at(match.entry))) {
            m_matches.append(match);
        }
    }
    showPages();
    if (!m_matches.isEmpty()) {
        open(m_targets.at(m_matches.first().entry), false);
    }
    highlight();
    m_announcement.start();
}

void SettingsSearchField::clear()
{
    m_index.reset();
    m_targets.clear();
    m_matches.clear();
    m_announcement.stop();
    showPages();
    highlight();
}

void SettingsSearchField::showPages()
{
    auto *list = qobject_cast<QListView *>(sidebar());
    const bool searching = m_field && !TextMatch::terms(m_field->text()).isEmpty();
    if (list) {
        auto *model = qobject_cast<KPageWidgetModel *>(list->model());
        QSet<KPageWidgetItem *> listed;
        for (const SettingsSearch::Match &match : std::as_const(m_matches)) {
            listed.insert(m_pages.at(m_targets.at(match.entry).page).item);
        }
        for (int row = 0; model && row < model->rowCount(); ++row) {
            list->setRowHidden(row, searching && !listed.contains(model->item(model->index(row, 0))));
        }
    }
    const bool none = searching && m_matches.isEmpty();
    if (none && !m_note && m_watchedView) {
        m_note = new QLabel(m_watchedView->viewport());
        m_note->setObjectName(QLatin1String(NoMatchName));
        m_note->setWordWrap(true);
        m_note->setTextFormat(Qt::PlainText);
        m_note->setAlignment(Qt::AlignCenter);
        m_note->setForegroundRole(QPalette::PlaceholderText);
    }
    if (m_note) {
        if (none) {
            m_note->setText(i18nc("@info %1 is what was searched for", "No settings match “%1”.", m_field->text().trimmed()));
            positionNote();
        }
        m_note->setVisible(none);
    }
}

void SettingsSearchField::positionNote()
{
    if (!m_note || !m_note->parentWidget()) {
        return;
    }
    const QRect area = m_note->parentWidget()->rect();
    const int margin = m_note->fontMetrics().averageCharWidth() * 2;
    const int width = std::max(0, area.width() - 2 * margin);
    const int height = std::min(area.height(), m_note->heightForWidth(width));
    m_note->setGeometry(area.x() + margin, area.y() + margin, width, std::max(height, m_note->fontMetrics().height()));
}

void SettingsSearchField::highlight()
{
    for (const QPointer<QWidget> &shown : std::as_const(m_highlights)) {
        delete shown.data();
    }
    m_highlights.clear();
    QSet<std::pair<QTabBar *, int>> tabsShown;
    const auto highlightTab = [this, &tabsShown](QTabWidget *tabs, int tab) {
        if (!tabs || tab < 0 || tabsShown.contains({tabs->tabBar(), tab})) {
            return;
        }
        tabsShown.insert({tabs->tabBar(), tab});
        m_highlights.append(new MatchHighlight(tabs->tabBar(), tabs->tabBar(), tab));
    };
    for (const SettingsSearch::Match &match : std::as_const(m_matches)) {
        const Target &target = m_targets.at(match.entry);
        if (!match.direct || !target.widget) {
            continue;
        }
        QTabWidget *tabs = m_pages.at(target.page).tabs;
        highlightTab(tabs, target.tab);
        if (!tabs || target.widget != tabs->widget(target.tab)) {
            m_highlights.append(new MatchHighlight(target.widget));
        }
    }
}

int SettingsSearchField::bestOn(int page) const
{
    for (int index = 0; index < m_matches.size(); ++index) {
        if (m_targets.at(m_matches.at(index).entry).page == page) {
            return index;
        }
    }
    return -1;
}

void SettingsSearchField::open(const Target &target, bool focus)
{
    const Page &page = m_pages.at(target.page);
    QWidget *root = page.item->widget();
    m_opening = true;
    m_pageWidget->setCurrentPage(page.item);
    if (page.tabs && target.tab >= 0) {
        page.tabs->setCurrentIndex(target.tab);
    }
    // Select the tab holding the widget in each tab widget inside the page's tab too.
    for (QWidget *child = target.widget; child && child != root; child = child->parentWidget()) {
        auto *stack = qobject_cast<QStackedWidget *>(child->parentWidget());
        if (auto *tabs = stack ? qobject_cast<QTabWidget *>(stack->parentWidget()) : nullptr; tabs && tabs->indexOf(child) >= 0) {
            tabs->setCurrentWidget(child);
        }
    }
    m_opening = false;
    if (!focus) {
        return;
    }
    QWidget *widget = target.widget;
    if (!widget || (page.tabs && widget == page.tabs->widget(target.tab))) {
        // A page or tab: focus its tab, so a screen reader reads its name.
        if (page.tabs && page.tabs->tabBar()->isVisible()) {
            page.tabs->tabBar()->setFocus(Qt::OtherFocusReason);
        } else if (QAbstractItemView *view = sidebar()) {
            view->setFocus(Qt::OtherFocusReason);
        }
        return;
    }
    QWidget *control = focusableFor(widget, root);
    // The page lays out the tab just shown before it can scroll to the match.
    QTimer::singleShot(0, widget, [widget = QPointer<QWidget>(widget), control = QPointer<QWidget>(control)] {
        if (!widget) {
            return;
        }
        for (QWidget *parent = widget->parentWidget(); parent; parent = parent->parentWidget()) {
            if (auto *area = qobject_cast<QScrollArea *>(parent)) {
                area->ensureWidgetVisible(widget);
            }
        }
        if (control && control != widget && control->isVisible()) {
            for (QWidget *parent = control->parentWidget(); parent; parent = parent->parentWidget()) {
                if (auto *area = qobject_cast<QScrollArea *>(parent)) {
                    area->ensureWidgetVisible(control);
                }
            }
        }
    });
    if (control) {
        control->setFocus(Qt::OtherFocusReason);
    }
}

bool SettingsSearchField::focusBestMatch()
{
    if (m_matches.isEmpty()) {
        return false;
    }
    int best = -1;
    for (int page = 0; page < m_pages.size() && best < 0; ++page) {
        if (m_pages.at(page).item == m_pageWidget->currentPage()) {
            best = bestOn(page);
        }
    }
    open(m_targets.at(m_matches.at(std::max(best, 0)).entry), true);
    return true;
}

void SettingsSearchField::announce()
{
    if (!m_field || TextMatch::terms(m_field->text()).isEmpty()) {
        return;
    }
    if (m_matches.isEmpty()) {
        SettingsAccessibility::announce(m_field, i18nc("@info %1 is what was searched for", "No settings match “%1”.", m_field->text().trimmed()));
        return;
    }
    QSet<int> pages;
    for (const SettingsSearch::Match &match : std::as_const(m_matches)) {
        pages.insert(m_targets.at(match.entry).page);
    }
    SettingsAccessibility::announce(m_field, i18ncp("@info accessible announcement", "Matches on 1 page", "Matches on %1 pages", int(pages.size())));
}

bool SettingsSearchField::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_field && event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        const bool plainKey = !(key->modifiers() & ~Qt::KeypadModifier);
        if (plainKey && (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)) {
            // Return never presses OK from the search field.
            focusBestMatch();
            return true;
        }
        if (plainKey && key->key() == Qt::Key_Down) {
            if (QAbstractItemView *view = sidebar()) {
                view->setFocus(Qt::TabFocusReason);
                return true;
            }
        }
        if (plainKey && key->key() == Qt::Key_Escape && !m_field->text().isEmpty()) {
            m_field->clear();
            return true;
        }
    }
    if (m_watchedView && watched == m_watchedView->viewport() && event->type() == QEvent::Resize) {
        positionNote();
    }
    return QObject::eventFilter(watched, event);
}
