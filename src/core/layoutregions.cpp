// SPDX-License-Identifier: GPL-3.0-or-later

#include "layoutregions.h"

namespace LayoutRegions
{
QList<Region> regions(Pane pane)
{
    switch (pane) {
    case Pane::Files:
    case Pane::Terminal:
    case Pane::Search:
        return {Region::MiddleColumn};
    case Pane::Navigation:
    case Pane::Information:
        return {Region::LeftColumn, Region::RightColumn};
    case Pane::Preview:
    case Pane::Editor:
        return {Region::LeftColumn, Region::MiddleColumn, Region::RightColumn, Region::Footer};
    case Pane::Metadata:
    case Pane::Tags:
        return {Region::LeftColumn, Region::RightColumn, Region::Footer};
    }
    return {};
}

bool canFloat(Pane pane)
{
    // The second file pane can pop out into a window, and the editor and
    // metadata editor can open in a separate window.
    return pane == Pane::Files || pane == Pane::Editor || pane == Pane::Metadata;
}

Qt::DockWidgetAreas dockAreas(Pane pane)
{
    Qt::DockWidgetAreas areas;
    for (const Region r : regions(pane)) {
        areas |= dockArea(r);
    }
    return areas;
}

Qt::DockWidgetArea dockArea(Region region)
{
    switch (region) {
    case Region::LeftColumn:
        return Qt::LeftDockWidgetArea;
    case Region::RightColumn:
        return Qt::RightDockWidgetArea;
    case Region::Footer:
        return Qt::BottomDockWidgetArea;
    case Region::Header:
    case Region::MiddleColumn:
        break;
    }
    return Qt::NoDockWidgetArea;
}

Region region(Qt::DockWidgetArea area)
{
    switch (area) {
    case Qt::LeftDockWidgetArea:
        return Region::LeftColumn;
    case Qt::RightDockWidgetArea:
        return Region::RightColumn;
    case Qt::BottomDockWidgetArea:
        return Region::Footer;
    case Qt::TopDockWidgetArea:
        return Region::Header;
    default:
        return Region::MiddleColumn;
    }
}

bool sizedAcross(Qt::DockWidgetArea area)
{
    return area == Qt::LeftDockWidgetArea || area == Qt::RightDockWidgetArea;
}

QString dockSizeKey(const QString &name, Qt::DockWidgetArea area)
{
    switch (area) {
    case Qt::LeftDockWidgetArea:
        return name + QLatin1String("Left");
    case Qt::RightDockWidgetArea:
        return name + QLatin1String("Right");
    default:
        return name + QLatin1String("Below");
    }
}
}
