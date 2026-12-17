// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "extractionspace.h"

#include <QUrl>

#include <functional>

class QWidget;

/// Checks the space an archive extraction needs before it starts.
namespace ExtractionSpaceCheck
{
using Proceed = std::function<void()>;
using Status = std::function<void(const QString &)>;
/// Returns the free space of a destination or temporary folder.
using Probe = std::function<ExtractionSpace::Volume(const QUrl &folder)>;

/**
 * Estimates in the background what extracting @p archivePath into a new
 * folder in @p destinationFolder needs, then runs @p proceed. When the
 * estimate may not fit, asks first, with Cancel as the default; @p proceed
 * doesn't run if the user cancels or @p window is closed. A remote
 * destination's free space is asked of its KIO worker. When nothing could be
 * concluded, @p status explains that.
 */
void run(QWidget *window, const QString &archivePath, const QUrl &destinationFolder, ExtractionSpace::Extractor extractor, Proceed proceed, Status status);

/// Replaces how free space is found, for tests; an empty probe restores it.
void setProbeForTesting(Probe probe);
}
