// SPDX-License-Identifier: GPL-3.0-or-later

#include "batchoutcome.h"

#include <KLocalizedString>

#include <algorithm>

QString BatchOutcome::keptAfterStop()
{
    return i18nc("@info", "Changes made before stopping were kept; stopping doesn't undo them.");
}

QString BatchOutcome::stoppedAfter(int done, int total)
{
    return i18ncp("@info %1 items done of %2", "Stopped after %1 of %2 items.", "Stopped after %1 of %2 items.", done, total) + QLatin1Char(' ')
        + keptAfterStop();
}

QStringList BatchOutcome::capped(const QStringList &lines, int limit)
{
    limit = std::max(limit, 0);
    if (lines.size() <= limit) {
        return lines;
    }
    QStringList result = lines.mid(0, limit);
    result.append(i18ncp("@info", "…and %1 more", "…and %1 more", lines.size() - limit));
    return result;
}
