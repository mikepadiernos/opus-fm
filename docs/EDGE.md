# Edge cases

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](README.md)
[![Testing plan](https://img.shields.io/badge/testing-plan-1f6feb?style=flat-square)](refinements/06-testing.md)
[![Reported bugs](https://img.shields.io/badge/reported-bugs-cf222e?style=flat-square)](BUGS.md)
[![Caveats](https://img.shields.io/badge/caveats-limitations-bf8700?style=flat-square)](CAVEATS.md)

This inventory lists candidate test scenarios from a targeted review of
implemented workflows and representative tests on 2026-11-20. It is not an
exhaustive audit or a claim that existing tests are missing. Each scenario links
to an `[edge]` issue; the
[project board](https://github.com/users/mikepadiernos/projects/3) has its
status.

> [!NOTE] These scenarios are test candidates, not confirmed bugs. Existing
> restrictions and workarounds are in [caveats](CAVEATS.md); confirmed reports
> belong in [reported bugs](BUGS.md).

> [!IMPORTANT] A scenario is complete when every part the development container
> and CI can test is covered by tests, every other part is a manual check in
> [pending tasks](TODO.md) or a limitation in [caveats](CAVEATS.md), and every
> note recorded for it is fixed, tracked as a bug, recorded as a caveat or
> handed off. It is then marked ![Complete][complete] and its issue is closed as
> completed.

> [!WARNING] Use temporary fixtures, synthetic credentials and isolated
> configuration, home and trash locations. Never test destructive operations
> against real user data, a live Baloo index or production remote services.
> Check existing tests before adding coverage.

## Contents

- [Find an edge case](#find-an-edge-case)
- [Coverage summary](#coverage-summary)
- Workflows
  - [Navigation and sessions](#navigation-and-sessions)
  - [File operations and transfers](#file-operations-and-transfers)
  - [Rename, duplicates and synchronization](#rename-duplicates-and-synchronization)
  - [Archives, checksums and split files](#archives-checksums-and-split-files)
  - [Search and filters](#search-and-filters)
  - [Preview, editing and metadata](#preview-editing-and-metadata)
  - [Settings, backups and commands](#settings-backups-and-commands)
  - [Interface and environment](#interface-and-environment)
  - [Downloads](#downloads)

## Find an edge case

| Area                                                                             | Issues                                                                                        | Related caveats                                                                                                                                                                                   |
| -------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Navigation and sessions](#navigation-and-sessions)                              | [#494][issue-494], [#495][issue-495], [#496][issue-496], [#497][issue-497]                    | [Linked pane navigation](CAVEATS.md#linked-pane-navigation)                                                                                                                                       |
| [File operations and transfers](#file-operations-and-transfers)                  | [#498][issue-498], [#499][issue-499], [#500][issue-500], [#501][issue-501]                    | [Transfer queue](CAVEATS.md#transfer-queue)                                                                                                                                                       |
| [Rename, duplicates and synchronization](#rename-duplicates-and-synchronization) | [#502][issue-502], [#503][issue-503], [#504][issue-504], [#505][issue-505], [#506][issue-506] | [Batch rename](CAVEATS.md#batch-rename), [Duplicate finder](CAVEATS.md#duplicate-finder), [Folder synchronization](CAVEATS.md#folder-synchronization)                                             |
| [Archives, checksums and split files](#archives-checksums-and-split-files)       | [#507][issue-507], [#508][issue-508], [#509][issue-509], [#510][issue-510]                    | [Archives](CAVEATS.md#archives), [Checksum files](CAVEATS.md#checksum-files), [Split and combine files](CAVEATS.md#split-and-combine-files)                                                       |
| [Search and filters](#search-and-filters)                                        | [#511][issue-511], [#512][issue-512], [#513][issue-513], [#514][issue-514]                    | [Search](CAVEATS.md#search)                                                                                                                                                                       |
| [Preview, editing and metadata](#preview-editing-and-metadata)                   | [#515][issue-515], [#516][issue-516], [#517][issue-517], [#518][issue-518]                    | [Previews and gallery](CAVEATS.md#previews-and-gallery), [Editor](CAVEATS.md#editor), [Folder metadata](CAVEATS.md#folder-metadata-and-listings), [Metadata editing](CAVEATS.md#metadata-editing) |
| [Settings, backups and commands](#settings-backups-and-commands)                 | [#519][issue-519], [#520][issue-520], [#521][issue-521], [#522][issue-522]                    | [Settings backups](CAVEATS.md#settings-backups), [Custom commands](CAVEATS.md#custom-commands)                                                                                                    |
| [Interface and environment](#interface-and-environment)                          | [#523][issue-523], [#524][issue-524], [#525][issue-525], [#526][issue-526]                    | [Embedded terminal](CAVEATS.md#embedded-terminal), [Themes](CAVEATS.md#themes), [Jalali dates](CAVEATS.md#jalali-dates), [Translation](CAVEATS.md#translation-format-overrides)                   |
| [Downloads](#downloads) | [#1295][issue-1295], [#1296][issue-1296], [#1297][issue-1297] | [Downloads](CAVEATS.md#downloads) |

Every scenario uses the same fields in the same order:

| Field        | Content                                                                |
| ------------ | ---------------------------------------------------------------------- |
| **Exercise** | The conditions to set up                                               |
| **Verify**   | The expected outcome to check                                          |
| **Coverage** | Automated tests and manual checks recorded for the scenario            |
| **Note**     | Optional: a known risk, precaution or current behaviour worth checking |

Each workflow section ends with its source files, tests and caveats.

## Coverage summary

![Complete][complete] means the scenario meets the completion rule above.
![Partial][partial] means some of the scenario has recorded automated coverage.
![Not covered][not-covered] means the existing tests were audited and none
exercises the scenario. ![Not assessed][not-assessed] means existing tests have
not been audited against the scenario; it is a gap to check, not proof that
coverage is missing. The ten scenarios that were not assessed were audited
against the tests on 2026-12-21, and tests for the gaps found were added then.
The **Manual check** column lists what automated tests cannot reach.

| Issue             | Scenario                                                               | Automated             | Manual check                             |
| ----------------- | ---------------------------------------------------------------------- | --------------------- | ---------------------------------------- |
| [#494][issue-494] | [Invalid saved tab before the active tab](#navigation-and-sessions)    | ![Partial][partial]   | Not recorded                             |
| [#495][issue-495] | [Unavailable locations](#navigation-and-sessions)                      | ![Partial][partial]   | Offline and authenticating remote tabs   |
| [#496][issue-496] | [Linked folder boundaries](#navigation-and-sessions)                   | ![Complete][complete] | None needed                              |
| [#497][issue-497] | [Changing tabs during loading](#navigation-and-sessions)               | ![Complete][complete] | None needed                              |
| [#498][issue-498] | [Conflicts and aliases](#file-operations-and-transfers)                | ![Partial][partial]   | Remote link creation over SFTP           |
| [#499][issue-499] | [Partial queued work](#file-operations-and-transfers)                  | ![Complete][complete] | [A destination disconnected mid-copy][todo-queue] |
| [#500][issue-500] | [Concurrent destination changes](#file-operations-and-transfers)       | ![Complete][complete] | None needed                              |
| [#501][issue-501] | [Queue lifecycle](#file-operations-and-transfers)                      | ![Complete][complete] | [The job tracker after closing the dialog][todo-queue] |
| [#502][issue-502] | [Rename preview becomes stale](#rename-duplicates-and-synchronization) | ![Partial][partial]   | Not recorded                             |
| [#503][issue-503] | [Name boundaries](#rename-duplicates-and-synchronization)              | ![Partial][partial]   | Not recorded                             |
| [#504][issue-504] | [Duplicate selection changes](#rename-duplicates-and-synchronization)  | ![Partial][partial]   | Not recorded                             |
| [#505][issue-505] | [Stale sync plan](#rename-duplicates-and-synchronization)              | ![Partial][partial]   | Not recorded                             |
| [#506][issue-506] | [Overlapping or aliased roots](#rename-duplicates-and-synchronization) | ![Partial][partial]   | Not recorded                             |
| [#507][issue-507] | [Unsafe archive entries](#archives-checksums-and-split-files)          | ![Partial][partial]   | Not recorded                             |
| [#508][issue-508] | [Protected archive failures](#archives-checksums-and-split-files)      | ![Partial][partial]   | Not recorded                             |
| [#509][issue-509] | [Checksum manifest boundaries](#archives-checksums-and-split-files)    | ![Partial][partial]   | Not recorded                             |
| [#510][issue-510] | [Split and combine interruptions](#archives-checksums-and-split-files) | ![Partial][partial]   | Not recorded                             |
| [#511][issue-511] | [Search limits and encodings](#search-and-filters)                     | ![Partial][partial]   | Not recorded                             |
| [#512][issue-512] | [Filters and traversal](#search-and-filters)                           | ![Partial][partial]   | Not recorded                             |
| [#513][issue-513] | [Index availability and staleness](#search-and-filters)                | ![Partial][partial]   | A real index while indexing or stale     |
| [#514][issue-514] | [Changing search state](#search-and-filters)                           | ![Partial][partial]   | Not recorded                             |
| [#515][issue-515] | [Preview boundaries](#preview-editing-and-metadata)                    | ![Partial][partial]   | Not recorded                             |
| [#516][issue-516] | [Changing or interrupted edits](#preview-editing-and-metadata)         | ![Complete][complete] | [KTextEditor's changed-on-disk prompt][todo-editor] |
| [#517][issue-517] | [Metadata limits and concurrent edits](#preview-editing-and-metadata)  | ![Partial][partial]   | Changes from another process             |
| [#518][issue-518] | [Media and optional tools](#preview-editing-and-metadata)              | ![Partial][partial]   | A real FAT or FUSE destination           |
| [#519][issue-519] | [Interrupted restore](#settings-backups-and-commands)                  | ![Partial][partial]   | Not recorded                             |
| [#520][issue-520] | [Sensitive data in backups](#settings-backups-and-commands)            | ![Partial][partial]   | Not recorded                             |
| [#521][issue-521] | [Command argument boundaries](#settings-backups-and-commands)          | ![Partial][partial]   | Not recorded                             |
| [#522][issue-522] | [Configuration changed elsewhere](#settings-backups-and-commands)      | ![Partial][partial]   | A full disk or a sync tool               |
| [#523][issue-523] | [Responsive and accessible controls](#interface-and-environment)       | ![Partial][partial]   | High DPI; translations; KWin             |
| [#524][issue-524] | [Terminal availability and lifecycle](#interface-and-environment)      | ![Partial][partial]   | Konsole profiles under KWin              |
| [#525][issue-525] | [Theme and motion](#interface-and-environment)                         | ![Partial][partial]   | Plasma session; KWin effects             |
| [#526][issue-526] | [Locale boundaries](#interface-and-environment)                        | ![Partial][partial]   | KDE-controlled displays                  |
| [#1295][issue-1295] | [Interrupted and restarted downloads](#downloads) | ![Complete][complete] | [A real server across a restart][todo-downloads] |
| [#1296][issue-1296] | [Expired download addresses](#downloads) | ![Complete][complete] | None needed |
| [#1297][issue-1297] | [Saved download secrets](#downloads) | ![Complete][complete] | None needed |

Scenarios added with M32 features link their feature issue instead of an
`[edge]` issue; that issue tracks them. This table lists the tests their
coverage links. `tools/testing/edgetraceability.py --feature-table`
regenerates it, and the `opusfm-edge-traceability` test checks both tables
against the scenarios and their links.

| Issue | Scenario | Tests |
| ----- | -------- | ----- |
| [#747][issue-747] | [Redo evaluation](#file-operations-and-transfers) | [`undoredotest`](../tests/undoredotest.cpp) |
| [#745][issue-745] | [Space before extraction](#archives-checksums-and-split-files) | [`extractionspacetest`](../tests/extractionspacetest.cpp), [`archivebrowsingtest`](../tests/archivebrowsingtest.cpp) |
| [#746][issue-746] | [Single compressed files](#archives-checksums-and-split-files) | [`compressedfiletest`](../tests/compressedfiletest.cpp), [`archivebrowsingtest`](../tests/archivebrowsingtest.cpp), [`extractionspacetest`](../tests/extractionspacetest.cpp) |
| [#763][issue-763] | [Gallery image comparison](#preview-editing-and-metadata) | [`imagecomparisontest`](../tests/imagecomparisontest.cpp), [`gallerycomparisonuitest`](../tests/gallerycomparisonuitest.cpp) |
| [#764][issue-764] | [External document viewers](#preview-editing-and-metadata) | [`documentviewerstest`](../tests/documentviewerstest.cpp), [`documentviewersuitest`](../tests/documentviewersuitest.cpp) |
| [#478][issue-478] | [Loading libmpv on first use](#preview-editing-and-metadata) | [`mpvplayertest`](../tests/mpvplayertest.cpp) |
| [#224][issue-224] | [Invalid or unavailable input](#settings-backups-and-commands) | [`settingsvalidationuitest`](../tests/settingsvalidationuitest.cpp), [`settingsvalidationtest`](../tests/settingsvalidationtest.cpp) |
| [#223][issue-223] | [Page or all-page defaults](#settings-backups-and-commands) | [`settingsdefaultstest`](../tests/settingsdefaultstest.cpp) |
| [#396][issue-396] | [Immediate and shared effects](#settings-backups-and-commands) | [`settingseffecttest`](../tests/settingseffecttest.cpp) |
| [#398][issue-398] | [Reset, backup and restore boundaries](#settings-backups-and-commands) | [`settingsrestoretest`](../tests/settingsrestoretest.cpp), [`settingsbackuptest`](../tests/settingsbackuptest.cpp), [`settingsdefaultstest`](../tests/settingsdefaultstest.cpp) |
| [#225][issue-225] | [Keyboard and screen readers](#settings-backups-and-commands) | [`settingsaccessibilitytest`](../tests/settingsaccessibilitytest.cpp) |
| [#226][issue-226] | [Small windows and long translations](#settings-backups-and-commands) | [`settingslayouttest`](../tests/settingslayouttest.cpp) |
| [#220][issue-220] | [Settings search](#settings-backups-and-commands) | [`settingssearchtest`](../tests/settingssearchtest.cpp), [`settingssearchuitest`](../tests/settingssearchuitest.cpp) |
| [#545][issue-545] | [List filters](#settings-backups-and-commands) | [`listfiltertest`](../tests/listfiltertest.cpp), [`settingslistfiltertest`](../tests/settingslistfiltertest.cpp) |
| [#395][issue-395] | [Scope and precedence](#settings-backups-and-commands) | [`settingsscopetest`](../tests/settingsscopetest.cpp), [`settingsscopeuitest`](../tests/settingsscopeuitest.cpp) |
| [#221][issue-221] | [Consistency and later effects](#settings-backups-and-commands) | [`settingsimpacttest`](../tests/settingsimpacttest.cpp), [`settingsconsistencytest`](../tests/settingsconsistencytest.cpp), [`settingsdefaultstest`](../tests/settingsdefaultstest.cpp) |
| [#227][issue-227] | [Contextual help](#settings-backups-and-commands) | [`settingshelptest`](../tests/settingshelptest.cpp), [`settingsconsistencytest`](../tests/settingsconsistencytest.cpp) |
| [#544][issue-544] | [Favourite pages](#settings-backups-and-commands) | [`settingspagestest`](../tests/settingspagestest.cpp), [`settingsfavoritestest`](../tests/settingsfavoritestest.cpp) |
| [#399][issue-399] | [Responsive status](#settings-backups-and-commands) | [`statusreadertest`](../tests/statusreadertest.cpp), [`integrationsettingstest`](../tests/integrationsettingstest.cpp) |
| [#748][issue-748] | [Remote folders](#settings-backups-and-commands) | [`mounttabletest`](../tests/mounttabletest.cpp), [`settingstest`](../tests/settingstest.cpp) |
| [#749][issue-749] | [Thumbnail cache](#settings-backups-and-commands) | [`thumbnailcachetest`](../tests/thumbnailcachetest.cpp), [`thumbnailcachewidgettest`](../tests/thumbnailcachewidgettest.cpp), [`settingstest`](../tests/settingstest.cpp) |
| [#400][issue-400] | [Unavailable controls](#settings-backups-and-commands) | [`settingsvalidationuitest`](../tests/settingsvalidationuitest.cpp) |
| [#401][issue-401] | [Representative pages](#settings-backups-and-commands) | [`settingsrepresentativepagestest`](../tests/settingsrepresentativepagestest.cpp) |
| [#477][issue-477] | [Startup profiling](#interface-and-environment) | [`startupprofiletest`](../tests/startupprofiletest.cpp), [`startupprofilertest`](../tests/startupprofilertest.cpp) |
| [#479][issue-479] | [Opening Preferences](#interface-and-environment) | [`settingsdialogtest`](../tests/settingsdialogtest.cpp) |
| [#677][issue-677] | [Faster development builds](#interface-and-environment) | See the scenario |
| [#480][issue-480] | [Ranking search results](#interface-and-environment) | [`searchrankingtest`](../tests/searchrankingtest.cpp), [`corebenchmark`](../tests/corebenchmark.cpp) |
| [#481][issue-481] | [Performance checks and libmpv failures](#interface-and-environment) | [`mpvloadfailuretest`](../tests/mpvloadfailuretest.cpp) |
| [#473][issue-473] | [Hostile names and imported files](#interface-and-environment) | See the scenario |

## Navigation and sessions

- **Invalid saved tab before the active tab** · [#494][issue-494]
  - **Exercise:** Restore tabs with an invalid URL before a valid active tab.
  - **Verify:** The intended tab is selected, and pinned, locked and named tabs
    are kept.
  - **Coverage:** [Session tests](../tests/sessiontest.cpp) cover the selected
    tab when earlier tabs, or the current tab itself, are dropped, and the
    pinned count, locked tabs and names that survive. Restoring such a session
    in the window is not assessed.
  - **Note:** `sanitizePane()` in `src/core/session.cpp` remaps the current tab
    past dropped ones; if the current tab is dropped, the next kept tab becomes
    current.
- **Unavailable locations** · [#495][issue-495]
  - **Exercise:** Restore local folders that were deleted or unmounted and
    remote tabs that are offline or require authentication.
  - **Verify:** Errors are visible, and other tabs and saved layouts survive.
  - **Coverage:** [Session tests](../tests/sessiontest.cpp) cover saving remote
    tab URLs without their credentials and keeping tabs whose folders are
    missing. [Main window tests](../tests/mainwindowtest.cpp) cover a folder
    that can't be listed being reported in the view and the status bar, and the
    report being withdrawn when the pane leaves it. They also cover a workspace
    whose folder is missing: the folder is named while both panes keep their
    tabs and the saved layout. Restoring a startup session with a deleted or
    unmounted folder, including as the active tab, is not assessed, and nor are
    offline remote tabs or ones that need a password.
- **Linked folder boundaries** · [#496][issue-496]
  - **Exercise:** Navigate through symlinks to locations inside and outside the
    linked roots, or remove a corresponding folder after linking.
  - **Verify:** Navigation cannot escape the roots, and a missing target does
    not unexpectedly move the other pane.
  - **Coverage:** [Linked navigation tests](../tests/linkednavigationtest.cpp)
    cover mapping subfolders and roots, and refusing a missing matching folder,
    a location above the root, a remote location and symbolic links that point
    outside either root. [Main window tests](../tests/mainwindowtest.cpp) cover
    both panes following each other, unlinking when the matching folder is
    missing, refusing to link a missing folder at startup and keeping the link
    when tabs are swapped. They also cover a symbolic link that stays inside the
    roots, one that leads outside them, a matching folder or root removed after
    linking, and going above the starting folder from the window, which unlinks
    the panes and leaves the other pane where it was.
- **Changing tabs during loading** · [#497][issue-497]
  - **Exercise:** Switch, close or move tabs while a folder listing or history
    selection is still loading.
  - **Verify:** Late results do not change the wrong tab, pane, selection or
    scroll position.
  - **Coverage:** [Main window tests](../tests/mainwindowtest.cpp) cover a late
    end of loading after **Go Up** within one tab, and
    [tab tests](../tests/tabstest.cpp) cover separate selections for tabs of the
    same folder and history restore once loading has finished. They also switch,
    move and close tabs while a history restore is pending, with a late end of
    loading, and check that each tab keeps its own selection and scroll position
    and that a pending reveal isn't finished in another tab. They also check
    that closing a revealing tab doesn't reveal in the tab that takes its place,
    that closing an earlier tab or moving the revealing tab keeps its reveal,
    that **Go Up** in one tab doesn't select its folder in another tab of the
    parent, and that a tab moved to a new window while loading keeps its state
    there while the tab left behind and the other pane keep theirs.
  - **Note:** A pending reveal and the folder **Go Up** selects belonged to a
    tab index, so they leaked into the tab that took a closed tab's place and
    were dropped when an earlier tab closed; they now belong to the visit and
    are dropped when the current tab or its folder changes (#497). A tab moved
    to a new window leaves its pane with `TabModel::takeTab()`, which refuses
    the last tab and doesn't add the tab to **Reopen Closed Tab**; see
    [tabs in new windows](CAVEATS.md#tabs-in-new-windows).

**Sources:** [session](../src/core/session.cpp),
[linked navigation](../src/core/linkednavigation.cpp) and
[pane](../src/app/pane.cpp). **Tests:**
[session tests](../tests/sessiontest.cpp),
[tab model tests](../tests/tabmodeltest.cpp) and
[tab window tests](../tests/tabwindowuitest.cpp). **Caveats:**
[linked pane navigation](CAVEATS.md#linked-pane-navigation),
[late results](CAVEATS.md#late-results),
[operation source and destination](CAVEATS.md#operation-source-and-destination),
[application states](CAVEATS.md#application-states),
[workflow accessibility](CAVEATS.md#workflow-accessibility) and
[tabs in new windows](CAVEATS.md#tabs-in-new-windows).

## File operations and transfers

- **Conflicts and aliases** · [#498][issue-498]
  - **Exercise:** Copy or move items onto existing names, including dangling
    links, case differences, hard links and a source that resolves to the
    destination.
  - **Verify:** Each conflict policy, and that the operation reports what
    actually happened.
  - **Coverage:** For **Create Symbolic Link**,
    [symbolic-link tests](../tests/symlinkstest.cpp) and
    [dialog tests](../tests/symlinkdialogtest.cpp) cover the behaviour in the
    note. They exercise remote links against the SFTP worker only as far as
    planning them, so check creation on a test SFTP server manually. Copy and
    move conflicts are not assessed.
  - **Note:** **Create Symbolic Link** refuses a name that already exists in the
    chosen folder, including a dangling link, and never replaces an item that
    appears after the dialog closes. It refuses links between local and remote
    locations, between hosts and in locations whose KIO worker can't create
    links. Relative targets are computed from the resolved local folders, so
    they work through linked folders. On a remote host they are computed from
    the paths as shown, so a remote folder reached through a link on the server
    can make a relative link point elsewhere; absolute targets, the default, are
    unaffected. **Move into New Folder…** in the drop menu refuses a name that
    already exists, including a file or a dangling link, so dropped items are
    never merged into an existing folder; on a remote drop target the existing
    name is found when KIO can't create the folder.
    [Move into new folder tests](../tests/moveintonewfolderuitest.cpp) cover
    local existing names; remote names are not assessed.
- **Partial queued work** · [#499][issue-499]
  - **Exercise:** Cancel a waiting, paused or running transfer, or disconnect a
    test destination mid-copy.
  - **Verify:** The final queue state, partial output and subsequent jobs.
  - **Coverage:** [Transfer queue tests](../tests/transferqueuetest.cpp) cover
    cancelling waiting and running jobs, pausing and resuming, and a failed or
    destroyed job ending as failed;
    [queue dialog tests](../tests/transferqueuedialogtest.cpp) cover the cancel
    prompt. They also cover cancelling a paused transfer and the next transfer
    starting after a cancel or a failure, and cancelling a paused real copy
    part-way, which keeps complete copies of the files already copied, leaves
    the sources and starts the next transfer. KIO copies local files
    in-process, so a destination disconnected mid-copy needs a remote server;
    it is a [manual check](TODO.md#transfer-queue-on-plasma-and-remote-destinations-499-501).
  - **Note:** Do not assume cancellation rolls back KIO work.
  - **Note:** **Tools › Operations…** lists each queued transfer, paste, drop,
    trash and delete of the session with its final state. Cancelling there asks
    first and says that finished items stay. **Retry Failed** runs again only
    the items that weren't fully transferred and still exist: a folder is
    retried whole, skipping the files already transferred.
    [Operation history tests](../tests/operationhistorytest.cpp) cover a skipped
    file, a skip inside a folder, a failed copy, a rename-move, a canceled
    waiting transfer, a failed delete and the retry's conflict handling; a
    disconnected remote destination isn't assessed. See
    [operations panel](CAVEATS.md#operations-panel).
- **Concurrent destination changes** · [#500][issue-500]
  - **Exercise:** Create or replace a destination after a transfer is queued but
    before it starts.
  - **Verify:** The selected conflict policy and any confirmation still apply to
    the actual destination.
  - **Coverage:** [Queue dialog tests](../tests/transferqueuedialogtest.cpp)
    hold the queue with a running job, queue copies with the Skip, Rename and
    Overwrite policies, then create their destinations and change the policy.
    Each copy applies the policy it was queued with to the destination that now
    exists. With the Ask policy, the question names the destination that now
    exists and its size, and the answer applies. A destination folder removed or
    replaced by a file while the transfer waits makes it fail with that reason,
    and a destination file replaced by a folder keeps the folder: overwriting
    fails and skipping skips.
  - **Note:** KIO takes a missing destination folder as the new name of a
    single item, so a queued copy or move into a folder removed while it waited
    wrote the item under the folder's name and reported success. A queued
    transfer now fails when its local destination folder is gone (#500).
- **Queue lifecycle** · [#501][issue-501]
  - **Exercise:** Change concurrency while jobs are paused or finishing, close
    the queue dialog, and clear finished jobs.
  - **Verify:** Running jobs remain controlled, and failures are not displayed
    as successes.
  - **Coverage:** [Transfer queue tests](../tests/transferqueuetest.cpp) cover
    lowering and removing the concurrency limit while a job is paused, pausing
    the whole queue, failed jobs reported as failed and clearing a finished
    queue. [Operation history tests](../tests/operationhistorytest.cpp) cover
    clearing while an operation runs, and
    [Yazi mode tests](../tests/yazimodeuitest.cpp) cover a failed job in the
    transfer indicator and closing the dialog while a job runs. Transfer queue
    tests also cover clearing the queue while transfers are running, waiting and
    paused, which keeps them and their control; queue dialog tests cover a
    reopened dialog that still pauses and resumes a running transfer, shows a
    failed one as **Failed** with its error, and clears only the finished one.
    They also cover a job cancelled by another job tracker ending as failed, the
    concurrency saved in **Preferences** applying to running transfers, and
    resuming the queue leaving transfers paused on their own. Plasma's job
    tracker after closing the dialog is a
    [manual check](TODO.md#transfer-queue-on-plasma-and-remote-destinations-499-501).
  - **Note:** The concurrency was read only when a transfer was queued, so a
    limit saved in **Preferences** waited for the next transfer, and resuming
    the queue resumed transfers paused on their own; both are fixed (#501).

- **Redo evaluation** · [#747][issue-747]
  - **Exercise:** Undo a copy, move, rename, batch rename, new folder or trash,
    then change the affected items: replace a source, take its original name or
    move a symbolic link across file systems.
  - **Verify:** **Edit** offers Undo only, Undo prompts are parented to the
    window, and a stale Undo trigger does nothing.
  - **Coverage:** [Undo and redo tests](../tests/undoredotest.cpp) cover the
    window's actions and pin KIO's redo behaviour, including the deleted
    replacement, so a KIO change that makes redo safe fails the test. Remote
    locations are not assessed.
  - **Note:** See
    [redo for file operations](CAVEATS.md#redo-for-file-operations).

**Sources:** [file operations](../src/app/fileoperations.cpp),
[transfer queue](../src/core/transferqueue.cpp),
[operation history](../src/core/operationhistory.cpp) and
[symbolic links](../src/core/symlinks.cpp). **Tests:**
[queue tests](../tests/transferqueuetest.cpp),
[operation history tests](../tests/operationhistorytest.cpp),
[operations dialog tests](../tests/operationsdialogtest.cpp),
[symbolic-link tests](../tests/symlinkstest.cpp),
[dialog tests](../tests/symlinkdialogtest.cpp),
[move into new folder tests](../tests/moveintonewfolderuitest.cpp),
[removal selection tests](../tests/removalselectionuitest.cpp) and
[undo and redo tests](../tests/undoredotest.cpp). **Caveats:**
[transfer caveats](CAVEATS.md#transfer-queue),
[batch outcomes](CAVEATS.md#batch-outcomes),
[operations panel](CAVEATS.md#operations-panel),
[next item after removal](CAVEATS.md#next-item-after-removal),
[move into new folder](CAVEATS.md#move-into-new-folder) and
[redo for file operations](CAVEATS.md#redo-for-file-operations).

## Rename, duplicates and synchronization

- **Rename preview becomes stale** · [#502][issue-502]
  - **Exercise:** Replace a source or create a destination after preview,
    including a dangling symlink or a name differing only in case.
  - **Verify:** Existing files are not overwritten, and completed earlier
    renames are reported if the operation stops.
  - **Coverage:** [Rename tests](../tests/batchrenametest.cpp) cover a
    destination created after the preview and just before the rename, a replaced
    source, a dangling symbolic link present at the preview, the fallbacks where
    no-replace renames are unsupported and the renamed items reported after
    cancelling partway. A dangling link created after the preview and names
    differing only in case are not assessed.
  - **Note:** On a case-insensitive file system, the existing-name check finds
    the source itself, so a rename that changes only the case of a name is
    refused; nothing is overwritten. This is inferred from the code, not tested.
- **Name boundaries** · [#503][issue-503]
  - **Exercise:** Preview empty, very long, Unicode-normalization, leading-dot
    and newline-containing names, and a folder together with its child in the
    same selection.
  - **Verify:** Validation, and the actual filesystem's naming rules.
  - **Coverage:** [Rename tests](../tests/batchrenametest.cpp) cover empty, `/`
    and NUL results, a folder with its child, and names at and beyond the
    folder's name-length limit, counted in bytes. Unicode normalization,
    leading-dot and newline results are not assessed.
  - **Note:** The preview rejects a name longer than the folder's file system
    allows, usually 255 bytes, so the batch no longer stops partway with “File
    name too long” ([#1122][issue-1122]). Names that differ only in Unicode
    normalization, start with a dot or contain a line break are accepted.
  - **Note:** Do not assume all filesystems behave alike. Listings, search
    results and the rename preview mark direction, control and invisible
    characters and edge spaces, and explain them in tooltips;
    [filename display tests](../tests/filenamedisplaytest.cpp) and
    [filename display UI tests](../tests/filenamedisplayuitest.cpp) cover them.
    See [difficult filenames](CAVEATS.md#difficult-filenames) for the limits.
- **Duplicate selection changes** · [#504][issue-504]
  - **Exercise:** Modify, replace or remove a candidate after scanning but
    before removal; include hard links and equal timestamps.
  - **Verify:** Revalidation and selection do not remove the last intended copy.
  - **Coverage:** [Duplicate finder tests](../tests/duplicatefindertest.cpp)
    cover revalidating modified, removed and cancelled candidates, automatic
    selection keeping a file in each group, including tied dates, and excluded
    symbolic links and missing files;
    [dialog tests](../tests/duplicatefinderdialogtest.cpp) cover refusing stale
    groups and confirming before a whole group is trashed. They also cover a
    hard link and a file reached through a linked folder, which count as one
    file.
  - **Note:** Paths that reach the same file count as one file, listed under the
    first path found, so they are never offered as duplicates of each other;
    previously, a file reached through a bind mount inside the scanned folder
    could be trashed as a duplicate of itself ([#1138][issue-1138]). See
    [duplicate finder](CAVEATS.md#duplicate-finder).
- **Stale sync plan** · [#505][issue-505]
  - **Exercise:** Change a source, target or parent directory after comparison,
    including replacing a directory with a symlink.
  - **Verify:** Stale actions are rejected, and completed actions and partial
    results are reported accurately.
  - **Coverage:** [Sync tests](../tests/foldersynctest.cpp) cover a destination
    that appeared, changed sources and deletion targets, a target parent
    replaced by a symbolic link, a parent moved and a temporary file replaced
    during a copy, a folder replaced by a link during comparison and the
    operations completed before a failure;
    [dialog tests](../tests/foldersyncdialogtest.cpp) cover reporting a changed
    destination. A source parent or a root replaced by a link is not assessed.
  - **Note:** A copy whose new file was installed before a later step failed,
    such as removing its staging folder, is listed as completed, and every
    failure says that this or earlier operations may already have changed files
    ([#1139][issue-1139]). Sync tests cover a staging folder that can't be
    removed.
- **Overlapping or aliased roots** · [#506][issue-506]
  - **Exercise:** Compare nested roots, symlinked roots and files sharing an
    inode.
  - **Verify:** Unsupported combinations are refused, and neither root is
    unintentionally overwritten.
  - **Coverage:** [Sync tests](../tests/foldersynctest.cpp) cover nested roots,
    `/` as a root, a shared inode in a plan and links that are not followed;
    [dialog tests](../tests/foldersyncdialogtest.cpp) cover reporting
    overlapping roots. Linked roots and roots that are the same folder through a
    link are not assessed.
  - **Note:** Comparison refuses linked roots and roots that resolve to the same
    or nested folders, but scanning doesn't check whether a subfolder is the
    other root, so a bind mount of one root inside the other isn't detected.
    This is inferred from the code, not tested.

**Sources:** [batch rename](../src/core/batchrename.cpp),
[duplicate finder](../src/core/duplicatefinder.cpp) and
[folder sync](../src/core/foldersync.cpp). **Tests:**
[rename tests](../tests/batchrenametest.cpp),
[duplicate finder tests](../tests/duplicatefindertest.cpp),
[duplicate finder dialog tests](../tests/duplicatefinderdialogtest.cpp),
[sync tests](../tests/foldersynctest.cpp) and
[sync dialog tests](../tests/foldersyncdialogtest.cpp). **Caveats:**
[batch rename](CAVEATS.md#batch-rename),
[duplicate finder](CAVEATS.md#duplicate-finder),
[folder synchronization](CAVEATS.md#folder-synchronization),
[destructive confirmations](CAVEATS.md#destructive-confirmations) and
[difficult filenames](CAVEATS.md#difficult-filenames).

## Archives, checksums and split files

- **Unsafe archive entries** · [#507][issue-507]
  - **Exercise:** In disposable archives, use traversal and absolute names,
    duplicate entries, links, existing destination entries and malformed or
    truncated data.
  - **Verify:** Extraction stays within its destination, reports failures and
    does not silently overwrite files.
  - **Coverage:** [Archive tests](../tests/archivestest.cpp) cover
    password-protected extraction refusing `..`, absolute and backslash names,
    links, a hard link and a FIFO, removing the folder it created and keeping an
    existing destination; [archive writer tests](../tests/archivewritertest.cpp)
    cover a ZIP with a traversal name, and
    [archive browsing tests](../tests/archivebrowsingtest.cpp) cover a second
    extraction making a new folder. Duplicate entries, truncated data and
    hostile entries in the normal extraction, which copies through KIO, are not
    assessed.
- **Protected archive failures** · [#508][issue-508]
  - **Exercise:** Try wrong passwords, unsupported entry types, missing optional
    tools and cancellation or write failure.
  - **Verify:** Error messages, and whether partial output remains.
  - **Coverage:** [Archive tests](../tests/archivestest.cpp) cover a wrong 7-Zip
    password, which leaves no folder, unsupported entry types and integrity
    results for missing and wrong passwords and unsupported formats;
    [archive writer tests](../tests/archivewritertest.cpp) cover a wrong ZIP
    password. A missing `7z` program and write failures are not assessed.
  - **Note:** Protected extraction can't be cancelled once it starts.
  - **Note:** Encrypted ZIP entry names are not secret.
- **Checksum manifest boundaries** · [#509][issue-509]
  - **Exercise:** Use escaped newlines and backslashes in filenames, invalid
    UTF-8, malformed hashes, oversized lines, excessive entry counts and paths
    outside the manifest directory.
  - **Verify:** Rejected entries cannot cause an unrelated file to be read or
    overwritten.
  - **Coverage:** [Checksum tests](../tests/checksumstest.cpp) cover escaped
    backslashes and line breaks, absolute, parent and invalid UTF-8 names, bad
    escapes, malformed digests, blank lines, a line at and beyond the 64 KiB
    limit and 10,000 and 10,001 entries. Each malformed manifest is rejected
    before any file is read.
  - **Note:** An oversized line is rejected as a whole; previously, the part
    after the first 64 KiB was read as another entry and could name an unrelated
    file in the same folder ([#1119][issue-1119]).
- **Split and combine interruptions** · [#510][issue-510]
  - **Exercise:** Test empty files, exact part boundaries, missing or reordered
    parts, an existing output, a full destination and cancellation during
    writing.
  - **Verify:** Output ordering, error reporting and identification of
    incomplete files. Complete outputs, including archive volumes, get the
    normal creation permissions for the umask; incomplete ones stay owner-only.
  - **Coverage:** [Split tests](../tests/filesplittertest.cpp) cover an empty
    file, exact part boundaries, an existing part, parts combined in the given
    and reversed order, a missing part, cancelled splitting and combining and
    output permissions under several umasks;
    [archive tests](../tests/archivewritertest.cpp) cover archive volumes, and
    [split dialog tests](../tests/filesplitdialogtest.cpp) cover the chosen
    order and existing destinations. A full destination is not assessed.
- **Space before extraction** · [#745][issue-745]
  - **Exercise:** Extract zip, plain tar, compressed tar and protected archives
    into a nearly full folder, with the temporary folder on the same and on
    another file system. Include a large compressed tar archive that takes more
    than 5 seconds to read, an archive without recorded sizes, an unreadable
    archive and a remote destination.
  - **Verify:** **Space May Run Out** appears only when the estimate may not
    fit, **Cancel** extracts nothing, and an estimate that ran out of time says
    more space may be needed. A failed extraction reports its error and the
    partial folder.
  - **Coverage:** [Extraction space tests](../tests/extractionspacetest.cpp)
    cover the estimates, the time limit and the assessment, and
    [archive browsing tests](../tests/archivebrowsingtest.cpp) cover the prompt.
    Space running out during extraction and remote destinations are not
    assessed.
- **Single compressed files** · [#746][issue-746]
  - **Exercise:** Open, preview, copy and extract gzip, bzip2, xz, zstd and lzip
    files that aren't tar archives, including an empty one, one with several
    gzip members, one with trailing data, a damaged and a truncated one, one
    without a known suffix and one on a remote location.
  - **Verify:** The inner file appears with the suffix-less name and an
    **Unknown** size, extraction writes the decompressed file next to existing
    names without overwriting them, and damaged or truncated data stops with an
    error naming the partial file. **Test Integrity** reports the same damage.
  - **Coverage:** [Compressed file tests](../tests/compressedfiletest.cpp) cover
    the reader, the KIO worker and damage reporting,
    [archive browsing tests](../tests/archivebrowsingtest.cpp) cover browsing
    and extraction, and
    [extraction space tests](../tests/extractionspacetest.cpp) cover the
    estimate. Other applications and the system file chooser are not assessed.

**Sources:** [archives](../src/core/archives.cpp),
[extraction space](../src/core/extractionspace.cpp),
[single compressed files](../src/core/compressedfile.cpp),
[checksum handling](../src/core/checksums.cpp) and
[split and combine](../src/core/filesplitter.cpp). **Tests:**
[archive tests](../tests/archivestest.cpp),
[archive writer tests](../tests/archivewritertest.cpp),
[checksum tests](../tests/checksumstest.cpp),
[extraction space tests](../tests/extractionspacetest.cpp),
[compressed file tests](../tests/compressedfiletest.cpp),
[split tests](../tests/filesplittertest.cpp) and
[split dialog tests](../tests/filesplitdialogtest.cpp). **Caveats:**
[archives](CAVEATS.md#archives),
[space before extraction](CAVEATS.md#space-before-extraction),
[single compressed files](CAVEATS.md#single-compressed-files),
[checksum files](CAVEATS.md#checksum-files) and
[split and combine files](CAVEATS.md#split-and-combine-files).

## Search and filters

- **Search limits and encodings** · [#511][issue-511]
  - **Exercise:** Produce results at and beyond the 5,000-result and
    200,000-scanned-entry limits, and content at and beyond the 2 MiB limit.
    Include UTF-8, invalid UTF-8 and binary files.
  - **Verify:** Limits, skipped files and incomplete results are visible.
  - **Coverage:** [Live-search tests](../tests/livesearchtest.cpp) cover exactly
    5,000 and 5,001 matches, an entry budget used up exactly and exceeded, files
    at and beyond 2 MiB, NUL bytes, invalid UTF-8, a character left unfinished
    at the end of a file and multibyte matches. The 200,000 entry budget shared
    by several search folders is not assessed.
  - **Note:** Exactly 5,000 matches, or a search that scans exactly its entry
    budget, is complete and no longer says results may be incomplete
    ([#1120][issue-1120]). A file that ends partway through a character is
    skipped as invalid UTF-8 ([#1121][issue-1121]).
- **Filters and traversal** · [#512][issue-512]
  - **Exercise:** Combine maximum depth, excluded subtrees, hidden entries,
    unreadable directories and symlink loops.
  - **Verify:** Exclusions are applied consistently, and errors are
    distinguished from no matches.
  - **Coverage:** [Live-search tests](../tests/livesearchtest.cpp) cover depth
    limits, excluded subtrees and their siblings, an excluded or relative root,
    linked folders that are not followed and an unreadable folder reported as an
    error, when not run as root. Hidden entries, which live search always
    includes, are not assessed.
  - **Note:** Excluding the search folder itself returns no results and a notice
    naming the folder, so it isn't mistaken for no matches
    ([#1141][issue-1141]).
  - **Note:** The pane's name filter shows its scope and a _shown of total_
    count, and its tooltip counts the items Ignored names and other filters
    hide; a filter restored with the session shows the filter bar.
    [Filter tests](../tests/filtertest.cpp) and
    [filter summary tests](../tests/filtersummarytest.cpp) cover them. See
    [filter visibility](CAVEATS.md#filter-visibility) for the limits.
  - **Note:** A recursive folder size that left out folders KIO couldn't list is
    marked with “≥” in the Size column, **Calculate Occupied Space** and the
    **Folder Content Chart**, with a tooltip or message saying how many were
    left out. [Folder size tests](../tests/foldersizestest.cpp) cover a
    subfolder too deep to list, a folder without read permission when not run as
    root, and a measured item that can't be listed; remote workers aren't
    assessed. See [incomplete folder sizes](CAVEATS.md#incomplete-folder-sizes).
- **Index availability and staleness** · [#513][issue-513]
  - **Exercise:** Use an isolated Baloo fixture with disabled, incomplete or
    stale indexing and missing or unreadable index data. Search indexed types
    and dates for files changed or renamed since indexing, and mix indexed and
    unindexed workspace locations.
  - **Verify:** Notices and cancellation, and that a different search scope is
    not silently substituted.
  - **Coverage:** [Indexed search tests](../tests/indexedsearchtest.cpp) run a
    real Baloo indexer in a temporary home when `baloo_file` and
    `dbus-run-session` are installed. They cover type and date queries, indexed
    and excluded folders searched together without other roots, and notices for
    folders that aren't indexed, disabled or file-name-only indexing and a
    missing database. [Index status tests](../tests/indexstatustest.cpp),
    [index status dialog tests](../tests/indexstatusdialogtest.cpp) and
    [search widget tests](../tests/searchwidgettest.cpp) cover suspended,
    incomplete and excluded warnings, and that live search is only offered after
    an indexed search, never substituted. Files changed or renamed after
    indexing, unreadable index data and cancelling an indexed search are not
    assessed.
  - **Note:** Do not assume indexed results are complete.
- **Changing search state** · [#514][issue-514]
  - **Exercise:** Cancel a search while results arrive, start a new search or
    hide the search panel; delete or move a saved collection's referenced files.
  - **Verify:** Stale results are not attributed to the new search, and
    collection operations do not modify referenced files.
  - **Coverage:** [Search panel tests](../tests/searchwidgettest.cpp) cover
    refusing another folder or a prepared search while a search runs, a single
    finish after cancelling, and removing collection items and saved searches
    without changing files. Hiding the panel during a search and collections
    whose files were deleted or moved are not assessed.
  - **Note:** Results arrive together when a search finishes, and another search
    can't start until it ends, so late results can't be attributed to another
    search. Hiding the panel doesn't cancel a search; see
    [search](CAVEATS.md#search).

**Sources:** [live search](../src/core/livesearch.cpp),
[indexed search](../src/core/indexedsearch.cpp) and
[search widget](../src/app/searchwidget.cpp). **Tests:**
[live-search tests](../tests/livesearchtest.cpp),
[search panel tests](../tests/searchwidgettest.cpp),
[index tests](../tests/indexedsearchtest.cpp) and
[folder size tests](../tests/foldersizestest.cpp). **Caveats:**
[search](CAVEATS.md#search) and
[incomplete folder sizes](CAVEATS.md#incomplete-folder-sizes).

## Preview, editing and metadata

- **Preview boundaries** · [#515][issue-515]
  - **Exercise:** Test text truncated inside a multibyte character, invalid
    encoding, images at byte and pixel limits, corrupt files and remote URLs.
  - **Verify:** Truncation, unsupported content and errors remain distinct.
  - **Coverage:** [Preview tests](../tests/previewcontenttest.cpp) cover text at
    and beyond the limit, a limit inside a character, a file that ends partway
    through a character, NUL bytes, invalid UTF-8, images at and beyond the byte
    and pixel limits, corrupt and truncated images, missing files, folders and
    remote URLs.
  - **Note:** A file that ends partway through a character is unsupported, as
    other invalid UTF-8 is; previously it was shown as complete text without the
    unfinished character ([#1121][issue-1121]).
- **Changing or interrupted edits** · [#516][issue-516]
  - **Exercise:** Change a file externally while it is open, interrupt saving,
    or switch documents with unsaved visual Markdown edits.
  - **Verify:** Conflict handling, draft recovery and preservation of both the
    source file and unsaved content.
  - **Coverage:** [Editor panel tests](../tests/editorpaneltest.cpp) cover
    recovering a draft without overwriting the source, consent and a draft
    before visual Markdown editing, refusing to switch or close while visual
    edits can't be synchronized, and keeping unsaved edits when a switch or
    close is cancelled. [Draft store tests](../tests/draftstoretest.cpp) cover
    drafts changed by another writer and malformed drafts. They also cover a
    save that fails because the document's folder was removed: the edits stay in
    the document and its draft until a later save succeeds. A file changed by
    another program while it has unsaved edits is covered: saving asks first,
    declining keeps both the change on disk and the edits with their draft, and
    reloading it discards the edits from the editor but keeps them recoverable.
    Switching documents after synchronized visual edits keeps them as a draft
    that restores into source mode, and saving the restored contents removes
    their draft. KTextEditor's changed-on-disk message bar is a
    [manual check](TODO.md#editor-changed-on-disk-on-plasma-516).
  - **Note:** Edits discarded by a reload were overwritten by the next draft
    save, and a restored draft stayed after its contents were saved; both are
    fixed (#516).
- **Metadata limits and concurrent edits** · [#517][issue-517]
  - **Exercise:** Use malformed or oversized `.mfm.json`, unknown fields and
    simultaneous changes from another process.
  - **Verify:** Errors are reported. Edits keep unknown keys, entries and format
    fields, and an edit that would exceed 4,096 bytes or replace an unsupported
    value is refused with the file unchanged. Key order and whitespace are not
    kept.
  - **Coverage:** [Folder metadata tests](../tests/foldermetadatatest.cpp) cover
    preserved data, refused writes, the size limit and validated reads. Check
    simultaneous changes from another process manually.
- **Media and optional tools** · [#518][issue-518]
  - **Exercise:** Test stale metadata previews, linked files, unsupported
    formats and missing, failing or incompatible ExifTool and image codecs.
  - **Verify:** Failures and any possible partial modifications are reported.
  - **Coverage:** [Publish tests](../tests/filepublishtest.cpp) and
    [conversion tests](../tests/imageconversiontest.cpp) simulate the
    filesystems in the note. Check a real FAT or FUSE destination manually.
    Metadata previews and optional tools are not assessed.
  - **Note:** Batch conversion never replaces an existing file. Where the
    destination doesn't support atomic no-replace renames, it publishes with a
    hard link; where it doesn't support hard links either, such as FAT, exFAT
    and some FUSE filesystems, it copies into a newly created file. During that
    copy, a partly written, owner-only file briefly exists under the final name,
    and a failed copy removes only the file it created.
- **Gallery image comparison** · [#763][issue-763]
  - **Exercise:** Compare two marked images, the last image, images of different
    sizes and aspect ratios, an image beside a video, an animation and an image
    that fails to load. Step each side quickly, zoom, pan and rotate with **Link
    Views** on and off, and leave comparison with unsaved edits pending.
  - **Verify:** Videos are skipped, each side shows its own error, linked sides
    show the same relative place, unlinked sides move alone, the pane follows
    the left side and the files are never changed.
  - **Coverage:** [Comparison tests](../tests/imagecomparisontest.cpp) cover the
    shared geometry, and
    [gallery comparison tests](../tests/gallerycomparisonuitest.cpp) cover the
    pair, linking, stepping, leaving and the menu action. Check rendering,
    touchpad gestures and high DPI on Plasma.
  - **Note:** See
    [gallery image comparison](CAVEATS.md#gallery-image-comparison).
- **External document viewers** · [#764][issue-764]
  - **Exercise:** Open a previewed PDF in a viewer after scrolling to a later
    page, before the page is shown and with a part other than Okular's. Compare
    two documents with Lektra, with only Okular, with neither installed and with
    a help file. Try a remote document, a file inside an archive, a viewer that
    fails to start and names with spaces, quotes, leading dashes and shell
    syntax.
  - **Verify:** The page is passed only when the part reports one, pairs prefer
    Lektra, each path stays one argument, the button is disabled for remote
    documents and every failure is reported in the status bar.
  - **Coverage:** [Viewer tests](../tests/documentviewerstest.cpp) cover
    formats, order, arguments, errors and the page, and
    [viewer launch tests](../tests/documentviewersuitest.cpp) run stand-in
    viewers. Check Okular's part, real viewers and startup feedback on Plasma.
  - **Note:** See
    [external document viewers](CAVEATS.md#external-document-viewers).
- **Loading libmpv on first use** · [#478][issue-478]
  - **Exercise:** In a build with mpv playback, start Plasma Opus and browse
    without playing media; then play audio and video with **mpv** chosen, close
    and reopen the preview and the gallery, and quit while playing. Remove or
    hide the libmpv runtime, for example with an `LD_LIBRARY_PATH` that shadows
    it with an incompatible library, and play again.
  - **Verify:** libmpv isn't loaded until mpv first plays, and stays loaded for
    later players. A missing or incompatible library falls back to Qt Multimedia
    with a notice naming the reason, and nothing crashes.
  - **Coverage:** [mpv player tests](../tests/mpvplayertest.cpp) check that
    libmpv isn't loaded before the first player and that the first player loads
    it. A missing runtime and drawing video are checked manually.
  - **Note:** See [embedded mpv playback](CAVEATS.md#applications-and-previews).

**Sources:** [preview](../src/core/previewcontent.cpp),
[document viewers](../src/core/documentviewers.cpp),
[libmpv loading](../src/core/mpvlibrary.cpp),
[image comparison](../src/core/imagecomparison.cpp),
[comparison view](../src/app/imagecomparisonview.cpp),
[editor](../src/app/editorpanel.cpp),
[folder metadata](../src/core/foldermetadata.cpp),
[media metadata](../src/core/metadataeditor.cpp),
[image conversion](../src/core/imageconversion.cpp) and
[file publication](../src/core/filepublish.cpp). **Tests:**
[preview tests](../tests/previewcontenttest.cpp),
[folder metadata tests](../tests/foldermetadatatest.cpp),
[metadata tests](../tests/metadataeditortest.cpp),
[publish tests](../tests/filepublishtest.cpp),
[conversion tests](../tests/imageconversiontest.cpp),
[comparison tests](../tests/imagecomparisontest.cpp) and
[gallery comparison tests](../tests/gallerycomparisonuitest.cpp). **Caveats:**
[previews and gallery](CAVEATS.md#previews-and-gallery),
[gallery image comparison](CAVEATS.md#gallery-image-comparison),
[editor](CAVEATS.md#editor),
[folder metadata and listings](CAVEATS.md#folder-metadata-and-listings) and
[metadata editing](CAVEATS.md#metadata-editing).

## Settings, backups and commands

- **Interrupted restore** · [#519][issue-519]
  - **Exercise:** Use an isolated configuration to simulate a corrupt backup, an
    unwritable destination or a failure between restoring settings and layout.
  - **Verify:** Errors, rollback and pending-restore state are clear.
  - **Coverage:** [Backup tests](../tests/settingsbackuptest.cpp) cover corrupt,
    oversized, locked and credential-bearing backups refused before staging or
    applying, with settings unchanged, and a restore that waits for startup and
    then removes its pending file. When not run as root, they also cover a
    layout that can't be written, after which the settings are rolled back and
    the error says so, and a pending restore that can't be removed. An
    unwritable settings file is not assessed.
  - **Note:** If a restore succeeds but its pending file can't be removed,
    Plasma Opus starts with the restored settings and warns that the backup will
    be restored again at the next start unless the file is removed
    ([#1140][issue-1140]).
- **Sensitive data in backups** · [#520][issue-520]
  - **Exercise:** Use synthetic secrets in varied key names, values and URLs.
  - **Verify:** The actual backup and restored configuration.
  - **Coverage:** [Backup tests](../tests/settingsbackuptest.cpp) cover a key
    named `AccessToken`, an address with a user name and password, the excluded
    credential, custom command and session groups, escaped keys and groups, and
    exported workspace profiles. Other key names and value patterns are not
    assessed.
  - **Note:** Only key names such as `password`, `username` and `token` are
    filtered, so remote profile entries such as `User`, `Host` and
    `IdentityFile` are kept.
  - **Note:** Heuristic filtering does not guarantee that secrets are removed.
- **Command argument boundaries** · [#521][issue-521]
  - **Exercise:** Use disposable helper programs and paths containing spaces,
    quotes, Unicode, leading dashes and line breaks.
  - **Verify:** Placeholder expansion preserves argument boundaries, and remote
    selections or missing required selections are rejected where unsupported.
  - **Coverage:** [Command tests](../tests/customcommandstest.cpp) cover paths
    with `;`, `$()` and quotes kept as one argument, missing selections,
    placeholders that don't fill a whole argument, templates with line breaks
    and relative paths; [dialog tests](../tests/customcommanddialogtest.cpp) run
    a helper program without shell interpolation. Paths with line breaks or
    Unicode are not assessed.
  - **Note:** Selected paths are absolute, so a name with a leading dash can't
    become an option. As the command dialog states, `{path}` and `%f` use the
    first selected item in sorted order, and `{paths}` and `%F` use all of them.
- **Configuration changed elsewhere** · [#522][issue-522]
  - **Exercise:** Open settings in multiple windows and change shared KDE or
    immediately applied data while another dialog has pending edits.
  - **Verify:** Cancel and save failures do not imply changes were reverted when
    they were not.
  - **Coverage:**
    [Preferences saving tests](../tests/settingspersistenceuitest.cpp)
    ([#397][issue-397]) cover settings that survive reopening Preferences and
    reloading the file, a settings file that can't be written, with the error
    shown, **OK** keeping Preferences open and **Try Again**, and settings
    changed in the file while Preferences is open: unedited ones are loaded and
    edited ones are kept and reported. Shared KDE settings and immediately
    applied data changed elsewhere aren't covered; see
    [preferences saving](CAVEATS.md#preferences-saving).
    [Preferences dismissal tests](../tests/settingsdismissaltest.cpp)
    ([#490][issue-490]) cover **Cancel**, **Esc** and closing Preferences or its
    main window with changes not applied or not saved: each answer, the edits
    kept by **Keep Editing** and shown again only after **Discard**, and
    **Apply** disabled until something is edited. They also cover the button
    tooltips, the **Changes not applied** note, input that can't be applied
    still asking and showing the field, **Defaults** reaching every page and
    **Discard** restoring the sidebar preview ([#222][issue-222]); see
    [Preferences dismissal](CAVEATS.md#preferences-dismissal).
  - **Note:** Saving or deleting commands updates toolbars only in the window
    where it happens; other open windows keep their previous saved commands
    until they are reopened. Reverting or resetting a toolbar likewise changes
    only the window where it is chosen.
- **Invalid or unavailable input** · [#224][issue-224]
  - **Exercise:** In Preferences, type date and time formats without a date or
    time part, file names with a slash, `.` or `..`, relative, missing and file
    paths for folders, and remote addresses. Disable a field while it's in
    error, and hover over options that another setting disables.
  - **Verify:** Each message is below its field and read with it, errors block
    **OK** and **Apply** while warnings don't, **Show** focuses the first field
    in error on its page, disabled fields aren't checked, and unavailable
    options say which setting enables them.
  - **Coverage:**
    [Preferences validation tests](../tests/settingsvalidationuitest.cpp) and
    [validation rule tests](../tests/settingsvalidationtest.cpp) cover each
    rule, message placement, blocked **Apply**, **Show**, warnings, unchecked
    unavailable fields and unavailable-option tooltips. Screen reader output on
    Plasma isn't covered; see
    [Preferences validation](CAVEATS.md#preferences-validation).
- **Page or all-page defaults** · [#223][issue-223]
  - **Exercise:** Edit settings on the tab shown and on another page, press
    **Defaults** and choose **Only**, **All Pages** or **Cancel**. Repeat on the
    tab with the selection filters and then press **Cancel** in Preferences.
  - **Verify:** The question names the page and tab and says which edits are
    replaced, **Only** leaves other pages, **All Pages** restores every page,
    nothing is saved before **Apply** and **Cancel** shows the saved settings
    again.
  - **Coverage:**
    [Preferences defaults tests](../tests/settingsdefaultstest.cpp) cover the
    question, each choice, the replaced-edits wording, the selection filters
    following the choice and **Cancel** afterwards. The message box on Plasma
    isn't covered; see [Preferences defaults](CAVEATS.md#preferences-defaults).
- **Immediate and shared effects** · [#396][issue-396]
  - **Exercise:** Hover over or use **What's This?** on **Clear Search
    History**, **Manage Workspaces…**, **Open KDE File Search Settings** and
    **Create Backup…**. Edit a setting, then press **Main Toolbar and Hamburger
    Menu…** and answer **Keep Editing**, **Discard** or **Apply**.
  - **Verify:** Each button says whether it acts at once, opens a manager or
    another component's window, or uses the saved settings, and that **Cancel**
    doesn't undo it. The toolbar editor asks about the edit first, opens only
    once Preferences has closed and doesn't open after **Keep Editing**.
  - **Coverage:** [Preferences effects tests](../tests/settingseffecttest.cpp)
    cover the explanation following tooltip changes, the kind of each button,
    unmarked buttons that open, configure, manage or clear something, and each
    answer before an editor opens. Tooltips on Plasma aren't covered; see
    [Preferences effects](CAVEATS.md#preferences-effects).
- **Reset, backup and restore boundaries** · [#398][issue-398]
  - **Exercise:** On **General › Backup**, choose a backup with **Restore
    Backup…** after changing a setting elsewhere, with and without changes in
    Preferences that aren't applied. Press **Cancel**, then choose it again and
    press **Restore on Next Launch**. Press **Defaults** on a tab with KIO
    options and on one without.
  - **Verify:** The preview lists each changed group with its count, the kept
    and shared data and a note about changes that aren't applied. **Cancel**
    stages nothing; confirming stages the restore and offers to quit, while the
    current settings stay until the next start. The **Defaults** question says
    saved lists stay and when shared settings change too.
  - **Coverage:** [settings restore tests](../tests/settingsrestoretest.cpp)
    cover the preview rows, staging, the pending note and the Backup page;
    [backup tests](../tests/settingsbackuptest.cpp) cover the comparison;
    [Preferences defaults tests](../tests/settingsdefaultstest.cpp) cover the
    question. The preview on Plasma isn't covered; see
    [settings restore preview](CAVEATS.md#settings-restore-preview).
- **Keyboard and screen readers** · [#225][issue-225]
  - **Exercise:** Press <kbd>Ctrl</kbd>+<kbd>Page Down</kbd> and
    <kbd>Ctrl</kbd>+<kbd>Page Up</kbd> on a page's last and first tab, on the
    last and first page, and with focus in the sidebar. With a screen reader,
    move through **Interface › Folders and Tabs** and type a relative path into
    **Home folder**.
  - **Verify:** The keys move on to the next or previous page and wrap around;
    focus moves to the tab unless it's in the sidebar. Each control is read with
    a name, the folder field's error is read with its text field and announced
    once, and the reason an option is unavailable is read with it.
  - **Coverage:**
    [Preferences accessibility tests](../tests/settingsaccessibilitytest.cpp)
    check every control on every page for a name and a place in the
    <kbd>Tab</kbd> order, and cover the naming rules, folder field errors and
    reasons, announcements and the page and tab keys. Orca and focus indicators
    on Plasma aren't covered; see
    [Preferences accessibility](CAVEATS.md#preferences-accessibility).
- **Small windows and long translations** · [#226][issue-226]
  - **Exercise:** Shrink Preferences to its smallest size with the default font,
    text 1.5 times larger, a right-to-left layout and a long translation, at
    scale factors of 1 to 2, and visit every page and tab.
  - **Verify:** The dialog stops at 40 characters by 10 lines of page and fits
    the screen; each page scrolls once, in both directions. Wrapped descriptions
    and messages show all their lines, no control is cut off or squeezed, the
    current tab is shown in full with arrow buttons for the rest, and the page
    names fit the sidebar.
  - **Coverage:** [Preferences layout tests](../tests/settingslayouttest.cpp)
    check every page and tab in each variant, and CTest runs them again at scale
    factors of 1.5 and 2. Real translations, windows opened from Preferences and
    Plasma's styles aren't covered; see
    [Preferences small windows](CAVEATS.md#preferences-small-windows).
- **Settings search** · [#220][issue-220]
  - **Exercise:** In Preferences, press <kbd>Ctrl</kbd>+<kbd>F</kbd> and search
    for a control's name, words from its tooltip with accents added, a tab's
    name and something nothing matches. Choose another listed page, press
    <kbd>Return</kbd>, <kbd>Down</kbd> and <kbd>Esc</kbd>, edit a setting first,
    and change **Page titles** while searching.
  - **Verify:** Only pages with a match are listed, or the sidebar says that
    nothing matches; the best match's page and tab open and the match is framed.
    A chosen page opens its best match's tab. <kbd>Return</kbd> focuses the
    match without closing Preferences, <kbd>Esc</kbd> clears the search and
    lists every page again, the edit stays pending, and the filter survives the
    new sidebar. Hidden notes and disabled pages aren't found.
  - **Coverage:** [settings search tests](../tests/settingssearchtest.cpp) cover
    the scoring and
    [Preferences search tests](../tests/settingssearchuitest.cpp) the field,
    results and keys. Orca and the frames on Plasma's styles aren't covered; see
    [Preferences search](CAVEATS.md#preferences-search).
- **List filters** · [#545][issue-545]
  - **Exercise:** Filter each of the five long lists of Preferences by a word
    from a row, a heading, a key with accents added and something nothing
    matches. Uncheck a property or choose an import target while filtered, press
    <kbd>Down</kbd>, <kbd>Return</kbd> and <kbd>Esc</kbd> twice, and choose
    another Yazi preset while the preset keys are filtered.
  - **Verify:** Only matching rows show, with their headings expanded, or the
    list says that nothing matches. <kbd>Return</kbd> focuses the first match
    without closing Preferences or changing the selection; the first
    <kbd>Esc</kbd> clears the filter and lists every row again, and the second
    closes Preferences. Checks and targets stay pending, unread properties stay
    out of the import list, and the new preset's keys are filtered.
  - **Coverage:** [list filter tests](../tests/listfiltertest.cpp) cover the
    matching and
    [Preferences list filter tests](../tests/settingslistfiltertest.cpp) the
    fields, keys and edits. Orca and the note on Plasma's styles aren't covered;
    see [Preferences list filters](CAVEATS.md#preferences-list-filters).
- **Scope and precedence** · [#395][issue-395]
  - **Exercise:** Hover the default view mode, a column, the colour scheme, a
    Yazi pane default and a folder synchronization option in Preferences, and
    one that is unavailable, such as the pane tint colour without a tint.
    Activate a workspace with appearance overrides, open Preferences, then
    remove its overrides with Preferences open.
  - **Verify:** Each tooltip, and the description a screen reader reads, ends
    with what takes the setting's place, first to last, and a folder's format
    comes before the workspace. An unavailable control shows its reason first
    and the notes after it. With the workspace, overridden controls also say
    that it overrides them now and tabs holding them show a notice naming it;
    both go when it stops overriding appearance, and other settings say nothing
    about it.
  - **Coverage:** [settings scope tests](../tests/settingsscopetest.cpp) cover
    the list and its order and
    [Preferences scope tests](../tests/settingsscopeuitest.cpp) the notes,
    notices and unavailable controls. Panes' and folders' own state, Plasma's
    styles and Orca aren't covered; see
    [Preferences scope and precedence](CAVEATS.md#preferences-scope-and-precedence).
- **Consistency and later effects** · [#221][issue-221]
  - **Exercise:** Hover the interface language, the default view mode, previews,
    the gallery's initial zoom, the preview size limit, a Places section, a
    service menu and the global shortcut key in Preferences. Press **Restore
    Defaults** on **Interface › Previews** and **Tools › Search**. Change the
    default view mode, then open another folder in an open pane.
  - **Verify:** Each tooltip, and the description a screen reader reads, ends
    with when the setting takes effect or where it is saved; settings that take
    effect at once in Plasma Opus alone say nothing. The prompt says that
    **Interface › Previews** holds settings shared with other KDE applications,
    and that **Tools › Search** doesn't. The pane shows the new view mode unless
    the folder has a format of its own or the pane's format is locked.
  - **Coverage:** [settings impact tests](../tests/settingsimpacttest.cpp) cover
    the list,
    [Preferences consistency tests](../tests/settingsconsistencytest.cpp) the
    style rules and the notes on every listed control, and
    [Preferences defaults tests](../tests/settingsdefaultstest.cpp) the prompt.
    Open panes, Plasma's styles and Orca aren't covered; see
    [Preferences consistency](CAVEATS.md#preferences-consistency).
- **Contextual help** · [#227][issue-227]
  - **Exercise:** Hover the calendar, the default column widths, the executable
    action, the ignored names, the folder tree's follow option and **Allow
    writing library values into files' embedded metadata** in Preferences, and
    search Preferences for "rubber band".
  - **Verify:** Each tooltip, and the description a screen reader reads, starts
    with one or two sentences on what the setting does, before any precedence or
    later-effect note. The search finds **Drag files and folders from anywhere
    in their row**. Settings whose label says enough show no help.
  - **Coverage:** [settings help tests](../tests/settingshelptest.cpp) cover the
    list, its length and facts against the code, and
    [Preferences consistency tests](../tests/settingsconsistencytest.cpp) the
    help on every listed control and its order. The wording of every text,
    Plasma's styles and Orca aren't covered; see
    [Preferences contextual help](CAVEATS.md#preferences-contextual-help).
- **Favourite pages** · [#544][issue-544]
  - **Exercise:** In Preferences, click the star beside the buttons on
    **Interface › Previews**, press **Ctrl+B** on **Tagging › Search**, then
    open **Settings › Favorite Preferences Pages** in the main window. Search
    Preferences for "sidebar icon" and open a favourite from the star's menu.
    Close Preferences on **Translation › Dates** and open it again.
  - **Verify:** The star is checked on a favourite tab only, and marking one
    doesn't enable **Apply**. Both menus list the favourites by page and tab,
    and a favourite opens its tab, clearing the search. Preferences reopens on
    **Translation › Dates**, but **Toolbar Settings…** still opens **Interface ›
    Toolbars**. A favourite whose tab no longer exists isn't offered.
  - **Coverage:** [settings pages tests](../tests/settingspagestest.cpp) cover
    the references, their limits and storage, and
    [Preferences favourite tests](../tests/settingsfavoritestest.cpp) every
    tab's key, marking without changing settings, the keys, both menus, a search
    and the last page. A language change, Plasma's styles, other keyboard
    layouts and Orca aren't covered; see
    [Preferences favourite pages](CAVEATS.md#preferences-favourite-pages).
- **Responsive status** · [#399][issue-399]
  - **Exercise:** With Baloo or Plasma Vault stopped, or not answering, open
    **KDE Plasma › Baloo** and **Security › Encryption** and click **Refresh
    List** twice. On **Applications › Editor**, type a vault folder on a
    disconnected network drive, then a local one. On **Remote and Cloud ›
    Transfers and Cache**, change the offline cache size while files wait to
    upload.
  - **Verify:** The dialog keeps responding and the labels say what is being
    checked, then show the latest answer only, or say that the service isn't
    available. Changing the cache size doesn't scan the cache again. No setting
    changes, and hidden vaults stay hidden.
  - **Coverage:** [status reader tests](../tests/statusreadertest.cpp) cover a
    read that doesn't block, stale and cancelled results, the delay and
    destroying the reader during a read, and
    [integration settings tests](../tests/integrationsettingstest.cpp) the
    folder checks and vault replies that arrive late, out of order, after the
    menu is turned off and with an error. An unresponsive Baloo, Plasma Vault or
    network drive on Plasma isn't covered; see
    [Preferences responsive status](CAVEATS.md#preferences-responsive-status).
- **Remote folders** · [#748][issue-748]
  - **Exercise:** With **Show previews in remote folders** and **Automatically
    calculate remote folder sizes** off and the local ones on, open folders on
    an sshfs or rclone mount, a gocryptfs vault, an NTFS-3G partition, an NFS
    share and the home folder. Then mount an sshfs folder at the open folder,
    and open a remote mount through a symbolic link.
  - **Verify:** sshfs, rclone, gocryptfs and NFS folders show no previews or
    automatic sizes until the remote settings are turned on; NTFS-3G and home
    folders show both. A mount made at the open folder takes effect when the
    folder is opened again, and a folder reached through a symbolic link follows
    the local settings. Both settings show the note.
  - **Coverage:** [mount table tests](../tests/mounttabletest.cpp) cover
    network, FUSE, disk-backed FUSE, local and system mounts, mount-point
    prefixes and the table set for tests, and
    [settings tests](../tests/settingstest.cpp) a folder on an rclone mount, the
    settings applied to it and both notes. Real mounts on Plasma aren't covered;
    see [Remote folder classification](CAVEATS.md#remote-folder-classification).
- **Thumbnail cache** · [#749][issue-749]
  - **Exercise:** Browse a few folders of images, then open **Interface ›
    Previews**. Click **Clear Cache…**, cancel, click it again and confirm.
    Switch to another tab and back, then view the image folders again.
  - **Verify:** The size and number of thumbnails are shown, and the question
    names Dolphin and the size. Cancelling keeps the cache; confirming says how
    much was freed, that the cache is empty and leaves **Apply** as it was. The
    size grows again as folders are viewed, and shows when the tab is shown
    again.
  - **Coverage:** [thumbnail cache tests](../tests/thumbnailcachetest.cpp) cover
    the folder, missing and empty caches, every size folder, symbolic links and
    files that can't be removed;
    [thumbnail cache widget tests](../tests/thumbnailcachewidgettest.cpp)
    measuring when shown, declining, clearing and an empty cache; and
    [settings tests](../tests/settingstest.cpp) the row and that clearing
    doesn't enable **Apply**. A large cache and Dolphin running on Plasma aren't
    covered; see [Thumbnail cache](CAVEATS.md#thumbnail-cache).
- **Unavailable controls** · [#400][issue-400]
  - **Exercise:** On **Remote and Cloud › LAN Sharing**, clear **Allow
    uploads**, then hover over and tab to the upload folder. Do the same on
    **KDE Plasma › KRunner**, **KDE Plasma › KWin** and **Security ›
    Encryption**, then turn the options back on.
  - **Verify:** Each control that turns unavailable says, in its tooltip and to
    a screen reader, which option makes it available, and shows its own tooltip
    again once it's available.
  - **Coverage:** [validation UI tests](../tests/settingsvalidationuitest.cpp)
    check every field that is unavailable when Preferences opens, and the fields
    each option's check box turns off. Fields that a combo box or spin box turns
    off aren't covered unless they are unavailable when Preferences opens, and
    Orca on Plasma isn't checked; see
    [Unavailable-reason coverage](CAVEATS.md#unavailable-reason-coverage).
- **Representative pages** · [#401][issue-401]
  - **Exercise:** On **Tools › Search**, search for "remember recent search
    queries", press Return and Space, then **Defaults**, Space again and
    **Apply**. Change it again and press Escape. On **Translation › Dates**,
    type `--` as the custom date format, switch to another page and click the
    note under the buttons. Make the settings file read-only and click **OK**.
  - **Verify:** Return focuses the check box; Defaults and Escape drop the
    change and **Apply** saves it. The date format is explained beside the
    field, OK and Apply wait, and the note returns to the field. A failed save
    keeps Preferences open with an error and Retry.
  - **Coverage:**
    [representative pages tests](../tests/settingsrepresentativepagestest.cpp)
    walk eleven check boxes and four checked fields through these steps.
    Settings that are neither, permissions as a normal user and Orca on Plasma
    aren't covered by them; see
    [Representative settings coverage](CAVEATS.md#representative-settings-coverage).

**Sources:** [settings backup](../src/core/settingsbackup.cpp),
[settings persistence](../src/core/settingspersistence.cpp),
[settings validation](../src/core/settingsvalidation.cpp),
[settings search](../src/core/settingssearch.cpp),
[list filters](../src/core/listfilter.cpp),
[settings scope](../src/core/settingsscope.cpp),
[settings impact](../src/core/settingsimpact.cpp),
[settings help](../src/core/settingshelp.cpp),
[settings pages](../src/core/settingspages.cpp),
[status reader](../src/core/statusreader.cpp),
[mount table](../src/core/mounttable.cpp),
[thumbnail cache](../src/core/thumbnailcache.cpp) and
[custom commands](../src/core/customcommands.cpp). **Tests:**
[backup tests](../tests/settingsbackuptest.cpp),
[settings persistence tests](../tests/settingspersistencetest.cpp),
[Preferences saving tests](../tests/settingspersistenceuitest.cpp),
[Preferences dismissal tests](../tests/settingsdismissaltest.cpp),
[Preferences validation tests](../tests/settingsvalidationuitest.cpp),
[Preferences defaults tests](../tests/settingsdefaultstest.cpp),
[Preferences effects tests](../tests/settingseffecttest.cpp),
[settings restore tests](../tests/settingsrestoretest.cpp),
[Preferences accessibility tests](../tests/settingsaccessibilitytest.cpp),
[Preferences layout tests](../tests/settingslayouttest.cpp),
[settings search tests](../tests/settingssearchtest.cpp),
[Preferences search tests](../tests/settingssearchuitest.cpp),
[list filter tests](../tests/listfiltertest.cpp),
[Preferences list filter tests](../tests/settingslistfiltertest.cpp),
[settings scope tests](../tests/settingsscopetest.cpp),
[Preferences scope tests](../tests/settingsscopeuitest.cpp),
[settings impact tests](../tests/settingsimpacttest.cpp),
[settings help tests](../tests/settingshelptest.cpp),
[Preferences consistency tests](../tests/settingsconsistencytest.cpp),
[settings pages tests](../tests/settingspagestest.cpp),
[Preferences favourite tests](../tests/settingsfavoritestest.cpp),
[status reader tests](../tests/statusreadertest.cpp),
[mount table tests](../tests/mounttabletest.cpp),
[thumbnail cache tests](../tests/thumbnailcachetest.cpp),
[thumbnail cache widget tests](../tests/thumbnailcachewidgettest.cpp),
[settings tests](../tests/settingstest.cpp),
[text matching tests](../tests/textmatchtest.cpp),
[validation rule tests](../tests/settingsvalidationtest.cpp),
[command tests](../tests/customcommandstest.cpp) and
[toolbar item tests](../tests/toolbaritemseditortest.cpp). **Caveats:**
[backup caveats](CAVEATS.md#settings-backups),
[preferences saving](CAVEATS.md#preferences-saving),
[Preferences dismissal](CAVEATS.md#preferences-dismissal),
[Preferences validation](CAVEATS.md#preferences-validation),
[Preferences defaults](CAVEATS.md#preferences-defaults),
[Preferences effects](CAVEATS.md#preferences-effects),
[settings restore preview](CAVEATS.md#settings-restore-preview),
[Preferences accessibility](CAVEATS.md#preferences-accessibility),
[Preferences small windows](CAVEATS.md#preferences-small-windows),
[Preferences search](CAVEATS.md#preferences-search),
[Preferences list filters](CAVEATS.md#preferences-list-filters),
[Preferences scope and precedence](CAVEATS.md#preferences-scope-and-precedence),
[Preferences consistency](CAVEATS.md#preferences-consistency),
[Preferences contextual help](CAVEATS.md#preferences-contextual-help),
[Preferences favourite pages](CAVEATS.md#preferences-favourite-pages),
[Preferences responsive status](CAVEATS.md#preferences-responsive-status),
[remote folder classification](CAVEATS.md#remote-folder-classification),
[thumbnail cache](CAVEATS.md#thumbnail-cache),
[custom commands](CAVEATS.md#custom-commands),
[toolbar custom items](CAVEATS.md#toolbar-custom-items),
[toolbar items by keyboard](CAVEATS.md#toolbar-items-by-keyboard) and
[toolbar revert and reset](CAVEATS.md#toolbar-revert-and-reset).

## Interface and environment

- **Responsive and accessible controls** · [#523][issue-523]
  - **Exercise:** Use narrow windows, large text, high DPI, right-to-left
    layouts, long translations and keyboard-only navigation.
  - **Verify:** Focus, labels, both panes and essential actions remain usable
    without discarding customized layouts.
  - **Coverage:** [Band tests](../tests/minimapbandstest.cpp),
    [panel extent tests](../tests/panelextenttest.cpp) and the
    [main window tests](../tests/mainwindowtest.cpp) cover the minimap and panel
    recovery behaviour in the notes.
    [Adaptive layout tests](../tests/adaptivelayouttest.cpp) cover small
    windows, text 1.5 times larger and right-to-left layouts for the main window
    and the largest dialogs.
    [Five-region layout tests](../tests/fiveregionlayouttest.cpp) and
    [layout region tests](../tests/layoutregionstest.cpp) cover left-column
    placements, per-region panel sizes, earlier saved placements and the
    first-run layout. Check the minimap's appearance at high DPI and with
    Plasma's styles, fractional scaling, real translations, left-column panels
    in right-to-left layouts, and maximizing and restoring through KWin,
    manually. Keyboard-only navigation is not assessed.
  - **Note:** The file-list minimap counts every shown item, including the
    children of expanded folders, so a large listing in a short window merges
    several items into each pixel row rather than skipping any. In Compact view
    it follows the horizontal scrollbar, so the top and bottom of the minimap
    reach the first and last columns.
  - **Note:** Docked panels squeezed by a smaller window regain their size when
    it grows again, unless the user resized, moved or floated them in the
    meantime. Double-clicking a divider rebalances only the two widgets beside
    it and never shrinks them below their minimum sizes. The tests resize the
    window directly rather than through KWin.
  - **Note:** **Preferences** pages and the Compare and Synchronize options
    scroll in both directions when the dialog is smaller than them, so each
    dialog's minimum size fits 800 × 600 with the default font. The
    **Preferences** page list keeps the fixed width KDE Frameworks gives it.
  - **Note:** Panel placements saved before the left column existed keep their
    regions, and each panel keeps a separate size for the left column, right
    column and footer. The first-run layout reviewed in
    [#461](https://github.com/mikepadiernos/opus-fm/issues/461) is pinned by a
    test, so changing a default is deliberate.
  - **Note:** Icon-only buttons that mirror a window action, such as the new tab
    button and the panel close buttons, name its shortcut in their tooltip and
    follow shortcut changes;
    [workflow accessibility tests](../tests/workflowaccessibilitytest.cpp) cover
    them. See [icon-only controls](CAVEATS.md#icon-only-controls) for the
    limits.
  - **Note:**
    [Interaction regression tests](../tests/interactionregressiontest.cpp)
    ([#468][issue-468]) cover the reasons disabled actions give, preview
    messages, named icon-only buttons with panels open in a 420 × 600 window, a
    hidden menu bar and toolbar after a restart, and stored toolbar, menu and
    shortcut customizations that survive an older ui.rc file and a toolbar
    reset.
  - **Note:** Holding <kbd>Alt</kbd> with the open gesture shows **Properties**
    only when no other modifier is held, and an <kbd>Alt</kbd>+click in
    double-click mode still only selects.
    [Alt Properties tests](../tests/altpropertiesuitest.cpp) cover both click
    modes; window managers that take <kbd>Alt</kbd>+click aren't assessed. See
    [Alt opens Properties](CAVEATS.md#alt-opens-properties).
- **Terminal availability and lifecycle** · [#524][issue-524]
  - **Exercise:** Test a missing Konsole component, unavailable local folders
    and remote locations; hide, reopen and move the terminal while sessions
    exist.
  - **Verify:** The reported state, and that hiding the panel does not
    unexpectedly end sessions.
  - **Coverage:** [Terminal panel tests](../tests/terminalpaneltest.cpp) cover a
    missing component, remote and missing folders reported without replacing
    sessions, and the same session surviving when the panel is hidden and
    reopened or moved with the layout.
    [Terminal provider tests](../tests/terminalproviderstest.cpp) cover the
    availability checks. The session tests skip without KonsolePart, and whether
    they run in CI isn't recorded. Hiding the panel with several sessions and
    moving it through the placement setting are not assessed.
- **Theme and motion** · [#525][issue-525]
  - **Exercise:** Switch themes and icon sizes, including themes without
    symbolic variants. Change **Animations** in **Preferences › Themes › Motion
    and Accessibility** between **Follow Plasma**, **Reduced** and **Off**, and
    change Plasma's animation speed.
  - **Verify:** Transitions follow the desktop motion preference and the app's
    reduced and disabled settings, and state is not communicated by animation
    alone.
  - **Coverage:** [Motion tests](../tests/motiontest.cpp) and
    [motion effect tests](../tests/motioneffectstest.cpp) cover the setting,
    Plasma's **Instant** speed, the filter bar and messages; see
    [animations](CAVEATS.md#animations). Plasma sessions and KWin effects aren't
    assessed.
- **Locale boundaries** · [#526][issue-526]
  - **Exercise:** Use calendar and digit overrides around date boundaries,
    missing translations and mixed KDE and Plasma Opus formatting.
  - **Verify:** The documented distinction between Plasma Opus and
    KDE-controlled displays.
  - **Coverage:** [Localized date tests](../tests/localizeddatestest.cpp) cover
    Jalali dates and date groups across month and year boundaries, calendar and
    format overrides and digit sets;
    [main window tests](../tests/mainwindowtest.cpp) cover Persian dates and the
    ISO override in the Details view.
    [Translation tests](../tests/translationtest.cpp) cover language fallback.
    KDE-controlled displays such as Icons view details, KDE dialogs and
    tooltips, mixed formatting on one screen and untranslated strings are not
    assessed.
- **Startup profiling** · [#477][issue-477]
  - **Exercise:** Start with `OPUSFM_STARTUP_PROFILE` naming a file, with and
    without the settings and pages flags; name a file in a read-only folder;
    start hidden in the tray; run `tools/benchmark/startup.py` twice with the
    same options.
  - **Verify:** Each run appends one line whose marks are in order. A file that
    can't be written produces a warning, not a failure, and the app is otherwise
    unchanged. Without the variable, nothing is written. Repeated runs give
    medians close enough to compare.
  - **Coverage:** [startup profile tests](../tests/startupprofiletest.cpp) and
    [startup profiler tests](../tests/startupprofilertest.cpp) cover the marks,
    the file format, a failed write and the settings timeout. Cold runs, Plasma
    sessions and tray or service starts aren't measured; see
    [Startup profiling coverage](CAVEATS.md#startup-profiling-coverage).
- **Opening Preferences** · [#479][issue-479]
  - **Exercise:** Open Preferences with the sidebar titles beside and below the
    icons and at small and large icon sizes. Change a shared toggle, such as a
    Places section, a global shortcut or an activity association, then reopen
    Preferences without saving. Open **Translation** with a long translated
    locale name, and with a locale whose native name needs a fallback font.
  - **Verify:** **Apply** and **Defaults** match the settings shown as soon as
    the dialog opens and after its editors reload. The sidebar keeps its layout
    and selected page, and the regional format list shows each locale's native
    name; check how a name wider than the closed list is shown.
  - **Coverage:** [Preferences tests](../tests/settingsdialogtest.cpp) check
    that reloading the editors leaves **Apply** matching them and that the
    sidebar face type and icon size persist. The opening time is measured with
    `tools/benchmark/startup.py --pages`; see
    [Preferences opening time](CAVEATS.md#preferences-opening-time).
- **Faster development builds** · [#677][issue-677]
  - **Exercise:** Configure fresh Debug trees with and without
    `-DCMAKE_LINKER_TYPE=MOLD`, `-DOPUSFM_SPLIT_DEBUG_INFO=ON` and
    `-DOPUSFM_THIN_ARCHIVES=ON`; touch a source file in `src/app/`, one in
    `src/core/` and a header, and rebuild; switch an existing tree's linker; run
    `tools/benchmark/build.py` on a folder that isn't a build tree.
  - **Verify:** Every configuration builds the same targets and passes the
    suite, and a touched file rebuilds what depends on it. The script refuses to
    delete the source tree or a folder that isn't a CMake build tree. Debugging
    works with split debug information.
  - **Coverage:** Measured manually with `tools/benchmark/build.py`; the full
    suite passed with all three options. Debugging with split debug information
    and builds on Plasma hosts aren't assessed; see
    [build performance](development/build-performance.md#limits) and
    [Test relinking](CAVEATS.md#test-relinking).
- **Ranking search results** · [#480][issue-480]
  - **Exercise:** With ranking on, search for a term that matches thousands of
    names, one that matches only by content, and several terms. Include hidden
    files, names with several dots or none, accented and camel-case names, and
    paths with repeated or trailing slashes.
  - **Verify:** Results appear in the same order as before the change, ties keep
    their search order, and the window stays responsive when a large search
    finishes.
  - **Coverage:** [Ranking tests](../tests/searchrankingtest.cpp) cover the
    score tiers, base names against `QFileInfo` and ranking against per-name
    scores; the [core benchmarks](../tests/corebenchmark.cpp) check the
    5000-result case. Responsiveness on Plasma isn't assessed; see
    [core benchmarks](development/core-benchmarks.md#limits).
- **Performance checks and libmpv failures** · [#481][issue-481]
  - **Exercise:** Run `ctest` without Python 3 or `dbus-run-session`; run
    `tools/benchmark/startup.py --check` with a binary that fails to start or
    quits early; compare labels with no runs in common, or from different build
    types. Play media with mpv chosen when libmpv is missing, has the wrong
    major version or lacks a function.
  - **Verify:** Missing tools leave the startup check out rather than failing
    it. A failed run, a missing or misordered mark or a timeout fails the check,
    whatever the machine's speed. Comparisons explain why nothing matched and
    warn about mixed build types. Playback falls back to Qt Multimedia with a
    notice giving the reason, and loading isn't retried for every file.
  - **Coverage:** `opusfm-startup-check`, `opusfm-benchmark-tools` and
    [the libmpv failure tests](../tests/mpvloadfailuretest.cpp), which use a
    stand-in libmpv without its functions. A libmpv that is missing entirely or
    has another major version isn't tested; see
    [performance checks](development/performance.md#checks).
- **Hostile names and imported files** · [#473][issue-473]
  - **Exercise:** Open a terminal, Yakuake or the embedded terminal in a folder
    named `$HOME`, or with a line break or Ctrl+U in its name. Extract a
    password-protected archive with `../` entries, links or a wrong password.
    Restore a backup made by someone else, open a `.flatpakref` whose `Name` is
    `..`, and save from a sandboxed application that suggests `../name`.
  - **Verify:** Nothing runs, opens or is written outside the folder shown or
    chosen; each refusal says why; a failed extraction leaves no folder; a
    restore never brings back custom commands or locks settings.
  - **Coverage:** See the [trust boundary review](testing/security.md) for the
    tests at each boundary. **Run in Terminal** and Kwi aren't checked; see
    [Terminal folder names](CAVEATS.md#terminal-folder-names) and
    [Imported settings and profiles](CAVEATS.md#imported-settings-and-profiles).

**Sources:** [terminal panel](../src/app/terminalpanel.cpp),
[file-list minimap](../src/app/filelistminimap.cpp) and
[panel recovery](../src/app/dockextentkeeper.cpp). **Tests:**
[terminal tests](../tests/terminalpaneltest.cpp),
[band tests](../tests/minimapbandstest.cpp),
[panel extent tests](../tests/panelextenttest.cpp),
[main window tests](../tests/mainwindowtest.cpp),
[Alt Properties tests](../tests/altpropertiesuitest.cpp),
[interaction regression tests](../tests/interactionregressiontest.cpp) and
[date tests](../tests/localizeddatestest.cpp). **Caveats:**
[embedded terminal](CAVEATS.md#embedded-terminal), [themes](CAVEATS.md#themes),
[Jalali dates](CAVEATS.md#jalali-dates),
[Alt opens Properties](CAVEATS.md#alt-opens-properties) and
[translation caveats](CAVEATS.md#translation-format-overrides).

## Downloads

- **Interrupted and restarted downloads** · [#1295][issue-1295]
  - **Exercise:** Pause a queued or running download, quit while downloads run,
    resume from a partial file, and resume against a server that ignores Range
    requests.
  - **Verify:** The download continues from its partial file, starts over
    cleanly when ranges are ignored, and is restored paused after a restart.
  - **Coverage:** [Download manager tests](../tests/downloadmanagertest.cpp)
    resume a partial file through KIO's HTTP worker against a local server,
    check the Range request, restart without appending when the server ignores
    it, pause a queued download, delete partial files on removal and restore a
    running download paused. A real server across a restart is a
    [manual check][todo-downloads].
  - **Note:** KIO is asked to resume without `KIO::Resume`, which would append
    to the partial file without asking the server for the rest.
- **Expired download addresses** · [#1296][issue-1296]
  - **Exercise:** A download fails with an HTTP error, then its address is
    changed; also change it to an address of another kind, and change a
    completed download.
  - **Verify:** The failure is reported, no empty file blocks the retry, the new
    address continues the download, and incompatible or completed changes are
    refused.
  - **Coverage:** [Download manager tests](../tests/downloadmanagertest.cpp)
    cover the failure, the retry with a new address and both refusals.
- **Saved download secrets** · [#1297][issue-1297]
  - **Exercise:** Add downloads with a password in the address and with cookies
    and headers from a pasted command, then restart.
  - **Verify:** The saved list has no password, cookie or header value, and the
    add dialog shows header names only.
  - **Coverage:** [Download manager tests](../tests/downloadmanagertest.cpp)
    check the saved list and the restored download;
    [download window tests](../tests/downloadswindowtest.cpp) cover the dialog.

**Sources:** [download links](../src/core/downloadlinks.cpp),
[download manager](../src/core/downloadmanager.cpp) and
[Downloads window](../src/app/downloadswindow.cpp). **Tests:**
[link tests](../tests/downloadlinkstest.cpp),
[download manager tests](../tests/downloadmanagertest.cpp) and
[download window tests](../tests/downloadswindowtest.cpp). **Caveats:**
[downloads](CAVEATS.md#downloads).

[complete]: https://img.shields.io/badge/Complete-1a7f37?style=flat-square
[todo-queue]: TODO.md#transfer-queue-on-plasma-and-remote-destinations-499-501
[todo-editor]: TODO.md#editor-changed-on-disk-on-plasma-516
[todo-downloads]: TODO.md#downloads-on-plasma-1282-1290
[partial]: https://img.shields.io/badge/Partial-bf8700?style=flat-square
[not-covered]:
  https://img.shields.io/badge/Not%20covered-6e7781?style=flat-square
[not-assessed]:
  https://img.shields.io/badge/Not%20assessed-6e7781?style=flat-square
[issue-397]: https://github.com/mikepadiernos/opus-fm/issues/397
[issue-490]: https://github.com/mikepadiernos/opus-fm/issues/490
[issue-220]: https://github.com/mikepadiernos/opus-fm/issues/220
[issue-545]: https://github.com/mikepadiernos/opus-fm/issues/545
[issue-395]: https://github.com/mikepadiernos/opus-fm/issues/395
[issue-221]: https://github.com/mikepadiernos/opus-fm/issues/221
[issue-227]: https://github.com/mikepadiernos/opus-fm/issues/227
[issue-544]: https://github.com/mikepadiernos/opus-fm/issues/544
[issue-399]: https://github.com/mikepadiernos/opus-fm/issues/399
[issue-400]: https://github.com/mikepadiernos/opus-fm/issues/400
[issue-401]: https://github.com/mikepadiernos/opus-fm/issues/401
[issue-477]: https://github.com/mikepadiernos/opus-fm/issues/477
[issue-478]: https://github.com/mikepadiernos/opus-fm/issues/478
[issue-479]: https://github.com/mikepadiernos/opus-fm/issues/479
[issue-677]: https://github.com/mikepadiernos/opus-fm/issues/677
[issue-480]: https://github.com/mikepadiernos/opus-fm/issues/480
[issue-481]: https://github.com/mikepadiernos/opus-fm/issues/481
[issue-473]: https://github.com/mikepadiernos/opus-fm/issues/473
[issue-748]: https://github.com/mikepadiernos/opus-fm/issues/748
[issue-749]: https://github.com/mikepadiernos/opus-fm/issues/749
[issue-222]: https://github.com/mikepadiernos/opus-fm/issues/222
[issue-223]: https://github.com/mikepadiernos/opus-fm/issues/223
[issue-224]: https://github.com/mikepadiernos/opus-fm/issues/224
[issue-396]: https://github.com/mikepadiernos/opus-fm/issues/396
[issue-398]: https://github.com/mikepadiernos/opus-fm/issues/398
[issue-225]: https://github.com/mikepadiernos/opus-fm/issues/225
[issue-226]: https://github.com/mikepadiernos/opus-fm/issues/226
[issue-494]: https://github.com/mikepadiernos/opus-fm/issues/494
[issue-495]: https://github.com/mikepadiernos/opus-fm/issues/495
[issue-496]: https://github.com/mikepadiernos/opus-fm/issues/496
[issue-497]: https://github.com/mikepadiernos/opus-fm/issues/497
[issue-498]: https://github.com/mikepadiernos/opus-fm/issues/498
[issue-499]: https://github.com/mikepadiernos/opus-fm/issues/499
[issue-500]: https://github.com/mikepadiernos/opus-fm/issues/500
[issue-501]: https://github.com/mikepadiernos/opus-fm/issues/501
[issue-502]: https://github.com/mikepadiernos/opus-fm/issues/502
[issue-503]: https://github.com/mikepadiernos/opus-fm/issues/503
[issue-504]: https://github.com/mikepadiernos/opus-fm/issues/504
[issue-505]: https://github.com/mikepadiernos/opus-fm/issues/505
[issue-506]: https://github.com/mikepadiernos/opus-fm/issues/506
[issue-507]: https://github.com/mikepadiernos/opus-fm/issues/507
[issue-508]: https://github.com/mikepadiernos/opus-fm/issues/508
[issue-509]: https://github.com/mikepadiernos/opus-fm/issues/509
[issue-510]: https://github.com/mikepadiernos/opus-fm/issues/510
[issue-511]: https://github.com/mikepadiernos/opus-fm/issues/511
[issue-512]: https://github.com/mikepadiernos/opus-fm/issues/512
[issue-513]: https://github.com/mikepadiernos/opus-fm/issues/513
[issue-514]: https://github.com/mikepadiernos/opus-fm/issues/514
[issue-515]: https://github.com/mikepadiernos/opus-fm/issues/515
[issue-516]: https://github.com/mikepadiernos/opus-fm/issues/516
[issue-517]: https://github.com/mikepadiernos/opus-fm/issues/517
[issue-518]: https://github.com/mikepadiernos/opus-fm/issues/518
[issue-519]: https://github.com/mikepadiernos/opus-fm/issues/519
[issue-520]: https://github.com/mikepadiernos/opus-fm/issues/520
[issue-521]: https://github.com/mikepadiernos/opus-fm/issues/521
[issue-522]: https://github.com/mikepadiernos/opus-fm/issues/522
[issue-523]: https://github.com/mikepadiernos/opus-fm/issues/523
[issue-468]: https://github.com/mikepadiernos/opus-fm/issues/468
[issue-524]: https://github.com/mikepadiernos/opus-fm/issues/524
[issue-525]: https://github.com/mikepadiernos/opus-fm/issues/525
[issue-526]: https://github.com/mikepadiernos/opus-fm/issues/526
[issue-745]: https://github.com/mikepadiernos/opus-fm/issues/745
[issue-746]: https://github.com/mikepadiernos/opus-fm/issues/746
[issue-747]: https://github.com/mikepadiernos/opus-fm/issues/747
[issue-763]: https://github.com/mikepadiernos/opus-fm/issues/763
[issue-764]: https://github.com/mikepadiernos/opus-fm/issues/764
[issue-1119]: https://github.com/mikepadiernos/opus-fm/issues/1119
[issue-1120]: https://github.com/mikepadiernos/opus-fm/issues/1120
[issue-1121]: https://github.com/mikepadiernos/opus-fm/issues/1121
[issue-1122]: https://github.com/mikepadiernos/opus-fm/issues/1122
[issue-1138]: https://github.com/mikepadiernos/opus-fm/issues/1138
[issue-1139]: https://github.com/mikepadiernos/opus-fm/issues/1139
[issue-1140]: https://github.com/mikepadiernos/opus-fm/issues/1140
[issue-1141]: https://github.com/mikepadiernos/opus-fm/issues/1141
[issue-1295]: https://github.com/mikepadiernos/opus-fm/issues/1295
[issue-1296]: https://github.com/mikepadiernos/opus-fm/issues/1296
[issue-1297]: https://github.com/mikepadiernos/opus-fm/issues/1297
