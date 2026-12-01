// SPDX-License-Identifier: GPL-3.0-or-later

#include "adaptivescrollarea.h"

#include <QScrollBar>

AdaptiveScrollArea::AdaptiveScrollArea(QWidget *content, QWidget *parent)
    : QScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setWidget(content);
}

QSize AdaptiveScrollArea::minimumSizeHint() const
{
    const int frame = 2 * frameWidth();
    const QSize floor(fontMetrics().averageCharWidth() * MinimumColumns, fontMetrics().lineSpacing() * MinimumLines);
    if (!widget()) {
        return floor;
    }
    const QSize content = widget()->minimumSizeHint().expandedTo(widget()->minimumSize());
    QSize size = content.boundedTo(floor);
    // Reserve room for a scroll bar in each direction the content overflows.
    if (content.width() > size.width()) {
        size.rheight() += horizontalScrollBar()->sizeHint().height();
    }
    if (content.height() > size.height()) {
        size.rwidth() += verticalScrollBar()->sizeHint().width();
    }
    return size + QSize(frame, frame);
}
