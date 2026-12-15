// SPDX-License-Identifier: GPL-3.0-or-later

#include "adaptivescrollarea.h"

#include <QCoreApplication>
#include <QEvent>
#include <QScrollBar>

AdaptiveScrollArea::AdaptiveScrollArea(QWidget *content, QWidget *parent)
    : QScrollArea(parent)
{
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setWidget(content);
    followHeightForWidth();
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

bool AdaptiveScrollArea::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == widget() && event->type() == QEvent::LayoutRequest) {
        followHeightForWidth();
        QCoreApplication::postEvent(this, new QEvent(QEvent::LayoutRequest));
    }
    return QScrollArea::eventFilter(watched, event);
}

void AdaptiveScrollArea::followHeightForWidth()
{
    // QScrollArea gives content the height it needs at its width only when the
    // content's layout or size policy says it depends on the width. A tab
    // widget has neither, so wrapped text in its tabs would be squeezed.
    QWidget *content = widget();
    if (!content || content->layout()) {
        return;
    }
    QSizePolicy policy = content->sizePolicy();
    if (policy.hasHeightForWidth() != content->hasHeightForWidth()) {
        policy.setHeightForWidth(content->hasHeightForWidth());
        content->setSizePolicy(policy);
    }
}
