# Code health refactor plan

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-6e7781?style=flat-square)](README.md)
[![Development guide](https://img.shields.io/badge/development-guide-1f6feb?style=flat-square)](../development/README.md)

![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

A staged, low-risk refactor plan based on the current maintainability audit,
focused on reducing coupling in large UI coordinators, centralizing duplicated
safety logic and making edge-case verification easier to track.

> [!IMPORTANT]
> This is an engineering execution plan, not a roadmap completion marker. Follow
> the [project workflow](../../CLAUDE.md#project-workflow) for issue and board
> state changes.

Related execution tracking drafts:
[Code health refactor issue drafts](08-code-health-issue-drafts.md)

## Goals

1. Reduce change risk in very large UI files by splitting by feature domain.
2. Keep behavior stable while improving readability and testability.
3. Centralize repeated validation and safety logic to avoid drift.
4. Make edge-case coverage traceable between `docs/EDGE.md`, `docs/CAVEATS.md`
   and tests/manual checks.

## Current hotspots (baseline)

- `src/app/mainwindow.cpp`
- `src/app/settingsdialog.cpp`
- `src/app/integrationsettingspages.cpp`
- `src/app/folderview.cpp`
- `src/app/pane.cpp`
- `src/app/settingswidgets.cpp`

## Execution strategy

Use vertical slices with behavior-preserving extractions:

- one narrowly scoped refactor per PR,
- no feature expansion in refactor-only PRs,
- focused tests first, broader regression checks after,
- each step leaves build and tests green.

## Phase 0 — Baseline and guardrails

### Scope

- Record baseline file/function complexity and key ownership boundaries.
- Add lightweight guardrails for refactor PR quality.

### Actions

1. Create a small maintenance issue set (one issue per phase below).
2. Capture baseline metrics (file size + key functions touched per area).
3. Define PR rules for refactor-only changes (no behavior changes unless
   explicitly called out).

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

(Names are suggestions; final naming should match existing style.)

### First safe slice

Extract `setupActions()` into domain-specific registration helpers without
changing action IDs, shortcuts, text or icons.

### Exit criteria

- `MainWindow` build/tests pass.
- No action ID/shortcut regressions.
- `mainwindow.cpp` reduced significantly and easier to navigate.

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
