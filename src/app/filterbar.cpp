// SPDX-License-Identifier: GPL-3.0-or-later

#include "filterbar.h"

#include "filtersummary.h"
#include "motioneffects.h"
#include "settings.h"
#include "symbolicicon.h"
#include "uiconventions.h"

#include <KLocalizedString>

#include <QActionGroup>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>

FilterBar::FilterBar(QWidget *parent)
    : QWidget(parent)
    , m_text(new QLineEdit(this))
    , m_scopeButton(new QToolButton(this))
    , m_counts(new QLabel(this))
{
    m_scope = static_cast<NameFilter::Scope>(qBound(0, static_cast<int>(Settings::defaultFilterScope()), 2));
    m_text->setObjectName(QStringLiteral("filterText"));
    m_text->setPlaceholderText(i18nc("@info:placeholder", "Filter this folder by name…"));
    m_text->setToolTip(i18nc("@info:tooltip", "Hide the items of this folder whose names don't match. To look in subfolders or other locations, use Search."));
    m_text->setClearButtonEnabled(true);
    m_text->installEventFilter(this);
    connect(m_text, &QLineEdit::textChanged, this, [this] {
        Q_EMIT filterChanged(filter());
    });

    auto *menu = new QMenu(m_scopeButton);
    auto *group = new QActionGroup(menu);
    const QList<NameFilter::Scope> scopes{NameFilter::Scope::Files, NameFilter::Scope::Folders, NameFilter::Scope::FilesAndFolders};
    for (const NameFilter::Scope scope : scopes) {
        QAction *action = menu->addAction(FilterSummary::scopeText(scope));
        action->setCheckable(true);
        action->setChecked(scope == m_scope);
        action->setData(static_cast<int>(scope));
        group->addAction(action);
        connect(action, &QAction::triggered, this, [this, scope] {
            setScope(scope);
        });
    }
    m_scopeButton->setObjectName(QStringLiteral("filterScope"));
    m_scopeButton->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-filter")));
    // The scope shows as text, so it is visible without opening the menu.
    m_scopeButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_scopeButton->setAutoRaise(true);
    m_scopeButton->setPopupMode(QToolButton::InstantPopup);
    m_scopeButton->setMenu(menu);
    updateScopeButton();

    m_counts->setObjectName(QStringLiteral("filterCounts"));
    m_counts->setFocusPolicy(Qt::NoFocus);
    m_counts->hide();

    auto *closeButton = new QToolButton(this);
    closeButton->setObjectName(QStringLiteral("filterClose"));
    closeButton->setIcon(SymbolicIcon::fromTheme(QStringLiteral("dialog-close")));
    closeButton->setToolTip(i18nc("@info:tooltip", "Clear the name filter and close the filter bar. Hidden files and ignored names stay hidden."));
    closeButton->setAccessibleName(i18nc("@action:button accessible name", "Clear name filter"));
    closeButton->setAutoRaise(true);
    connect(closeButton, &QToolButton::clicked, this, &FilterBar::close);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(UiConventions::compactMargins());
    layout->addWidget(m_text, 1);
    layout->addWidget(m_counts);
    layout->addWidget(m_scopeButton);
    layout->addWidget(closeButton);
    hide();
}

NameFilter FilterBar::filter() const
{
    return NameFilter(m_text->text(), m_scope);
}

void FilterBar::setFilter(const NameFilter &filter)
{
    m_text->setText(filter.text());
    setScope(filter.scope());
    // A filter restored with a session, workspace, Activity or tab stays in
    // view, so it can't hide files without showing why (#863).
    if (!filter.isEmpty()) {
        show();
    }
}

void FilterBar::setSummary(const FilterSummary::Input &input)
{
    const QString counts = FilterSummary::countText(input);
    m_counts->setText(counts);
    const QString description = FilterSummary::description(input);
    m_counts->setToolTip(description);
    m_counts->setAccessibleName(counts);
    m_counts->setAccessibleDescription(description);
    m_counts->setVisible(!counts.isEmpty());
    m_text->setAccessibleDescription(description);
}

void FilterBar::open(const QString &typedText)
{
    // Growing open shows where the bar came from; without motion it appears at once.
    MotionEffects::reveal(this);
    if (!typedText.isEmpty()) {
        m_text->setText(m_text->text() + typedText);
    }
    m_text->setFocus();
}

void FilterBar::close()
{
    m_text->clear();
    MotionEffects::conceal(this);
    Q_EMIT closed();
}

void FilterBar::setEscapeKeepsFilter(bool keep)
{
    m_escapeKeepsFilter = keep;
}

bool FilterBar::escapeKeepsFilter() const
{
    return m_escapeKeepsFilter;
}

bool FilterBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_text && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Escape) {
            if (m_escapeKeepsFilter && !m_text->text().isEmpty()) {
                Q_EMIT leaveRequested();
            } else {
                close();
            }
            return true;
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            Q_EMIT activateFirstRequested();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FilterBar::setScope(NameFilter::Scope scope)
{
    m_scope = scope;
    for (QAction *action : m_scopeButton->menu()->actions()) {
        action->setChecked(action->data().toInt() == static_cast<int>(scope));
    }
    updateScopeButton();
    Q_EMIT filterChanged(filter());
}

void FilterBar::updateScopeButton()
{
    const QString scope = FilterSummary::scopeText(m_scope);
    m_scopeButton->setText(scope);
    m_scopeButton->setToolTip(i18nc("@info:tooltip %1 is Files, Folders or Files and Folders", "The filter applies to: %1. Click to change.", scope));
    m_scopeButton->setAccessibleName(i18nc("@action:button accessible name, %1 is Files, Folders or Files and Folders", "Filter applies to %1", scope));
}
