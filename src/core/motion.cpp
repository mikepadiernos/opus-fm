// SPDX-License-Identifier: GPL-3.0-or-later

#include "motion.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QtMath>

namespace
{
/// Longer transitions get in the way more than they help orientation.
constexpr int MaximumDuration = 400;
}

int Motion::duration(Kind kind, int styleDuration, bool movementAllowed, double desktopFactor)
{
    if (styleDuration <= 0 || !(desktopFactor > 0) || (kind == Kind::Movement && !movementAllowed)) {
        return 0;
    }
    // Durations come from the widget style; Plasma's factor is used only to turn motion off.
    return qMin(styleDuration, MaximumDuration);
}

double Motion::desktopFactor(const KConfigGroup &kdeGroup)
{
    const QString text = kdeGroup.readEntry("AnimationDurationFactor", QString()).trimmed();
    if (text.isEmpty()) {
        return 1.0;
    }
    bool ok = false;
    const double factor = text.toDouble(&ok);
    if (!ok || !qIsFinite(factor)) {
        return 1.0;
    }
    return qMax(0.0, factor);
}

double Motion::desktopFactor()
{
    // The same shared configuration as the window's kdeglobals watcher, which reloads it when Plasma changes it.
    return desktopFactor(KSharedConfig::openConfig(QStringLiteral("kdeglobals"))->group(QStringLiteral("KDE")));
}
