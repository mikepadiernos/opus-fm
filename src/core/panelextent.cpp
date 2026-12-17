// SPDX-License-Identifier: GPL-3.0-or-later

#include "panelextent.h"

#include <algorithm>

namespace PanelExtent
{
int recovered(int preferred, int preferredWindow, int current, int window)
{
    if (preferred <= 0 || preferredWindow <= 0 || current <= 0 || window <= 0) {
        return current;
    }
    // Keep the panel's share of the window at intermediate sizes, so a window
    // still smaller than before does not give the panel all of its space back.
    const int share = int(qint64(preferred) * window / preferredWindow);
    return std::max(current, std::min(preferred, share));
}

QPair<int, int> rebalanced(int total, int firstWeight, int secondWeight, int firstMinimum, int secondMinimum)
{
    total = std::max(total, 0);
    firstWeight = std::max(firstWeight, 1);
    secondWeight = std::max(secondWeight, 1);
    firstMinimum = std::clamp(firstMinimum, 0, total);
    secondMinimum = std::clamp(secondMinimum, 0, total - firstMinimum);
    const int first = int(qint64(total) * firstWeight / (qint64(firstWeight) + secondWeight));
    const int bounded = std::clamp(first, firstMinimum, total - secondMinimum);
    return {bounded, total - bounded};
}
}
