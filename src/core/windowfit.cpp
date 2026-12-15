// SPDX-License-Identifier: GPL-3.0-or-later

#include "windowfit.h"

#include <algorithm>

namespace WindowFit
{
QRect fitted(const QRect &requested, const QList<QRect> &available)
{
    if (requested.isEmpty()) {
        return requested;
    }
    const QRect *best = nullptr;
    qint64 bestOverlap = -1;
    for (const QRect &area : available) {
        if (area.isEmpty()) {
            continue;
        }
        if (area.contains(requested)) {
            return requested;
        }
        const QRect overlap = area.intersected(requested);
        const qint64 size = overlap.isEmpty() ? 0 : qint64(overlap.width()) * overlap.height();
        if (size > bestOverlap) {
            bestOverlap = size;
            best = &area;
        }
    }
    if (!best) {
        return requested;
    }
    const int width = std::min(requested.width(), best->width());
    const int height = std::min(requested.height(), best->height());
    const int x = std::clamp(requested.x(), best->x(), best->x() + best->width() - width);
    const int y = std::clamp(requested.y(), best->y(), best->y() + best->height() - height);
    return QRect(x, y, width, height);
}

QRect geometryToSave(const QRect &requested, const QRect &applied, const QRect &current)
{
    return requested.isValid() && current == applied ? requested : current;
}
}
