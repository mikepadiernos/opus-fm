// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QSplitter>

/**
 * A splitter whose dividers return the two widgets beside them to their
 * default balance when double-clicked, so a layout dragged into an awkward
 * shape can be recovered without resetting every size.
 */
class RebalancingSplitter : public QSplitter
{
    Q_OBJECT

public:
    explicit RebalancingSplitter(Qt::Orientation orientation, QWidget *parent = nullptr);

    /// Sets the default weight of the widget at each index; missing weights count as 1.
    void setDefaultWeights(const QList<int> &weights);
    QList<int> defaultWeights() const;

    /**
     * Splits the space of the visible widgets on either side of the handle
     * at @p handleIndex by their default weights. Does nothing when either
     * side has no visible widget.
     */
    void rebalanceAt(int handleIndex);

protected:
    QSplitterHandle *createHandle() override;

private:
    QList<int> m_defaultWeights;
};
