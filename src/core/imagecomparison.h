// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPointF>
#include <QSizeF>
#include <QTransform>

/**
 * The view geometry shared by the two sides of the gallery's image comparison.
 *
 * Zoom is relative to fitting each image in its own view and the centre is a
 * position relative to the image's size, so linked views show the same part of
 * two versions of an image even when their pixel sizes differ. Rotation turns
 * the view only; the images are never changed.
 */
namespace ImageComparison
{
constexpr qreal minimumZoom = 0.125;
constexpr qreal maximumZoom = 64.0;

struct Viewport {
    /// Magnification relative to fitting the image in the view; 1 fits it.
    qreal zoom = 1.0;
    /// The point of the image at the view's centre, from (0, 0) at its top
    /// left to (1, 1) at its bottom right, before rotation.
    QPointF centre{0.5, 0.5};
    /// Clockwise rotation of the view in degrees: 0, 90, 180 or 270.
    int rotation = 0;

    bool operator==(const Viewport &other) const = default;
};

/// Returns @p degrees as a clockwise quarter turn from 0 to 270, rounding to
/// the nearest quarter.
int normalizedRotation(int degrees);

/// The scale that fits @p image, rotated by @p rotation, in @p view, or 0 when
/// either is empty.
qreal fitScale(const QSizeF &image, const QSizeF &view, int rotation);

/// The view transform that shows @p image in @p view as @p viewport describes.
QTransform transform(const QSizeF &image, const QSizeF &view, const Viewport &viewport);

/// The point of @p image at @p viewport's centre, in image coordinates.
QPointF scenePoint(const QSizeF &image, const Viewport &viewport);

/// @p point of @p image as a relative centre, limited to the image.
QPointF relativeCentre(const QSizeF &image, const QPointF &point);

/// @p viewport with its zoom multiplied by @p factor, within the zoom limits.
Viewport zoomed(Viewport viewport, qreal factor);

/// @p viewport turned clockwise by @p degrees.
Viewport rotated(Viewport viewport, int degrees);
}
