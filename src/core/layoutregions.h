// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <Qt>

/**
 * The five-region window layout of the interface design (#583): a header,
 * three columns and a footer.
 *
 * The header holds the menu bar and toolbars, and the middle column the file
 * panes. The side columns and footer are the main window's left, right and
 * bottom dock areas; the bottom area takes both bottom corners, so the footer
 * spans the window under all three columns. Panes outside these regions float
 * in their own window or slide over the active pane.
 */
namespace LayoutRegions
{
enum class Region {
    Header,
    LeftColumn,
    MiddleColumn,
    RightColumn,
    Footer,
};

enum class Pane {
    Files,
    Navigation,
    Information,
    Preview,
    Editor,
    Metadata,
    Terminal,
    Search,
    Tags,
};

/// The fixed regions a pane can be placed in.
QList<Region> regions(Pane pane);
/// Whether the pane can also leave the fixed regions in a window of its own.
bool canFloat(Pane pane);
/// The dock areas for the side columns and footer a pane can be placed in.
Qt::DockWidgetAreas dockAreas(Pane pane);

/// The dock area for a side column or the footer; none for other regions.
Qt::DockWidgetArea dockArea(Region region);
/// The region a dock area forms.
Region region(Qt::DockWidgetArea area);
/// Whether a panel docked in an area is sized across the window, by its width,
/// rather than down it, by its height.
bool sizedAcross(Qt::DockWidgetArea area);
/// The state key storing the size of a docked panel in an area, such as
/// "PreviewDockLeft". The footer keeps the earlier "Below" suffix.
QString dockSizeKey(const QString &name, Qt::DockWidgetArea area);

/// The dock area for a panel placement with Left, Below and Right values.
template<typename Placement>
Qt::DockWidgetArea placementDockArea(Placement placement)
{
    return placement == Placement::Left ? Qt::LeftDockWidgetArea : placement == Placement::Below ? Qt::BottomDockWidgetArea : Qt::RightDockWidgetArea;
}

/// The panel placement for a dock area, or the fallback for other areas.
template<typename Placement>
Placement dockPlacement(Qt::DockWidgetArea area, Placement fallback)
{
    switch (area) {
    case Qt::LeftDockWidgetArea:
        return Placement::Left;
    case Qt::RightDockWidgetArea:
        return Placement::Right;
    case Qt::BottomDockWidgetArea:
        return Placement::Below;
    default:
        return fallback;
    }
}
}
