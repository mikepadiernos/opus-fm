// SPDX-License-Identifier: GPL-3.0-or-later

#include "rebalancingsplitter.h"

#include "panelextent.h"

#include <KLocalizedString>

#include <QMouseEvent>
#include <QSplitterHandle>

namespace
{
class RebalancingHandle : public QSplitterHandle
{
public:
    RebalancingHandle(Qt::Orientation orientation, RebalancingSplitter *parent)
        : QSplitterHandle(orientation, parent)
    {
        setToolTip(i18nc("@info:tooltip", "Drag to resize. Double-click to restore the default balance."));
    }

protected:
    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            QSplitterHandle::mouseDoubleClickEvent(event);
            return;
        }
        auto *owner = static_cast<RebalancingSplitter *>(splitter());
        owner->rebalanceAt(owner->indexOf(this));
        event->accept();
    }
};

int extent(const QWidget *widget, Qt::Orientation orientation)
{
    const QSize minimum = widget->minimumSize().expandedTo(widget->minimumSizeHint());
    return orientation == Qt::Horizontal ? minimum.width() : minimum.height();
}
}

RebalancingSplitter::RebalancingSplitter(Qt::Orientation orientation, QWidget *parent)
    : QSplitter(orientation, parent)
{
}

void RebalancingSplitter::setDefaultWeights(const QList<int> &weights)
{
    m_defaultWeights = weights;
}

QList<int> RebalancingSplitter::defaultWeights() const
{
    return m_defaultWeights;
}

void RebalancingSplitter::rebalanceAt(int handleIndex)
{
    // A handle shares its index with the widget after it.
    int first = handleIndex - 1;
    while (first >= 0 && widget(first)->isHidden()) {
        --first;
    }
    int second = handleIndex;
    while (second >= 0 && second < count() && widget(second)->isHidden()) {
        ++second;
    }
    if (first < 0 || second < 0 || second >= count()) {
        return;
    }
    QList<int> sizes = this->sizes();
    const auto [firstSize, secondSize] = PanelExtent::rebalanced(sizes.at(first) + sizes.at(second),
                                                                 m_defaultWeights.value(first, 1),
                                                                 m_defaultWeights.value(second, 1),
                                                                 extent(widget(first), orientation()),
                                                                 extent(widget(second), orientation()));
    sizes[first] = firstSize;
    sizes[second] = secondSize;
    setSizes(sizes);
    // Report the change as a divider move, so listeners treat it like a drag.
    const QWidget *moved = handle(second);
    Q_EMIT splitterMoved(orientation() == Qt::Horizontal ? moved->x() : moved->y(), second);
}

QSplitterHandle *RebalancingSplitter::createHandle()
{
    return new RebalancingHandle(orientation(), this);
}
