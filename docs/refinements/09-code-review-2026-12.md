# December 2026 code review

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-6e7781?style=flat-square)](README.md)
[![Development guide](https://img.shields.io/badge/development-guide-1f6feb?style=flat-square)](../development/README.md)
[![Issue #1023](https://img.shields.io/badge/issue-%231023-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/1023)

![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

A whole-application review of `main` at `2bbbb73` (2026-12-18), covering the
interface layer, core logic, build, tests, documentation and the project board.
Each finding was checked in the code and links to the issue that tracks it.

> [!IMPORTANT] This is a review record, not a completion marker. The
> [project board](https://github.com/users/mikepadiernos/projects/3) is the
> source of issue status; [reported bugs](../BUGS.md) records bug status. Follow
> the [project workflow](../../CLAUDE.md#project-workflow) for issue and board
> changes.

## Contents

- [Method](#method)
- [What is in good shape](#what-is-in-good-shape)
- [Findings](#findings)
- [Board reconciliation](#board-reconciliation)
- [Quick-win plan](#quick-win-plan)
- [Progress](#progress)
- [Not quick](#not-quick)

## Method

- **Code:** targeted reads and searches of `src/app/`, `src/core/` and the other
  `src/` targets, sampling large files rather than reading them whole.
- **Build and tests:** `CMakeLists.txt` files, `tests/`, the
  [build performance](../development/build-performance.md) and
  [CI evaluation](../testing/ci.md) records.
- **Board:** all 779 items of the project board and the open issues' bodies,
  comments, branches and pull requests.

No build or test run was part of the review itself. Fixes made afterwards record
their own verification in their pull requests.

## What is in good shape

- Every lambda `connect` passes a context object, and the 99 `QtConcurrent` and
  `QFutureWatcher` uses capture by value.
- `src/app/` has no `QProcess::waitFor*` calls, no `tr()` and no bare
  user-visible literals; icons come from the theme.
- Every `QProcess` call passes an argument list; the one `sh -c` quotes its
  input with `KShell::quoteArg`. Custom commands substitute whole arguments.
- 7z extraction blocks `..` and links twice, through libarchive's secure flags
  and an entry-name check.
- Configuration and state are written with `QSaveFile`; temporary files use
  `QTemporaryFile` or `QTemporaryDir`. No passwords or tokens are written to
  KConfig.
- The MCP server talks only over standard input and output and checks each
  path's real parent against its allowed folders. LAN share binds only to chosen
  addresses with a 128-bit token and limits headers, bodies and connections.

## Findings

Effort: **S** is under half a day, **M** one to three days, **L** a week or
more.

### Security and data safety

| Finding                                                                                                  | Where                                                 | Effort | Issue                                                         |
| -------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- | ------ | ------------------------------------------------------------- |
| Upload free-space check overflows for very large declared lengths                                        | `src/core/lanshare.cpp`, `startUpload`                | S      | [#1024](https://github.com/mikepadiernos/opus-fm/issues/1024) |
| Sessions are recorded before the share token is checked, with no size limit                              | `src/core/lanshare.cpp`, request parsing and `target` | S      | [#1025](https://github.com/mikepadiernos/opus-fm/issues/1025) |
| Sync remotes keep user names and credential-like query parameters in KConfig                             | `src/core/cloudsync.cpp`, `storedUrl`                 | S      | [#1026](https://github.com/mikepadiernos/opus-fm/issues/1026) |
| ZIP and tar output can replace a file created after the archive name was chosen                          | `src/core/archivewriter.cpp`, `write`                 | S      | [#1027](https://github.com/mikepadiernos/opus-fm/issues/1027) |
| `fusermount` runs synchronously on the interface thread; the 7z password test waits without a time limit | `src/core/remotemounts.cpp`, `src/core/archives.cpp`  | S      | [#1028](https://github.com/mikepadiernos/opus-fm/issues/1028) |
| Batch rename fails where `RENAME_NOREPLACE` is unsupported                                               | `src/core/batchrename.cpp`                            | M      | [#1029](https://github.com/mikepadiernos/opus-fm/issues/1029) |

### Responsiveness

| Finding                                                                                                                      | Where                                                                                                        | Effort | Issue                                                         |
| ---------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------ | ------ | ------------------------------------------------------------- |
| Blocking D-Bus calls with 2–5 second timeouts on the interface thread                                                        | `kdeconnectclient.cpp`, `terminallauncher.cpp`, `indexbackend.cpp`, `kwinintegration.cpp`, `desktoptray.cpp` | M      | [#1031](https://github.com/mikepadiernos/opus-fm/issues/1031) |
| `updateActions()` runs on every selection and clipboard change and searches `PATH` each time                                 | `src/app/mainwindow.cpp`, `src/core/edittools.cpp`                                                           | M      | [#1032](https://github.com/mikepadiernos/opus-fm/issues/1032) |
| Sorting rebuilds metadata lists per comparison; filtering parses JSON per row and reads hidden-folder metadata synchronously | `src/app/folderview.cpp`, `src/core/hiddenfolders.cpp`                                                       | M      | [#1033](https://github.com/mikepadiernos/opus-fm/issues/1033) |
| Preferences builds all pages, some with folder scans and executable lookups, every time it opens                             | `src/app/settingsdialog.cpp`, `src/app/integrationsettingspages.cpp`                                         | L      | [#881](https://github.com/mikepadiernos/opus-fm/issues/881)   |
| Certificate creation and the portal restart wait up to 30 seconds on the interface thread                                    | `src/app/lansharedialog.cpp`, `src/app/integrationsettingspages.cpp`                                         | M      | [#1031](https://github.com/mikepadiernos/opus-fm/issues/1031) |
| Index coverage reads the whole folder before sampling 200 entries; search results are inserted one at a time                 | `src/app/indexstatusdialog.cpp`, `src/app/searchwidget.cpp`                                                  | S      | [#1032](https://github.com/mikepadiernos/opus-fm/issues/1032) |

The certificate, index-coverage and search-insertion findings are recorded on
the closest related issue rather than as separate issues.

### Maintainability

| Finding                                                                                                                             | Where                                                                     | Effort | Issue                                                                                                                    |
| ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- | ------ | ------------------------------------------------------------------------------------------------------------------------ |
| `MainWindow` has about 10,700 lines, 325 methods and 180 members; `setupActions()` is 1,431 lines                                   | `src/app/mainwindow.cpp`, `src/app/mainwindow.h`                          | L      | [#777](https://github.com/mikepadiernos/opus-fm/issues/777)                                                              |
| `SettingsDialog` is one class across about 11,500 lines                                                                             | `src/app/settingsdialog.cpp`, `integrationsettingspages.cpp`              | L      | [#778](https://github.com/mikepadiernos/opus-fm/issues/778), [#779](https://github.com/mikepadiernos/opus-fm/issues/779) |
| Eleven separate "path is inside folder" checks that already disagree about `/` and the folder itself                                | `cloudsync`, `foldergates`, `lanshare`, `libraryregistry`, `mounttable` … | M      | [#780](https://github.com/mikepadiernos/opus-fm/issues/780)                                                              |
| Format-version checks copied six times; size-limited JSON reads copied per file, and `CloudSync` snapshot loading has no size limit | `taglibrary`, `libraryarchive`, `themeprofiles`, `workspacecatalog` …     | S–M    | [#780](https://github.com/mikepadiernos/opus-fm/issues/780)                                                              |
| System Settings modules are launched five ways, only one with a fallback                                                            | `settingsdialog.cpp`, `indexbackend.cpp`, `integrationsettingspages.cpp`  | S      | [#1034](https://github.com/mikepadiernos/opus-fm/issues/1034)                                                            |
| The "every main window" loop is repeated six times; configuration group names are repeated as literals                              | `src/app/mainwindow.cpp`, `src/app/toolbarcustomizer.cpp`                 | S–M    | [#777](https://github.com/mikepadiernos/opus-fm/issues/777)                                                              |

### Build, tests and repository

| Finding                                                                                                   | Where                                                                       | Effort | Issue                                                                                                                    |
| --------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------- | ------ | ------------------------------------------------------------------------------------------------------------------------ |
| No CI workflow, although the [CI evaluation](../testing/ci.md) recommends one                             | `.github/`                                                                  | M      | [#1030](https://github.com/mikepadiernos/opus-fm/issues/1030)                                                            |
| About 102 large test binaries relink after any library change, because both internal libraries are static | `src/core/CMakeLists.txt`, `src/app/CMakeLists.txt`, `tests/CMakeLists.txt` | M      | [#882](https://github.com/mikepadiernos/opus-fm/issues/882)                                                              |
| 106 fixed `QTest::qWait` calls in 49 files and 89 `QTRY` timeouts of 20 seconds or more                   | `tests/`                                                                    | M      | [#782](https://github.com/mikepadiernos/opus-fm/issues/782), [#797](https://github.com/mikepadiernos/opus-fm/issues/797) |
| Isolation setup repeated in about 220 test files; no shared test-support library                          | `tests/`                                                                    | M      | [#782](https://github.com/mikepadiernos/opus-fm/issues/782)                                                              |
| `rust/searchquery` builds only with an option that is off by default and runs in no automated job         | `rust/`, `docs/development/rust-prototype.md`                               | S      | Decision needed; see [Rust prototype](../development/rust-prototype.md)                                                  |

### Documentation

| Finding                                                                                                               | Where                                | Effort | Issue                                                         |
| --------------------------------------------------------------------------------------------------------------------- | ------------------------------------ | ------ | ------------------------------------------------------------- |
| About 2,100 links still use the former repository name                                                                | `docs/`, `README.md`                 | S      | [#1035](https://github.com/mikepadiernos/opus-fm/issues/1035) |
| Most issue sections in pending tasks refer to closed issues and hold Plasma verification checklists, not blocked work | `docs/TODO.md`                       | M      | None yet                                                      |
| The caveats log has 7,485 lines and the roadmap 3,380; both would read better split into indexed subdocuments         | `docs/CAVEATS.md`, `docs/ROADMAP.md` | M      | None yet                                                      |

## Board reconciliation

On 2026-12-18 the board had 779 items: 610 Merged, 141 Backlog, 16 Development,
10 Defined, 1 Review and 1 Completed. These items did not match their issues and
were reconciled with a progress comment on each issue:

| Issue                                                       | Found                                  | Action                                                            |
| ----------------------------------------------------------- | -------------------------------------- | ----------------------------------------------------------------- |
| [#887](https://github.com/mikepadiernos/opus-fm/issues/887) | Open, Development; fix merged in #888  | Closed as completed, moved to Merged, added to [bugs](../BUGS.md) |
| [#907](https://github.com/mikepadiernos/opus-fm/issues/907) | Closed, still in Development           | Fix confirmed on `main`; moved to Merged                          |
| [#914](https://github.com/mikepadiernos/opus-fm/issues/914) | Closed, still in Development           | Fix confirmed on `main`; moved to Merged                          |
| [#950](https://github.com/mikepadiernos/opus-fm/issues/950) | Closed, Completed; merged through #951 | Moved to Merged                                                   |

[#885](https://github.com/mikepadiernos/opus-fm/issues/885) has its context-menu
fix on `main` (`815a426`) but still needs the pointer scenario checked on
Plasma; branch `fix/GH885-places-menu` holds an unmerged navigation-menu change.
[#843](https://github.com/mikepadiernos/opus-fm/issues/843) has its fixes on
`main`, but its caveat still lists Move to Trash and the moves as unchecked on
Plasma.

## Quick-win plan

Small, self-contained items, in the order they are being taken:

1. [#1024](https://github.com/mikepadiernos/opus-fm/issues/1024) and
   [#1025](https://github.com/mikepadiernos/opus-fm/issues/1025): LAN share
   checks.
2. [#797](https://github.com/mikepadiernos/opus-fm/issues/797): wait for the
   tree listing instead of a fixed timeout.
3. [#1026](https://github.com/mikepadiernos/opus-fm/issues/1026): store sync
   remotes without credentials.
4. [#1027](https://github.com/mikepadiernos/opus-fm/issues/1027): never replace
   an existing file when compressing.
5. [#1028](https://github.com/mikepadiernos/opus-fm/issues/1028): bound the
   unmount and 7z test commands.
6. [#817](https://github.com/mikepadiernos/opus-fm/issues/817): report an
   unreachable WebDAV remote as Offline.
7. [#820](https://github.com/mikepadiernos/opus-fm/issues/820): apply the remote
   preview setting to Yazi mode.
8. [#1034](https://github.com/mikepadiernos/opus-fm/issues/1034) and
   [#1035](https://github.com/mikepadiernos/opus-fm/issues/1035): shared System
   Settings launcher and repository links.
9. [#1030](https://github.com/mikepadiernos/opus-fm/issues/1030): CI workflow.

## Progress

As of 2026-12-19, these quick wins are merged into `main` through
[#1051](https://github.com/mikepadiernos/opus-fm/pull/1051) and
[#1052](https://github.com/mikepadiernos/opus-fm/pull/1052); each pull request
records its verification:

| Issue                                                         | Pull request                                                |
| ------------------------------------------------------------- | ----------------------------------------------------------- |
| [#1024](https://github.com/mikepadiernos/opus-fm/issues/1024) | [#1037](https://github.com/mikepadiernos/opus-fm/pull/1037) |
| [#1025](https://github.com/mikepadiernos/opus-fm/issues/1025) | [#1038](https://github.com/mikepadiernos/opus-fm/pull/1038) |
| [#797](https://github.com/mikepadiernos/opus-fm/issues/797)   | [#1039](https://github.com/mikepadiernos/opus-fm/pull/1039) |
| [#1026](https://github.com/mikepadiernos/opus-fm/issues/1026) | [#1040](https://github.com/mikepadiernos/opus-fm/pull/1040) |
| [#1027](https://github.com/mikepadiernos/opus-fm/issues/1027) | [#1041](https://github.com/mikepadiernos/opus-fm/pull/1041) |
| [#1028](https://github.com/mikepadiernos/opus-fm/issues/1028) | [#1042](https://github.com/mikepadiernos/opus-fm/pull/1042) |
| [#817](https://github.com/mikepadiernos/opus-fm/issues/817)   | [#1043](https://github.com/mikepadiernos/opus-fm/pull/1043) |
| [#1035](https://github.com/mikepadiernos/opus-fm/issues/1035) | [#1045](https://github.com/mikepadiernos/opus-fm/pull/1045) |
| [#1034](https://github.com/mikepadiernos/opus-fm/issues/1034) | [#1048](https://github.com/mikepadiernos/opus-fm/pull/1048) |
| [#1029](https://github.com/mikepadiernos/opus-fm/issues/1029) | [#1049](https://github.com/mikepadiernos/opus-fm/pull/1049) |

Still open from the plan:
[#820](https://github.com/mikepadiernos/opus-fm/issues/820), which needs a new
remote-preview setting shared by the preview panel and Yazi mode. The CI
workflow of [#1030](https://github.com/mikepadiernos/opus-fm/issues/1030) is
merged through [#1047](https://github.com/mikepadiernos/opus-fm/pull/1047). It
passes formatting, the build and 291 of 292 test entries; two `mainwindowtest`
cases also fail on unchanged `main` in the CI image while passing on this
CachyOS host ([#1053](https://github.com/mikepadiernos/opus-fm/issues/1053)), so
CI runs fail until that is fixed.

## Not quick

- **Need a Plasma session or the reporter's system:**
  [#903](https://github.com/mikepadiernos/opus-fm/issues/903),
  [#970](https://github.com/mikepadiernos/opus-fm/issues/970), and the visual
  checks for [#964](https://github.com/mikepadiernos/opus-fm/issues/964) (closed
  draft [#965](https://github.com/mikepadiernos/opus-fm/pull/965)) and
  [#968](https://github.com/mikepadiernos/opus-fm/issues/968) (closed draft
  [#969](https://github.com/mikepadiernos/opus-fm/pull/969)).
- **Feature or refactor work:**
  [#966](https://github.com/mikepadiernos/opus-fm/issues/966) needs a complete
  reference first; [#818](https://github.com/mikepadiernos/opus-fm/issues/818),
  [#819](https://github.com/mikepadiernos/opus-fm/issues/819),
  [#821](https://github.com/mikepadiernos/opus-fm/issues/821),
  [#1031](https://github.com/mikepadiernos/opus-fm/issues/1031)–[#1033](https://github.com/mikepadiernos/opus-fm/issues/1033)
  and the code health phases
  [#775](https://github.com/mikepadiernos/opus-fm/issues/775)–[#782](https://github.com/mikepadiernos/opus-fm/issues/782).
- **Backlog caveats and edge cases:** about 100 caveats and 33 edge-case items
  that mainly track documented limitations.
