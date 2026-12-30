# Code health refactor plan

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-6e7781?style=flat-square)](README.md)
[![Development guide](https://img.shields.io/badge/development-guide-1f6feb?style=flat-square)](../development/README.md)

![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

A staged, low-risk refactor plan based on the current maintainability audit,
focused on reducing coupling in large UI coordinators, centralizing duplicated
safety logic and making edge-case verification easier to track. The program is
tracked by [#775](https://github.com/mikepadiernos/opus-fm/issues/775), with
one sub-issue per phase. All six phases are done; each phase's **Result**
records what changed, and the candidates for a later pass.

> [!IMPORTANT] This is an engineering execution plan, not a roadmap completion
> marker. Follow the [project workflow](../../CLAUDE.md#project-workflow) for
> issue and board state changes.

Related execution tracking drafts:
[Code health refactor issue drafts](08-code-health-issue-drafts.md)

## Goals

1. Reduce change risk in very large UI files by splitting by feature domain.
2. Keep behavior stable while improving readability and testability.
3. Centralize repeated validation and safety logic to avoid drift.
4. Make edge-case coverage traceable between `docs/EDGE.md`, `docs/CAVEATS.md`
   and tests/manual checks.

## Current hotspots (baseline)

Measured on 2026-12-30 at `develop` commit `83cc238d` with
`tools/analysis/hotspots.py`, which counts lines and the function definitions
that clang-format lays out at column 0. Rerun it after each phase and compare.

| File                                   | Lines | Functions | Longest functions (lines)                                                                                                                                                  |
| -------------------------------------- | ----: | --------: | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/app/mainwindow.cpp`               | 11082 |       344 | `MainWindow::setupActions` (1466), `MainWindow::showContextMenu` (369), `MainWindow::MainWindow` (351)                                                                     |
| `src/app/settingsdialog.cpp`           |  5931 |       183 | `SettingsDialog::SettingsDialog` (428), `SettingsDialog::createSearchPage` (157), `SettingsDialog::createTaggingLibrariesPage` (120)                                       |
| `src/app/integrationsettingspages.cpp` |  4551 |        77 | `SettingsDialog::createNextcloudIntegrationPage` (279), `SettingsDialog::createLanSharingIntegrationPage` (193), `SettingsDialog::createRemoteDrivesIntegrationPage` (192) |
| `src/app/folderview.cpp`               |  3406 |       130 | `FolderView::FolderView` (416), `FolderView::showColumnMenu` (131), `FolderView::eventFilter` (115)                                                                        |
| `src/app/pane.cpp`                     |  2936 |       138 | `Pane::Pane` (606), `Pane::runYaziCommand` (227), `Pane::showTabContextMenu` (111)                                                                                         |
| `src/app/settingswidgets.cpp`          |  2418 |       135 | `ThemeProfileManager::ThemeProfileManager` (123), `StyleSheetEditor::StyleSheetEditor` (108), `ColorPaletteEditor::ColorPaletteEditor` (108)                               |
| `src/app/toolbarcustomizer.cpp`        |  2355 |        65 | `ToolbarCustomizer::handleToolbarDrop` (241), `ToolbarCustomizer::eventFilter` (195), `ToolbarCustomizer::ToolbarCustomizer` (159)                                         |

Key pressure points:

- `MainWindow::setupActions` registers every window action in one function,
  about an eighth of `mainwindow.cpp`. Phase 1 starts there.
- `SettingsDialog` pages are split across `settingsdialog.cpp` and
  `integrationsettingspages.cpp`, but both define `SettingsDialog` members, so
  the class itself stays the coordinator. Phases 2 and 3 split it by page
  domain.
- `Pane::Pane` and `FolderView::FolderView` build their whole widget trees and
  connections in their constructors. They are outside phases 1 to 6; split them
  before adding major new behaviour to either class.

## Execution strategy

Use vertical slices with behavior-preserving extractions:

- one narrowly scoped refactor per PR,
- no feature expansion in refactor-only PRs,
- focused tests first, broader regression checks after,
- each step leaves build and tests green.

## Phase 0 — Baseline and guardrails

Issue: [#776](https://github.com/mikepadiernos/opus-fm/issues/776)

### Scope

- Record baseline file/function complexity and key ownership boundaries.
- Add lightweight guardrails for refactor PR quality.

### Actions

1. Create a small maintenance issue set (one issue per phase below): #776 to
   #782, sub-issues of #775.
2. Capture baseline metrics (file size + key functions touched per area): see
   [Current hotspots](#current-hotspots-baseline).
3. Define PR rules for refactor-only changes (no behavior changes unless
   explicitly called out): see [Refactor guardrails](#refactor-guardrails) and
   the [development guide](../development/README.md#branches-and-commits).

### Refactor guardrails

- **One extraction per commit:** move one domain at a time, so each diff is
  mostly moved code.
- **No behaviour changes:** keep action IDs, shortcuts, text, icons, settings
  keys, signal order and error messages. Call out any unavoidable change in the
  pull request and the commit message, with a test.
- **Move, then tidy:** move code unchanged first; rename or simplify it in a
  later commit.
- **Tests stay green:** run the tests closest to the moved code, then the full
  suite, before each pull request. Don't change existing tests to fit a
  refactor, except to follow a moved header.
- **Measure:** rerun `tools/analysis/hotspots.py` and record the change on the
  phase issue.

### Exit criteria

- Baseline snapshot is documented.
- Refactor tasks are tracked as discrete issues.

## Phase 1 — `MainWindow` decomposition

### Scope

Split `src/app/mainwindow.cpp` by domain, keeping `MainWindow` as orchestrator.

### Proposed extraction units

- `src/app/mainwindow_actions_file.cpp`
- `src/app/mainwindow_actions_view.cpp`
- `src/app/mainwindow_actions_tools.cpp`
- `src/app/mainwindow_actions_integrations.cpp`
- `src/app/mainwindow_appearance.cpp`
- `src/app/mainwindow_workspace.cpp`

(Names are suggestions; final naming should match existing style. The result
follows the existing `mainwindowtabs.cpp` naming.)

### First safe slice

Extract `setupActions()` into domain-specific registration helpers without
changing action IDs, shortcuts, text or icons.

### Exit criteria

- `MainWindow` build/tests pass.
- No action ID/shortcut regressions.
- `mainwindow.cpp` reduced significantly and easier to navigate.

### Result

Issue: [#777](https://github.com/mikepadiernos/opus-fm/issues/777)

- `setupActions()` keeps the workspace and Settings actions and calls one
  `setup…Actions(KActionCollection *)` member per menu, in the original
  registration order: `mainwindowfileactions.cpp` (File, archives, disk images
  and packages), `mainwindoweditactions.cpp`, `mainwindowviewactions.cpp`
  (View, flat view, filters and panels), `mainwindowgoactions.cpp`,
  `mainwindowtabs.cpp` and `mainwindowtagactions.cpp`. Expanding the calls
  gives the original function body line for line.
- The Nextcloud members move to `mainwindownextcloud.cpp`, and the workspace,
  workspace appearance and Activity association members to
  `mainwindowworkspaces.cpp`, unchanged.
- Helpers that the split files share with `mainwindow.cpp` are in the private
  `mainwindowinternal.h`; `passwordFolder()` became a private static member.
- `mainwindow.cpp` went from 11082 to 8295 lines and its longest function from
  1466 to 369 lines. `setupViewActions()` (564 lines) and `setupFileActions()`
  (394) are now the longest registration functions.

Candidates for a later pass: `showContextMenu()` (369 lines),
`MainWindow::MainWindow` (351) and `updateActions()` (268).

## Phase 2 — `SettingsDialog` page extraction

### Scope

Split settings page construction and page-specific apply/read helpers from
`src/app/settingsdialog.cpp`.

### Proposed extraction units

- `src/app/settingsdialog_pages_general.cpp`
- `src/app/settingsdialog_pages_themes.cpp`
- `src/app/settingsdialog_pages_editor.cpp`
- `src/app/settingsdialog_pages_workspaces.cpp`
- `src/app/settingsdialog_pages_backups.cpp`

### First safe slice

Extract workspace profile import/export UI and backup-related page logic
(currently large, self-contained routines) to reduce central-file pressure.

### Exit criteria

- Dialog behavior and stored settings are unchanged.
- Existing settings and dialog tests stay green.

### Result

Issue: [#778](https://github.com/mikepadiernos/opus-fm/issues/778)

- The pages follow the existing `integrationsettingspages.cpp` and
  `keyboardsettingspages.cpp` pattern, one `<domain>settingspages.cpp` file of
  `SettingsDialog` members per domain: `workspacesettingspages.cpp`
  (Workspaces pages, workspace profile import and export, settings backups),
  `appearancesettingspages.cpp`, `yazisettingspages.cpp` and
  `taggingsettingspages.cpp`. The code moved unchanged, with the file-local
  helpers that only it uses.
- `folderRequester()`, which the Tagging pages share with others, joined the
  `SettingsWidgets` factories.
- `settingsdialog.cpp` went from 5931 to 3435 lines. It keeps the dialog
  itself, navigation, saving, defaults, validation and the remaining general,
  view, tool and editor pages.

Candidates for a later pass: the constructor (428 lines) and
`createSearchPage()` (157).

## Phase 3 — Integration settings isolation

### Scope

Refactor `src/app/integrationsettingspages.cpp` into one file per integration
cluster.

### Proposed extraction units

- `src/app/integrationsettings_default_file_manager.cpp`
- `src/app/integrationsettings_file_chooser.cpp`
- `src/app/integrationsettings_notifications_shortcuts.cpp`
- `src/app/integrationsettings_activities_kwin.cpp`
- `src/app/integrationsettings_cloud_remote.cpp`

### First safe slice

Move helper widget factories and status/open-module utilities to a dedicated
helper pair (e.g., `integrationsettingshelpers.*`) reused by extracted pages.

### Exit criteria

- Integration pages remain functionally equivalent.
- Existing integration settings tests pass unchanged.

### Result

Issue: [#779](https://github.com/mikepadiernos/opus-fm/issues/779)

- The shared status group, status label, action button, button row, message
  and System Settings helpers moved unchanged to `integrationsettingshelpers.*`,
  in the `IntegrationSettings` namespace.
- The pages split along the Preferences groups that show them:
  `filemanagersettingspages.cpp` (default file manager and file chooser, with
  the portal and activation helpers only they use, 367 lines),
  `applicationsettingspages.cpp` (1148), `remotesettingspages.cpp` (1363) and
  `securitysettingspages.cpp` (590). `integrationsettingspages.cpp` keeps the
  other KDE Plasma tabs and went from 4551 to 1110 lines.
- The [settings page guide](../development/settings-pages.md#placing-a-page)
  lists the files, and pending tasks name the file that now holds each page.

The longest functions are unchanged: `createNextcloudIntegrationPage()` (279
lines) and the LAN sharing, remote drives and sync pages (186 to 193) are
candidates for a later pass.

## Phase 4 — Shared parser and safety helpers

### Scope

Centralize duplicated schema/version and validation routines in `src/core/`.

### Candidate shared helpers

- JSON version parsing/validation helper (used by theme profiles, keymaps,
  library exports/imports).
- Shared constraints for string/list bounds and integer range validation where
  semantics match.

### Constraints

- Keep user-visible error messages stable unless a mismatch is intentionally
  fixed.
- Do not over-generalize when formats are intentionally different.

### Exit criteria

- Reduced duplicated version-check code paths.
- Existing parser tests (theme/keymap/library) remain green.

### Result

Issue: [#780](https://github.com/mikepadiernos/opus-fm/issues/780)

- `FormatVersion::check()` in `src/core/formatversion.h` classifies a JSON
  `version` member as supported, invalid (missing, not a whole number, or below
  1. or newer than this build reads. `formatversiontest` covers the boundaries.
- Theme profiles, keymaps, tag libraries and library exports use it in place
  of four copies of the same check, and keep their own messages. The tag
  library and library exports compared versions as `int`, so a whole number
  beyond the `int` range was invalid; it is now newer, as it already was for
  theme profiles and keymaps.
- Kept separate on purpose: formats that accept exactly one version (cloud
  sync snapshots, column presets, draft locks) and the workspace catalog, which
  reads versions 1 to 9 and reports anything else as an invalid catalog. Their
  semantics differ, as the constraints above require.

## Phase 5 — Temp artifact lifecycle normalization

### Scope

Unify temporary-file/temporary-directory lifecycle rules where behavior should
match.

### Actions

- Introduce shared helper(s) for temporary artifact creation and cleanup policy
  (naming prefix, cleanup timing, cancellation behavior notes).
- Apply first to one narrow flow (for example remote preview or mail attachment
  staging), then expand.

### Exit criteria

- No regressions in preview/mail/settings backup flows.
- Cleanup and user messaging are consistent for updated flows.

### Result

Issue: [#781](https://github.com/mikepadiernos/opus-fm/issues/781)

- `src/core/temporaryartifacts.h` names every staged artifact
  `<system temporary folder>/opus-file-manager-<purpose>-XXXXXX`, with a
  safe-suffix rule for files that viewers open by extension, and states the
  lifecycle policy: the object that needs the content owns it and removes it
  when destroyed, ownership is shared while an asynchronous job still writes,
  and cancelling or failing drops the owner, so nothing waits for a later
  cleanup. `temporaryartifactstest` covers the names, suffixes and removal.
- First flows: mail attachment staging and send-by-mail copies keep their
  names; remote previews moved from `opus-preview-XXXXXX.<suffix>` to
  `opus-file-manager-preview-XXXXXX.<suffix>`.
- Expanded to the folders that used Qt's default template: AppImage
  extraction, KWin script packaging, the LAN sharing certificate and settings
  backups.
- Kept as they are: files staged beside their destination for an atomic
  replacement (`QSaveFile`, image conversion, restore candidates), and the
  encryption key folder, which stays in the runtime directory. Messages and
  error handling are unchanged.

## Phase 6 — Test harness and docs traceability

### Scope

Reduce repeated test setup and improve edge-case verification traceability.

### Actions

1. Add a shared test setup helper for common isolation steps.
2. Add a simple edge-case mapping table (scenario → issue → test/manual check)
   and keep it synchronized with `docs/EDGE.md` and `docs/CAVEATS.md`.
3. Split oversized operational docs into indexed subdocuments when practical,
   starting with caveats or pending tasks sections that are mostly independent.

### Exit criteria

- Common test setup boilerplate is reduced.
- Coverage gaps are easier to identify from docs.

### Result

Issue: [#782](https://github.com/mikepadiernos/opus-fm/issues/782)

- **Shared test setup:** the ten Nextcloud tests each carried the same
  hand-written HTTP/1.1 server. `LocalHttpServer` in
  `tests/httpserverfixture.h` replaces them; each test keeps its own request
  type and responses. The audit also found 44 tests that reset `Settings` in
  `init()`, but their resets differ, so a shared helper would hide what each
  test relies on.
- **Traceability:** `tools/testing/edgetraceability.py` checks that every
  scenario in the [edge cases](../EDGE.md) has a row in the coverage summary
  or in the new table of scenarios that link M32 feature issues, and that the
  issue, test, caveat and pending-task links from and to it resolve. CTest runs
  it as `opusfm-edge-traceability`, and its own tests as
  `opusfm-edge-traceability-tool`. `--report` prints the scenario map.
- **Splitting operational docs:** not done. `CAVEATS.md` (7670 lines) and
  `TODO.md` (3025) are linked by section from issue comments, at least 48 of
  which link `CAVEATS.md#…` anchors, so splitting them would break those
  links. Revisit with a redirect plan if they grow further.

## Validation plan per phase

For each phase:

1. Run targeted suites first (the tests closest to touched files).
2. Run broader suites next.
3. For integration-heavy changes, keep a manual verification checklist in the
   PR.

Suggested baseline command in the container:

```bash
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
```

## Non-goals

- Rewriting stable core workflows without measured pain points.
- Changing roadmap feature status through plan text alone.
- Broad style-only churn that obscures behavioral diffs.

## Deliverables

- Smaller, domain-focused source files.
- Shared validation/safety helpers with existing behavior preserved.
- Cleaner test setup reuse.
- Traceable edge-case verification links across docs and tests.
