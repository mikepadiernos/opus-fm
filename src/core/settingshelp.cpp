// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingshelp.h"
#include "symlinks.h"

#include <KCoreConfigSkeleton>
#include <KLocalizedString>

namespace SettingsHelp
{
QHash<QString, QString> help(const KCoreConfigSkeleton *settings)
{
    QHash<QString, QString> table;
    const auto add = [&table](const char *entry, const QString &text) {
        table.insert(QLatin1String(entry), text);
    };
    // Each text follows the code that reads the setting, named beside it.

    // LocalizedDates::calendar()
    add("CalendarOverride",
        i18nc("@info:tooltip",
              "Following the regional locale uses the Jalali calendar for Persian, except in ISO dates, and the Gregorian calendar otherwise."));
    // FolderView::applyDetailsPreferences()
    add("DetailsColumnWidth",
        i18nc("@info:tooltip",
              "Stretch name gives the spare width to the Name column, Automatic fits each column to its contents, and Manual keeps the widths you drag."));
    // MainWindow::updateTabBarPlacement()
    add("StackedTabBarsTogether",
        i18nc("@info:tooltip", "In stacked panes, puts the upper pane's tabs below it and the lower pane's above it, whatever their tab positions say."));
    // FileOperations::open()
    add("ExecutableAction",
        i18nc("@info:tooltip",
              "Applies to programs and scripts with execute permission. Running in a terminal needs a local file; other files open in their application."));
    // IgnoreList, FolderView's filterAcceptsRow()
    add("IgnoreList",
        i18nc("@info:tooltip", "Exact names or wildcards such as *.tmp, ignoring case. Matching items are never listed, even when hidden files are shown."));
    // MainWindow::addTransferMenu()
    add("CopyToSubmenu", i18nc("@info:tooltip", "The menu offers Home Folder, Choose Folder… and, while Copy to Other Pane is shown, Other Pane."));
    add("MoveToSubmenu",
        i18nc("@info:tooltip",
              "The menu offers Home Folder, Choose Folder… and, while Move to Other Pane is shown, Other Pane. It is disabled when the items can't be moved."));
    add("ShowCopyMoveToMenus",
        i18nc("@info:tooltip", "Adds KDE's standard Copy To and Move To submenus, which list recent destinations and let you browse for another."));
    // ActivityUsage::reportableUrl()
    add("ReportActivityUsage",
        i18nc(
            "@info:tooltip",
            "Plasma lists them as recent per Activity. Items in encrypted folders, such as open vaults, and in the trash or search results aren't reported."));
    // FolderView::previewsShown()
    add("ShowRemotePreviews",
        i18nc("@info:tooltip",
              "Applies to the file listings when previews are shown. Making previews of remote files can be slow, since their contents must be read."));
    // Symlinks::defaultName()
    add("SymlinkSuffix",
        i18nc("@info:tooltip %1 is an example link name",
              "New links are named after their target with this suffix. When it is empty, they are named like “%1”.",
              Symlinks::defaultName(i18nc("@item:intext example link target", "target"), QString())));
    // FolderView's proxy model data()
    add("HighlightFilterMatches",
        i18nc("@info:tooltip",
              "Tints the names the filter applies to, unless it starts with # or *, and makes names containing its text bold when it has no wildcards."));
    // MetadataImportDialog
    add("AllowEmbeddedMetadataWrites",
        i18nc("@info:tooltip", "Turns on Edit Embedded Metadata… in the Import Embedded Metadata window, which previews the changes before writing them."));
    // MainWindow::setupPlaces(), setupPanels()
    add("AutoFocusPaneAfterPanelNavigation",
        i18nc("@info:tooltip", "After you open a folder from Places or another navigation panel, the keyboard focus moves to the active pane's listing."));
    // MainWindow::syncFolderTrees()
    add("PanelAutoFocus", i18nc("@info:tooltip", "The folder trees expand to select the active pane's folder whenever it changes."));
    // FilterBar, Pane::reloadFilterSettings()
    add("DefaultFilterScope", i18nc("@info:tooltip", "The scope the filter bar starts with. Changing it also applies it to each pane's current filter."));
    // DetailsView::mousePressEvent()
    add("DragFromAnywhere",
        i18nc("@info:tooltip", "Applies to the Details view. When off, dragging from the empty part of a row selects items with a rubber band."));
    add("OpenFromAnywhere",
        i18nc("@info:tooltip", "Applies to the Details view and follows the desktop's single- or double-click setting. Dragging can still select items."));
    // FolderView::selectionMarkersVisibleFor()
    add("CardSelectionMarkers",
        i18nc("@info:tooltip", "Shows selection markers in Cards even when the pane's selection markers are off. Other views are unchanged."));
    // Pane::setUrl()
    add("FollowSymlinks", i18nc("@info:tooltip", "Opening a folder through a symbolic link shows its real location in the location bar, history and tab."));
    // FolderView::applyDetailsPreferences()
    add("InlineFolderExpansion",
        i18nc("@info:tooltip", "In the Details view, shows an arrow beside each folder that lists its contents beneath it, outside flat views."));
    // FolderView's proxy model subSortLessThan()
    add("PinnedItemsFirst", i18nc("@info:tooltip", "Pinned items come first in either sort order, within each group when the listing is grouped."));
    // Pane's currentUrlChanged handler
    add("RestoreHistorySelection",
        i18nc("@info:tooltip", "Going back or forward, or switching tabs, selects again the items that were selected when you left the folder."));
    add("RetainFilterOnNavigation", i18nc("@info:tooltip", "When off, opening another folder clears the filter text and keeps its scope."));
    // MainWindow::applySettings(), WindowShortcuts::defaults()
    add("TabSwitchesPanes", i18nc("@info:tooltip", "When off, Tab moves the keyboard focus between controls, and Switch Pane keeps only its other shortcuts."));
    // TagSearch::selectedTags()
    add("TagMatchesChildTags",
        i18nc("@info:tooltip", "tag:Name also finds items tagged with any tag nested under Name. tag=Name always finds only Name itself."));
    // LibraryScan
    add("IndexHiddenItems",
        i18nc("@info:tooltip", "Library refreshes include files and folders whose names start with a dot. Turning it off skips them in the next refresh."));
    // PreviewPanel
    add("TextPreviewLimitKiB",
        i18nc("@info:tooltip", "Longer files show only their beginning, and the preview says it is truncated. Remote text files are read up to this size."));
    // FileOperations, TransferQueue::startNext()
    add("TransferQueueEnabled",
        i18nc("@info:tooltip",
              "Copies and moves beyond the limit wait in the transfer queue and start in order. A paused transfer still counts towards the limit."));
    // DownloadsWindow::sharedManager(), DownloadManager's queue
    add("DownloadConcurrency",
        i18nc("@info:tooltip",
              "Downloads beyond this number wait in the list and start in order. Magnet links open in the BitTorrent client and don't count."));
    // DownloadManager::add()
    add("DownloadCategoryFolders",
        i18nc("@info:tooltip",
              "Videos, music, pictures, documents, archives, programs and torrents go to subfolders named after their category. Remote folders are "
              "used as they are."));
    // DownloadFolders::destination()
    add("DownloadTypeFolders",
        i18nc("@info:tooltip", "Rules are checked first, then each category's folder. Categories without a folder use the download folder."));
    // DownloadFolders::matches()
    add("DownloadTypeRules", i18nc("@info:tooltip", "Use a MIME type such as application/pdf, a group such as image/*, or a file name pattern such as *.iso."));
    // DownloadDropZone::applySettings()
    add("DownloadDropZoneOpacity", i18nc("@info:tooltip", "The drop zone is fully opaque while the pointer is over it or a link is dragged onto it."));
    // BrowserIntegration::handle(), the browser extension's downloads.onCreated
    add("BrowserTakeover",
        i18nc("@info:tooltip", "The extension asks Plasma Opus about each download it starts. Downloads in private windows stay in the browser."));
    // ClipboardCapture::consider()
    add("ClipboardCapture",
        i18nc("@info:tooltip", "Only file addresses, magnet links, streams and download commands are offered, never web pages or copied passwords."));
    // ClipboardCapture::consider()
    add("ClipboardStart",
        i18nc("@info:tooltip", "They are saved as Add Downloads would save them, and a notification says so. It works while only the tray icon is shown."));
    // AppImageLauncher::open()
    add("AppImageOpening",
        i18nc("@info:tooltip",
              "Integrating makes the AppImage executable, can move it to the AppImages folder and adds it to the menu. AppImages in the menu run at once."));
    // AppImageLauncher::integrateAndRun(), AppImageManager::integrationTarget()
    add("AppImageMoveOnIntegrate",
        i18nc("@info:tooltip", "An AppImage with the same name already in the folder is kept, and the new one gets a numbered name."));
    // MainWindow::syncApplicationsPlace(), the opus-applications KIO worker
    add("ApplicationsPlace",
        i18nc("@info:tooltip", "Opening an application in it starts the application. AppImages open as AppImages, so Application Package can update them."));
    // PasswordsWindow::copyPassword(), SecretClipboard
    add("PasswordClipboardSeconds",
        i18nc("@info:tooltip", "The clipboard is cleared only if it still holds the copied secret, and also when Plasma Opus quits."));
    // PasswordsWindow::showDetails()
    add("PasswordsRevealed",
        i18nc("@info:tooltip", "Off hides each password until you reveal it with the eye button, so it can't be read over your shoulder."));
    // AdministratorRetry::historyChanged()
    add("OfferAdministratorRetry",
        i18nc("@info:tooltip", "Copies, moves and deletions in local folders you can't change are offered. Items moved to the trash aren't."));

    // Only entries the settings have, so the table can't describe a setting that doesn't exist.
    for (auto it = table.begin(); it != table.end();) {
        if (!settings->findItem(it.key())) {
            it = table.erase(it);
        } else {
            ++it;
        }
    }
    return table;
}

QString helpFor(const KCoreConfigSkeleton *settings, const QString &entry)
{
    return help(settings).value(entry);
}
}
