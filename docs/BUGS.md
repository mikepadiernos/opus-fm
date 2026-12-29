# Reported bugs

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](README.md)
[![Project board](https://img.shields.io/badge/project-board-6e7781?style=flat-square&logo=github)](https://github.com/users/mikepadiernos/projects/3)
[![Edge cases](https://img.shields.io/badge/edge-cases-6e7781?style=flat-square)](EDGE.md)
[![Caveats](https://img.shields.io/badge/caveats-limitations-bf8700?style=flat-square)](CAVEATS.md)

This log records user-visible bugs and reliability issues with their last
verified project status. The [issue workflow](../CLAUDE.md#issues-and-caveats)
sets the tracking rules.

> [!IMPORTANT] A bug is complete only when its project status is **Completed**
> or **Merged**. Completed does not necessarily mean merged into `main`.
> [Edge cases](EDGE.md) are possible scenarios, not confirmed bugs.

## Contents

- [Current tracked issues](#current-tracked-issues)
- [Status legend](#status-legend)
- [Report fields](#report-fields)
- [Open reports](#open-reports)
- [Completed reports](#completed-reports)

## Current tracked issues

Ordered by issue number, newest first. Each bug links to its report below.

| Issue               | Bug                                                                                                                    | Complete?   | Project status              |
| ------------------- | ---------------------------------------------------------------------------------------------------------------------- | ----------- | --------------------------- |
| [#1310][issue-1310] | [A window shown from the tray opens with empty panes][report-1310]                                                    | ![Yes][yes] | ![Merged][merged]           |
| [#1217][issue-1217] | [Folder tree can miss a listed folder's child while revealing it][report-1217]                                         | ![Yes][yes] | ![Merged][merged]           |
| [#1212][issue-1212] | [Folder icons stay blue instead of following the accent colour][report-1212]                                           | ![Yes][yes] | ![Merged][merged]           |
| [#1206][issue-1206] | [CI image build fails when invent.kde.org refuses the runner][report-1206]                                             | ![Yes][yes] | ![Merged][merged]           |
| [#1195][issue-1195] | [`integrationsettingstest` reads the fake terminal output too early][report-1195]                                      | ![Yes][yes] | ![Merged][merged]           |
| [#1170][issue-1170] | [Nextcloud search isn't reported as cut short when it matches your folder][report-1170]                                | ![Yes][yes] | ![Merged][merged]           |
| [#1166][issue-1166] | [Show Toolbar can disappear from the Settings menu after a GUI rebuild][report-1166]                                   | ![Yes][yes] | ![Merged][merged]           |
| [#1162][issue-1162] | [A folder view can keep showing Loading after its listing finished][report-1162]                                       | ![Yes][yes] | ![Merged][merged]           |
| [#1151][issue-1151] | [`compressedfiletest` sometimes finds a partial copy left after a failed copy][report-1151]                            | ![Yes][yes] | ![Merged][merged]           |
| [#1150][issue-1150] | [`combinedpaneltest` tree sometimes has no current item][report-1150]                                                  | ![Yes][yes] | ![Merged][merged]           |
| [#1149][issue-1149] | [`terminalpaneltest` reads the stand-in atuin arguments too early][report-1149]                                        | ![Yes][yes] | ![Merged][merged]           |
| [#1141][issue-1141] | [Searching an excluded folder looks like no matches][report-1141]                                                      | ![Yes][yes] | ![Merged][merged]           |
| [#1140][issue-1140] | [A successful restore is reported as failed when its pending file remains][report-1140]                                | ![Yes][yes] | ![Merged][merged]           |
| [#1139][issue-1139] | [Folder sync leaves a completed change out of its report][report-1139]                                                 | ![Yes][yes] | ![Merged][merged]           |
| [#1138][issue-1138] | [Duplicate finder lists one file under two paths as duplicates][report-1138]                                           | ![Yes][yes] | ![Merged][merged]           |
| [#1134][issue-1134] | [Scrollbar and focus colours ignore the app-local accent][report-1134]                                                 | ![Yes][yes] | ![Merged][merged]           |
| [#1132][issue-1132] | [`terminalpaneltest` history search sometimes finds atuin running][report-1132]                                        | ![Yes][yes] | ![Merged][merged]           |
| [#1131][issue-1131] | [`moveintonewfolderuitest` sometimes undoes the folder before the move][report-1131]                                   | ![Yes][yes] | ![Merged][merged]           |
| [#1130][issue-1130] | [`runnermatchestest` can match its random temporary folder name][report-1130]                                          | ![Yes][yes] | ![Merged][merged]           |
| [#1122][issue-1122] | [Batch rename accepts names longer than the file system allows][report-1122]                                           | ![Yes][yes] | ![Merged][merged]           |
| [#1121][issue-1121] | [A file ending partway through a UTF-8 character is treated as text][report-1121]                                      | ![Yes][yes] | ![Merged][merged]           |
| [#1120][issue-1120] | [Live search reports a limit at exactly the maximum][report-1120]                                                      | ![Yes][yes] | ![Merged][merged]           |
| [#1119][issue-1119] | [Checksum verification splits over-long manifest lines][report-1119]                                                   | ![Yes][yes] | ![Merged][merged]           |
| [#1114][issue-1114] | [`compressedfiletest` crashes after its tests pass](#compressedfiletest-crashes-after-its-tests-pass)                  | ![Yes][yes] | ![Merged][merged]           |
| [#1082][issue-1082] | [Folder reported listed before its items arrive](#a-folder-is-reported-listed-before-its-items-reach-the-view)         | ![Yes][yes] | ![Merged][merged]           |
| [#1072][issue-1072] | [Preferences layout test measures too early](#settingslayouttest-measures-a-tab-before-its-layout-settles)             | ![Yes][yes] | ![Merged][merged]           |
| [#1070][issue-1070] | [Second undo starts too early in a move test](#moveintonewfolderuitest-starts-the-second-undo-too-early)               | ![Yes][yes] | ![Merged][merged]           |
| [#1068][issue-1068] | [Going up sometimes loses the folder just left](#going-up-sometimes-loses-the-folder-just-left)                        | ![Yes][yes] | ![Merged][merged]           |
| [#1065][issue-1065] | [`mainwindowtest` reads the fake mpv output too early](#mainwindowtest-reads-the-fake-mpv-output-too-early)            | ![Yes][yes] | ![Merged][merged]           |
| [#1053][issue-1053] | [`mainwindowtest` cases fail in the CI image](#mainwindowtest-cases-fail-in-the-ci-image)                              | ![Yes][yes] | ![Merged][merged]           |
| [#1029][issue-1029] | [Batch rename fails on filesystems without `RENAME_NOREPLACE`](#batch-rename-without-rename_noreplace)                 | ![Yes][yes] | ![Merged][merged]           |
| [#1028][issue-1028] | [Stale sshfs cleanup and 7z password tests can block without a timeout](#commands-without-a-timeout)                   | ![Yes][yes] | ![Merged][merged]           |
| [#1027][issue-1027] | [Compressing to ZIP or tar can replace a file created after the name was chosen](#compress-can-replace-a-new-file)     | ![Yes][yes] | ![Merged][merged]           |
| [#1026][issue-1026] | [Cloud sync stores remote user names and credential query parameters](#cloud-sync-stores-url-credentials)              | ![Yes][yes] | ![Merged][merged]           |
| [#1025][issue-1025] | [LAN share records sessions before checking the share token](#lan-share-sessions-before-token-check)                   | ![Yes][yes] | ![Merged][merged]           |
| [#1024][issue-1024] | [LAN share upload size check can overflow](#lan-share-upload-size-overflow)                                            | ![Yes][yes] | ![Merged][merged]           |
| [#998][issue-998]   | [Show Toolbar moves to the end of Settings](#show-toolbar-moves-to-the-end-of-settings)                                | ![Yes][yes] | ![Merged][merged]           |
| [#974][issue-974]   | [Installer misses system mpv with Homebrew pkg-config](#installer-misses-system-mpv)                                   | ![Yes][yes] | ![Merged][merged]           |
| [#972][issue-972]   | [Installed application still uses the old name][report-972]                                                            | ![Yes][yes] | ![Merged][merged]           |
| [#970][issue-970]   | [Global menu is absent for the running window](#global-menu-is-absent-for-the-running-window)                          | ![Yes][yes] | ![Merged][merged]           |
| [#954][issue-954]   | [Abbreviated location editing has inconsistent icon spacing](#abbreviated-location-editing-spacing)                    | ![Yes][yes] | ![Merged][merged]           |
| [#925][issue-925]   | [Lower pane tab is blank in stacked layout](#lower-pane-tab-is-blank-in-stacked-layout)                                | ![Yes][yes] | ![Merged][merged]           |
| [#923][issue-923]   | [Main toolbar expanding spacer does not expand vertically](#main-toolbar-expanding-spacer-does-not-expand-vertically)  | ![Yes][yes] | ![Merged][merged]           |
| [#919][issue-919]   | [File chooser view controls do not follow the name filter](#file-chooser-view-controls-do-not-follow-the-name-filter)  | ![Yes][yes] | ![Merged][merged]           |
| [#914][issue-914]   | [Yazi chooser Enter opens instead of confirming folders](#yazi-chooser-enter-opens-instead-of-confirming-folders)      | ![Yes][yes] | ![Merged][merged]           |
| [#907][issue-907]   | [Enabling mpv leaves Qt metadata missing at link time](#mpv-enabled-installation-fails-to-link)                        | ![Yes][yes] | ![Merged][merged]           |
| [#903][issue-903]   | [Local file KIO worker cannot be created](#local-file-kio-worker-cannot-be-created)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#899][issue-899]   | [Analysis runner hides analyzer failures](#analysis-runner-hides-analyzer-failures)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#893][issue-893]   | [Keyboard context menu clears selection](#keyboard-context-menu-clears-selection)                                      | ![Yes][yes] | ![Merged][merged]           |
| [#892][issue-892]   | [Development image rejects valid encrypted 7z archives](#development-image-rejects-valid-encrypted-7z-archives)        | ![Yes][yes] | ![Merged][merged]           |
| [#890][issue-890]   | [Fedora validation regressions](#fedora-validation-regressions)                                                        | ![Yes][yes] | ![Merged][merged]           |
| [#889][issue-889]   | [Session tab URLs can persist credentials](#session-tab-urls-can-persist-credentials)                                  | ![Yes][yes] | ![Merged][merged]           |
| [#887][issue-887]   | [Card view cards do not follow the configured corner radius](#card-corner-radius)                                      | ![Yes][yes] | ![Merged][merged]           |
| [#885][issue-885]   | [The folder context menu has no entry to add a folder to Places](#missing-entry-to-add-a-folder-to-places)             | ![Yes][yes] | ![Merged][merged]           |
| [#863][issue-863]   | [Lower pane shows folders but no files in the same folder](#lower-pane-shows-folders-but-no-files)                     | ![Yes][yes] | ![Merged][merged]           |
| [#847][issue-847]   | [Showing hidden files while a cached folder lists can add hidden items twice](#duplicate-hidden-items-while-listing)   | ![Yes][yes] | ![Merged][merged]           |
| [#845][issue-845]   | [Grouping with pinned items first can crash the icons and cards views](#pinned-items-split-groups)                     | ![Yes][yes] | ![Merged][merged]           |
| [#817][issue-817]   | [Unreachable WebDAV sync remote is reported missing instead of Offline](#unreachable-sync-remote-reported-missing)     | ![Yes][yes] | ![Merged][merged]           |
| [#803][issue-803]   | [Cancelling a tag library refresh can still mark entries missing](#canceled-library-refresh-marks-missing)             | ![Yes][yes] | ![Merged][merged]           |
| [#802][issue-802]   | [Nextcloud search and tag tests list favourites results under load](#nextcloud-assets-dialog-stale-favourites)         | ![Yes][yes] | ![Merged][merged]           |
| [#800][issue-800]   | [Vim go-to-parent tests lose the selection under load](#vim-go-to-parent-selection-under-load)                         | ![Yes][yes] | ![Merged][merged]           |
| [#798][issue-798]   | [Settings and Yazi mode tests race on the shared test-mode `kiorc`](#shared-kiorc-test-race)                           | ![Yes][yes] | ![Merged][merged]           |
| [#797][issue-797]   | [`treeFollowsTheActivePane` times out under load](#combined-panel-tree-test-timeout)                                   | ![Yes][yes] | ![Merged][merged]           |
| [#785][issue-785]   | [`install.sh` build stops with "subcommand failed"](#install-build-failure)                                            | ![Yes][yes] | ![Merged][merged]           |
| [#756][issue-756]   | [Abbreviated breadcrumbs spread their segments across the location bar](#abbreviated-breadcrumb-spacing)               | ![Yes][yes] | ![Merged][merged]           |
| [#752][issue-752]   | [Opening the app and Preferences takes a long time](#slow-startup-and-preferences)                                     | ![Yes][yes] | ![Merged][merged]           |
| [#696][issue-696]   | [Checksum test times out waiting for the folder listing under load](#checksum-test-listing-timeout)                    | ![Yes][yes] | ![Merged][merged]           |
| [#694][issue-694]   | [`mainwindowtest` intermittently crashes after restoring a pane filter](#intermittent-mainwindowtest-crash)            | ![Yes][yes] | ![Merged][merged]           |
| [#682][issue-682]   | [Icons view shows image thumbnails at Details size](#icons-view-thumbnail-size)                                        | ![Yes][yes] | ![Merged][merged]           |
| [#606][issue-606]   | [Visual Markdown editing loses formatting with a fixed-pitch font](#visual-markdown-formatting-with-fixed-pitch-fonts) | ![Yes][yes] | ![Merged][merged]           |
| [#605][issue-605]   | [Panes without a saved view mode open in Details](#default-view-for-restored-panes)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#558][issue-558]   | [Headers, titles and status bar need horizontal padding](#header-title-and-status-bar-padding)                         | ![Yes][yes] | ![Merged][merged]           |
| [#555][issue-555]   | [Application icon accent colour and size](#application-icon-accent-color-and-size)                                     | ![Yes][yes] | ![Merged][merged]           |
| [#549][issue-549]   | [Combined panel section spacing and title accents](#combined-panel-section-spacing)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#533][issue-533]   | [Embedded panel titles cannot be hidden like Explorer](#hide-embedded-panel-titles)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#532][issue-532]   | [Consistent panel placement beside or below the panes](#consistent-panel-placement)                                    | ![Yes][yes] | ![Merged][merged]           |
| [#476][issue-476]   | [Toolbar context menus and symbolic icons](#toolbar-context-menus-and-symbolic-icons)                                  | ![Yes][yes] | ![Merged][merged]           |
| [#457][issue-457]   | [Embedded terminal panel controls and background blur](#embedded-terminal-panel-controls-and-background-blur)          | ![Yes][yes] | ![Merged][merged]           |
| [#446][issue-446]   | [Metadata editing fails with an unusable ExifTool installation](#metadata-editing-with-unusable-exiftool)              | ![Yes][yes] | ![Merged][merged]           |
| [#444][issue-444]   | [KDE toolbar editor separators and spacers do not match the toolbar](#kde-toolbar-editor-separators-and-spacers)       | ![Yes][yes] | ![Merged][merged]           |
| [#383][issue-383]   | [Editor settings should use the notepad symbolic icon](#editor-settings-icon)                                          | ![Yes][yes] | ![Merged][merged]           |
| [#378][issue-378]   | [Embedded Konsole terminal does not honour profile background blur](#embedded-terminal-profile-blur)                   | ![Yes][yes] | ![Merged][merged]           |
| [#37][issue-37]     | [Combined panel header and accordion titles are misaligned](#combined-panel-header-and-accordion-alignment)            | ![Yes][yes] | ![Merged][merged]           |

## Status legend

Statuses use the project board's names, in workflow order.

| Status                      | Meaning                                                  |
| --------------------------- | -------------------------------------------------------- |
| ![Merged][merged]           | Merged into `main`                                       |
| ![Completed][completed]     | Closed as completed, but not necessarily merged          |
| ![Review][review]           | Implementation is ready for review                       |
| ![Development][development] | Work is in progress                                      |
| ![Backlog][backlog]         | Recorded on the project board; work has not started      |
| ![Untriaged][untriaged]     | Logged here but not yet created or assigned on the board |

## Report fields

Every report, open or completed, uses these fields in this order. "Not recorded"
means this log does not capture the field; the linked issue may have more
detail.

| Field                  | Content                                                       |
| ---------------------- | ------------------------------------------------------------- |
| **Issue**              | Issue link and project status                                 |
| **Severity**           | Impact, with the affected area in brackets where known        |
| **Summary**            | What went wrong, in one or two sentences                      |
| **Evidence**           | Measurements, logs, backtraces or screenshots from the report |
| **Steps to reproduce** | How to trigger the bug                                        |
| **Expected behaviour** | What should happen                                            |
| **Actual behaviour**   | What happened, and the cause where it was found               |
| **Resolution**         | The fix, its pull request and its tests, where known          |

## Open reports

In the same order as the [tracking table](#current-tracked-issues).

## Completed reports

In the same order as the [tracking table](#current-tracked-issues).

### A window shown from the tray opens with empty panes

- **Issue:** [#1310][issue-1310] ![Merged][merged]
- **Severity:** Medium (startup folders and the saved session).
- **Summary:** A window that started without being shown opened with both panes
  empty, and closing it could replace the saved session with empty panes.
- **Evidence:** Reported on 2026-12-28: clicking the tray icon showed a window
  whose panes read "This folder is empty".
- **Steps to reproduce:** Start Plasma Opus in the tray, with
  `--background-sync`, `--background-mount` or `opus-fm --downloads`, then
  click the tray icon or use **Open Containing Folder** in Downloads.
- **Expected behaviour:** The window opens the folders chosen in **Preferences ›
  General › Startup**: the Home folder, the fixed folders or the last session.
- **Actual behaviour:** Both panes were empty.
- **Cause:** A window's panes get their folders the first time
  `MainWindow::openUrls()` runs, and only a normal launch called it. Closing the
  window then saved its empty panes as the session.
- **Resolution:** A window now opens its startup folders the first time it is
  shown if nothing opened folders before, and a window that never restored its
  session doesn't save one. `settingstest::windowShownLaterOpensTheStartupFolders`,
  `windowShownLaterRestoresTheLastFolders` and
  `closingAWindowThatNeverOpenedFoldersKeepsTheSession` fail without the fix.
  The tray on a Plasma session wasn't checked.

[issue-1310]: https://github.com/mikepadiernos/opus-fm/issues/1310

### Folder tree can miss a listed folder's child while revealing it

- **Issue:** [#1217][issue-1217] ![Merged][merged]
- **Severity:** Low (folder tree selection; intermittently fails the required
  `build` check).
- **Summary:** `treeFollowsTheActivePane` timed out with the folder's parent
  listed and its lister finished, but the folder itself missing from the tree.
- **Evidence:** CI run 51109282264 for
  [#1216](https://github.com/mikepadiernos/opus-fm/pull/1216) failed at
  `tests/combinedpaneltest.cpp:1099` after 67 seconds, with
  `…/a missing; …/combinedpaneltest-KIRfps listed; /tmp listed; / listed; lister finished`;
  the rerun and three other runs of the same code passed in 7
  to 9 seconds. [#1150](#combinedpaneltest-tree-sometimes-has-no-current-item)
  fixed a different cause in the same test.
- **Steps to reproduce:** Make KIO report a folder deleted while it still
  exists, as `KDirWatch::setDeleted()` does, either while a reveal below it is
  pending or while another folder is revealed, then reveal a folder below it.
- **Expected behaviour:** The tree reveals and selects the active pane's
  folder.
- **Actual behaviour:** The [#1150](#combinedpaneltest-tree-sometimes-has-no-current-item)
  fix listed the parent again only for a false deletion at or above the folder
  already revealed. A report during a pending reveal, or away from the revealed
  folder, left the folder out of KIO's shared directory cache. `KDirModel` only
  lists folders it hasn't listed yet, so later reveals in any tree waited
  forever with the parent listed and the folder missing, as in CI.
- **Resolution:** A false deletion at or above a pending reveal now lists the
  parent again and continues the reveal, like one above the revealed folder.
  When a finished listing misses an existing folder on the way to a pending
  reveal, the tree lists its parent again, at most twice per reveal so folders
  it never shows, such as hidden ones, can't loop.
  `combinedpaneltest::revealListsTheParentAgainWhenTheFolderIsMissing` and
  `revealFollowsAFalseDeletionWhileItIsPending` failed before the fix and pass
  after it; the whole test passed 20 repeats under CPU load.
  Published on `main` through #1221, #1222 and #1223.

[issue-1217]: https://github.com/mikepadiernos/opus-fm/issues/1217
[report-1310]: #a-window-shown-from-the-tray-opens-with-empty-panes
[report-1217]: #folder-tree-can-miss-a-listed-folders-child-while-revealing-it

### Folder icons stay blue instead of following the accent colour

- **Issue:** [#1212][issue-1212] ![Merged][merged]
- **Severity:** Medium (appearance; folders in every view, Places, Favourites
  and tabs).
- **Summary:** With an icon theme whose folders keep their own colour, folder
  icons stayed blue while the rest of the application followed the accent
  colour.
- **Evidence:** With the `AMoleNameEd` icon theme and colour scheme and
  `AccentColor=plasma`, the folder list, folder tree, Places and tabs showed
  blue folders under a non-blue accent. The startup presentation's folder mark
  was always Breeze blue too.
- **Steps to reproduce:** Choose an icon theme whose folder icons don't use
  `ColorScheme-Accent` and a non-blue accent colour, then open any folder.
- **Expected behaviour:** Folder icons follow the theme's accent colour, like
  the rest of the application.
- **Actual behaviour:** Folder icons kept the icon theme's own blue. The
  application only recoloured folders with a colour of their own, and the
  startup logo drew its mark in a fixed `#3daee9`.
- **Resolution:** Folder icons are recoloured to the palette's accent by their
  dominant hue, keeping greys, outlines, emblems and transparency; selected
  icons blend in the selection text colour as KDE does. File lists, the folder
  tree, Yazi columns, folder previews, Places, Favourites and tabs use it, and
  folder colours and badges still take precedence. **Folder icons follow the
  accent colour** on the Folder Colours settings page, on by default and
  available to theme profiles and workspace appearance, turns it off. The
  startup presentation draws the folder mark in the accent too. Covered by
  `FolderColorsTest` and `BrandingTest`. The remaining limits are in
  [Accent-coloured folder icons](CAVEATS.md#accent-coloured-folder-icons)
  ([#1213](https://github.com/mikepadiernos/opus-fm/issues/1213)).
  Published on `main` through #1214, #1215 and #1216.

[issue-1212]: https://github.com/mikepadiernos/opus-fm/issues/1212
[report-1212]: #folder-icons-stay-blue-instead-of-following-the-accent-colour

### CI image build fails when invent.kde.org refuses the runner

- **Issue:** [#1206][issue-1206] ![Merged][merged]
- **Severity:** Medium (CI; blocks every `build` check, merges and promotions).
- **Summary:** The development image fetched its patched KArchive only from
  `invent.kde.org`, which answered GitHub's runners with HTTP 403.
- **Evidence:** Both `build` jobs of
  [#1205](https://github.com/mikepadiernos/opus-fm/pull/1205), and their
  reruns, failed in **Build the development image** with that 403; the same URL
  answered 200 from a developer machine.
- **Steps to reproduce:** Build the image where `invent.kde.org` refuses the
  connection.
- **Expected behaviour:** The image builds from another source of the same
  commits.
- **Actual behaviour:** The single fetch failed, so the image and every build
  failed.
- **Resolution:** The image tries `invent.kde.org` first and falls back to KDE's
  GitHub mirror, which has the same commits; fetching and cherry-picking from
  the mirror was checked locally, and the PR's CI builds the image.
  Published on `main` through #1207, #1205 and #1208.

[issue-1206]: https://github.com/mikepadiernos/opus-fm/issues/1206
[report-1206]: #ci-image-build-fails-when-invent-kde-org-refuses-the-runner

### integrationsettingstest reads the fake terminal output too early

- **Issue:** [#1195][issue-1195] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `terminalTabChoosesTheSeparateTerminal` read only part of the
  arguments its fake terminal recorded.
- **Evidence:** CI run 51001824334 for
  [#1194](https://github.com/mikepadiernos/opus-fm/pull/1194) failed at
  `tests/integrationsettingstest.cpp:1876` with one argument instead of two; a
  second run of the same commit passed.
- **Steps to reproduce:** Run `integrationsettingstest` on a loaded machine;
  the failure is intermittent.
- **Expected behaviour:** The test reads the arguments only once the stub has
  written all of them.
- **Actual behaviour:** The stand-in programs wrote with a shell redirect, so
  the file could be non-empty before every line was written, and the test read
  it once. [#1189](https://github.com/mikepadiernos/opus-fm/pull/1189) fixed the
  same race in `terminallaunchertest`.
- **Resolution:** The stand-in terminal, editors, office suite and rclone write
  a temporary file and rename it into place, as in #1189. The two affected cases
  passed 30 repeats beside two busy processes. Test-only change. Merged into
  `main` through #1196 and the promotions after it.

[issue-1195]: https://github.com/mikepadiernos/opus-fm/issues/1195
[report-1195]: #integrationsettingstest-reads-the-fake-terminal-output-too-early

### Nextcloud search isn't reported as cut short when it matches your folder

- **Issue:** [#1170][issue-1170] ![Merged][merged]
- **Severity:** Low (Nextcloud search results).
- **Summary:** A Nextcloud search with more matches than the result limit, such
  as one without text, wasn't reported as cut short.
- **Evidence:** Against a self-hosted Nextcloud 34.0.7 server, searches by name
  for `%` with `nresults` 4, 11, 101 and 501 returned 3, 10, 100 and 500 items
  and never the user's own folder, while a name the folder doesn't match
  returned all 11 requested.
- **Steps to reproduce:** Open **Go › Nextcloud › _account_ › Search and
  Organize…** on an account with more files than the limit and search without
  text.
- **Expected behaviour:** The dialog says that only the first results are
  listed.
- **Actual behaviour:** The search asked for one result more than the limit to
  tell whether there were more, but Nextcloud counts the user's folder toward
  the limit without returning it.
- **Resolution:** Merged in
  [#1171](https://github.com/mikepadiernos/opus-fm/pull/1171) and published on
  `main` through [#1174](https://github.com/mikepadiernos/opus-fm/pull/1174).
  The request asks for one more result. With the fix, the same server reported a
  limit of 3 as cut short.

[issue-1170]: https://github.com/mikepadiernos/opus-fm/issues/1170
[report-1170]: #nextcloud-search-isnt-reported-as-cut-short-when-it-matches-your-folder

### Show Toolbar can disappear from the Settings menu after a GUI rebuild

- **Issue:** [#1166][issue-1166] ![Merged][merged]
- **Severity:** Low (Settings menu after toolbar changes; intermittently fails
  the required `build` check).
- **Summary:** After the window's GUI is rebuilt, **Settings › Show Toolbar**
  can be missing from the Settings menu.
- **Evidence:** CI run 50828775479 for
  [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165) failed
  `toolbarVisibilityKeepsItsSettingsMenuGroup` at
  `tests/mainwindowtest.cpp:3835`; it failed 2 of 200 local runs under load, on
  a later rebuild each time.
- **Steps to reproduce:** Rebuild the window's GUI repeatedly, as applying
  toolbar changes does, and open the Settings menu.
- **Expected behaviour:** Show Toolbar stays in the Settings menu after every
  rebuild.
- **Actual behaviour:** KXmlGui's toolbar menu handler rebuilds its action only
  when it finds toolbars missing from its saved list of toolbar pointers, and a
  rebuilt toolbar can take the old one's address. The action is then neither
  recreated nor plugged into the rebuilt menu. The cause is inferred from
  KXmlGui's source and an instrumented failure.
- **Resolution:** The window owns **Show Toolbar** (`options_show_toolbar`)
  instead of KXmlGui's toolbar menu handler. It sits before the handler's merge
  point, so the Settings menu keeps its order, looks the main toolbar up each
  time it is used, and follows the current toolbar's visibility after every
  rebuild. Layout version 89 replaces saved menus. The visibility test now also
  hides and shows the toolbar directly, and passed 100 repeats beside two busy
  processes. Merged into `main` through #1191 and the promotions after it.

[issue-1166]: https://github.com/mikepadiernos/opus-fm/issues/1166
[report-1166]: #show-toolbar-can-disappear-from-the-settings-menu-after-a-gui-rebuild

### A folder view can keep showing Loading after its listing finished

- **Issue:** [#1162][issue-1162] ![Merged][merged]
- **Severity:** Low (folder listing message; also intermittently failed the
  required `build` check).
- **Summary:** A folder view could keep showing **Loading…** after its listing
  had finished, such as an empty folder that should say it's empty.
- **Evidence:** A CI run for
  [#1156](https://github.com/mikepadiernos/opus-fm/pull/1156) failed
  `emptyFilteredAndFailedListingsExplainThemselves`: the view wasn't loading,
  but its listing state still read `Loading…`.
- **Steps to reproduce:** Let a listing end through
  `KDirLister::listingDirCompleted`, or through the delayed items of a cached
  listing, after the loading message showed.
- **Expected behaviour:** When loading ends, the view shows what the folder
  holds.
- **Actual behaviour:** Those two paths cleared the loading flag without
  updating the message, which is otherwise updated on `loadingChanged`,
  `completed()` and row changes.
- **Resolution:** Merged in
  [#1163](https://github.com/mikepadiernos/opus-fm/pull/1163) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  Both paths update the message. The new `filtertest` case failed before the fix
  and passes after it.

[issue-1162]: https://github.com/mikepadiernos/opus-fm/issues/1162
[report-1162]: #a-folder-view-can-keep-showing-loading-after-its-listing-finished

### compressedfiletest sometimes finds a partial copy left after a failed copy

- **Issue:** [#1151][issue-1151] ![Merged][merged]
- **Severity:** Low (local extraction of single compressed files; also
  intermittently fails the required `build` check).
- **Summary:** `discardsPartialCopyLeftByFailedKioCopy` sometimes finds an item
  in the destination folder after the failed copy.
- **Evidence:** CI run 50721317984 for
  [#1146](https://github.com/mikepadiernos/opus-fm/pull/1146) failed at
  `tests/compressedfiletest.cpp:330`; a rerun passed. [#1114][issue-1114] is a
  different failure of the same test program.
- **Steps to reproduce:** Run the CI workflow; the failure is intermittent.
- **Expected behaviour:** The destination folder is empty once the failed copy
  is cleaned up.
- **Actual behaviour:** When reading fails, `FileCopyJob` reports the error and
  kills its put job quietly while KIO's destination worker keeps running and
  keeps a partial file of a few kilobytes or more, so the partial file could
  appear after the extraction had discarded it. A failed extraction to a local
  folder could then leave it without a mention. Reproduced locally in 3 of 320
  runs under load.
- **Resolution:** Merged in
  [#1155](https://github.com/mikepadiernos/opus-fm/pull/1155) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The copy's partial file is discarded again for three seconds after the
  failure, stopping when a newer extraction to the same target starts, and a
  partial file that can't be removed is reported. None of 320 runs under load
  failed after the fix.

[issue-1151]: https://github.com/mikepadiernos/opus-fm/issues/1151
[report-1151]: #compressedfiletest-sometimes-finds-a-partial-copy-left-after-a-failed-copy

### combinedpaneltest tree sometimes has no current item

- **Issue:** [#1150][issue-1150] ![Merged][merged]
- **Severity:** Low (folder tree selection after a false deletion report;
  intermittently fails the required `build` check).
- **Summary:** `treeFollowsTheActivePane` sometimes finds no current item in the
  folder tree.
- **Evidence:** CI run 50721173301 for
  [#1143](https://github.com/mikepadiernos/opus-fm/pull/1143) failed at
  `tests/combinedpaneltest.cpp:1072`; other runs passed.
  [#797](#combined-panel-tree-test-timeout) fixed an earlier timeout in the same
  test.
- **Steps to reproduce:** Reveal a folder in the tree, then make KIO report one
  of its parents deleted while it still exists, as `KDirWatch::setDeleted()`
  does in the test.
- **Expected behaviour:** The tree shows the active pane's folder as current.
- **Actual behaviour:** The tree's lister dropped the folder and its subfolders,
  so the current item was lost and nothing revealed it again. Under load KIO's
  updates of `/tmp`, which other tests change, can make such a report, as
  [#1068](#going-up-sometimes-loses-the-folder-just-left) found for folder
  views; this probably caused the CI failure. It didn't reproduce in about 500
  local runs without forcing the report.
- **Resolution:** When KIO reports the revealed folder or one of its parents
  deleted while it still exists, the tree lists the parent again and reveals
  the folder once more. `combinedpaneltest::treeRevealsTheFolderAgainAfterAFalseDeletion`
  failed before the fix and passes after it; with `treeFollowsTheActivePane` it
  passed 30 repeats under CPU load and folder churn.
  Published on `main` through #1204, #1205 and #1208.

[issue-1150]: https://github.com/mikepadiernos/opus-fm/issues/1150
[report-1150]: #combinedpaneltest-tree-sometimes-has-no-current-item

### terminalpaneltest reads the stand-in atuin arguments too early

- **Issue:** [#1149][issue-1149] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `historySearchRunsOnlyInIdleSessions` sometimes reads only the
  first argument the stand-in `atuin` wrote.
- **Evidence:** CI run 50721173301 for
  [#1143](https://github.com/mikepadiernos/opus-fm/pull/1143) failed at
  `tests/terminalpaneltest.cpp:175` with `search` where `search` and
  `--interactive` were expected; a later run passed. [#1132][issue-1132] is a
  different failure in the same file.
- **Steps to reproduce:** Run the CI workflow; the failure is intermittent.
- **Expected behaviour:** The test reads all the arguments the stand-in wrote.
- **Actual behaviour:** Only the first argument was read: the stand-in wrote its
  arguments with one shell redirection, which isn't atomic, and the test read
  the marker as soon as it existed. The cause is inferred; the failure didn't
  reproduce locally.
- **Resolution:** Merged in
  [#1159](https://github.com/mikepadiernos/opus-fm/pull/1159) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The stand-in writes its arguments under another name and renames that into
  place. Test-only change.

[issue-1149]: https://github.com/mikepadiernos/opus-fm/issues/1149
[report-1149]: #terminalpaneltest-reads-the-stand-in-atuin-arguments-too-early

### Scrollbar and focus colours ignore the app-local accent

- **Issue:** [#1134][issue-1134] ![Merged][merged]
- **Severity:** Low (appearance; scrollbar handles and style focus and hover
  colours).
- **Summary:** With an app-local colour scheme and an accent, selections,
  checkboxes and pane headers used the accent, but scrollbar handles and other
  focus and hover colours drawn by the widget style kept the scheme's blue.
- **Evidence:** The reporter's screenshots, with **Colour scheme** set to the
  installed scheme that Plasma also uses, **Accent colour** following Plasma's
  red accent and the Starkly widget style, show blue handles on the focused
  folder view and the toolbar editor's list.
- **Steps to reproduce:** Choose an accent other than the scheme's own in
  Plasma's System Settings, choose an installed scheme or bundled preset in
  **Preferences › Colour scheme**, then focus or hover a scrolling view.
- **Expected behaviour:** Scrollbar handles and other style focus and hover
  colours use the same accent as selections.
- **Actual behaviour:** The accent changed only the Qt palette roles
  `Highlight`, `Accent` and `HighlightedText`. Breeze-based styles and KDE
  widgets read selection, focus and hover colours through `KColorScheme`, from
  the scheme file or `kdeglobals`. Plasma applies its accent to `kdeglobals`
  but not to installed `.colors` files, and the bundled presets set `#3daee9`.
  A custom accent while following Plasma had the same gap.
- **Resolution:** Merged in
  [#1136](https://github.com/mikepadiernos/opus-fm/pull/1136). When selection
  or accent roles are overridden, Plasma Opus writes a copy of the scheme, or of
  Plasma's colours, with them applied as Plasma applies its accent, points
  `KColorScheme` at it and rewrites it when Plasma's colours change. The new
  `colorschemestest` cases failed without the copy and pass with it. Other
  custom colour roles still reach only the Qt palette; see
  [Theme settings](CAVEATS.md#theme-settings). The result with Starkly wasn't
  checked on Plasma. Published on `main`.

[issue-1134]: https://github.com/mikepadiernos/opus-fm/issues/1134
[report-1134]: #scrollbar-and-focus-colours-ignore-the-app-local-accent

### terminalpaneltest history search sometimes finds atuin running

- **Issue:** [#1132][issue-1132] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `historySearchFollowsTheSessionSetting` sometimes times out
  waiting for its history-search marker.
- **Evidence:** CI run 50689472510 for
  [#1128](https://github.com/mikepadiernos/opus-fm/pull/1128) failed at
  `tests/terminalpaneltest.cpp:267` with the status "The terminal session is
  running atuin. Finish it or open another session, then search command history
  again."; a rerun of the same commit passed.
- **Steps to reproduce:** Run the CI workflow; the failure is intermittent.
- **Expected behaviour:** Each history search in the test runs and writes its
  marker.
- **Actual behaviour:** After a search in a newly opened session, the test
  searched in that session again at once, while the stand-in `atuin` could still
  be running there; the panel then correctly refused the busy session.
  Reproduced in 2 of 200 runs under load.
- **Resolution:** Merged in
  [#1159](https://github.com/mikepadiernos/opus-fm/pull/1159) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The test waits until the session is idle before searching in it again. None of
  200 runs failed after the fix. Test-only change.

[issue-1132]: https://github.com/mikepadiernos/opus-fm/issues/1132
[report-1132]: #terminalpaneltest-history-search-sometimes-finds-atuin-running

### moveintonewfolderuitest sometimes undoes the folder before the move

- **Issue:** [#1131][issue-1131] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `createsTheFolderMovesTheItemsAndRecordsBothSteps` sometimes
  finds the moved files still in the new folder after its first undo.
- **Evidence:** CI run 50691723798 for
  [#1129](https://github.com/mikepadiernos/opus-fm/pull/1129) logged `Could not
  remove folder …/target/Bundle.` and failed at
  `tests/moveintonewfolderuitest.cpp:99`; a rerun passed. The same warning
  preceded the hang fixed in [#1070][issue-1070].
- **Steps to reproduce:** Run the CI workflow; the failure is intermittent.
- **Expected behaviour:** The first undo returns the moved files.
- **Actual behaviour:** The moved files arrive before the move job finishes and
  records its undo step, and undo is already available for the new folder, so
  the test's first undo could revert the folder, which fails because it isn't
  empty. Reproduced in 72 of 320 runs under load and folder churn.
- **Resolution:** Merged in
  [#1158](https://github.com/mikepadiernos/opus-fm/pull/1158) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The test waits until the undo text names the move. None of 320 runs failed
  after the fix. Test-only change.

[issue-1131]: https://github.com/mikepadiernos/opus-fm/issues/1131
[report-1131]: #moveintonewfolderuitest-sometimes-undoes-the-folder-before-the-move

### runnermatchestest can match its random temporary folder name

- **Issue:** [#1130][issue-1130] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `ranksExactPrefixAndWordMatches` sometimes finds a match for
  the query `zz`, which should match nothing.
- **Evidence:** CI run 50687584615 for
  [#1127](https://github.com/mikepadiernos/opus-fm/pull/1127) failed at
  `tests/runnermatchestest.cpp:77`; a rerun of the same commit passed.
- **Steps to reproduce:** Run the test until its temporary folder's random
  suffix contains `zz` in any case, about once in 200 runs.
- **Expected behaviour:** The test's queries match only the names it sets up.
- **Actual behaviour:** `match()` also scores a location by its folder name,
  and the test's location is its `runnermatchestest-XXXXXX` temporary folder.
  The cause is inferred from the code.
- **Resolution:** Merged in
  [#1157](https://github.com/mikepadiernos/opus-fm/pull/1157) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The test uses a fixed folder name inside its temporary folder. Test-only
  change.

[issue-1130]: https://github.com/mikepadiernos/opus-fm/issues/1130
[report-1130]: #runnermatchestest-can-match-its-random-temporary-folder-name

### compressedfiletest crashes after its tests pass

- **Issue:** [#1114][issue-1114] ![Merged][merged]
- **Severity:** Low (tests only; intermittently fails the required `build`
  check).
- **Summary:** `opusfm-compressedfiletest` sometimes ends with a segmentation
  fault after every test function, including `cleanupTestCase()`, has passed.
- **Evidence:** On 2026-12-20 it crashed on five CI runs on `main`, `develop`
  and a documentation-only pull request, and passed on reruns and other runs
  with identical files. The KIO copy tests added in
  [#1104](https://github.com/mikepadiernos/opus-fm/pull/1104) arrived shortly
  before the first crash.
- **Steps to reproduce:** Run the CI workflow, or
  `ctest -R opusfm-compressedfiletest --repeat until-fail:50` in the development
  image.
- **Expected behaviour:** The test exits cleanly after its functions pass.
- **Actual behaviour:** The process sometimes crashes during teardown.
- **Resolution:** Merged in
  [#1156](https://github.com/mikepadiernos/opus-fm/pull/1156) and published on
  `main` through [#1165](https://github.com/mikepadiernos/opus-fm/pull/1165).
  The cause is that KIO runs workers in threads of the test process by default,
  and a worker finishing the failed copy could still be running when the last
  test returned. The test program now runs KIO workers as separate processes. It
  crashed or aborted 4 times in 320 runs under load before, and none of 480
  after. Test-only change.

[issue-1114]: https://github.com/mikepadiernos/opus-fm/issues/1114

### Searching an excluded folder looks like no matches

- **Issue:** [#1141][issue-1141] ![Merged][merged]
- **Severity:** Low (search panel status).
- **Summary:** A live search whose folder is itself excluded returned no results
  and no notice.
- **Evidence:** Found while assessing the [filters and
  traversal](EDGE.md#search-and-filters) edge case.
- **Steps to reproduce:** Add the folder being searched to the search exclusions
  and search it.
- **Expected behaviour:** The panel says the search folder is excluded and
  wasn't searched.
- **Actual behaviour:** The panel reported a finished search with no matches;
  `LiveSearch::find()` returned an empty result without a notice.
- **Resolution:** Merged in
  [#1145](https://github.com/mikepadiernos/opus-fm/pull/1145) and published on
  `main` through [#1148](https://github.com/mikepadiernos/opus-fm/pull/1148). A
  notice names the excluded folder. The updated test failed before the fix and
  passes after it.

[issue-1141]: https://github.com/mikepadiernos/opus-fm/issues/1141
[report-1141]: #searching-an-excluded-folder-looks-like-no-matches

### A successful restore is reported as failed when its pending file remains

- **Issue:** [#1140][issue-1140] ![Merged][merged]
- **Severity:** Medium (settings restore; a later start restores the backup
  again over newer changes).
- **Summary:** When a restore was applied but its pending file couldn't be
  removed, startup said the settings couldn't be restored and quit.
- **Evidence:** Found while assessing the [interrupted
  restore](EDGE.md#settings-backups-and-commands) edge case.
- **Steps to reproduce:** Stage a restore, make the folder holding the pending
  restore read-only and start Plasma Opus.
- **Expected behaviour:** Plasma Opus starts with the restored settings and
  warns that the pending file must be removed.
- **Actual behaviour:** **Could Not Restore Settings** said to remove the file
  only to cancel the restore, and the next start applied it again.
  `applyPendingRestore()` returned only an error message, so startup couldn't
  tell this case from a failed restore.
- **Resolution:** Merged in
  [#1144](https://github.com/mikepadiernos/opus-fm/pull/1144) and published on
  `main` through [#1148](https://github.com/mikepadiernos/opus-fm/pull/1148).
  Startup learns whether the restore was applied, warns and continues; a restore
  rolled back after a layout write failure says that nothing was restored. The
  new tests pass as an unprivileged user and are skipped as root.

[issue-1140]: https://github.com/mikepadiernos/opus-fm/issues/1140
[report-1140]: #a-successful-restore-is-reported-as-failed-when-its-pending-file-remains

### Folder sync leaves a completed change out of its report

- **Issue:** [#1139][issue-1139] ![Merged][merged]
- **Severity:** Low (folder synchronization report).
- **Summary:** After a failure, the completed list could leave out the operation
  that had already changed files.
- **Evidence:** Found while assessing the [stale sync
  plan](EDGE.md#rename-duplicates-and-synchronization) edge case.
- **Steps to reproduce:** Synchronize two new files and, while the first is
  copied, put another item in its `.opus-sync-*` staging folder.
- **Expected behaviour:** The installed file is listed as completed and the
  error says changes may already have been made.
- **Actual behaviour:** The file was installed but the completed list was empty.
  An operation was listed only when it returned no error, although a copy can
  fail after installing its file.
- **Resolution:** Merged in
  [#1143](https://github.com/mikepadiernos/opus-fm/pull/1143) and published on
  `main` through [#1148](https://github.com/mikepadiernos/opus-fm/pull/1148).
  Each operation reports whether its change took effect and is listed either
  way; every failure carries the may-have-changed note. The new test failed
  before the fix and passes after it.

[issue-1139]: https://github.com/mikepadiernos/opus-fm/issues/1139
[report-1139]: #folder-sync-leaves-a-completed-change-out-of-its-report

### Duplicate finder lists one file under two paths as duplicates

- **Issue:** [#1138][issue-1138] ![Merged][merged]
- **Severity:** High (duplicate finder; could trash the only copy of a file).
- **Summary:** A file reached through two paths, such as a folder mounted twice
  or a hard link, formed a duplicate group of itself.
- **Evidence:** Found while assessing the [duplicate selection
  changes](EDGE.md#rename-duplicates-and-synchronization) edge case.
- **Steps to reproduce:** Find duplicates among `real/a` and `alias/a`, where
  `alias` is a link to `real`, or among a file and a hard link to it.
- **Expected behaviour:** Paths that reach the same file count as one file.
- **Actual behaviour:** They formed a group, and automatic selection marked one
  path for removal; with a bind mount that removes the only copy. Inputs were
  deduplicated by path, not by device and inode.
- **Resolution:** Merged in
  [#1142](https://github.com/mikepadiernos/opus-fm/pull/1142) and published on
  `main` through [#1148](https://github.com/mikepadiernos/opus-fm/pull/1148).
  The first path to each device and inode is kept, as with `fdupes` by default,
  so hard links are no longer listed as duplicates. The new test failed before
  the fix and passes after it.

[issue-1138]: https://github.com/mikepadiernos/opus-fm/issues/1138
[report-1138]: #duplicate-finder-lists-one-file-under-two-paths-as-duplicates

### Batch rename accepts names longer than the file system allows

- **Issue:** [#1122][issue-1122] ![Merged][merged]
- **Severity:** Low (batch rename; earlier items stay renamed).
- **Summary:** The preview accepted a resulting name longer than the folder's
  file system allows, usually 255 bytes, and the batch then stopped partway.
- **Evidence:** Found while assessing the
  [name boundaries](EDGE.md#rename-duplicates-and-synchronization) edge case. A
  256-byte name, and one of 128 accented characters, passed the preview.
- **Steps to reproduce:** Select files named `a` and `bb` and rename them with
  the pattern `{name}` followed by 254 letters.
- **Expected behaviour:** The preview marks the too-long name as an error and
  nothing is renamed.
- **Actual behaviour:** The preview was valid; applying it renamed `a` and
  stopped at `bb` with "File name too long". Names were checked only for
  emptiness, `.`, `..`, `/` and NUL.
- **Resolution:** Merged in
  [#1126](https://github.com/mikepadiernos/opus-fm/pull/1126) and published on
  `main` through [#1129](https://github.com/mikepadiernos/opus-fm/pull/1129).
  The preview checks each name against the folder's limit in bytes of the
  encoded name. The new test failed before the fix and passes after it.

[issue-1122]: https://github.com/mikepadiernos/opus-fm/issues/1122
[report-1122]: #batch-rename-accepts-names-longer-than-the-file-system-allows

### A file ending partway through a UTF-8 character is treated as text

- **Issue:** [#1121][issue-1121] ![Merged][merged]
- **Severity:** Low (content search and text preview).
- **Summary:** Content search searched such a file instead of skipping it as
  invalid UTF-8, and the preview showed it as complete text without the
  unfinished character.
- **Evidence:** Found while assessing the
  [search limits and encodings](EDGE.md#search-and-filters) and
  [preview boundaries](EDGE.md#preview-editing-and-metadata) edge cases.
- **Steps to reproduce:** Create a file containing `needle ` followed by the
  bytes `e2 82`, the start of `€`. Search folder contents for `needle`, and
  preview the file.
- **Expected behaviour:** Search skips the file and the preview reports it as
  unsupported, as for other invalid UTF-8.
- **Actual behaviour:** Search listed it as a match and the preview showed
  `needle ` as complete text. Both decoded with a stateful `QStringDecoder`,
  which holds an unfinished final character back instead of reporting an error.
- **Resolution:** Merged in
  [#1125](https://github.com/mikepadiernos/opus-fm/pull/1125) and published on
  `main` through [#1129](https://github.com/mikepadiernos/opus-fm/pull/1129).
  Whole files are decoded statelessly; a truncated preview still drops a
  character cut by its limit. The new tests failed before the fix and pass after
  it.

[issue-1121]: https://github.com/mikepadiernos/opus-fm/issues/1121
[report-1121]: #a-file-ending-partway-through-a-utf-8-character-is-treated-as-text

### Live search reports a limit at exactly the maximum

- **Issue:** [#1120][issue-1120] ![Merged][merged]
- **Severity:** Low (search panel notice).
- **Summary:** A search with exactly 5,000 matches, or a search of several
  folders that scanned exactly 200,000 entries, said its results might be
  incomplete.
- **Evidence:** Found while assessing the
  [search limits and encodings](EDGE.md#search-and-filters) edge case.
- **Steps to reproduce:** Search a folder containing exactly 5,000 files whose
  names match.
- **Expected behaviour:** All matches are listed and the search is complete.
- **Actual behaviour:** The panel showed **Search limit reached; results may be
  incomplete**. The limit was set when the 5,000th match was added, and when the
  scanned count reached 200,000, without checking for anything left out.
- **Resolution:** Merged in
  [#1124](https://github.com/mikepadiernos/opus-fm/pull/1124) and published on
  `main` through [#1129](https://github.com/mikepadiernos/opus-fm/pull/1129).
  The limit is reported only when a further match or entry arrives. The new test
  failed before the fix and passes after it.

[issue-1120]: https://github.com/mikepadiernos/opus-fm/issues/1120
[report-1120]: #live-search-reports-a-limit-at-exactly-the-maximum

### Checksum verification splits over-long manifest lines

- **Issue:** [#1119][issue-1119] ![Merged][merged]
- **Severity:** Medium (checksum verification reads a file the manifest
  shouldn't reach).
- **Summary:** A manifest line longer than the 64 KiB limit was read as two
  entries, so the rest of the line could name an unrelated file in the
  manifest's folder.
- **Evidence:** Found while assessing the
  [checksum manifest boundaries](EDGE.md#archives-checksums-and-split-files)
  edge case; a test fixture had an unrelated file opened and hashed.
- **Steps to reproduce:** Write a manifest whose first line is a valid entry
  padded to exactly 65,536 bytes, followed on the same line by a valid entry for
  another file in the folder, and verify it.
- **Expected behaviour:** The manifest is rejected and no file is read.
- **Actual behaviour:** Both entries were verified. `readLine()` returns at most
  the requested size, so the length check never fired.
- **Resolution:** Merged in
  [#1123](https://github.com/mikepadiernos/opus-fm/pull/1123) and published on
  `main` through [#1129](https://github.com/mikepadiernos/opus-fm/pull/1129). A
  line that stops without a line break before the end of the file is rejected as
  oversized. The new test failed before the fix and passes after it.

[issue-1119]: https://github.com/mikepadiernos/opus-fm/issues/1119
[report-1119]: #checksum-verification-splits-over-long-manifest-lines

### A folder is reported listed before its items reach the view

- **Issue:** [#1082][issue-1082] ![Merged][merged]
- **Severity:** Low (selection after going up; makes CI runs fail
  intermittently).
- **Summary:** After going to the parent folder, the folder just left is
  sometimes neither current nor selected. The [#1068][issue-1068] fix covered a
  different cause.
- **Evidence:** `vimnavigationuitest` and `yazimodeuitest` kept failing in CI,
  including on pull requests #1080 and #1081. Running them while other processes
  created and removed folders in `/tmp` reproduced it within about six runs.
- **Steps to reproduce:** List a folder, leave it, then open it again, so KIO
  serves it from its cache, and report it complete before its items reach the
  view, as `filtertest::listingReadyWaitsForTheItems` does.
- **Expected behaviour:** `FolderView::listingReady` fires once the folder's
  items are in the view.
- **Actual behaviour:** KIO reported the folder complete while its lister held
  the items but the model had none yet. The view reported the listing ready, so
  selecting the folder just left found nothing.
- **Resolution:** Merged in
  [#1083](https://github.com/mikepadiernos/opus-fm/pull/1083) and published on
  `main` through [#1085](https://github.com/mikepadiernos/opus-fm/pull/1085).
  When the folder is reported complete with items the model hasn't received, the
  view stays loading and reports the listing ready once they arrive. The new
  test failed before the fix and passes after it. Under the same `/tmp` churn,
  both go-to-parent tests passed 60 runs each.

[issue-1082]: https://github.com/mikepadiernos/opus-fm/issues/1082

### settingslayouttest measures a tab before its layout settles

- **Issue:** [#1072][issue-1072] ![Merged][merged]
- **Severity:** Low (tests only; makes CI runs fail intermittently).
- **Summary:** `pagesFitTheMinimumSize(large text)` reported the Plasma Vault
  group as 524 pixels high, below its 547-pixel minimum.
- **Evidence:** A CI run on `develop` failed with that single problem; the test
  passes locally.
- **Steps to reproduce:** Run the `settingslayout` tests repeatedly under load;
  the failure is intermittent.
- **Expected behaviour:** Each tab is measured once its layout has settled, and
  a layout that stays too small still fails.
- **Actual behaviour:** The test measured each tab after five rounds of event
  processing. The Plasma Vault group asks Plasma Vault for its vaults when shown
  and fills its list when the reply arrives, so its content could grow after the
  last round, before the layout was redone. The cause is inferred.
- **Resolution:** Merged in
  [#1073](https://github.com/mikepadiernos/opus-fm/pull/1073) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075). A
  tab with problems is measured again every 50 milliseconds for up to three
  seconds, and only problems that remain fail the test. The three
  `settingslayout` entries passed three repeats under `ctest -j3`. Test-only
  change.

[issue-1072]: https://github.com/mikepadiernos/opus-fm/issues/1072

### moveintonewfolderuitest starts the second undo too early

- **Issue:** [#1070][issue-1070] ![Merged][merged]
- **Severity:** Low (tests only; makes CI runs fail intermittently).
- **Summary:** `createsTheFolderMovesTheItemsAndRecordsBothSteps` can hang until
  its 300-second timeout.
- **Evidence:** A CI run on `develop` logged "Could not remove folder
  …/target/Bundle." and then timed out.
- **Steps to reproduce:** Run `moveintonewfolderuitest` repeatedly under load;
  the failure is intermittent and didn't reproduce locally.
- **Expected behaviour:** Each undo finishes before the next starts.
- **Actual behaviour:** The test started the second undo once the moved files
  were back and undo was available, without waiting for the first undo job to
  finish. Removing the new folder could then fail, and KIO's undo shows a modal
  error that nothing closes, so the test hung. The cause is inferred from the
  log.
- **Resolution:** Merged in
  [#1071](https://github.com/mikepadiernos/opus-fm/pull/1071) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075).
  The test waits for `FileUndoManager::undoJobFinished` after each undo, as
  `undoredotest` does. It passed 20 repeats beside four busy processes.
  Test-only change.

[issue-1070]: https://github.com/mikepadiernos/opus-fm/issues/1070

### Going up sometimes loses the folder just left

- **Issue:** [#1068][issue-1068] ![Merged][merged]
- **Severity:** Low (selection after a false deletion report; makes CI runs fail
  intermittently).
- **Summary:** After going to the parent folder with the Vim keys, the folder
  just left is sometimes neither current nor selected.
- **Evidence:** CI failed intermittently after the [#800][issue-800] fix, in
  `yazimodeuitest::vimKeysGoToTheParentAndOpenFolders` and
  `vimnavigationuitest::goesToTheParentOpensAndMovesThroughHistoryAndTabs`, with
  four test suites running at once. Neither failed in local repeats under load.
- **Steps to reproduce:** Select an item, then make KIO report the shown folder
  deleted while it still exists, as `KDirWatch::setDeleted()` does in the test.
- **Expected behaviour:** The folder is listed again with the same current and
  selected items.
- **Actual behaviour:** Since [#696][issue-696], a folder KIO wrongly reports
  deleted is listed again, but its items were removed from the model first, so
  the current and selected items were lost. Under load, KIO's updates of `/tmp`,
  which other tests change, can make that report right after going up, and
  probably caused the CI failures.
- **Resolution:** Merged in
  [#1069](https://github.com/mikepadiernos/opus-fm/pull/1069) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075).
  The view keeps the current and selected items when KIO reports the shown
  folder deleted, before the model removes them, and restores them once the
  folder is listed again, unless something else was chosen meanwhile. A relist
  after duplicated items does the same.
  `mainwindowtest::relistingAFolderReportedDeletedKeepsTheSelection` failed
  before the fix and passes after it.

[issue-1068]: https://github.com/mikepadiernos/opus-fm/issues/1068

### mainwindowtest reads the fake mpv output too early

- **Issue:** [#1065][issue-1065] ![Merged][merged]
- **Severity:** Low (tests only; makes CI runs fail intermittently).
- **Summary:** `opensMediaWithMpvWithoutShellInterpolation` can read an empty
  file instead of the arguments its fake `mpv` script wrote.
- **Evidence:** The CI run for
  [#1064](https://github.com/mikepadiernos/opus-fm/pull/1064) failed at
  `tests/mainwindowtest.cpp:458` with an empty actual value.
- **Steps to reproduce:** Run `mainwindowtest` on a loaded machine, such as a CI
  runner; the failure is intermittent.
- **Expected behaviour:** The test waits until the arguments are written.
- **Actual behaviour:** The fake script writes with `printf … > file`. The shell
  creates the file before `printf` writes to it, and the test waited only for
  the file to exist before reading it once.
- **Resolution:** Merged in
  [#1066](https://github.com/mikepadiernos/opus-fm/pull/1066) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075).
  The test polls the file's contents with `QTRY_COMPARE`, as the Ark tests
  beside it do. Test-only change.

[issue-1065]: https://github.com/mikepadiernos/opus-fm/issues/1065

### mainwindowtest cases fail in the CI image

- **Issue:** [#1053][issue-1053] ![Merged][merged]
- **Severity:** Low (tests only; makes CI runs fail).
- **Summary:** `keyboardHintsLabelAndActivateTargets` and
  `narrowWindowsOverflowToolbarActions` fail in the Fedora 44 development image
  that CI uses.
- **Evidence:** The CI workflow of
  [#1047](https://github.com/mikepadiernos/opus-fm/pull/1047) on unchanged
  `main` passed 291 of 292 CTest entries; `opusfm-mainwindowtest` failed with
  these two cases, at `tests/mainwindowtest.cpp:3312` (no hint label for a
  location segment) and `:8380` (`navigator->width() >= 80`). Both pass on a
  CachyOS host with Qt 6.12.1.
- **Steps to reproduce:** In the dev container, run `ctest` with
  `-R opusfm-mainwindowtest --output-on-failure` on a `build-container` tree, or
  run the CI workflow.
- **Expected behaviour:** Both cases pass in the development image.
- **Actual behaviour:** Both fail in the full suite. The cause is order, not the
  image: `tagPanelFollowsTheSelection` shows the tag dock, and KXmlGui saves the
  window state, including visible docks, into the shared state configuration's
  `MainWindow` group. The test window is destroyed without a close event, so
  hiding the dock again isn't saved, and later windows open with the tag dock,
  which narrows each pane to about 389 pixels. Running only those two tests
  reproduces the failure on the CachyOS host as well.
- **Resolution:** Merged in
  [#1063](https://github.com/mikepadiernos/opus-fm/pull/1063) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075).
  `MainWindowTest::init()` also resets the `MainWindow` and `Panels` state
  groups, so no test inherits another's dock layout. The full `mainwindowtest`
  passes twice in the development container (144 passed) and in both halves that
  previously failed. Test-only change.

[issue-1053]: https://github.com/mikepadiernos/opus-fm/issues/1053

### Batch rename without RENAME_NOREPLACE

- **Issue:** [#1029][issue-1029] ![Merged][merged]
- **Severity:** Medium (batch rename on FUSE, CIFS and older filesystems).
- **Summary:** Batch rename fails with "Could not rename" on filesystems that
  reject `renameat2` with `RENAME_NOREPLACE`.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `src/core/batchrename.cpp` calls `renameat2(..., RENAME_NOREPLACE)` directly,
  while `src/core/filepublish.cpp` already treats `EINVAL`, `ENOSYS` and
  `EOPNOTSUPP` as an unsupported flag.
- **Steps to reproduce:** Batch rename files on a filesystem that rejects
  `RENAME_NOREPLACE`, such as some FUSE mounts.
- **Expected behaviour:** The rename succeeds without replacing existing files,
  or the limitation is explained and recorded as a caveat.
- **Actual behaviour:** The first rename fails with the filesystem error.
- **Resolution:** Merged in
  [#1049](https://github.com/mikepadiernos/opus-fm/pull/1049). Batch rename now
  uses `FilePublish::renameWithoutReplacing`: a no-replace rename, then a hard
  link for files, then a checked plain rename, which the
  [batch rename caveat](CAVEATS.md#batch-rename) records as not atomic. On an
  rclone FUSE mount, where no-replace renames fail with `EINVAL` and hard links
  with `EPERM`, `batchrenametest::renamesOnAFuseFolder` failed with "Invalid
  argument" before the fix and passes after it; simulated filesystems with and
  without hard links are covered by `renamesWhereNoReplaceIsUnsupported`.

[issue-1029]: https://github.com/mikepadiernos/opus-fm/issues/1029

### Commands without a timeout

- **Issue:** [#1028][issue-1028] ![Merged][merged]
- **Severity:** Medium (remote mounts, archives).
- **Summary:** Two external commands can block without a time limit.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `RemoteMountManager::releaseFolder` runs `fusermount -u -z` with
  `QProcess::execute` on the interface thread, and the 7z password test waits
  for `7z t` with `waitForFinished(-1)` on a worker thread.
- **Steps to reproduce:** Let sshfs exit without unmounting while `fusermount`
  hangs, or test a password with a `7z` that never exits.
- **Expected behaviour:** Neither command blocks the interface, and both end
  after a bounded time with a clear error.
- **Actual behaviour:** The window freezes, or a worker thread waits forever.
- **Resolution:** Merged in
  [#1042](https://github.com/mikepadiernos/opus-fm/pull/1042). The stale sshfs
  cleanup now runs `fusermount -u -z` in the background and kills it after 5
  seconds; the folder is removed and the unmounted or failed signal is sent when
  it ends. When the application quits, the cleanup waits for at most that time
  instead. `remotemountstest::cleansUpStaleMountsWithoutBlocking`, with a
  `fusermount` that hangs, measured a 30-second stall of the event loop before
  the fix. The 7z password test keeps no fixed limit: it reads every file, so
  large archives legitimately take long, and its standard input is closed after
  the password, so it can't wait for input. Making the test cancellable remains
  a possible improvement.

[issue-1028]: https://github.com/mikepadiernos/opus-fm/issues/1028

### Compress can replace a new file

- **Issue:** [#1027][issue-1027] ![Merged][merged]
- **Severity:** Medium (data safety, compression).
- **Summary:** ZIP and tar output is opened with truncation, so a file created
  at the chosen archive path before the background write starts is replaced.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `ArchiveWriter::write` opens KArchive output with `QIODevice::WriteOnly`; the
  7z path already uses `QIODevice::NewOnly` and refuses.
- **Steps to reproduce:** Create a file at the archive path after Plasma Opus
  chooses the name and before it writes the archive.
- **Expected behaviour:** Compressing fails instead of replacing the file.
- **Actual behaviour:** The file is replaced by the archive.
- **Resolution:** Merged in
  [#1041](https://github.com/mikepadiernos/opus-fm/pull/1041). ZIP and tar
  output now claims the archive name with `QIODevice::NewOnly` before KArchive
  writes it, as 7z output already did, so an existing file is refused and left
  unchanged. `archivewritertest::neverReplacesAnExistingFile` covers every
  format and failed for ZIP before the fix.

[issue-1027]: https://github.com/mikepadiernos/opus-fm/issues/1027

### Cloud sync stores URL credentials

- **Issue:** [#1026][issue-1026] ![Merged][merged]
- **Severity:** Medium (privacy, cloud sync configuration).
- **Summary:** Sync pair remotes are stored with only the password removed, so
  user names and credential-like query parameters reach the configuration.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `storedUrl` in `src/core/cloudsync.cpp` uses `QUrl::RemovePassword` and not
  `UrlPrivacy::withoutCredentials`.
- **Steps to reproduce:** Add a sync pair whose remote URL contains a user name
  or a `token` query parameter, then inspect the configuration file.
- **Expected behaviour:** Stored remotes contain no credentials.
- **Actual behaviour:** The user name and query parameters are stored.
- **Resolution:** Merged in
  [#1040](https://github.com/mikepadiernos/opus-fm/pull/1040). A new
  `UrlPrivacy::withoutSecrets` removes the password, fragment and
  credential-like query parameters but keeps the user name, which identifies the
  account and the sign-in KIO saved for it. Cloud sync remotes and the folders
  of activity associations, which kept query parameters the same way, are stored
  through it; the [cloud sync caveat](CAVEATS.md#remote-and-cloud-access)
  records the behaviour. `cloudsynctest::storesRemotesWithoutCredentials` and
  `activityassociationstest::storesFoldersWithoutSecrets` failed before the fix.

[issue-1026]: https://github.com/mikepadiernos/opus-fm/issues/1026

### LAN share sessions before token check

- **Issue:** [#1025][issue-1025] ![Merged][merged]
- **Severity:** Medium (security, LAN share).
- **Summary:** Every parsed request creates a connected-device session before
  the share token is checked, and the session list has no size limit.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `LanShareConnection` calls `session(m_peer)` after parsing headers; `target()`
  compares the token later.
- **Steps to reproduce:** Share a folder, then send a request without the token
  from another device.
- **Expected behaviour:** Only requests with the share token appear in
  **Connected devices**, and retained sessions are bounded.
- **Actual behaviour:** The device appears, and many source addresses can grow
  the list without bound.
- **Resolution:** Merged in
  [#1038](https://github.com/mikepadiernos/opus-fm/pull/1038). Sessions are now
  recorded only for requests whose path starts with the share token, and no
  longer when a connection is accepted. The server keeps at most 64 sessions,
  forgetting the least recently seen idle one.
  `lansharetest::recordsSessionsOnlyWithTheToken` and
  `lansharetest::limitsTheNumberOfSessions`, which uses 70 loopback source
  addresses, failed before the fix.

[issue-1025]: https://github.com/mikepadiernos/opus-fm/issues/1025

### LAN share upload size overflow

- **Issue:** [#1024][issue-1024] ![Merged][merged]
- **Severity:** Medium (security, LAN share uploads; needs the share token).
- **Summary:** The upload free-space check adds a 16 MiB margin to the declared
  length, which overflows for lengths close to the 64-bit maximum and skips the
  507 response.
- **Evidence:** Found in the
  [December 2026 code review](refinements/09-code-review-2026-12.md).
  `startUpload` in `src/core/lanshare.cpp` compares
  `m_remaining + freeSpaceMargin` with the available space.
- **Steps to reproduce:** Send an authenticated `PUT` with a `Content-Length`
  close to the maximum `qint64`.
- **Expected behaviour:** The upload is refused with 507.
- **Actual behaviour:** The free-space check is skipped.
- **Resolution:** Merged in
  [#1037](https://github.com/mikepadiernos/opus-fm/pull/1037). The check now
  subtracts the margin from the available space instead of adding it to the
  declared length, so any declared length larger than the free space minus the
  margin gets 507. `lansharetest::refusesUploadsLargerThanTheFreeSpace` sends
  the maximum `qint64` length; it crashed with `std::bad_alloc` before the fix.

[issue-1024]: https://github.com/mikepadiernos/opus-fm/issues/1024

### Show Toolbar moves to the end of Settings

- **Issue:** [#998][issue-998] ![Merged][merged]
- **Severity:** Low (menu organization).
- **Summary:** **Show Toolbar** appears after **Configure Plasma Opus…** instead
  of beside the other visibility controls.
- **Evidence:** The reported Settings-menu screenshot shows the toolbar toggle
  as the final entry.
- **Steps to reproduce:** Open **Settings**, rebuild the menus through toolbar
  configuration or restart with an older saved UI layout, then inspect the
  toolbar visibility action.
- **Expected behaviour:** **Show Toolbar** stays after **Customize Main
  Toolbar** and before **Show Statusbar**, including after menu rebuilds.
- **Actual behaviour:** The layout duplicated KDE's standard Configure action,
  shifting dynamic insertion positions, and omitted the named toolbar-handler
  merge point.
- **Resolution:** [#999](https://github.com/mikepadiernos/opus-fm/pull/999),
  published to `main` through
  [#1001](https://github.com/mikepadiernos/opus-fm/pull/1001), anchors toolbar
  visibility with the native merge point and lets KDE supply its standard
  configuration actions without duplication. Layout version 88 migrates older
  saved menus. Regression checks cover ordering, visibility toggling, repeated
  menu rebuilds and legacy-layout migration; existing customization and shortcut
  checks also pass.

[issue-998]: https://github.com/mikepadiernos/opus-fm/issues/998

### Installer misses system mpv

- **Issue:** [#974][issue-974] ![Merged][merged]
- **Severity:** Medium (embedded playback).
- **Summary:** A fresh installer build can fail to detect installed system mpv.
- **Evidence:** On CachyOS, Homebrew `pkg-config` did not find the installed
  system `mpv.pc`, and CMake selected Homebrew Qt with system KDE Frameworks.
- **Steps to reproduce:** Put Homebrew `pkg-config` ahead of the system tool and
  configure a fresh build with system Qt and mpv development packages installed.
- **Expected behaviour:** Compatible system dependencies are detected without
  replacing explicitly selected toolchains.
- **Actual behaviour:** The installer reports mpv unavailable and can mix Qt and
  KDE installations.
- **Resolution:** [#975](https://github.com/mikepadiernos/opus-fm/pull/975)
  selects native Qt and `pkg-config` for fresh builds when the default tool
  misses system mpv and matching system dependencies are available. It preserves
  existing or explicitly selected configurations and warns if the selected
  configuration misses mpv. Installer tests and a fresh native configure verify
  detection.

[issue-974]: https://github.com/mikepadiernos/opus-fm/issues/974

### Installed application still uses the old Plasma Opus name

- **Issue:** [#972][issue-972] ![Merged][merged]
- **Severity:** Medium (installed application identity).
- **Summary:** The installed application appeared as **Plasma Opus** instead of
  **Plasma Opus File Manager**, and the installer did not advertise `opus-fm`.
- **Evidence:** When reported, the installed `org.kde.opusfilemanager.desktop`
  had `Name=Plasma Opus`; the application identity and installer on `main` used
  the same obsolete name.
- **Steps to reproduce:** Install a version predating
  [#973](https://github.com/mikepadiernos/opus-fm/pull/973), inspect the
  application launcher or About dialog, and run `./install.sh --help`.
- **Expected behaviour:** Installed application surfaces use **Plasma Opus File
  Manager**, with `opus-fm` as the preferred command and `opus-file-manager`
  retained for compatibility.
- **Actual behaviour:** The naming implementation remained in draft #973, so
  stable installs still used the old identity. The installer also hid
  application-cache refresh failures.
- **Resolution:** #973, published through
  [#1006](https://github.com/mikepadiernos/opus-fm/pull/1006), finishes the
  naming change and updates installer messages and documentation. The installer
  verifies the installed launcher and both command names, and reports cache
  refresh failures. Native identity, tray, KRunner, installer and customization
  checks pass, as do staged installation, translated metadata and both command
  names. The full main-window suite has the same 142 passing cases and two
  failures on both the unchanged base and naming branch: archive launching and
  narrow-window toolbar width. No settings are deleted; desktop, D-Bus and
  configuration identifiers remain unchanged.

[issue-972]: https://github.com/mikepadiernos/opus-fm/issues/972
[report-972]: #installed-application-still-uses-the-old-plasma-opus-name

### Global menu is absent for the running window

- **Issue:** [#970][issue-970] ![Merged][merged]
- **Severity:** Medium (desktop menu integration).
- **Summary:** The configured Plasma global menu is absent while the reported
  Plasma Opus window is active.
- **Evidence:** The screenshot shows no global menu. The running process exports
  a populated D-Bus menu, and the Wayland session has loaded a custom
  global-menu applet. The running binary matches a preserved pre-spacer-fix
  executable.
- **Steps to reproduce:** Activate the reported Opus window in the affected
  Plasma session and inspect the configured global menu.
- **Expected behaviour:** The global menu shows the active window's menus.
- **Actual behaviour:** The menu is not visible in the screenshot; the cause has
  not been established.
- **Resolution:** The reporter confirmed on 2026-12-22 that the global menu now
  works in the affected session. No further change was needed; the cause, most
  likely the preserved older executable the launcher started, wasn't
  established.

[issue-970]: https://github.com/mikepadiernos/opus-fm/issues/970

### Abbreviated location editing spacing

- **Issue:** [#954][issue-954] ![Merged][merged]
- **Severity:** Low (location bar appearance).
- **Summary:** The editable location field has less space beside the toolbar
  controls when entered from abbreviated breadcrumbs than from full breadcrumbs.
- **Evidence:** The reporter's screenshot shows different gaps beside the
  location field in the two panes.
- **Steps to reproduce:** Choose **Abbreviated Breadcrumbs**, click the location
  bar to edit it, and compare it with an editable full-breadcrumb bar.
- **Expected behaviour:** Both editing fields have consistent gaps beside the
  adjacent controls.
- **Actual behaviour:** Abbreviated mode removes the spacing used by full
  breadcrumbs.
- **Resolution:** [#955](https://github.com/mikepadiernos/opus-fm/pull/955)
  matches the full-breadcrumb spacing while an abbreviated location is being
  edited and restores its original spacing when editing ends. It was published
  on `main` through [#961](https://github.com/mikepadiernos/opus-fm/pull/961);
  the issue is closed as completed and the board status is **Merged**.

[issue-954]: https://github.com/mikepadiernos/opus-fm/issues/954

### Lower pane tab is blank in stacked layout

- **Issue:** [#925][issue-925] ![Merged][merged]
- **Severity:** Low (tab display).
- **Summary:** The lower pane's tab strip can appear blank in stacked layout.
- **Evidence:** The report shows the upper tab and both new-tab buttons, but no
  lower tab label or icon. The reporter says swapping panes made the tab appear.
- **Steps to reproduce:** Restore a stacked session with the tab bars together
  and a folder such as `__ Records` open in the lower pane. An automated
  reproduction also failed with a folder name without underscores.
- **Expected behaviour:** Both panes show their current tab.
- **Actual behaviour:** The lower pane's tab is not visible.
- **Resolution:** The tab bar now invalidates its cached layout size when tabs
  are synchronized. The fix still needs verification in the affected desktop
  session. See the [verification handoff](TODO.md#lower-pane-tab-on-plasma-925).

[issue-925]: https://github.com/mikepadiernos/opus-fm/issues/925

### Main toolbar expanding spacer does not expand vertically

- **Issue:** [#923][issue-923] ![Merged][merged]
- **Severity:** Low (toolbar layout).
- **Summary:** An expanding spacer does not separate actions on a vertically
  docked main toolbar.
- **Evidence:** The report shows a spacer in the toolbar editor while the
  actions remain adjacent on the left-hand toolbar.
- **Steps to reproduce:** Dock the main toolbar vertically and place an
  expanding spacer between its actions.
- **Expected behaviour:** The spacer fills available vertical space.
- **Actual behaviour:** The spacer does not expand vertically.
- **Resolution:** The fix makes recreated spacers expand in both toolbar
  orientations. Offscreen regression tests cover restored and newly added
  spacers; verification in a Plasma session remains pending.

[issue-923]: https://github.com/mikepadiernos/opus-fm/issues/923

### File chooser view controls do not follow the name filter

- **Issue:** [#919][issue-919] ![Merged][merged]
- **Severity:** Low (file chooser layout).
- **Summary:** The Details, Grid and Yazi controls are separated from the
  name-filter field.
- **Evidence:** The request places the three view controls to the right of the
  file chooser's filter.
- **Steps to reproduce:** Open the file chooser and look at the location row.
- **Expected behaviour:** The three view controls appear immediately after the
  name-filter field.
- **Actual behaviour:** The controls remain in a separate row inside the folder
  browser.
- **Resolution:** PR #920 moved the view controls into the location row after
  the name-filter field. Native tests cover their order and vertical centering
  without depending on widget-style heights. Published on `main` through #994;
  the issue is closed as completed and the board status is **Merged**.

### Yazi chooser Enter opens instead of confirming folders

- **Issue:** [#914][issue-914] ![Merged][merged]
- **Severity:** Medium (file chooser keyboard interaction).
- **Summary:** Enter in the middle Yazi column opens a highlighted folder
  instead of confirming it in folder-picking and Save Files dialogs.
- **Evidence:** Four regressions reproduce the missing confirmation with Return,
  keypad Enter, the Vim preset and Save Files requests.
- **Steps to reproduce:** Open a folder-picking dialog, switch to Yazi,
  highlight a folder in the middle column and press Enter.
- **Expected behaviour:** Enter confirms the selected folder; Right Arrow
  continues to open it.
- **Actual behaviour:** Enter and Right Arrow share the folder-opening command,
  so the dialog stays open inside the highlighted folder.
- **Resolution:** Merged in
  [#915](https://github.com/mikepadiernos/opus-fm/pull/915). Chooser-scoped
  confirmation handles the middle column without changing parent-column
  navigation or ordinary file-manager shortcuts. Regression tests cover keypad
  Enter, Vim, empty folders and Save filename entry. The native installation and
  isolated Wayland chooser check pass.

[issue-914]: https://github.com/mikepadiernos/opus-fm/issues/914

### mpv-enabled installation fails to link

- **Issue:** [#907][issue-907] ![Merged][merged]
- **Severity:** High (incremental native installation).
- **Summary:** Enabling embedded mpv playback in an existing build can leave Qt
  metadata missing for `MpvPlayer` and `MpvVideoWidget`.
- **Evidence:** The final link reports undefined vtables, `staticMetaObject` and
  signal methods despite the installer reporting mpv playback enabled.
- **Steps to reproduce:** Configure and generate metadata without mpv, then
  enable it in the same build tree without modifying the source headers.
- **Expected behaviour:** Qt regenerates metadata for the enabled classes and
  the application links successfully.
- **Actual behaviour:** CMake lists the optional headers, but Ninja reuses
  autogen output from the disabled configuration.
- **Resolution:** Merged in
  [#908](https://github.com/mikepadiernos/opus-fm/pull/908). Enabled and
  disabled builds use separate autogen output directories. Four disabled/enabled
  transitions pass, as do the installer, native playback and missing-library
  checks. The reported checkout was updated, rebuilt and installed successfully
  without deleting its build tree. Its separate Homebrew Qt/system KDE mismatch
  was corrected by selecting native Qt; see
  [native Qt discovery](development/README.md#native-qt-discovery).

[issue-907]: https://github.com/mikepadiernos/opus-fm/issues/907

### Local file KIO worker cannot be created

- **Issue:** [#903][issue-903] ![Merged][merged]
- **Severity:** High (local folder browsing).
- **Summary:** The reported native installation cannot list files in either pane
  because the local KIO worker is unavailable.
- **Evidence:** The screenshots show
  `Unable to create KIO worker. Unknown protocol 'file'.` for both folders.
- **Steps to reproduce:** Start the installed application in the affected
  desktop session and open a local folder.
- **Expected behaviour:** Both panes list local files through KIO.
- **Actual behaviour:** Both panes show an error instead of their contents.
- **Resolution:** The reporter confirmed on 2026-12-22 that both panes now list
  local folders in the affected session. No code change was needed after the
  native reinstall; the original failure's cause wasn't established, and no
  global plugin-path override was applied.

[issue-903]: https://github.com/mikepadiernos/opus-fm/issues/903

### Analysis runner hides analyzer failures

- **Issue:** [#899][issue-899] ![Merged][merged]
- **Severity:** Medium (developer verification).
- **Summary:** Static analysis can report success after an analyzer crashes.
- **Evidence:** Clazy aborted with an LLVM assertion after starting only 202 of
  338 source files; the analysis driver nevertheless exited successfully.
- **Steps to reproduce:** Run the driver with an analyzer that exits
  unsuccessfully or aborts.
- **Expected behaviour:** Failed invocations fail the driver and identify the
  diagnostic report.
- **Actual behaviour:** Unconditional success fallbacks hide each analyzer's
  failure.
- **Resolution:** Merged. Invocation failures stop the driver with an explicit
  error and report path. Disposable mock-tool tests reproduce the defect and
  cover ordinary findings, failed invocations and a Clazy abort. Analyzer
  findings remain nonfatal; engine limitations still need triage.

[issue-899]: https://github.com/mikepadiernos/opus-fm/issues/899

### Keyboard context menu clears selection

- **Issue:** [#893][issue-893] ![Merged][merged]
- **Severity:** Medium (keyboard navigation and selected-folder actions).
- **Summary:** Shift+F10 can open the background menu instead of the selected
  folder's menu, hiding actions such as Add to Places.
- **Steps to reproduce:** Select a folder, leave blank space in the view and
  press Shift+F10 with focus in the file list.
- **Expected behaviour:** The context menu retains the selected entries.
- **Actual behaviour:** A keyboard context event positioned over blank space
  clears the selection as though the user had clicked the background.
- **Resolution:** Merged. Keyboard context events retain the selection and
  anchor the menu to the current entry. Pointer background events still clear
  selection. Regression tests failed before the fix and pass for Details, Icons,
  Compact and Cards. Interaction, accessibility and settings suites pass. Actual
  Shift+F10 on Plasma Wayland retains the selected fixture folder and shows Add
  to Places.

[issue-893]: https://github.com/mikepadiernos/opus-fm/issues/893

### Development image rejects valid encrypted 7z archives

- **Issue:** [#892][issue-892] ![Merged][merged]
- **Severity:** Medium (encrypted archive extraction and validation).
- **Summary:** The Fedora development image intermittently rejects valid
  encrypted 7z archives.
- **Evidence:** The complete Fedora run passed 288 of 289 CTest entries.
  `ArchivesTest::extractsPasswordProtectedSevenZip` failed with
  `Error while reading main streams information`; repeated runs reproduced the
  failure with `kf6-karchive-6.33.0-1.fc44`.
- **Steps to reproduce:** Repeat `opusfm-archivestest` with
  `ctest --repeat until-fail:30 --output-on-failure`.
- **Expected behaviour:** Valid encrypted fixtures extract consistently.
- **Actual behaviour:** KArchive reads a signed `0xFF` coder-property byte as
  its end-of-buffer sentinel.
- **Resolution:** Merged. The image backports the pinned upstream correction
  without changing the application's archive assertions. Upstream's
  deterministic regression passes, as do 100 consecutive runs of the
  application's archive suite. Unpatched desktop libraries remain affected; see
  [the caveat](CAVEATS.md#karchive-7z-header-bytes).

[issue-892]: https://github.com/mikepadiernos/opus-fm/issues/892

### Fedora validation regressions

- **Issue:** [#890][issue-890] ![Merged][merged]
- **Severity:** Medium (Places menu, symbolic icons and Preferences layout).
- **Summary:** Fedora guest validation reports four distinct failures across six
  CTest entries, and static analysis lacks its compilation database.
- **Evidence:** `add_to_places` is absent from the menu bar; the periodic
  folder-size test observes a changed size with its timer disabled; symbolic
  symlink decorations keep their regular base icon; and the large-text
  encryption settings group is too short at default, 1.5 and 2 scales.
- **Steps to reproduce:** Run `mainwindowtest`, `filtertest`,
  `symbolicappiconstest` and all three `settingslayout` CTest entries in the
  Fedora development environment.
- **Expected behaviour:** Places actions remain reachable, symbolic icons retain
  their emblems, settings fit or scroll, and the periodic refresh test waits for
  its initial calculation before changing files.
- **Actual behaviour:** The reported assertions fail. Analysis also stops when
  the build was configured without compilation database export.
- **Resolution:** Merged. The Go menu includes the Places action; symbolic
  wrapping preserves bottom-left and bottom-right emblems; and content layout
  requests reach the scroll area so wrapped status text receives enough height.
  The folder-size fixture distinguishes directory metadata from calculated
  totals, avoiding an early asynchronous match. All eight affected and adjacent
  Fedora suites pass, including the three layout scales. The analysis guide
  explicitly enables `CMAKE_EXPORT_COMPILE_COMMANDS`; the database is verified,
  and the integrated 289-entry rerun passes. The
  [analysis record](testing/analysis.md) documents the remaining engine limit.
  Fix: [#891](https://github.com/mikepadiernos/opus-fm/pull/891).

[issue-890]: https://github.com/mikepadiernos/opus-fm/issues/890

### Session tab URLs can persist credentials

- **Issue:** [#889][issue-889] ![Merged][merged]
- **Severity:** High (privacy, session state)
- **Summary:** Session tab locations can include remote URL credentials.
- **Evidence:** A synthetic URL with user information and a token query was
  found in a temporary KConfig state file.
- **Steps to reproduce:** Save a remote tab URL containing credentials in a
  session and inspect the saved tab list.
- **Expected behaviour:** Saved tab URLs do not contain user information,
  fragments or credential-like query parameters.
- **Actual behaviour:** Session serialization wrote the full URL.
- **Resolution:** Merged. The change filters saved URLs and cleans legacy tab
  URLs when loaded; a failed cleanup logs a warning. Filtering is heuristic and
  old state not loaded remains unchanged.

### Card corner radius

- **Issue:** [#887][issue-887] ![Merged][merged]
- **Severity:** Low (appearance, Cards view).
- **Summary:** Card backgrounds used a fixed fallback radius instead of the
  configured corner-radius setting.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Change **Preferences › Appearance › Corner radius**
  and open a folder in the Cards view.
- **Expected behaviour:** Every corner-radius choice changes the card corners.
- **Actual behaviour:** Cards kept the delegate's fallback radius.
- **Resolution:** [#888](https://github.com/mikepadiernos/opus-fm/pull/888)
  derives the card radius and borders from `AppearanceStyle::cornerRadius()`,
  which follows the setting. A visual check of each choice on Plasma was not
  recorded.

[issue-887]: https://github.com/mikepadiernos/opus-fm/issues/887

### Missing entry to add a folder to Places

- **Issue:** [#885][issue-885] ![Merged][merged]
- **Severity:** Medium (Places context menu).
- **Summary:** The reported folder context menu has no entry for adding the
  selected folder to Places.
- **Evidence:** The user's `Library` folder menu includes Add to Favorites but
  omits Add to Places or an equivalent entry.
- **Steps to reproduce:** Browse to a folder, right-click it and inspect its
  context menu.
- **Expected behaviour:** An entry adds the selected folder to Places.
- **Actual behaviour:** The reported menu omits that entry.
- **Resolution:** Merged in
  [#1067](https://github.com/mikepadiernos/opus-fm/pull/1067) and published on
  `main` through [#1075](https://github.com/mikepadiernos/opus-fm/pull/1075). A
  folder's menu in a pane has offered **Add to Places** since the fix for the
  keyboard selection regression in #893, and the **Go** menu lists it too; the
  reported menu came from an older build. The menu of a folder in the
  **Folders** tree, alone or in the combined panel, still offered only **Add to
  Favorites**; it now also offers **Add to Places**, disabled when the folder is
  already a place. `mainwindowtest::folderContextMenuOffersAddToPlaces` and
  `combinedpaneltest::folderTreeMenuAddsToPlaces` cover both menus. Bookmark
  persistence on a Plasma session wasn't checked.

[issue-885]: https://github.com/mikepadiernos/opus-fm/issues/885

### Lower pane shows folders but no files

- **Issue:** [#863][issue-863] ![Merged][merged]
- **Severity:** Medium (folder panes, split view)
- **Summary:** With two panes open on the same folder, the lower pane listed
  only subfolders and hid every file. The upper pane at the same path listed the
  files.
- **Evidence:** Screenshot from the file manager. Both panes show `docs/` in
  `plasma-opus-file-manager`. The status bar reads "Pane navigation unlinked:
  The folder is outside the linked starting folder."
- **Steps to reproduce:** Type in a pane to filter it, or leave a filter in it,
  then quit Plasma Opus. On the next start, or on switching to a workspace or
  Activity that restores the filter, open a folder in which no file matches the
  filter.
- **Expected behaviour:** Both panes list every entry in the folder, unless a
  filter or view option is set on that pane, and a filter that's set is shown.
- **Actual behaviour:** Sessions, workspaces and Activities save each pane's
  filter, and restoring it set the filter text while the filter bar stayed
  hidden. The default filter scope is **Files**, so folders always passed, and
  **Keep filters when changing folders** is on by default, so the hidden filter
  followed the pane to other folders. KIO's shared folder cache was ruled out:
  listers with and without folders-only mode list the same folder correctly in
  every order. The reported pane wasn't inspected, so this is the likely cause
  rather than a confirmed one.
- **Resolution:** `FilterBar::setFilter()` now shows the bar, without focusing
  it, whenever it's given a filter with text, so a restored filter is always
  visible and can be cleared from the bar. The new
  `filtertest::restoredFilterShowsTheBar` failed before the fix and passes after
  it.

### Duplicate hidden items while listing

- **Issue:** [#847][issue-847] ![Merged][merged]
- **Severity:** Medium (folder panes; needs a cached folder and precise timing)
- **Summary:** Showing hidden files in a pane just after it opened a folder
  could list each hidden item twice.
- **Evidence:** Found while implementing [#739](ROADMAP.md#m32-refinements). In
  the dev container, the new test listed three items instead of `a.txt` and
  `.hidden.txt`.
- **Steps to reproduce:** List a folder with hidden files so KIO caches it, then
  open it in another pane and show hidden files before the listing delivers its
  items. `MainWindow::applyViewDefaults()` may trigger this in the app; not
  verified.
- **Expected behaviour:** Each hidden item is listed once.
- **Actual behaviour:** KIO emits a cached folder's items from a queued job.
  `FolderView::setShowHiddenFiles()` called `KDirLister::emitChanges()`, which
  added the hidden items from the cache before that job ran, and the job then
  added them again.
- **Resolution:** `FolderView` now tracks whether its listing has delivered the
  folder's items. Until it has, showing or hiding hidden files restarts the
  listing instead of calling `emitChanges()`. The new
  `filtertest::showingHiddenFilesWhileACachedFolderListsAddsThemOnce` failed
  before the fix and passes after it. `FolderPreview`, `YaziColumns` and
  `FolderTree` use the same `emitChanges()` pattern and may be affected; not
  verified.

### Pinned items split groups

- **Issue:** [#845][issue-845] ![Merged][merged]
- **Severity:** High (crash when grouping a folder with pinned items)
- **Summary:** With **Sort pinned items first** on, the default, grouping a
  folder could crash the icons and cards views when a pinned item belonged to a
  group other than the first.
- **Evidence:** Found while implementing [#739](ROADMAP.md#m32-refinements). The
  new test crashed with SIGSEGV in the dev container. The same group split,
  caused there by the hidden-items check, crashed in
  `KCategorizedViewPrivate::rowsInserted()` from
  `KCategorizedView::slotLayoutChanged()`.
- **Steps to reproduce:** In a folder with a subfolder and some `.jpg` and
  `.txt` files, pin a text file, switch to the icons view and group by
  extension.
- **Expected behaviour:** Pinned items go first within their own group, and
  grouping never crashes.
- **Actual behaviour:** `NameFilterProxyModel::subSortLessThan()` compared pins
  before the group key, so a pinned item sorted above every group and its
  group's rows were no longer contiguous, which `KCategorizedView` requires. The
  details view would likely show the split group's heading twice.
- **Resolution:** Pins are now compared after the group key, so pinned items go
  first within their group. The new
  `filtertest::pinnedItemsStayInsideTheirGroup` groups by extension and by type
  in the icons view; it crashed before the fix and passes after it.

### Unreachable sync remote reported missing

- **Issue:** [#817][issue-817] ![Merged][merged]
- **Severity:** Medium (cloud sync, WebDAV remotes)
- **Summary:** A sync pair whose WebDAV server refuses connections is treated as
  if its remote folder were missing, instead of ending with the Offline outcome.
- **Evidence:** Found during the
  [M32.01 integration validation](acceptance/integrations.md). In the dev
  container, KIO's WebDAV worker reports a refused connection as
  `ERR_DOES_NOT_EXIST`, not `ERR_CANNOT_CONNECT`.
- **Steps to reproduce:** Preview or run a pair whose remote is a WebDAV URL on
  a host and port that refuse connections.
- **Expected behaviour:** The run ends Offline, changes nothing and is retried
  later.
- **Actual behaviour:** `CloudSync::Runner` handles `ERR_DOES_NOT_EXIST` before
  it classifies errors. The first run plans to create the remote folder; later
  runs fail with "The remote folder ... is missing", which advises removing the
  pair.
- **Resolution:** Merged in
  [#1043](https://github.com/mikepadiernos/opus-fm/pull/1043). When listing the
  remote reports `ERR_DOES_NOT_EXIST`, the runner now checks the remote's parent
  folders up to the server root. If one exists, the folder is missing as before;
  if none does, or a check reports a connection error, the run ends Offline and
  changes nothing. `cloudsyncrunnertest::unreachableRemoteEndsOffline`,
  previously an expected failure, now passes, and the missing-folder tests still
  pass. Checking against real Nextcloud and plain WebDAV servers was not
  possible here.

### Canceled library refresh marks missing

- **Issue:** [#803][issue-803] ![Merged][merged]
- **Severity:** Low (rare timing when clicking Cancel; seen in tests)
- **Summary:** Cancelling a tag library refresh just as its scan finished could
  still mark entries missing. `tagginguitest` showed it under load.
- **Evidence:** Observed in the headless dev container with `ctest -j4` while
  verifying [#798][issue-798]: `changes.missing` was 1 instead of 0 in 1 of 3
  full runs, and again in a full `ctest -j6` run while starting M32.01. The test
  passes when run alone.
- **Steps to reproduce:** In the dev container, repeat
  `ctest --test-dir build-container -j4 --output-on-failure`.
- **Expected behaviour:** A cancelled refresh marks nothing missing.
- **Actual behaviour:** `LibraryRefreshDialog::start()` scans on a worker
  thread. If Cancel arrived after the worker finished but before `finish()` ran
  on the GUI thread, `finish()` applied the complete scan and marked the deleted
  file missing.
- **Resolution:** `finish()` now treats the result as cancelled whenever
  cancellation was requested before it applies the scan, so it records the items
  found and marks nothing missing. The new
  `tagginguitest::lateCancelStillMarksNothingMissing` waits for the scan without
  running the event loop, then cancels; it failed before the fix and passes
  after it. Found and fixed as part of the
  [M32.01 review](ROADMAP.md#m32-refinements). Verified in the dev container
  with repeated `tagginguitest` runs and a full `ctest -j6` run.

### Nextcloud assets dialog stale favourites

- **Issue:** [#802][issue-802] ![Completed][completed]
- **Severity:** Low (Search and Organize dialog reopened in Favourites)
- **Summary:** After the Search and Organize dialog reopened in Favourites mode,
  switching to Search or Tag could leave **Run** disabled and list the
  favourites instead. `nextcloudorganizedialogtest` showed it under load.
- **Evidence:** Observed in the headless dev container with `ctest -j4`.
  `searchReportsTruncatedResults` listed 2 results instead of 500, on unmodified
  `main` and with the [#798][issue-798] changes. `tagModeListsTaggedFiles`
  listed 2 instead of 1 in 1 of 3 full runs. Both pass when run alone.
- **Steps to reproduce:** Open **Search and Organize** in Favourites mode, close
  it, open it again and switch to Search or Tag before the favourites finish
  listing.
- **Expected behaviour:** The dialog lists only the results of the latest search
  or tag listing, and **Run** is available after switching mode.
- **Actual behaviour:** The dialog saves its mode and lists favourites as it
  opens. Switching mode kept that listing current, so **Run** stayed disabled
  until it finished and its 2 favourites filled the new mode's results. The
  tests hit it because an earlier test left the saved mode at Favourites and the
  tag list could arrive before the favourites.
- **Resolution:** Switching mode now abandons the listing in flight: its reply
  is ignored and **Run** is enabled again. The new
  `switchingModeAbandonsTheOpeningListing` test reopens the dialog in Favourites
  and searches straight away; it failed before the fix and passes after it. Each
  test in `nextcloudorganizedialogtest` now also starts from the dialog's
  default mode. Found and fixed as part of the
  [M32.01 review](ROADMAP.md#m32-refinements). Verified in the dev container
  with 3 runs of the test binary and 6 repeats of the Nextcloud, settings, main
  window and tagging group under `ctest -j6`.

### Vim go-to-parent selection under load

- **Issue:** [#800][issue-800] ![Merged][merged]
- **Severity:** Low (tests, possibly slow folders)
- **Summary:** The Vim-key "go to parent" UI tests sometimes find no current or
  selected item after `h` opens the parent folder, when the suite runs under
  load.
- **Evidence:** Observed in the headless dev container with `ctest -j4` while
  verifying [#798][issue-798], after its per-test homes ruled out shared
  configuration. `yazimodeuitest::vimKeysGoToTheParentAndOpenFolders` found no
  selection in 1 of 3 full runs and 1 of 12 group repeats.
  `vimnavigationuitest::goesToTheParentOpensAndMovesThroughHistoryAndTabs` found
  no current item in 1 of 3 full runs. Both pass when run alone.
- **Steps to reproduce:** In the dev container, run
  `ctest --test-dir build-container -j4 --repeat until-fail:12 -R 'combinedpanel|mainwindow|settings|integrationsettings|yazimodeui|vimnavigation'`.
- **Expected behaviour:** After `h`, the parent folder opens with the folder
  just left current and selected, regardless of machine load.
- **Actual behaviour:** The parent folder opens, but the folder just left is
  neither current nor selected.
- **Resolution:** `Pane::showFolderItem` selected the folder just left on the
  first `FolderView::loadingChanged(false)` after the switch. That signal also
  fires when an earlier listing completes, is cancelled or fails, so under load
  the selection could run before the parent's items were listed. It now waits
  for the parent's own listing, through `FolderView::listingReady`, or selects
  at once if the parent is already listed, and drops the request if the listing
  fails. The new
  `mainwindowtest::goingUpSelectsTheFolderLeftAfterTheParentIsListed` emits an
  early `loadingChanged(false)` after going up; it failed before the fix and
  passes after it. Found and fixed as part of the
  [M32.01 review](ROADMAP.md#m32-refinements). Verified in the dev container
  with 6 repeats of the Yazi mode, Vim navigation, combined panel, main window,
  settings and archive browsing tests under `ctest -j6`.

### Shared kiorc test race

- **Issue:** [#798][issue-798] ![Merged][merged]
- **Severity:** Low (tests only)
- **Summary:** Tests shared KDE-wide configuration and data through Qt's test
  mode, so tests that CTest ran in parallel could change each other's settings.
- **Evidence:** Test mode keeps configuration and data in `~/.qttest`, which
  every test process shares. Plasma Opus's own settings are per test binary, but
  `kiorc`, `kservicemenurc`, autostart entries and `user-places.xbel` are not.
  `settingsdialogtest`, `settingstest` and `yazimodeuitest` write or delete
  `kiorc`'s `[Confirmations]` and `[PreviewSettings]` groups, and
  `integrationsettingstest` writes autostart entries. On unmodified `main`,
  `ctest -j4` runs failed `settingstest::kioConfirmationsAreSharedWithDolphin`,
  the autostart status checks in `integrationsettingstest`, and
  `yazimodeuitest`.
- **Steps to reproduce:** In the dev container, run
  `ctest --test-dir build-container -j4 --repeat until-fail:16 -R 'settingsdialog|settingstest|integrationsettings|yazimodeui'`.
- **Expected behaviour:** Each test sees only the configuration it wrote.
- **Actual behaviour:** One test could delete or overwrite another's entries
  between its write and its check, so a check could fail, or a confirmation
  dialog could appear unexpectedly, depending on scheduling.
- **Resolution:** CTest now gives each test its own home. A setup fixture
  recreates one folder per test below `opusfm-<hash>` in the system temporary
  folder. Each test's `HOME` and `XDG_CONFIG_HOME`, `XDG_DATA_HOME`,
  `XDG_CACHE_HOME` and `XDG_STATE_HOME` point into its folder, and a cleanup
  fixture removes them after the run. Running a test binary directly still uses
  `~/.qttest`, and the Rust test keeps the real home for Cargo. A per-test
  `TMPDIR` was rejected because Qt derives its fallback `XDG_RUNTIME_DIR` from
  it, where KIO could not create worker sockets. The isolation exposed a hang in
  `settingstest`: a transfer started by a context menu test could still be
  queued when a later test closed its window, which then waited for the
  "Transfers in Progress" confirmation. `settingstest` now waits in `cleanup()`
  for the transfer queue to finish and names any transfer that does not.
  Verified in the dev container with 3 full `ctest -j4` runs and 12 repeats of
  the settings, main window, integration and Yazi mode group, with no
  configuration failures or hangs. The remaining Vim go-to-parent failure is
  tracked as [#800][issue-800].

### Combined panel tree test timeout

- **Issue:** [#797][issue-797] ![Merged][merged]
- **Severity:** Low (tests only, possibly slow roots)
- **Summary:** `combinedpaneltest::treeFollowsTheActivePane` fails about 1 in 8
  runs when the suite runs under load, and passes when run alone.
- **Evidence:** Observed in the headless dev container with `ctest -j4` while
  verifying [#752][issue-752] and [#696][issue-696]. The `QTRY_COMPARE` times
  out before the Root tree's current index reaches the pane's folder.
- **Steps to reproduce:** In the dev container, run
  `ctest --test-dir build-container -j4 --repeat until-fail:16 -R 'combinedpanel|mainwindow|settings'`.
- **Expected behaviour:** The test passes regardless of machine load.
- **Actual behaviour:** The folder is in a temporary folder several levels below
  `/`, so the Root tree lists each ancestor before it can select it, which can
  exceed `QTRY_COMPARE`'s default 5 s.
- **Resolution:** Merged in
  [#1039](https://github.com/mikepadiernos/opus-fm/pull/1039). Not reproduced.
  About 150 runs found no failure: the function alone, the function with 6 to 8
  CPU-bound processes and folder churn in `/tmp`, the full binary, full
  `ctest -j4` runs and group repeats, with and without the [#798][issue-798]
  fix. That fix also removes shared configuration as a possible cause.
  Unconfirmed leads: `FolderTree::reveal` clears every tree's selection,
  including the current index, so a reveal of the other pane's folder would undo
  the Root tree's position; and the tree's `KDirModel` lacks the relist that
  [#696][issue-696] added to `FolderView`. The test now waits up to 20 seconds
  instead of the default 5 seconds, which covers listing every ancestor under
  load. It passed alone and in five consecutive runs beside six CPU-bound
  processes; the leads above remain unconfirmed.

### Install build failure

- **Issue:** [#785][issue-785] ![Merged][merged]
- **Severity:** High (installation)
- **Summary:** Installing the latest `main` with `./install.sh` stopped during
  the build with `ninja: build stopped: subcommand failed.`, so the installed
  version was not updated.
- **Evidence:** The reporter's compiler rejected
  `src/core/nextcloudphotos.cpp:431`, added with M29's Nextcloud Photos support:
  `error: call of overloaded 'append(<brace-enclosed initializer list>)' is ambiguous`
  for `groups.append({key, title, {}});`.
- **Steps to reproduce:** Run `./install.sh` on the latest `main` with the
  reporter's toolchain. It does not reproduce in the dev container (Fedora 44,
  GCC 16.2.1, Qt 6.11.2, KDE Frameworks 6.32) or with Debian's GCC 12 to 14 and
  Qt 6.8, which accept the code.
- **Expected behaviour:** The build completes and Plasma Opus is installed.
- **Actual behaviour:** `QList::append` has overloads for one element and for a
  whole list. An untyped brace list with empty or nested braces, such as
  `{key, title, {}}`, can convert to either, and the reporter's compiler found
  the call ambiguous. The installer showed only Ninja's last line, which hid the
  error.
- **Resolution:** Appends of brace-initialized aggregates with empty or nested
  braces now name the element type, such as `PhotoGroup{key, title, {}}`, in 13
  files. The rewritten installer lists the current dependencies, names the
  packages to install when configuring fails, limits parallel jobs by available
  memory and retries with one job when the compiler runs out of memory. When the
  build fails, it prints the first errors, the toolchain versions and the log
  path. `--check` reports the optional features a build will include, `--clean`
  starts a fresh build tree, and `--uninstall` also removes the KWin script and
  autostart entries Plasma Opus added.

### Abbreviated breadcrumb spacing

- **Issue:** [#756][issue-756] ![Merged][merged]
- **Severity:** Low (layout)
- **Summary:** With **Abbreviated Breadcrumbs** selected, the location bar
  spread its path segments and separators evenly across its full width.
- **Evidence:** In a 1600 px window, each `/` separator was laid out 87 px wide
  instead of its natural 6 px.
- **Steps to reproduce:** Choose **Abbreviated Breadcrumbs** from a pane's
  location mode menu, then open a folder a few levels deep.
- **Expected behaviour:** The segments and separators stay together at the start
  of the bar, like full breadcrumbs, with the spare space at the end.
- **Actual behaviour:** `Pane::updateBreadcrumbs()` in `src/app/pane.cpp` added
  the segments and separators to a horizontal layout without a trailing stretch,
  so the layout shared the spare width among them.
- **Resolution:** The layout now ends with a stretch, which keeps the segments
  at their natural width and together at the start of the bar.
  `keepsAbbreviatedBreadcrumbsTogether()` in `tests/mainwindowtest.cpp` checks
  that each segment and separator keeps its natural width and touches the
  previous one; it fails without the fix.

### Slow startup and Preferences

- **Issue:** [#752][issue-752] ![Merged][merged]
- **Severity:** Moderate (performance)
- **Summary:** Plasma Opus took a long time to open, and so did its Preferences
  dialog.
- **Evidence:** In the headless dev container with a Debug build, the main
  window was constructed in about 125 ms and shown in about 150 ms, and
  Preferences was shown in about 260 ms; no single phase or settings page took
  more than about 65 ms. The container has no Plasma session, few KParts plugins
  and no KWin or system tray, so it hides the costs below. Timings on Plasma
  were not recorded.
- **Steps to reproduce:** Launch Plasma Opus, then open **Settings › Configure
  Plasma Opus…** once the window is shown.
- **Expected behaviour:** The main window becomes usable quickly, and
  Preferences opens without a noticeable wait.
- **Actual behaviour:** Preferences builds all of its pages each time it opens,
  and some pages read slow statuses while hidden, some more than once:
  - The **Office** and **Ebooks and Fonts** preview groups looked up the viewer
    part for about 19 document types, and each lookup scans every installed
    KParts plugin. They did so when built and again whenever loading the saved
    settings toggled their check boxes.
  - The **KWin** tab asked KWin over D-Bus twice per refresh whether the script
    was loaded, because the status text read the state again; each call can wait
    up to 1 s.
  - At startup, with the tray icon on, every launch asked the
    `StatusNotifierWatcher` over D-Bus whether a tray host was running, even
    when **Start hidden in the system tray** was off; the call can wait up to 1
    s.
- **Resolution:** These status groups now read their status only when shown, and
  again when an option changes while they are shown. The KWin tab reuses the
  state it has read for the status text, and startup checks the start-hidden
  setting before probing for a tray host.
  `kwinTabManagesTheScriptAndWindowManagement()`,
  `officeTabChoosesTheOfficeApplication()` and
  `ebookFontTabSetsPreviewsAndSampleText()` in
  `tests/integrationsettingstest.cpp` check that statuses are read only once
  their tab is shown, and once per KWin refresh;
  `startsShownWithoutProbingTheTrayHost()` in `tests/desktoptraytest.cpp` checks
  that the probe is skipped. The speedup still needs measuring on Plasma. M32.06
  improved settings-opening performance, but did not make page construction
  lazy. Lazy page construction is a possible follow-up, not an item on the
  completed roadmap ([#477][issue-477], [#478][issue-478], [#479][issue-479]).

### Checksum test listing timeout

- **Issue:** [#696][issue-696] ![Merged][merged]
- **Severity:** Moderate (a folder could appear empty)
- **Summary:** First reported as a test reliability problem:
  `createsAndVerifiesChecksumFiles()` in `tests/mainwindowtest.cpp` timed out
  under load while waiting for the folder view to show the new checksum file.
  The cause also affected users: a pane could go empty and stay empty while its
  folder still existed.
- **Evidence:** Before the fix, the test failed in about 1 of 4 loaded runs. KIO
  logged no `deleted` event from KDirWatch, but the pane's lister received
  `itemsDeleted` for its own folder followed by `clear`.
- **Steps to reproduce:** Run `mainwindowtest` repeatedly in the dev container
  while other processes load the CPU. In the app, open a folder whose parent is
  also shown in a folder tree, such as one in `/tmp`, while files in the parent
  change.
- **Expected behaviour:** The view lists `source.txt` and the new manifest, and
  the test verifies the manifest. A folder that still exists keeps its items.
- **Actual behaviour:** The folder trees list the parent folder. Writing the
  manifest updated that parent, and under load KIO's update could miss the child
  folder. KIO then treated the child as deleted
  (`KCoreDirListerCache::deleteDir()`), told the pane its folder was gone and
  cleared it, and the pane stayed empty.
- **Resolution:** When KIO reports the shown folder deleted, `FolderView` now
  checks it with `KIO::stat` and lists it again if it is still a folder. A
  folder tree can list the same folder at that moment, and joining that listing
  can make KIO send the items twice, which still happens in KIO master. The view
  therefore checks once more after a second and lists again if an item appears
  twice. `relistsFolderReportedDeletedWhileItExists()` in
  `tests/mainwindowtest.cpp` covers the relisting, the changes that follow and a
  folder that really is deleted; it fails without the fix. `mainwindowtest` now
  also runs with its own temporary home and XDG folders, so window and dock
  state no longer carry over from earlier runs, and
  `keepsAbbreviatedBreadcrumbsTogether()` no longer depends on the window width
  left by earlier tests. With 6 busy processes, the focused tests passed 60 of
  60 runs and the full `mainwindowtest` passed 4 of 4.

### Intermittent mainwindowtest crash

- **Issue:** [#694][issue-694] ![Merged][merged]
- **Severity:** Moderate (test reliability)
- **Summary:** `mainwindowtest` intermittently crashed with SIGSEGV when a main
  window was destroyed, first seen in `filterPersistsWithThePaneSession()`.
- **Evidence:** A `gdb` backtrace showed that destroying the places model
  stopped its shared directory lister job, which made a pane's lister report
  items. The pane's item-count signal then updated the status bar through a
  window member that had already been destroyed, because Qt destroys child
  widgets after the window's own members.
- **Steps to reproduce:** Run `mainwindowtest` repeatedly in the dev container.
  It crashed in about 3 of 8 runs, on feature branches and on unchanged `main`.
- **Expected behaviour:** Closing a window never crashes, and the test passes.
- **Actual behaviour:** The process crashed during window teardown.
- **Resolution:** The main window disconnects its panes and other children from
  itself before its members are destroyed. `ignoresPaneSignalsDuringTeardown()`
  in `tests/mainwindowtest.cpp` emits pane signals during child teardown.

### Icons view thumbnail size

- **Issue:** [#682][issue-682] ![Merged][merged]
- **Severity:** Moderate
- **Summary:** With previews enabled, image thumbnails in Icons view rendered at
  Details-view size, about 16 px, inside full-size icon cells.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Enable **View › Previews**, switch a pane to Icons
  view and open a folder that contains images.
- **Expected behaviour:** Thumbnails fill the icon cell at the Icons view's
  size.
- **Actual behaviour:** Thumbnails appeared at Details-view size. The views
  share one model, and every view's preview generator was enabled, so the
  smaller Details and Compact previews overwrote the Icons previews.
- **Resolution:** Only the current view's preview generator is enabled, and
  switching views refreshes the previews at the new view's size.

### Visual Markdown formatting with fixed-pitch fonts

- **Issue:** [#606][issue-606] ![Merged][merged]
- **Severity:** High (data loss)
- **Summary:** Saving a document edited in the visual Markdown editor wrote all
  text as inline code and dropped its formatting when the editor font was
  fixed-pitch, which is the default.
- **Evidence:** Not recorded.
- **Steps to reproduce:** With a fixed-pitch editor font, open a Markdown file,
  switch to visual editing, make a change and save.
- **Expected behaviour:** Headings, emphasis, lists and other formatting are
  preserved.
- **Actual behaviour:** With Qt 6.11, Markdown export treats fixed-pitch text as
  code.
- **Resolution:** The visual editor uses the system general font at the
  configured editor font size; the source editor keeps the fixed-pitch font.

### Default view for restored panes

- **Issue:** [#605][issue-605] ![Merged][merged]
- **Severity:** Moderate
- **Summary:** Restored session panes without a saved view mode opened in
  Details instead of the configured default view mode.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Set a default view mode other than Details, then
  restore a session whose panes have no `ViewMode` entry.
- **Expected behaviour:** Such panes use the configured default view mode.
- **Actual behaviour:** They opened in Details because session loading fell back
  to view mode 0. This regressed when M15 made the default view configurable.
- **Resolution:** Session loading accepts the configured default view mode,
  which the main window passes when restoring sessions and window properties.

### Header, title and status-bar padding

- **Issue:** [#558][issue-558] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** Headers, titles and the status bar needed more horizontal
  padding.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Not recorded.
- **Actual behaviour:** Not recorded.
- **Resolution:** Application-owned headers, titles and status-bar content have
  at least eight logical pixels of horizontal padding. Native dock titles and
  column headers keep their active style; see the
  [padding caveat](CAVEATS.md#native-title-and-header-padding)
  ([#560][issue-560]).

### Application icon accent color and size

- **Issue:** [#555][issue-555] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The application icon did not follow the Plasma accent colour and
  appeared smaller than Dolphin's icon.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** The folder follows the active accent colour, has a
  visual footprint comparable to Dolphin's and carries a slightly smaller white
  golden-ratio motif.
- **Actual behaviour:** Not recorded.
- **Resolution:** The folder uses KDE's accent colour scheme, the icon's visual
  footprint is larger and the white motif is smaller. Icon renderers that do not
  apply colour schemes use the SVG's default blue. See
  [Branding](BRANDING.md#mark).

### Combined panel section spacing

- **Issue:** [#549][issue-549] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** Large vertical gaps appeared between combined-panel sections when
  some were expanded and others collapsed. Section titles also showed the
  ampersand before mnemonic letters.
- **Evidence:** The reporter's screenshot shows expanded Favorites and Remote
  sections with substantial empty space between neighbouring section headers.
- **Steps to reproduce:** Open the combined Explorer panel, expand some sections
  and collapse others, then observe the spacing between sections.
- **Expected behaviour:** Collapsed sections take only their header height, and
  each section header follows the preceding content without a large gap.
  Expanded content stays usable, with scrolling and resizing, and section order,
  visibility, expanded state and navigation are preserved. Section titles hide
  the ampersand and underline the mnemonic letter in the active accent colour,
  keep the normal text colour, and keep their accessible names and keyboard
  behaviour.
- **Actual behaviour:** Not recorded.
- **Resolution:** Section containers size to their content rather than absorbing
  spare vertical space. Mnemonic markers are hidden and their letters are
  underlined in the active accent colour, while accessible names and keyboard
  shortcuts are preserved.

### Hide embedded panel titles

- **Issue:** [#533][issue-533] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** Embedded panel titles could not be hidden without losing
  controls, document status, metadata changes or terminal sessions.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Not recorded.
- **Actual behaviour:** Not recorded.
- **Resolution:** **Preferences › Interface › Panel Appearance** offers a
  separate, persistent embedded-title preference for the terminal, preview, text
  editor, metadata editor and information panel. Controls stay available,
  document identity and unsaved status move out of the title area, and the
  information panel supplies a placement and hide menu when its dock title is
  hidden. Existing navigation title preferences and separate-window decorations
  are unchanged.

### Consistent panel placement

- **Issue:** [#532][issue-532] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** Preview, text editor and metadata editor needed placement below
  or to the right of the panes without losing their existing modes or content.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Not recorded.
- **Actual behaviour:** Not recorded.
- **Resolution:** Preview and metadata editing offer below and right placement
  alongside their existing pane and separate-window modes. Editor placement and
  dock sizes are remembered. Moving metadata editing keeps pending fields and
  the preview and apply safeguards, and active operations prevent closing. The
  navigation and information docks already allowed right-side placement.

### Toolbar context menus and symbolic icons

- **Issue:** [#476][issue-476] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The view mode button and **Open Editor** used full-colour icons
  instead of symbolic ones like other small toolbar controls, and the main and
  pane toolbars lacked context menus with access to toolbar settings.
- **Evidence:** Not recorded.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Small toolbar controls use the active theme's symbolic
  icon, falling back to the regular icon at larger sizes or in themes without a
  symbolic variant. **Open Editor** and other editor actions use the Editor
  settings page's notepad icon. The main toolbar and each pane toolbar have
  context menus with relevant entries, including one that opens **Preferences ›
  Interface › Toolbars**. Existing action-specific context menus and view-mode,
  editor and toolbar customization behaviour are preserved.
- **Actual behaviour:** The toolbar customizer overwrote the pane view and sort
  buttons' symbolic icons with their empty widget-action icons. The separate
  `toggle_view_mode` action requested regular icons directly, and `open_editor`
  requested `accessories-text-editor`, whereas the Editor settings page uses
  `view-pim-notes`. Other editor actions were reviewed for the same mismatch.
- **Resolution:** Widget-action icons are preserved, the view and editor actions
  use theme-aware icons, and the toolbars have their own context menus with
  settings access and the existing KDE toolbar options.

### Embedded terminal panel controls and background blur

- **Issue:** [#457][issue-457] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The embedded terminal lacked an accessible panel context menu and
  dismissal controls, and profile blur reportedly disappeared after opening.
- **Evidence:** The reporter's screenshot shows the terminal and the persistent
  "Terminal sessions remain open until their tabs are closed." message. The
  reporter saw the background blurred at first, then transparent without blur.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Panel controls are available independently of
  Konsole's terminal context menu, the informational message can be dismissed,
  and the panel can be hidden without ending sessions. The active profile's blur
  setting is honoured consistently where supported.
- **Actual behaviour:** Right-clicking offered the terminal's menu, the message
  could not be dismissed, and the reporter found no in-panel way to close the
  panel without ending a session. Blur reportedly did not persist.
- **Resolution:** [#459][pr-459] adds panel controls to hide the panel without
  ending sessions and to dismiss messages. When the Konsole profile enables
  blur, Plasma Opus reapplies a window-wide blur request during repaint so the
  active style cannot replace it with an incomplete region. The earlier blur
  report was [#378][issue-378].

### Metadata editing with unusable ExifTool

- **Issue:** [#446][issue-446] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** Metadata editing failed when ExifTool could not load its Perl
  module.
- **Evidence:** The audit environment selected a system ExifTool with an
  incompatible Homebrew Perl. The reporter installed ExifTool 13.64 with mise;
  the shell resolves it, and the metadata editor and dialog suites pass in an
  isolated environment that uses it.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Not recorded.
- **Actual behaviour:** Not recorded.
- **Resolution:** [#451][pr-451] improves diagnostics to identify the executable
  and report silent failures. When launched from the desktop, Plasma Opus must
  also have the working executable on its `PATH`.

### KDE toolbar editor separators and spacers

- **Issue:** [#444][issue-444] ![Merged][merged]
- **Severity:** Moderate
- **Summary:** Separators and expanding spacers in KDE's toolbar editor did not
  match the live or restored toolbar.
- **Evidence:** The reporter's screenshots show the KDE toolbar editor and the
  resulting toolbar. KDE replaced the toolbar on **Apply**, leaving Plasma Opus
  with the old toolbar and saved layout.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Not recorded.
- **Actual behaviour:** Not recorded.
- **Resolution:** [#454][pr-454] synchronizes the editor with the current layout
  and saves the rebuilt toolbar, and [#452][pr-452] preserves the default spacer
  when saving. Layouts overridden before the fix must be configured and applied
  again.

### Editor settings icon

- **Issue:** [#383][issue-383] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The Editor settings page did not use the requested notepad-style
  symbolic icon.
- **Evidence:** The issue identifies the Editor page in the settings sidebar.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** The page uses a notepad symbolic icon from the active
  icon theme.
- **Actual behaviour:** The page requested `accessories-text-editor`.
- **Resolution:** [#385][pr-385] switches the Editor page to `view-pim-notes`.
  `editorSidebarUsesNotepadIcon()` in `tests/settingstest.cpp` checks that the
  sidebar shows `view-pim-notes-symbolic` at small sizes and `view-pim-notes` at
  32 px.

### Embedded terminal profile blur

- **Issue:** [#378][issue-378] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The embedded terminal did not honour the active Konsole profile's
  background blur.
- **Evidence:** The issue compares embedded and standalone Konsole sessions
  using a translucent profile with blur enabled.
- **Steps to reproduce:** Not recorded.
- **Expected behaviour:** Profile blur is honoured when the compositor supports
  it, and blur is not forced when the profile disables it.
- **Actual behaviour:** The embedded background was not blurred.
- **Resolution:** [#404][pr-404] makes the main window translucent where
  compositing allows it and requests KWin blur behind the terminal when its
  profile enables blur, updating the region as the panel moves, resizes, changes
  tab or is hidden. `blurTracksProfilePlacementAndVisibility()` in
  `tests/terminalpaneltest.cpp` covers this. [#457][issue-457] later replaced
  the region with a window-wide blur request.

### Combined panel header and accordion alignment

- **Issue:** [#37][issue-37] ![Merged][merged]
- **Severity:** Not recorded
- **Summary:** The combined panel used the wrong header and centred accordion
  titles, with the caret on the left.
- **Evidence:** The issue includes the original screenshot.
- **Steps to reproduce:** Recorded in the issue.
- **Expected behaviour:** The panel shows the Explorer header, section titles
  are left-aligned with carets on the right, and the relevant sections are
  expandable.
- **Actual behaviour:** The header said Places, titles were centred and section
  expansion did not match the requested layout.
- **Resolution:** [#299][pr-299] renames the dock from Places to the Explorer
  panel (now titled **Explorer**), draws section titles left-aligned with the
  expand arrow on the right and makes the Places groups expandable sections.
  `tests/combinedpaneltest.cpp` covers the sections.

[merged]: https://img.shields.io/badge/Merged-8250df?style=flat-square
[completed]: https://img.shields.io/badge/Completed-2da44e?style=flat-square
[review]: https://img.shields.io/badge/Review-2f81f7?style=flat-square
[development]: https://img.shields.io/badge/Development-9a6700?style=flat-square
[backlog]: https://img.shields.io/badge/Backlog-6e7781?style=flat-square
[untriaged]: https://img.shields.io/badge/Untriaged-cf222e?style=flat-square
[yes]: https://img.shields.io/badge/Yes-2ea44f?style=flat-square
[no]: https://img.shields.io/badge/No-cf222e?style=flat-square
[issue-37]: https://github.com/mikepadiernos/opus-fm/issues/37
[issue-378]: https://github.com/mikepadiernos/opus-fm/issues/378
[issue-383]: https://github.com/mikepadiernos/opus-fm/issues/383
[issue-444]: https://github.com/mikepadiernos/opus-fm/issues/444
[issue-446]: https://github.com/mikepadiernos/opus-fm/issues/446
[issue-457]: https://github.com/mikepadiernos/opus-fm/issues/457
[issue-476]: https://github.com/mikepadiernos/opus-fm/issues/476
[issue-477]: https://github.com/mikepadiernos/opus-fm/issues/477
[issue-478]: https://github.com/mikepadiernos/opus-fm/issues/478
[issue-479]: https://github.com/mikepadiernos/opus-fm/issues/479
[issue-532]: https://github.com/mikepadiernos/opus-fm/issues/532
[issue-533]: https://github.com/mikepadiernos/opus-fm/issues/533
[issue-549]: https://github.com/mikepadiernos/opus-fm/issues/549
[issue-555]: https://github.com/mikepadiernos/opus-fm/issues/555
[issue-558]: https://github.com/mikepadiernos/opus-fm/issues/558
[issue-560]: https://github.com/mikepadiernos/opus-fm/issues/560
[issue-605]: https://github.com/mikepadiernos/opus-fm/issues/605
[issue-606]: https://github.com/mikepadiernos/opus-fm/issues/606
[issue-682]: https://github.com/mikepadiernos/opus-fm/issues/682
[issue-694]: https://github.com/mikepadiernos/opus-fm/issues/694
[issue-696]: https://github.com/mikepadiernos/opus-fm/issues/696
[issue-752]: https://github.com/mikepadiernos/opus-fm/issues/752
[issue-756]: https://github.com/mikepadiernos/opus-fm/issues/756
[issue-785]: https://github.com/mikepadiernos/opus-fm/issues/785
[issue-797]: https://github.com/mikepadiernos/opus-fm/issues/797
[issue-798]: https://github.com/mikepadiernos/opus-fm/issues/798
[issue-800]: https://github.com/mikepadiernos/opus-fm/issues/800
[issue-802]: https://github.com/mikepadiernos/opus-fm/issues/802
[issue-803]: https://github.com/mikepadiernos/opus-fm/issues/803
[issue-817]: https://github.com/mikepadiernos/opus-fm/issues/817
[issue-845]: https://github.com/mikepadiernos/opus-fm/issues/845
[issue-847]: https://github.com/mikepadiernos/opus-fm/issues/847
[issue-863]: https://github.com/mikepadiernos/opus-fm/issues/863
[issue-889]: https://github.com/mikepadiernos/opus-fm/issues/889
[issue-919]: https://github.com/mikepadiernos/opus-fm/issues/919
[pr-299]: https://github.com/mikepadiernos/opus-fm/pull/299
[pr-385]: https://github.com/mikepadiernos/opus-fm/pull/385
[pr-404]: https://github.com/mikepadiernos/opus-fm/pull/404
[pr-451]: https://github.com/mikepadiernos/opus-fm/pull/451
[pr-452]: https://github.com/mikepadiernos/opus-fm/pull/452
[pr-454]: https://github.com/mikepadiernos/opus-fm/pull/454
[pr-459]: https://github.com/mikepadiernos/opus-fm/pull/459
