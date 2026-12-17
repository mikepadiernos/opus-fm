// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QRect>

/**
 * Keeps restored window geometry usable when the display configuration has
 * changed since it was saved, for example after a display was disconnected
 * or its resolution or scale changed.
 */
namespace WindowFit
{
/**
 * Returns @p requested moved and, if needed, shrunk so that it lies inside
 * one of the @p available screen areas: the area it overlaps most, or the
 * first area when it overlaps none. @p requested is returned unchanged when
 * it already lies inside an area, is empty or there are no valid areas.
 */
QRect fitted(const QRect &requested, const QList<QRect> &available);

/**
 * Returns the geometry to save for a window that was given @p applied when
 * @p requested was restored and now has @p current. While the window keeps
 * the fitted geometry, the original request is kept, so that it applies
 * again once its display returns; once the user moves or resizes the window,
 * its current geometry is saved instead.
 */
QRect geometryToSave(const QRect &requested, const QRect &applied, const QRect &current);
}
