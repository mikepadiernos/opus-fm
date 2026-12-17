# Code health refactor issue drafts

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-6e7781?style=flat-square)](README.md)
[![Refactor plan](https://img.shields.io/badge/related-07%20code%20health%20plan-6e7781?style=flat-square)](07-code-health-refactor-plan.md)

![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

Copy/paste-ready GitHub issue drafts for tracking the code-health refactor plan
as one parent issue with child issues.

> [!IMPORTANT] These drafts are for issue tracking and execution planning. They
> do not mark roadmap completion by themselves.

## Parent issue draft

### Title

`[refactor] Code health program: split UI coordinators, centralize safety helpers, and improve edge-case traceability`

### Body

````md
## Summary

Track the staged code-health refactor program from
`docs/refinements/07-code-health-refactor-plan.md`.

Goals:

- reduce coupling in very large UI coordinator files,
- centralize repeated schema/version and safety logic,
- improve test setup reuse and edge-case traceability.

## Scope

This parent issue tracks planning and execution of child issues only. No roadmap
feature is considered complete from this parent alone.

## Child issues

- [ ] Phase 0: baseline + guardrails
- [ ] Phase 1: MainWindow decomposition
- [ ] Phase 2: SettingsDialog page extraction
- [ ] Phase 3: Integration settings isolation
- [ ] Phase 4: Shared parser/version helpers
- [ ] Phase 5: Temporary artifact lifecycle normalization
- [ ] Phase 6: Test harness + docs traceability

## Acceptance criteria

- [ ] All child issues are completed or merged.
- [ ] Refactor-only PRs preserve behavior unless explicitly noted.
- [ ] Targeted and broad test commands in child issues are executed and
      recorded.
- [ ] Documentation updates stay synchronized with implementation changes.

## Validation commands (final verification)

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja
-DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure
-j4
```
````

## Suggested labels

`refactor`, `tech-debt`, `maintenance`

````

## Child issue drafts

### 1) Phase 0 — baseline and guardrails

#### Title

`[refactor] Phase 0: capture baseline metrics and define refactor guardrails`

#### Body

```md
## Summary

Create baseline measurements and lightweight guardrails for refactor-only PRs.

## Scope

- capture current file-size and hotspot baseline,
- define refactor PR rules (behavior stability, narrow scope, test
  expectations),
- create follow-up child issues for phases 1–6.

## Non-goals

- no production behavior changes,
- no roadmap status changes.

## Acceptance criteria

- [ ] Baseline snapshot is documented in
      `docs/refinements/07-code-health-refactor-plan.md` or linked companion
      notes.
- [ ] PR guardrails are documented in `docs/development/README.md` and/or issue
      checklist.
- [ ] Child issues for phases 1–6 are created and linked from the parent.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
````

## Suggested labels

`refactor`, `maintenance`, `docs`

````

---

### 2) Phase 1 — MainWindow decomposition

#### Title

`[refactor] Phase 1: decompose MainWindow action and orchestration domains`

#### Body

```md
## Summary

Split `src/app/mainwindow.cpp` into domain-focused implementation units while
keeping `MainWindow` as orchestrator.

## Scope

First slice:
- extract `setupActions()` into domain registration helpers,
- keep action IDs, shortcuts, text, icons and semantics unchanged.

## Non-goals

- no UI redesign,
- no action behavior expansion.

## Acceptance criteria

- [ ] `MainWindow` behavior remains unchanged for existing actions.
- [ ] Action IDs and default shortcuts are unchanged.
- [ ] `src/app/mainwindow.cpp` size is reduced with extracted domain files.
- [ ] Related tests pass.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-mainwindowtest|opusfm-tabstest|opusfm-filtertest|opusfm-shortcutstoragetest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `ui`, `maintenance`

````

---

### 3) Phase 2 — SettingsDialog page extraction

#### Title

`[refactor] Phase 2: extract SettingsDialog page builders and backup/workspace flows`

#### Body

```md
## Summary

Split `src/app/settingsdialog.cpp` into page-focused units and extract large,
self-contained workspace profile import/export and backup-related routines.

## Scope

- move page construction and page-local helpers to dedicated compilation units,
- preserve settings keys, defaults, and apply/revert behavior.

## Non-goals

- no settings schema changes,
- no behavior change in profile import/export.

## Acceptance criteria

- [ ] Settings pages behave the same as before extraction.
- [ ] Workspace profile import/export behavior is unchanged.
- [ ] Existing settings-related tests pass.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-settingstest|opusfm-settingsbackuptest|opusfm-workspacedialogtest|opusfm-integrationsettingstest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `ui`, `settings`

````

---

### 4) Phase 3 — Integration settings isolation

#### Title

`[refactor] Phase 3: split integration settings pages by integration domain`

#### Body

```md
## Summary

Refactor `src/app/integrationsettingspages.cpp` into domain files and shared
helpers for repeated page wiring.

## Scope

- extract reusable page helper utilities,
- split integration page construction into coherent domain files.

## Non-goals

- no change to integration feature scope,
- no change to user-facing settings semantics.

## Acceptance criteria

- [ ] Integration tabs/controls retain current behavior and wiring.
- [ ] Shared helpers are used for repeated status/action/message patterns.
- [ ] Integration settings tests pass.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-integrationsettingstest|opusfm-filechoosertest|opusfm-defaultfilemanagertest|opusfm-portalsetuptest|opusfm-kwinintegrationtest|opusfm-sendbyemaildialogtest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `integrations`, `settings`

````

---

### 5) Phase 4 — shared parser/version helpers

#### Title

`[refactor] Phase 4: centralize shared JSON schema/version validation helpers`

#### Body

```md
## Summary

Introduce shared helpers for repeated JSON version and common validation
patterns
used by theme profiles, keymaps and library imports/exports.

## Scope

- centralize compatible validation routines in `src/core/`,
- apply incrementally where semantics match,
- preserve existing user-visible behavior and error text unless explicitly
  fixed.

## Non-goals

- no format-version changes,
- no broad parser rewrites.

## Acceptance criteria

- [ ] Duplicated version-check logic is reduced across targeted modules.
- [ ] Existing format compatibility is preserved.
- [ ] Parser-related tests pass.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-themeprofilestest|opusfm-keymapfiletest|opusfm-taglibrarytest|opusfm-libraryarchivetest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `core`, `safety`

````

---

### 6) Phase 5 — temporary artifact lifecycle normalization

#### Title

`[refactor] Phase 5: normalize temporary file and directory lifecycle handling`

#### Body

```md
## Summary

Create shared conventions/helpers for temporary artifact creation, naming and
cleanup timing in flows that stage local copies or render intermediates.

## Scope

- define helper(s) and apply in one narrow flow first,
- extend to additional flows after validation.

## Non-goals

- no changes to data retention policies beyond documented cleanup consistency,
- no user-facing workflow redesign.

## Acceptance criteria

- [ ] Updated flows use shared lifecycle policy/helper.
- [ ] Cancellation/failure paths keep current safety behavior.
- [ ] Preview/mail/backup tests pass.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-remotepreviewtest|opusfm-mailpreviewtest|opusfm-sendbyemaildialogtest|opusfm-settingsbackuptest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `core`, `reliability`

````

---

### 7) Phase 6 — test harness and docs traceability

#### Title

`[refactor] Phase 6: add shared test setup helpers and edge-case traceability mapping`

#### Body

```md
## Summary

Reduce repeated test setup boilerplate and make scenario coverage traceable
between edge cases, caveats and verification artifacts.

## Scope

- add shared test helper(s) for repeated setup,
- add scenario mapping (edge case → issue → test/manual check),
- update docs links to keep traceability explicit.

## Non-goals

- no reduction in existing test coverage,
- no claim that all manual Plasma checks are automated.

## Acceptance criteria

- [ ] Shared test helper(s) are adopted by at least one representative test
      group.
- [ ] Mapping document/table exists and links are valid.
- [ ] `docs/EDGE.md` and `docs/CAVEATS.md` references are synchronized.

## Validation commands

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -R 'opusfm-themeprofilestest|opusfm-settingsbackuptest|opusfm-mainwindowtest|opusfm-integrationsettingstest'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
````

## Suggested labels

`refactor`, `tests`, `docs`

```

## Suggested board sequencing

1. Parent issue to **Defined**.
2. Phase 0 to **Development** first.
3. Then phases 1 → 6 in order, allowing overlap only where write scopes are
   disjoint.
4. Move each child through **Review → Completed → Merged** per project workflow.
```
