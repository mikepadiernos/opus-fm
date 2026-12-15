# M32.01 Inspiration principles comparison

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Acceptance index](https://img.shields.io/badge/acceptance-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Inspirations guide](https://img.shields.io/badge/philosophy-inspirations-3daee9?style=flat-square)](../philosophy/inspirations.md)
[![Issue #809](https://img.shields.io/badge/issue-%23809-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/809)
![M32.01 Review and acceptance](https://img.shields.io/badge/M32.01-Review%20and%20acceptance-8957e5?style=flat-square)
![Draft](https://img.shields.io/badge/Draft-6e7781?style=flat-square)

This document compares the workflows Plasma Opus supports today with the
principles behind its [inspirations](../philosophy/inspirations.md). It
prioritizes the gaps and routes each one to an M32 subsection or an existing
issue. It covers [#809][issue-809] of the
[review and acceptance plan](../refinements/00-review-and-acceptance.md).

> [!NOTE]
> **Status:** draft for review. Findings reflect the `feature/M32-refinements`
> checkout on 2026-11-30. They are review findings, not acceptance results;
> [#810][issue-810] records those.

## Contents

- [Method](#method)
- [Principles](#principles)
  - [Discoverability](#discoverability)
  - [Keyboard reach](#keyboard-reach)
  - [Dual-pane efficiency](#dual-pane-efficiency)
  - [Operation feedback](#operation-feedback)
  - [Transparency of remote and cloud state](#transparency-of-remote-and-cloud-state)
  - [Safety of destructive operations](#safety-of-destructive-operations)
  - [Customization without clutter](#customization-without-clutter)
  - [KDE integration](#kde-integration)
  - [Content at a glance](#content-at-a-glance)
- [Prioritized gaps](#prioritized-gaps)
- [Deliberately not adopted](#deliberately-not-adopted)

## Method

**Parity is not a goal.** Plasma Opus complements Dolphin rather than
replacing or masking it, and adapts its inspirations to KDE facilities; see
the [scope](../philosophy/scope.md). This review therefore compares by
principle, not by feature checklist. A missing feature counts as a gap only
when its absence weakens a principle that Plasma Opus already holds.

**Sources:**

- Principles and inspirations come from the
  [inspirations guide](../philosophy/inspirations.md), the
  [scope](../philosophy/scope.md) and the
  [interface design](../philosophy/designs.md).
- [Parity notes](../parity/ui.md) describe a reviewed Max checkout. They are
  upstream references, not current Plasma Opus behaviour.
- Current behaviour comes from `src/`, `src/core/opusfilemanager.kcfg`,
  `tests/` and the checked items and Plasma-native decisions in the
  [roadmap](../ROADMAP.md).

**Verified** means that the action label, default shortcut, setting key and
default, or code path was confirmed in the source file named in the table.
Test coverage is claimed only where a named test exists. No behaviour was
exercised in a Plasma session; several cited features still have
[pending Plasma checks](../TODO.md). Statements about upstream applications go
no further than the inspirations guide and parity notes, and other claims are
marked as inferences.

**Priority and effort:**

| Level | Meaning                                                                                                           |
| ----- | ----------------------------------------------------------------------------------------------------------------- |
| P1    | Affects a frequent workflow, or risks a misdirected operation, data loss or misleading state. Resolve within M32. |
| P2    | Friction or poor discovery in a frequent but recoverable workflow. Resolve within M32 where capacity allows.      |
| P3    | Convenience or less frequent workflows. Schedule after P1 and P2.                                                 |
| S     | One action, label, setting or explanation inside an existing component.                                           |
| M     | Several components or a new section of an existing dialog, with tests.                                            |
| L     | A new panel, model or cross-cutting change, with tests.                                                           |

Effort estimates are inferences from the code read for this review, not
measurements.

## Principles

Each table lists facets of one principle. The **Plasma Opus today** column
names the action, setting or file that was verified. A dash means that no gap
was found.

### Discoverability

Users can find what Plasma Opus can do from where they are, without
mandatory onboarding.

| Facet                       | Inspirations (how)                                                          | Plasma Opus today (verified)                                                                                                                                                                     | Gap                                                                                                          | KDE-consistent adaptation                                                                                                                                                                                                    |
| --------------------------- | --------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Finding actions by name     | Lektra: command palette                                                     | **Help › Command Palette…** (<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>I</kbd>) on `KCommandBar` ([#761][issue-761]); test `commandPaletteRunsListedActionsInTheActivePane`                            | —                                                                                                            | Keep `KCommandBar`, as in Dolphin and Kate.                                                                                                                                                                                  |
| Discovering shortcuts       | which-key.nvim: hints while a sequence is pending; Directory Opus: key list | **Help › Shortcut Hints** ([#234][issue-234]; `ShortcutHintDelay` 500 ms) and **Help › Keyboard Map…** ([#232][issue-232]); `tests/shortcuthintstest.cpp`                                        | —                                                                                                            | The hint pane never takes focus, as the guide requires.                                                                                                                                                                      |
| Contextual help             | Directory Opus: its manual informs contextual help                          | KDE's standard **Help** menu through `setupGUI()`. `CMakeLists.txt` does not use `KF6DocTools`, so no handbook is built, and `src/` has no `setWhatsThis()` calls                                | No help from the current window, page or dialog; what the **Help** menu's handbook entry opens is unverified | KDE help facilities that open local documentation and explain missing help ([#541][issue-541], [#467][issue-467]); per-setting help ([#227][issue-227])                                                                      |
| Menu structure              | Directory Opus: depth organized so that it stays findable                   | File menu in `src/app/opus-file-managerui.rc`: 53 top-level actions and the **Password Protection** submenu, split by only 3 separators                                                          | Long, weakly grouped File menu                                                                               | Regroup in the KXmlGui `ui.rc` with separators and submenus, keeping action names and customized menus. Done in M32.02 ([#458][issue-458]): **File** has 19 entries in 6 groups, and utilities moved to a new **Tools** menu |
| Filter visibility           | Directory Opus: its manual informs filter visibility                        | **Edit › Filter…** (<kbd>Ctrl</kbd>+<kbd>F</kbd>) and **Clear Filter**; the filter bar offers a Files, Folders, or Files and Folders scope                                                       | Whether the pane shows visible and hidden counts was not verified                                            | Show the active filter, its scope and counts in the affected pane ([#543][issue-543])                                                                                                                                        |
| Explaining disabled actions | —                                                                           | **Move to Trash** is enabled only when `props.isLocal()` (`src/app/mainwindow.cpp`); on remote locations its tooltip now reads "Remote locations have no trash. Use Delete Permanently instead." | Other disabled actions give no reason                                                                        | Tooltip or status text that explains why; the trash tooltip is a partial fix ([#465][issue-465])                                                                                                                             |

### Keyboard reach

Every frequent action and every interface region can be reached from the
keyboard with configurable bindings, without capturing text or terminal input.

| Facet                      | Inspirations (how)                                   | Plasma Opus today (verified)                                                                                                                                     | Gap                                                                                                      | KDE-consistent adaptation                                                                                                           |
| -------------------------- | ---------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------- |
| Switching panes            | Krusader, Directory Opus: two panes as one workspace | **Switch Pane** on <kbd>Tab</kbd> (`TabSwitchesPanes`, default true), **Focus First Pane** and **Focus Second Pane**                                             | —                                                                                                        | —                                                                                                                                   |
| Reaching every region      | Directory Opus: layout and shortcut depth            | Only four `focus_*` actions in `src/app/mainwindow.cpp`: first pane, second pane, preview panel and terminal                                                     | No focus actions for Places, Folders, Information, search or tag panels; the design requires all regions | One KXmlGui action per region, bindable in `KShortcutsDialog` ([#463][issue-463], with the five-region layout of [#583][issue-583]) |
| Keyboard-first browsing    | Yazi: modal navigation, counts and previews          | **View › Yazi Mode**, presets in **Preferences › Yazi Mode › Keyboard**, and **View › Vim-Style Navigation** (`VimNavigation`, default false; [#228][issue-228]) | — (caveats tracked in [#723][issue-723] and [#771][issue-771])                                           | —                                                                                                                                   |
| Activating without a mouse | Lektra: link hints                                   | **Go › Keyboard Hints** (<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>J</kbd>; [#762][issue-762]); test `keyboardHintsLabelAndActivateTargets`                          | —                                                                                                        | —                                                                                                                                   |
| Portable keymaps           | Directory Opus: shortcut settings                    | Keymap import and export with conflict preview ([#237][issue-237])                                                                                               | —                                                                                                        | —                                                                                                                                   |
| Copying path components    | Yazi: copy path, parent, filename or basename        | **Copy Path** copies the full paths of the selection or the current folder (`src/app/mainwindow.cpp`:3443)                                                       | No parent, filename or basename variants                                                                 | Extra clipboard actions that distinguish local paths from remote URLs, as the [interface design](../philosophy/designs.md) proposes |

### Dual-pane efficiency

Two panes work as source and destination with little ceremony, and the user
always knows which is which.

| Facet                       | Inspirations (how)                                                                     | Plasma Opus today (verified)                                                                                                                                         | Gap                                                                       | KDE-consistent adaptation                                                                                                                                     |
| --------------------------- | -------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Pane-to-pane operations     | Krusader, Directory Opus: function-key copy and move; Max: same                        | **Copy to Other Pane** (<kbd>F5</kbd>) and **Move to Other Pane** (<kbd>F6</kbd>) run through KIO at once, with no destination prompt; test `copyToOtherPaneUsesKio` | Neither the source nor the destination is named before the operation runs | Name the target folder in the action's tooltip or status text, using text rather than colour alone; keep KIO semantics ([#542][issue-542], [#460][issue-460]) |
| Which pane is active        | Max: the status bar shows "Destination: <other pane>" in single layout (upstream only) | **View › Dim Inactive Pane** (`DimInactivePane`, default false; `InactivePaneOpacity` 65); test `inactivePaneDimmingFollowsFocusAndPersists`                         | Dimming is off by default and relies on opacity alone                     | An accessible text indication of the active pane and destination ([#542][issue-542])                                                                          |
| Comparing and synchronizing | Krusader: folder comparison and synchronization preview                                | **Compare Pane Folders** and **Compare and Synchronize Folders…** with per-item preview ([#150][issue-150])                                                          | —                                                                         | —                                                                                                                                                             |
| Linked navigation           | Orcinus (source unverified): linked panes                                              | **View › Link Pane Navigation**                                                                                                                                      | — (caveat tracked in [#322][issue-322])                                   | —                                                                                                                                                             |
| Changing the layout         | Directory Opus: layout customization                                                   | **Dual Pane** (<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>L</kbd>), **Stacked Panes** and **Swap Panes**; the second pane can move to a tab or a window                   | A pane or panel can become too small to use                               | Easy recovery while preserving saved layouts ([#484][issue-484])                                                                                              |

### Operation feedback

Long or batch operations report what is running, what finished and what
failed, without duplicating Plasma's job notifications.

| Facet                 | Inspirations (how)                                                   | Plasma Opus today (verified)                                                                                                                                                                                      | Gap                                                                                        | KDE-consistent adaptation                                                                                                    |
| --------------------- | -------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| Queued transfers      | Krusader: queued copy and move                                       | **Tools › Transfer Queue…** ([#163][issue-163]) with **Pause**, **Resume**, **Cancel Transfer** and **Clear Finished**; `tests/transferqueuetest.cpp`, `tests/transferqueuedialogtest.cpp`                        | Paste and drag and drop are not queued, and the queue is held in memory only               | Tracked as a caveat in [#375][issue-375]                                                                                     |
| History of operations | Yazi: task manager; Luciole: operations panel with retry and reports | **Tools › Operations…** ([#744][issue-744]) with **Cancel Operation**, **Details…**, **Copy Report**, **Retry Failed** and **Clear Finished**; `tests/operationhistorytest.cpp`, `tests/operationsdialogtest.cpp` | Skips inside a folder retry the whole folder, and the history is kept for the session only | Tracked as a caveat in [#853][issue-853]                                                                                     |
| Partial results       | Luciole: partial totals marked as such                               | Recursive folder sizes; batch operations report through KIO                                                                                                                                                       | Partial sizes look final; skipped items and failures in batches are hard to follow         | Mark partial sizes with ≥ and a tooltip ([#743][issue-743]); explain partial completion and cancellation ([#488][issue-488]) |
| Undo and redo         | Luciole: redo                                                        | **Edit › Undo** through `KStandardAction::undo` and `FileUndoManager` ([#48][issue-48]); KIO 6.17's redo was evaluated and isn't offered ([#747][issue-747]); `tests/undoredotest.cpp`                            | Undo only, because KIO's redo doesn't check that the affected items are unchanged          | Tracked as a caveat in [#856][issue-856]                                                                                     |

### Transparency of remote and cloud state

Users can tell whether content is local, mounted, synchronized or pending,
and settings for remote locations apply wherever content is remote.

| Facet                     | Inspirations (how)                                                           | Plasma Opus today (verified)                                                                                                                                                                                                                                               | Gap                                                                                                                                                                                                       | KDE-consistent adaptation                                                                        |
| ------------------------- | ---------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------ |
| Cloud activity            | SDrive, DucksDrive: connection state, quota, pending uploads and speed       | **Tools › Cloud Activity…** ([#719][issue-719]) lists connections (**Type**, **Status**, **Space**, **Waiting to Upload**), transfers (**Speed**, **Time Remaining**), recent errors and rclone limits; `tests/cloudactivitytest.cpp`, `tests/cloudactivitydialogtest.cpp` | —                                                                                                                                                                                                         | —                                                                                                |
| Two-way sync              | Syncative: per-file conflict choices that never overwrite both-sides changes | **Tools › Cloud Sync…** ([#718][issue-718])                                                                                                                                                                                                                                | —                                                                                                                                                                                                         | —                                                                                                |
| Remote storage as folders | RaiDrive: remote storage mounted as drives; Krusader: MountMan               | Remote drives ([#702][issue-702]) and **Tools › Mount Manager…** ([#703][issue-703], [Plasma check pending](../TODO.md#mount-manager-on-plasma-703))                                                                                                                       | —                                                                                                                                                                                                         | —                                                                                                |
| Remote settings on mounts | Luciole: treats network FUSE mounts as remote for thumbnails                 | Previews (`src/app/folderview.cpp`:1403) and automatic folder sizes (`folderview.cpp`:2021) decide by `QUrl::isLocalFile()`. `src/core/mounttable.cpp`:117–128 already classifies `fuse.sshfs`, `fuse.rclone` and similar types as network mounts                          | Folders on sshfs and rclone mounts, including Plasma Opus's own remote drives, are treated as local, so **Show remote previews** (`ShowRemotePreviews`, default false) and `AutomaticRemote` do not apply | Reuse the mount table's classification and explain it next to those settings ([#748][issue-748]) |
| Nextcloud sync state      | Nextcloud desktop client                                                     | **Go › Nextcloud** menu (`src/app/nextcloudmenu.cpp`) shows each sync folder's availability and status from the desktop client's socket ([#592][issue-592]); `tests/nextclouddesktopmenutest.cpp`                                                                          | No per-item sync emblems in listings: nothing in `src/` uses `KOverlayIconPlugin`. That Dolphin shows these emblems through the client's plugin is an inference                                           | Load KDE overlay icon plugins in the listing; never start a second sync engine. Out of M32 scope |

### Safety of destructive operations

Destructive operations are clearly separated, confirmed according to KDE
policy, previewed where they affect many items, and undoable where KIO allows.

| Facet                        | Inspirations (how)                                           | Plasma Opus today (verified)                                                                                                                                                                                                                                                            | Gap                                                                                                                  | KDE-consistent adaptation                                                                       |
| ---------------------------- | ------------------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------- |
| Confirmation policy          | Dolphin: shared KDE confirmations                            | **Move to Trash** and **Delete Permanently** run `KIO::DeleteOrTrashJob` with `DefaultConfirmation` (`src/app/fileoperations.cpp`:206, 216), with the **Confirmations** preferences shared with Dolphin ([#59][issue-59])                                                               | Plasma Opus's own destructive prompts have not been reviewed as a set for naming items, destination and consequences | Review them against KDE policy with a safe default and no redundant prompts ([#487][issue-487]) |
| Separating trash from delete | Dolphin: trash by default, delete on a modifier              | **Move to Trash** on <kbd>F8</kbd> or <kbd>Delete</kbd>; **Delete Permanently** on <kbd>Shift</kbd>+<kbd>Delete</kbd>. In the File menu both follow **Create Symbolic Link** with no separator                                                                                          | Destructive entries are not set apart in the menu                                                                    | Group them behind a separator ([#458][issue-458])                                               |
| Unavailable trash            | —                                                            | **Move to Trash** is disabled on non-local locations (`src/app/mainwindow.cpp`), while **Delete Permanently** stays enabled. The disabled action's tooltip explains why (M32.01)                                                                                                        | Fixed for the tooltip; the menu still gives no other hint                                                            | Done for **Move to Trash** ([#465][issue-465], partial)                                         |
| Previews before applying     | Krusader: synchronization preview; Max: batch rename preview | Folder synchronization preview ([#150][issue-150]) and **Batch Rename…** (<kbd>Shift</kbd>+<kbd>F2</kbd>) preview ([#153][issue-153])                                                                                                                                                   | —                                                                                                                    | —                                                                                               |
| Space before extraction      | Luciole: archive checks                                      | **Extract to Other Pane** and protected extraction estimate the space needed from the archive's recorded sizes, including KIO's temporary tar copy, and ask before extracting when it may not fit ([#745][issue-745]); `tests/extractionspacetest.cpp`, `tests/archivebrowsingtest.cpp` | Only an estimate; large compressed tar archives and archives without sizes give a lower bound                        | Tracked as a caveat in [#854][issue-854]                                                        |
| Continuing after deletion    | Luciole: select the next item after deleting                 | —                                                                                                                                                                                                                                                                                       | Keyboard work loses its place after items leave the listing                                                          | Select the next or previous item in the originating pane only ([#738][issue-738])               |

### Customization without clutter

Power users can reshape the interface, while defaults stay calm and every
change can be found and reverted.

| Facet                | Inspirations (how)                                            | Plasma Opus today (verified)                                                                                                                                                                                                                                           | Gap                                                                                                    | KDE-consistent adaptation                                                                                                                                                       |
| -------------------- | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Toolbars             | Directory Opus: its manual informs discoverable customization | **Settings › Customize Main Toolbar** in place ([#181][issue-181], [#182][issue-182]) and **Settings › Configure Toolbars…** (`KEditToolBar`). **Restore Default Toolbars…** in Preferences resets every toolbar after confirmation (`src/app/settingsdialog.cpp`:765) | No per-toolbar revert or reset; actions added by updates are hard to find; keyboard editing is limited | Per-toolbar revert ([#540][issue-540]), a searchable action reference ([#539][issue-539]), keyboard-accessible editing ([#493][issue-493]) and custom items ([#492][issue-492]) |
| Context menus        | MiXplorer: reorderable menus                                  | **Preferences › Context Menu › Actions** shows and hides actions (`HiddenContextActions`; [#66][issue-66]); a **Service Menus** tab ([#67][issue-67])                                                                                                                  | No reordering or reset                                                                                 | Reorder and reset Plasma Opus actions only, keeping KDE service-menu order separate ([#673][issue-673])                                                                         |
| Settings breadth     | Orcinus (source unverified): grouped settings                 | Preferences has 15 tabs under **Tools** and 11 under **KDE Plasma**; no settings search                                                                                                                                                                                | Settings are hard to find by name                                                                      | Search by name and description ([#220][issue-220]), quick access to pages ([#544][issue-544]) and consistent grouping ([#221][issue-221])                                       |
| Optional power modes | Yazi, Vim: modal keys; Directory Opus: depth                  | **View › Yazi Mode**, **View › Vim-Style Navigation** and **View › Dim Inactive Pane** are off by default                                                                                                                                                              | —                                                                                                      | —                                                                                                                                                                               |
| Contextual layouts   | TagSpaces: workspaces                                         | Workspaces save pane, toolbar and panel layouts and scope search (M15); a status-bar workspace button                                                                                                                                                                  | —                                                                                                      | Workspaces stay an interface scope, not a security boundary                                                                                                                     |

### KDE integration

Plasma Opus uses KDE facilities wherever one exists and fits into Plasma
alongside Dolphin.

| Facet                | Inspirations (how)                           | Plasma Opus today (verified)                                                                                                                                                                                                                                    | Gap                                        | KDE-consistent adaptation                      |
| -------------------- | -------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------ | ---------------------------------------------- |
| Shared components    | Dolphin: the KDE desktop model               | The roadmap's Plasma-native decisions: KIO and `FileUndoManager`, `KFilePlacesView` and Solid, `KFileItemActions`, `KPropertiesDialog` (**Properties**, <kbd>Alt</kbd>+<kbd>Return</kbd>), KConfig, `KEditToolBar`, `KShortcutsDialog` and `QIcon::fromTheme()` | —                                          | —                                              |
| Plasma surfaces      | Strata: opt-in system file chooser           | KRunner plugin (`src/runner/`), file chooser portal (`src/portal/`; [#286][issue-286]) and KWin integration (`src/kwin/`)                                                                                                                                       | Not exercised together in a Plasma session | Validate them together under [#808][issue-808] |
| Accounts and secrets | RaiDrive, MiXplorer: accounts and encryption | KDE accounts, KWallet, Plasma Vault and KIO workers rather than separate implementations, per the inspirations guide                                                                                                                                            | —                                          | —                                              |
| Help                 | Dolphin: KDE handbook (inference)            | No handbook build; see [Discoverability](#discoverability)                                                                                                                                                                                                      | See [Discoverability](#discoverability)    | [#541][issue-541]                              |

### Content at a glance

Users can judge a file's content without opening another application, and
know when what they see is incomplete.

| Facet                   | Inspirations (how)                                         | Plasma Opus today (verified)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    | Gap                                                                                                                                                                                                                                                                                        | KDE-consistent adaptation                                            |
| ----------------------- | ---------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------- |
| Previews                | Yazi: previews beside the listing; Directory Opus: viewers | **View › Preview Panel** (<kbd>F3</kbd>) and **Open Gallery** (<kbd>Space</kbd>)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                | —                                                                                                                                                                                                                                                                                          | —                                                                    |
| Comparing content       | Lektra: synchronized views and page options                | **Compare** in the gallery (<kbd>C</kbd>) and **Tools › Compare › Compare Images** show two images side by side with linked zoom, pan and rotation ([#763][issue-763]); the preview panel's **Open in Viewer** opens a document in Okular or Lektra at the previewed page, and **Tools › Compare › Compare Documents** opens two in Lektra side by side ([#764][issue-764]); [comparison tests](../../tests/imagecomparisontest.cpp), [gallery comparison tests](../../tests/gallerycomparisonuitest.cpp), [viewer tests](../../tests/documentviewerstest.cpp) and [viewer launch tests](../../tests/documentviewersuitest.cpp) | Linked views match relative positions rather than pixels, and there is no difference view. Tracked as a caveat in [#857][issue-857]. Viewers open local documents only, the page comes from Okular's part only and there is no viewer preference. Tracked as a caveat in [#858][issue-858] | Implemented; Lektra is launched only as a separate application       |
| Compressed single files | Luciole: archive checks                                    | Single compressed files such as `dump.sql.gz` open as a read-only folder holding the decompressed file, and **Extract to Other Pane** and **Test Integrity** handle them ([compressed file tests](../../tests/compressedfiletest.cpp))                                                                                                                                                                                                                                                                                                                                                                                          | The decompressed size is unknown until extraction, and `.Z`, `.lzma` and `.br` files aren't supported. Tracked as a caveat in [#855][issue-855]                                                                                                                                            | A read-only KIO worker using zlib and libarchive ([#746][issue-746]) |
| Thumbnail cost          | Luciole: thumbnail policy                                  | Thumbnails use the cache shared with Dolphin and other applications                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             | The cache size is not shown and cannot be cleared from Plasma Opus                                                                                                                                                                                                                         | Show and clear it after confirmation ([#749][issue-749])             |
| Ordering hidden items   | Luciole: hidden items last                                 | —                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               | Hidden items mix with visible ones                                                                                                                                                                                                                                                         | An optional sort setting ([#739][issue-739])                         |

## Prioritized gaps

Rows are ordered by priority, then by frequency of the affected workflow.
Effort uses the scale in [Method](#method).

| ID  | Gap                                                                                                   | Principle            | Priority | Rationale                                                                                               | Effort | Routing                                                                                                  |
| --- | ----------------------------------------------------------------------------------------------------- | -------------------- | -------- | ------------------------------------------------------------------------------------------------------- | ------ | -------------------------------------------------------------------------------------------------------- |
| G01 | Source and destination are not named before <kbd>F5</kbd> or <kbd>F6</kbd> runs                       | Dual-pane efficiency | P1       | The most frequent dual-pane operation runs at once; a wrong active pane sends files to the wrong folder | M      | M32.04 [#542][issue-542]; toolbars in M32.02 [#460][issue-460]                                           |
| G02 | Disabled trash on remote locations is unexplained, and the destructive menu entries are not set apart | Safety               | P1       | Leaves **Delete Permanently** as the visible option without saying why                                  | S      | M32.04 [#465][issue-465]; menu grouping in M32.02 [#458][issue-458]                                      |
| G03 | Plasma Opus's own destructive prompts are not reviewed as a set                                       | Safety               | P1       | Prompts must name items, destination and consequences under KDE policy                                  | M      | M32.04 [#487][issue-487]                                                                                 |
| G04 | Network FUSE mounts are treated as local for previews and folder sizes                                | Remote transparency  | P1       | Plasma Opus's own remote drives can trigger slow remote reads that the defaults are meant to avoid      | M      | M32.05 [#748][issue-748]                                                                                 |
| G05 | Long, weakly grouped File menu                                                                        | Discoverability      | P1       | Every menu-driven workflow passes through it                                                            | M      | M32.02 [#458][issue-458]                                                                                 |
| G06 | No single view of running and finished operations; partial results look complete                      | Operation feedback   | P1       | Failures and skipped items can go unnoticed in batch work                                               | L      | M32.04 [#744][issue-744], [#488][issue-488], [#743][issue-743]; queue scope stays with [#375][issue-375] |
| G07 | No settings search                                                                                    | Discoverability      | P2       | 26 Preferences tabs make settings hard to find; recoverable but frequent                                | M      | M32.05 [#220][issue-220], [#544][issue-544]                                                              |
| G08 | No contextual help from windows, pages or dialogs                                                     | Discoverability      | P2       | Directory Opus-depth features need help in place; no handbook is built                                  | M      | M32.04 [#541][issue-541], [#467][issue-467]; M32.05 [#227][issue-227]                                    |
| G09 | No focus actions for side panels                                                                      | Keyboard reach       | P2       | The design requires every region to be reachable by a configurable binding                              | M      | M32.04 [#463][issue-463]; M32.03 [#583][issue-583]                                                       |
| G10 | Toolbar edits cannot be reverted per toolbar; actions are hard to find and edit by keyboard           | Customization        | P2       | The only reset discards every toolbar                                                                   | M      | M32.03 [#540][issue-540], [#539][issue-539]; M32.04 [#493][issue-493]                                    |
| G11 | No context-menu reordering or reset                                                                   | Customization        | P2       | Hiding is the only control over a long context menu                                                     | M      | M32.02 [#673][issue-673]                                                                                 |
| G12 | Filter scope and counts not shown in the pane (unverified)                                            | Discoverability      | P2       | An unnoticed filter makes files look missing                                                            | S      | M32.04 [#543][issue-543]                                                                                 |
| G13 | Selection lost after deleting or moving items                                                         | Safety               | P2       | Breaks keyboard flow in frequent clean-up work                                                          | S      | M32.04 [#738][issue-738]                                                                                 |
| G14 | No space estimate before extraction                                                                   | Safety               | P2       | A failed extraction can fill a disk partway                                                             | M      | M32.04 [#745][issue-745]                                                                                 |
| G15 | Splitter and panel recovery                                                                           | Dual-pane efficiency | P2       | A collapsed pane or panel is hard to restore                                                            | M      | M32.03 [#484][issue-484]                                                                                 |
| G16 | Hidden items cannot be sorted last                                                                    | Content at a glance  | P3       | Convenience for users who show hidden files                                                             | S      | M32.04 [#739][issue-739]                                                                                 |
| G17 | No **Move into New Folder…** on drop                                                                  | Dual-pane efficiency | P3       | Saves a step when organizing                                                                            | M      | M32.04 [#740][issue-740]                                                                                 |
| G18 | No <kbd>Alt</kbd>+open for **Properties**                                                             | Keyboard reach       | P3       | **Properties** is already on <kbd>Alt</kbd>+<kbd>Return</kbd>                                           | S      | M32.04 [#741][issue-741]                                                                                 |
| G19 | Tabs cannot be dragged into a new window                                                              | Customization        | P3       | The second pane can already move to a window                                                            | M      | M32.04 [#742][issue-742]                                                                                 |
| G20 | No redo                                                                                               | Operation feedback   | P3       | KIO has redo since 6.17, but it isn't safe to offer; see [#747][issue-747]                              | L      | M32.04 [#747][issue-747]                                                                                 |
| G21 | Gallery image comparison has no difference view; external viewers open local documents only           | Content at a glance  | P3       | Specialist workflows                                                                                    | M      | M32.04 [#763][issue-763], [#764][issue-764]                                                              |
| G22 | Single compressed files cannot be browsed                                                             | Content at a glance  | P3       | Less frequent file types                                                                                | M      | M32.04 [#746][issue-746]                                                                                 |
| G23 | Thumbnail cache size not shown                                                                        | Content at a glance  | P3       | Disk use is shared with Dolphin and rebuilt on demand                                                   | S      | M32.05 [#749][issue-749]                                                                                 |
| G24 | No per-item Nextcloud sync emblems in listings                                                        | Remote transparency  | —        | Needs overlay-plugin support, a new feature                                                             | M      | Out of M32 scope: follow-up to M29 [#592][issue-592]; needs a new issue                                  |
| G25 | No copy actions for path components                                                                   | Keyboard reach       | —        | Proposed in the interface design but not on the roadmap                                                 | S      | Out of M32 scope: no issue                                                                               |

> [!NOTE]
> Workload measurements for the remote and preview gaps belong to
> [#807][issue-807], and Plasma-session validation of integrations to
> [#808][issue-808]. This document only prioritizes the gaps.

## Deliberately not adopted

These conflict with KDE conventions or the project's philosophy. They are
decisions, not gaps.

| From             | Not adopted                                                                          | Reason                                                                                                                                                                        |
| ---------------- | ------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Max File Manager | Electron architecture, custom title bar and window buttons, and a bundled icon theme | Plasma Opus is a native KDE application; the roadmap's Plasma-native decisions defer to Plasma styles, KWin decorations and `QIcon::fromTheme()`                              |
| Max File Manager | Type-ahead that swallows single-character bindings                                   | Recorded as a quirk not to copy in the [UI parity notes](../parity/ui.md)                                                                                                     |
| Directory Opus   | Feature-by-feature parity, and replacing the system file manager                     | The [inspirations guide](../philosophy/inspirations.md#directory-opus--power-user-benchmark) adapts its workflows instead; Plasma Opus complements Dolphin without masking it |
| MiXplorer        | Its mobile interface, and its own encryption, servers and cloud providers            | Plasma Vault, KIO workers, Ark and KDE's credential storage provide these on Plasma                                                                                           |
| Yazi             | Embedding Yazi or its plugins                                                        | Yazi mode reuses Plasma Opus's KDE file operations and assumes no plugin compatibility                                                                                        |
| Luciole          | Its self-drawn interface and its code                                                | Plasma Opus builds on Qt Widgets and KDE Frameworks and adapts only ideas                                                                                                     |
| Lektra           | Embedding Lektra or MuPDF code                                                       | They are AGPL-licensed and Plasma Opus is GPL-3.0; Lektra is launched only as a separate, optional application                                                                |
| RaiDrive         | A separate provider and credential list                                              | Accounts and credentials stay with KDE's facilities                                                                                                                           |
| Syncative        | Syncing folders owned by the Nextcloud desktop client                                | Plasma Opus never starts a second sync engine on those folders ([#592][issue-592])                                                                                            |
| which-key.nvim   | A hint popup that takes focus                                                        | Hints must not intercept typing or change focus                                                                                                                               |
| TagSpaces        | Workspaces as a security boundary                                                    | Workspaces organize the interface and search scope only                                                                                                                       |
| Any              | Silently changing saved layouts, settings or shortcuts to adopt a new default        | M32 applies revised defaults only to new configurations or after a confirmed reset ([#461][issue-461], [#583][issue-583])                                                     |

[issue-48]: https://github.com/mikepadiernos/plasma-opus/issues/48
[issue-59]: https://github.com/mikepadiernos/plasma-opus/issues/59
[issue-66]: https://github.com/mikepadiernos/plasma-opus/issues/66
[issue-67]: https://github.com/mikepadiernos/plasma-opus/issues/67
[issue-150]: https://github.com/mikepadiernos/plasma-opus/issues/150
[issue-153]: https://github.com/mikepadiernos/plasma-opus/issues/153
[issue-163]: https://github.com/mikepadiernos/plasma-opus/issues/163
[issue-181]: https://github.com/mikepadiernos/plasma-opus/issues/181
[issue-182]: https://github.com/mikepadiernos/plasma-opus/issues/182
[issue-220]: https://github.com/mikepadiernos/plasma-opus/issues/220
[issue-221]: https://github.com/mikepadiernos/plasma-opus/issues/221
[issue-227]: https://github.com/mikepadiernos/plasma-opus/issues/227
[issue-228]: https://github.com/mikepadiernos/plasma-opus/issues/228
[issue-232]: https://github.com/mikepadiernos/plasma-opus/issues/232
[issue-234]: https://github.com/mikepadiernos/plasma-opus/issues/234
[issue-237]: https://github.com/mikepadiernos/plasma-opus/issues/237
[issue-286]: https://github.com/mikepadiernos/plasma-opus/issues/286
[issue-322]: https://github.com/mikepadiernos/plasma-opus/issues/322
[issue-375]: https://github.com/mikepadiernos/plasma-opus/issues/375
[issue-458]: https://github.com/mikepadiernos/plasma-opus/issues/458
[issue-460]: https://github.com/mikepadiernos/plasma-opus/issues/460
[issue-461]: https://github.com/mikepadiernos/plasma-opus/issues/461
[issue-463]: https://github.com/mikepadiernos/plasma-opus/issues/463
[issue-465]: https://github.com/mikepadiernos/plasma-opus/issues/465
[issue-467]: https://github.com/mikepadiernos/plasma-opus/issues/467
[issue-484]: https://github.com/mikepadiernos/plasma-opus/issues/484
[issue-487]: https://github.com/mikepadiernos/plasma-opus/issues/487
[issue-488]: https://github.com/mikepadiernos/plasma-opus/issues/488
[issue-492]: https://github.com/mikepadiernos/plasma-opus/issues/492
[issue-493]: https://github.com/mikepadiernos/plasma-opus/issues/493
[issue-539]: https://github.com/mikepadiernos/plasma-opus/issues/539
[issue-540]: https://github.com/mikepadiernos/plasma-opus/issues/540
[issue-541]: https://github.com/mikepadiernos/plasma-opus/issues/541
[issue-542]: https://github.com/mikepadiernos/plasma-opus/issues/542
[issue-543]: https://github.com/mikepadiernos/plasma-opus/issues/543
[issue-544]: https://github.com/mikepadiernos/plasma-opus/issues/544
[issue-583]: https://github.com/mikepadiernos/plasma-opus/issues/583
[issue-592]: https://github.com/mikepadiernos/plasma-opus/issues/592
[issue-673]: https://github.com/mikepadiernos/plasma-opus/issues/673
[issue-702]: https://github.com/mikepadiernos/plasma-opus/issues/702
[issue-703]: https://github.com/mikepadiernos/plasma-opus/issues/703
[issue-718]: https://github.com/mikepadiernos/plasma-opus/issues/718
[issue-719]: https://github.com/mikepadiernos/plasma-opus/issues/719
[issue-723]: https://github.com/mikepadiernos/plasma-opus/issues/723
[issue-738]: https://github.com/mikepadiernos/plasma-opus/issues/738
[issue-739]: https://github.com/mikepadiernos/plasma-opus/issues/739
[issue-740]: https://github.com/mikepadiernos/plasma-opus/issues/740
[issue-741]: https://github.com/mikepadiernos/plasma-opus/issues/741
[issue-742]: https://github.com/mikepadiernos/plasma-opus/issues/742
[issue-743]: https://github.com/mikepadiernos/plasma-opus/issues/743
[issue-744]: https://github.com/mikepadiernos/plasma-opus/issues/744
[issue-745]: https://github.com/mikepadiernos/plasma-opus/issues/745
[issue-746]: https://github.com/mikepadiernos/plasma-opus/issues/746
[issue-747]: https://github.com/mikepadiernos/plasma-opus/issues/747
[issue-748]: https://github.com/mikepadiernos/plasma-opus/issues/748
[issue-749]: https://github.com/mikepadiernos/plasma-opus/issues/749
[issue-761]: https://github.com/mikepadiernos/plasma-opus/issues/761
[issue-762]: https://github.com/mikepadiernos/plasma-opus/issues/762
[issue-763]: https://github.com/mikepadiernos/plasma-opus/issues/763
[issue-764]: https://github.com/mikepadiernos/plasma-opus/issues/764
[issue-771]: https://github.com/mikepadiernos/plasma-opus/issues/771
[issue-807]: https://github.com/mikepadiernos/plasma-opus/issues/807
[issue-808]: https://github.com/mikepadiernos/plasma-opus/issues/808
[issue-809]: https://github.com/mikepadiernos/plasma-opus/issues/809
[issue-810]: https://github.com/mikepadiernos/plasma-opus/issues/810
[issue-853]: https://github.com/mikepadiernos/plasma-opus/issues/853
[issue-854]: https://github.com/mikepadiernos/plasma-opus/issues/854
[issue-855]: https://github.com/mikepadiernos/plasma-opus/issues/855
[issue-856]: https://github.com/mikepadiernos/plasma-opus/issues/856
[issue-857]: https://github.com/mikepadiernos/plasma-opus/issues/857
[issue-858]: https://github.com/mikepadiernos/plasma-opus/issues/858
