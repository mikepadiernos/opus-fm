// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QStringList>

/**
 * Shared wording for the outcome of operations over several items, so a stopped
 * operation is never mistaken for one that was undone.
 */
namespace BatchOutcome
{
/// States that work finished before stopping stays done.
QString keptAfterStop();
/// "Stopped after %1 of %2 items." followed by keptAfterStop().
QString stoppedAfter(int done, int total);
/// Returns at most @p limit lines, ending with "…and N more" when some were left out.
QStringList capped(const QStringList &lines, int limit);
}
