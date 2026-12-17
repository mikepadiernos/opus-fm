// SPDX-License-Identifier: GPL-3.0-or-later

#include "detailsview.h"

#include "treelines.h"

#include <KDirModel>
#include <KFileItemDelegate>

#include <QApplication>
#include <QHeaderView>
#include <QMouseEvent>
#include <QRubberBand>

DetailsView::DetailsView(QWidget *parent)
    : QTreeView(parent)
    , m_band(new QRubberBand(QRubberBand::Rectangle, viewport()))
{
}

bool DetailsView::dragFromAnywhere() const
{
    return m_dragFromAnywhere;
}

void DetailsView::setDragFromAnywhere(bool enabled)
{
    m_dragFromAnywhere = enabled;
}

void DetailsView::setOpenFromAnywhere(bool enabled)
{
    m_openFromAnywhere = enabled;
}

QModelIndex DetailsView::rowIndexAt(const QPoint &pos) const
{
    const QModelIndex index = indexAt(pos);
    if (index.isValid() || !m_openFromAnywhere || !viewport()->rect().contains(pos)) {
        return index;
    }
    if (header()->logicalIndexAt(pos.x()) >= 0) {
        return {};
    }
    for (int section = 0; section < header()->count(); ++section) {
        if (header()->isSectionHidden(section)) {
            continue;
        }
        const int left = qMax(0, header()->sectionViewportPosition(section));
        const int right = qMin(viewport()->width() - 1, header()->sectionViewportPosition(section) + header()->sectionSize(section) - 1);
        if (left <= right) {
            const QModelIndex row = indexAt(QPoint((left + right) / 2, pos.y()));
            if (row.isValid()) {
                return row;
            }
        }
    }
    return {};
}

bool DetailsView::isOnEmptyPartOfRow(const QPoint &pos) const
{
    const QModelIndex index = rowIndexAt(pos);
    if (!index.isValid()) {
        return false;
    }
    const QModelIndex name = index.siblingAtColumn(KDirModel::Name);
    const QRect nameRect = visualRect(name);
    if ((layoutDirection() == Qt::LeftToRight && pos.x() < nameRect.left()) || (layoutDirection() == Qt::RightToLeft && pos.x() > nameRect.right())) {
        return false;
    }
    auto *delegate = qobject_cast<KFileItemDelegate *>(itemDelegateForIndex(name));
    if (!delegate) {
        return false;
    }
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.rect = nameRect;
    return !delegate->shape(option, name).contains(pos);
}

void DetailsView::mousePressEvent(QMouseEvent *event)
{
    const QPoint pos = event->position().toPoint();
    const QModelIndex row = rowIndexAt(pos);
    if (m_dragFromAnywhere && m_openFromAnywhere && event->button() == Qt::LeftButton && !indexAt(pos).isValid() && row.isValid()) {
        // Translate trailing space to a cell while preserving the drag distance.
        m_translatedIndex = row;
        m_translatedOrigin = pos;
        m_translatedPosition = QPoint(visualRect(row).intersected(viewport()->rect()).center().x(), pos.y());
        QMouseEvent press(QEvent::MouseButtonPress,
                          m_translatedPosition,
                          viewport()->mapToGlobal(m_translatedPosition),
                          event->button(),
                          event->buttons(),
                          event->modifiers());
        QTreeView::mousePressEvent(&press);
        return;
    }
    if (m_dragFromAnywhere || event->button() != Qt::LeftButton || !isOnEmptyPartOfRow(pos)) {
        QTreeView::mousePressEvent(event);
        return;
    }
    m_bandPending = true;
    m_bandOrigin = pos;
    m_bandPressedIndex = rowIndexAt(pos);
    m_clickPosition = indexAt(pos).isValid() ? pos : QPoint(visualRect(m_bandPressedIndex).intersected(viewport()->rect()).center().x(), pos.y());
    m_pressModifiers = event->modifiers();
    m_bandKeepsSelection = event->modifiers() & Qt::ControlModifier;
    setFocus(Qt::MouseFocusReason);
}

