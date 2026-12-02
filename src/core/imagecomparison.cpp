// SPDX-License-Identifier: GPL-3.0-or-later

#include "imagecomparison.h"

#include <algorithm>
#include <cmath>

namespace ImageComparison
{
int normalizedRotation(int degrees)
{
    const int quarters = int(std::lround(degrees / 90.0)) % 4;
    return (quarters + 4) % 4 * 90;
}

qreal fitScale(const QSizeF &image, const QSizeF &view, int rotation)
{
    if (image.isEmpty() || view.isEmpty()) {
        return 0;
    }
    const QSizeF turned = normalizedRotation(rotation) % 180 ? image.transposed() : image;
    return std::min(view.width() / turned.width(), view.height() / turned.height());
}

QTransform transform(const QSizeF &image, const QSizeF &view, const Viewport &viewport)
{
    const qreal scale = fitScale(image, view, viewport.rotation) * std::clamp(viewport.zoom, minimumZoom, maximumZoom);
    if (scale <= 0) {
        return {};
    }
    QTransform result;
    result.rotate(normalizedRotation(viewport.rotation));
    result.scale(scale, scale);
    return result;
}

QPointF scenePoint(const QSizeF &image, const Viewport &viewport)
{
    const QPointF centre = relativeCentre(QSizeF(1, 1), viewport.centre);
    return {centre.x() * image.width(), centre.y() * image.height()};
}

QPointF relativeCentre(const QSizeF &image, const QPointF &point)
{
    if (image.isEmpty()) {
        return {0.5, 0.5};
    }
    const qreal x = std::isfinite(point.x()) ? point.x() / image.width() : 0.5;
    const qreal y = std::isfinite(point.y()) ? point.y() / image.height() : 0.5;
    return {std::clamp(x, 0.0, 1.0), std::clamp(y, 0.0, 1.0)};
}

Viewport zoomed(Viewport viewport, qreal factor)
{
    if (factor > 0 && std::isfinite(factor)) {
        viewport.zoom = std::clamp(viewport.zoom * factor, minimumZoom, maximumZoom);
    }
    return viewport;
}

Viewport rotated(Viewport viewport, int degrees)
{
    viewport.rotation = normalizedRotation(viewport.rotation + degrees);
    return viewport;
}
}
