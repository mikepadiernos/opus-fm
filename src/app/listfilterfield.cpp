// SPDX-License-Identifier: GPL-3.0-or-later

#include "listfilterfield.h"
#include "settingsaccessibility.h"
#include "textmatch.h"

#include <KLocalizedString>

#include <QAbstractItemModel>
#include <QEvent>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QListView>
#include <QSet>
#include <QTableView>
#include <QTreeView>

ListFilterField::ListFilterField(QAbstractItemView *view, const QString &label, const QString &placeholder, QWidget *parent)
    : QLineEdit(parent)
    , m_view(view)
{
    setObjectName(view->objectName() + QStringLiteral("Filter"));
    setAccessibleName(label);
    setPlaceholderText(placeholder);
    setToolTip(i18nc("@info:tooltip",
                     "Show only the entries that contain every word typed, ignoring case and accents. Clear the filter to show every "
                     "entry again; the entries themselves don't change."));
    setClearButtonEnabled(true);
    view->viewport()->installEventFilter(this);

    m_refilter.setSingleShot(true);
    m_refilter.setInterval(0);
    m_refilter.callOnTimeout(this, &ListFilterField::refilter);
    m_announcement.setSingleShot(true);
    m_announcement.setInterval(700);
    m_announcement.callOnTimeout(this, &ListFilterField::announce);

    connect(this, &QLineEdit::textChanged, this, [this] {
        refilter();
        if (TextMatch::terms(text()).isEmpty()) {
            m_announcement.stop();
        } else {
            m_announcement.start();
        }
    });
    // Lists that are filled again, or whose entries change, are filtered again once they are done.
    if (QAbstractItemModel *model = view->model()) {
        const auto later = [this] {
            m_refilter.start();
        };
        connect(model, &QAbstractItemModel::modelReset, this, later);
        connect(model, &QAbstractItemModel::rowsInserted, this, later);
        connect(model, &QAbstractItemModel::rowsRemoved, this, later);
        connect(model, &QAbstractItemModel::layoutChanged, this, later);
        connect(model, &QAbstractItemModel::dataChanged, this, [this, later](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
            if (!TextMatch::terms(text()).isEmpty() && (roles.isEmpty() || roles.contains(Qt::DisplayRole))) {
                later();
            }
        });
    }
}

void ListFilterField::setExcluded(ListFilter::Excluded excluded)
{
    m_excluded = std::move(excluded);
    refilter();
}

void ListFilterField::refilter()
{
    m_refilter.stop();
    if (!m_view || !m_view->model()) {
        return;
    }
    const ListFilter::Result result = ListFilter::apply(*m_view->model(), text(), m_excluded);
    const QSet<QPersistentModelIndex> hide(result.hidden.cbegin(), result.hidden.cend());
    for (const QPersistentModelIndex &index : std::as_const(m_hidden)) {
        if (index.isValid() && !hide.contains(index)) {
            setRowHidden(index, false);
        }
    }
    for (const QPersistentModelIndex &index : result.hidden) {
        setRowHidden(index, true);
    }
    m_hidden = result.hidden;
    m_matches = int(result.matches.size());
    m_firstMatch = result.matches.isEmpty() ? QPersistentModelIndex() : result.matches.first();
    if (auto *tree = qobject_cast<QTreeView *>(m_view)) {
        for (const QPersistentModelIndex &match : result.matches) {
            for (QModelIndex parent = match.parent(); parent.isValid(); parent = parent.parent()) {
                tree->expand(parent);
            }
        }
    }
    showNote(!TextMatch::terms(text()).isEmpty() && result.matches.isEmpty());
}

void ListFilterField::setRowHidden(const QModelIndex &index, bool hidden)
{
    if (auto *tree = qobject_cast<QTreeView *>(m_view)) {
        tree->setRowHidden(index.row(), index.parent(), hidden);
    } else if (auto *list = qobject_cast<QListView *>(m_view)) {
        list->setRowHidden(index.row(), hidden);
    } else if (auto *table = qobject_cast<QTableView *>(m_view)) {
        table->setRowHidden(index.row(), hidden);
    }
}

void ListFilterField::showNote(bool shown)
{
    if (shown && !m_note) {
        m_note = new QLabel(m_view->viewport());
        m_note->setObjectName(QLatin1String(NoMatchName));
        m_note->setWordWrap(true);
        m_note->setTextFormat(Qt::PlainText);
        m_note->setAlignment(Qt::AlignCenter);
        m_note->setForegroundRole(QPalette::PlaceholderText);
    }
    if (!m_note) {
        return;
    }
    if (shown) {
        m_note->setText(i18nc("@info %1 is what the list was filtered by", "No entries match “%1”.", text().trimmed()));
        positionNote();
    }
    m_note->setVisible(shown);
}

void ListFilterField::positionNote()
{
    if (!m_note || !m_note->parentWidget()) {
        return;
    }
    const QRect area = m_note->parentWidget()->rect();
    const int margin = m_note->fontMetrics().averageCharWidth() * 2;
    const int width = std::max(0, area.width() - 2 * margin);
    const int height = std::max(m_note->heightForWidth(width), m_note->fontMetrics().height());
    m_note->setGeometry(area.x() + margin, area.y() + margin, width, std::min(height, std::max(0, area.height() - 2 * margin)));
}

void ListFilterField::announce()
{
    if (TextMatch::terms(text()).isEmpty()) {
        return;
    }
    SettingsAccessibility::announce(this,
                                    m_matches == 0 ? i18nc("@info %1 is what the list was filtered by", "No entries match “%1”.", text().trimmed())
                                                   : i18ncp("@info accessible announcement", "1 entry matches", "%1 entries match", m_matches));
}

void ListFilterField::focusView()
{
    if (!m_view) {
        return;
    }
    const QModelIndex current = m_view->currentIndex();
    bool hidden = !current.isValid();
    for (QModelIndex row = current.siblingAtColumn(0); row.isValid() && !hidden; row = row.parent()) {
        hidden = m_hidden.contains(QPersistentModelIndex(row));
    }
    if (hidden && m_firstMatch.isValid() && m_view->selectionModel()) {
        // Moves the current row without selecting it, so nothing that follows the selection changes.
        m_view->selectionModel()->setCurrentIndex(m_firstMatch, QItemSelectionModel::NoUpdate);
    }
    m_view->setFocus(Qt::TabFocusReason);
}

void ListFilterField::keyPressEvent(QKeyEvent *event)
{
    const bool plainKey = !(event->modifiers() & ~Qt::KeypadModifier);
    if (plainKey && (event->key() == Qt::Key_Down || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)) {
        // Return moves to the list rather than pressing the dialog's default button.
        focusView();
        event->accept();
        return;
    }
    if (plainKey && event->key() == Qt::Key_Escape && !text().isEmpty()) {
        // Only an empty field lets Escape close the dialog.
        clear();
        event->accept();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

bool ListFilterField::eventFilter(QObject *watched, QEvent *event)
{
    if (m_view && watched == m_view->viewport() && event->type() == QEvent::Resize) {
        positionNote();
    }
    return QLineEdit::eventFilter(watched, event);
}
