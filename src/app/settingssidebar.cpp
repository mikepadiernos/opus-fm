// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingssidebar.h"

#include <KPageWidget>
#include <KPageWidgetModel>

#include <QAbstractItemView>
#include <QEvent>
#include <QHelpEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolTip>

namespace
{
/// Draws only the page icons, and shows each page's name as its tooltip.
class IconOnlyDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override
    {
        if (event && event->type() == QEvent::ToolTip && index.isValid() && index.data(Qt::ToolTipRole).toString().isEmpty()) {
            QToolTip::showText(event->globalPos(), index.data(Qt::DisplayRole).toString(), view);
            return true;
        }
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    }

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        option->text.clear();
        option->features &= ~QStyleOptionViewItem::HasDisplay;
        option->decorationAlignment = Qt::AlignCenter;
        option->decorationPosition = QStyleOptionViewItem::Top;
    }
};
}

SettingsSidebar::SettingsSidebar(KPageWidget *pages, QObject *parent)
    : QObject(parent)
    , m_pages(pages)
    , m_iconDelegate(new IconOnlyDelegate(this))
{
    pages->installEventFilter(this);
    connect(pages, &KPageWidget::currentPageChanged, this, &SettingsSidebar::scheduleUpdate);
    // KDE Frameworks sets the list's width again when the model's layout changes.
    connect(pages->model(), &QAbstractItemModel::layoutChanged, this, &SettingsSidebar::keepCompactWidth, Qt::QueuedConnection);
    scheduleUpdate();
}

bool SettingsSidebar::isCompact() const
{
    return m_compact;
}

QAbstractItemView *SettingsSidebar::view() const
{
    if (!m_pages) {
        return nullptr;
    }
    const auto views = m_pages->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
    for (QAbstractItemView *candidate : views) {
        if (candidate->model() && !candidate->isHidden()) {
            return candidate;
        }
    }
    return nullptr;
}

QScrollArea *SettingsSidebar::pageArea() const
{
    KPageWidgetItem *item = m_pages ? m_pages->currentPage() : nullptr;
    QWidget *page = item ? item->widget() : nullptr;
    if (!page) {
        return nullptr;
    }
    // The innermost visible scroll area holds what the page shows now, such as the current tab.
    const auto areas = page->findChildren<QScrollArea *>();
    QScrollArea *found = qobject_cast<QScrollArea *>(page);
    for (QScrollArea *area : areas) {
        if (area->isVisible() && area->widget() && (!found || found->isAncestorOf(area))) {
            found = area;
        }
    }
    return found;
}

bool SettingsSidebar::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize || event->type() == QEvent::Show || event->type() == QEvent::LayoutRequest) {
        scheduleUpdate();
    } else if (event->type() == QEvent::FontChange && watched == m_view) {
        // KDE Frameworks sets the list's width again when its font changes.
        QTimer::singleShot(0, this, &SettingsSidebar::keepCompactWidth);
    }
    return QObject::eventFilter(watched, event);
}

void SettingsSidebar::scheduleUpdate()
{
    if (!m_scheduled) {
        m_scheduled = true;
        QTimer::singleShot(0, this, [this] {
            m_scheduled = false;
            update();
        });
    }
}

void SettingsSidebar::update()
{
    QAbstractItemView *current = view();
    if (current != m_view) {
        // The face type was changed, which replaces the list.
        if (m_view) {
            m_view->removeEventFilter(this);
        }
        m_view = current;
        m_compact = false;
        m_fullDelegate.clear();
        if (m_view) {
            m_view->installEventFilter(this);
        }
    }
    QScrollArea *area = pageArea();
    if (area != m_watchedArea) {
        if (m_watchedArea) {
            m_watchedArea->removeEventFilter(this);
        }
        m_watchedArea = area;
        if (area) {
            // The page's tabs and growing groups change what it needs.
            area->installEventFilter(this);
        }
    }
    if (!m_view || !area || !area->widget()) {
        return;
    }
    if (!m_compact) {
        m_fullWidth = m_view->width();
    }
    const int needed = area->widget()->minimumSizeHint().width();
    const int shown = area->viewport()->width();
    if (!m_compact) {
        if (needed > shown) {
            setCompact(m_view, true);
        }
        return;
    }
    // Expanding takes back the room the collapsed list gave, so the page must fit without it.
    if (needed <= shown - (m_fullWidth - m_view->width())) {
        setCompact(m_view, false);
    }
}

void SettingsSidebar::setCompact(QAbstractItemView *view, bool compact)
{
    if (compact == m_compact) {
        return;
    }
    m_compact = compact;
    if (compact) {
        m_fullDelegate = view->itemDelegate();
        view->setItemDelegate(m_iconDelegate);
        keepCompactWidth();
    } else {
        view->setItemDelegate(m_fullDelegate ? m_fullDelegate.data() : nullptr);
        view->setFixedWidth(m_fullWidth);
    }
    view->setProperty("opusfmCompact", compact);
    view->doItemsLayout();
}

void SettingsSidebar::keepCompactWidth()
{
    if (!m_compact || !m_view) {
        return;
    }
    const int scrollBar = m_view->verticalScrollBar()->isVisible() ? m_view->verticalScrollBar()->sizeHint().width() : 0;
    m_view->setFixedWidth(m_view->sizeHintForColumn(0) + scrollBar + 2 * m_view->frameWidth() + 5);
}
