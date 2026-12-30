// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Helpers shared by the files that implement MainWindow. Not part of its interface.

#include "editorpanel.h"
#include "workspacecatalog.h"

#include <KStandardAction>

#include <QPointer>
#include <QString>

#include <optional>

class MainWindow;

namespace MainWindowInternal
{
/// Whether the editor placement docks it in a side column or the footer.
inline bool editorDocked(EditorPanel::Placement placement)
{
    return placement == EditorPanel::Placement::Below || placement == EditorPanel::Placement::Right || placement == EditorPanel::Placement::Left;
}

inline QString stdName(KStandardAction::StandardAction id)
{
    return KStandardAction::name(id);
}

/// The workspace appearance previewed from the workspace manager, shown in every window until it is reverted (#687).
struct AppearancePreview {
    std::optional<WorkspaceCatalog::Appearance> appearance;
    /// The window whose workspace manager shows the preview; the preview ends with it.
    QPointer<MainWindow> owner;
};

inline AppearancePreview &appearancePreview()
{
    static AppearancePreview preview;
    return preview;
}
}