void DetailsView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (m_translatedIndex.isValid()) {
        QMouseEvent doubleClick(QEvent::MouseButtonDblClick,
                                m_translatedPosition,
                                viewport()->mapToGlobal(m_translatedPosition),
                                event->button(),
                                event->buttons(),
                                event->modifiers());
        QTreeView::mouseDoubleClickEvent(&doubleClick);
        return;
    }
    if (!m_openFromAnywhere || !m_bandPending || !m_bandPressedIndex.isValid()) {
        QTreeView::mouseDoubleClickEvent(event);
        return;
    }
    QMouseEvent press(QEvent::MouseButtonPress, m_clickPosition, viewport()->mapToGlobal(m_clickPosition), Qt::LeftButton, Qt::LeftButton, m_pressModifiers);
    QTreeView::mousePressEvent(&press);
    m_bandPending = false;
    QMouseEvent doubleClick(QEvent::MouseButtonDblClick,
                            m_clickPosition,
                            viewport()->mapToGlobal(m_clickPosition),
                            event->button(),
                            event->buttons(),
                            event->modifiers());
    QTreeView::mouseDoubleClickEvent(&doubleClick);
}

void DetailsView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_translatedIndex.isValid()) {
        const QPoint pos = m_translatedPosition + event->position().toPoint() - m_translatedOrigin;
        QMouseEvent move(QEvent::MouseMove, pos, viewport()->mapToGlobal(pos), event->button(), event->buttons(), event->modifiers());
        QTreeView::mouseMoveEvent(&move);
        return;
    }
    if (!m_bandPending) {
        QTreeView::mouseMoveEvent(event);
        return;
    }
    const QPoint pos = event->position().toPoint();
    if (!m_band->isVisible() && (pos - m_bandOrigin).manhattanLength() < QApplication::startDragDistance()) {
        return;
    }
    m_band->setGeometry(QRect(m_bandOrigin, pos).normalized());
    m_band->show();
    selectRowsInBand(pos, m_bandKeepsSelection);
}

void DetailsView::drawBranches(QPainter *painter, const QRect &rect, const QModelIndex &index) const
{
    if (!TreeLines::drawBranches(this, painter, rect, index)) {
        QTreeView::drawBranches(painter, rect, index);
    }
}

void DetailsView::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_translatedIndex.isValid()) {
        const bool sameRow = rowIndexAt(event->position().toPoint()).siblingAtColumn(0) == QModelIndex(m_translatedIndex).siblingAtColumn(0);
        const QPoint pos = sameRow ? m_translatedPosition : event->position().toPoint();
        m_translatedIndex = QModelIndex();
        QMouseEvent release(QEvent::MouseButtonRelease, pos, viewport()->mapToGlobal(pos), event->button(), event->buttons(), event->modifiers());
        QTreeView::mouseReleaseEvent(&release);
        return;
    }
    if (!m_bandPending) {
        QTreeView::mouseReleaseEvent(event);
        return;
    }
    if (!m_band->isVisible() && m_bandPressedIndex.isValid()) {
        if (m_openFromAnywhere) {
            // Forward a click only after it has not become a selection rectangle.
            QMouseEvent press(QEvent::MouseButtonPress,
                              m_clickPosition,
                              viewport()->mapToGlobal(m_clickPosition),
                              Qt::LeftButton,
                              Qt::LeftButton,
                              m_pressModifiers);
            QMouseEvent release(QEvent::MouseButtonRelease,
                                m_clickPosition,
                                viewport()->mapToGlobal(m_clickPosition),
                                event->button(),
                                event->buttons(),
                                event->modifiers());
            m_bandPending = false;
            QTreeView::mousePressEvent(&press);
            QTreeView::mouseReleaseEvent(&release);
            return;
        }
        selectionModel()->setCurrentIndex(m_bandPressedIndex,
                                          (m_bandKeepsSelection ? QItemSelectionModel::Toggle : QItemSelectionModel::ClearAndSelect)
                                              | QItemSelectionModel::Rows);
    }
    m_band->hide();
    m_bandPending = false;
}

void DetailsView::selectRowsInBand(const QPoint &pos, bool keepSelection)
{
    const QRect band = QRect(m_bandOrigin, pos).normalized();
    QItemSelection rows;
    for (QModelIndex index = indexAt(QPoint(0, band.top())); index.isValid(); index = indexBelow(index)) {
        const QRect row = visualRect(index);
        if (row.top() > band.bottom()) {
            break;
        }
        if (row.bottom() >= band.top()) {
            rows.select(index, index);
        }
    }
    if (rows.isEmpty() && !keepSelection) {
        selectionModel()->clearSelection();
        return;
    }
    selectionModel()->select(rows, (keepSelection ? QItemSelectionModel::Select : QItemSelectionModel::ClearAndSelect) | QItemSelectionModel::Rows);
}
