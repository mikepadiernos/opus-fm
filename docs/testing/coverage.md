# Feature and test coverage

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](https://img.shields.io/badge/testing-records-3daee9?style=flat-square)](README.md)
[![M32.07 Testing](https://img.shields.io/badge/M32.07-Functional%20and%20security%20testing-8957e5?style=flat-square)](../refinements/06-testing.md)
[![Issue #470](https://img.shields.io/badge/issue-%23470-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/470)

An inventory of what Plasma Opus implements, how each part is reached, and which
automated tests or documented manual checks cover it. Line coverage shows where
tests never run; the gaps are listed explicitly so later work can fill them.

> [!IMPORTANT] Coverage shows code that ran during the tests, not code whose
> behaviour was checked. A covered line can still be wrong, and an uncovered one
> can be covered by a [manual check](#manual-records). Treat low coverage as a
> lead, not a verdict.

## Contents

- [Measuring coverage](#measuring-coverage)
- [Implemented features](#implemented-features)
- [Entry points](#entry-points)
- [Coverage by area](#coverage-by-area)
- [Manual records](#manual-records)
- [Gaps](#gaps)
- [Keeping the matrix current](#keeping-the-matrix-current)
- [Limits](#limits)

## Measuring coverage

`tools/testing/coverage.sh` configures a Debug build with the `OPUSFM_COVERAGE`
CMake option, which compiles and links with `--coverage`, runs the whole suite
headlessly and writes a per-file report with [gcovr](https://gcovr.com/).
`tools/testing/coverage-areas.py` groups that report into the feature areas
below:

```bash
tools/dev-container/run.sh tools/testing/coverage.sh build-container/coverage
python3 tools/testing/coverage-areas.py build-container/coverage/coverage/summary.json --markdown
```

The report covers `src/`, without generated moc and uic code. Pass ctest
arguments after the build folder, such as `-R archives`, to measure some tests
only. `COVERAGE_JOBS` sets how many tests run at once (default 2).

## Implemented features

The [roadmap](../ROADMAP.md) now records all planned feature work through M32 as
merged. This coverage snapshot was measured on 2026-12-02, before the final
M32.07 verification; its percentages below are historical measurements, not a
claim that coverage was recomputed at closeout. Each roadmap item links its
issue, and recent work names it in commit messages, so
`git log --grep=GH<issue>` finds a feature's changes and the tests they added.

Some features build or run only when their dependencies are present:

| Feature                        | Needs                                                      | When missing                                                                                         |
| ------------------------------ | ---------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| Indexed search                 | Baloo development files at build time, and a Baloo index   | Not built, or reports that indexing is off                                                           |
| Embedded mpv playback          | libmpv and Qt OpenGL Widgets at build time, and libmpv     | Not built, or falls back to Qt Multimedia                                                            |
| Rust query-parser prototype    | `OPUSFM_RUST_PROTOTYPE`, Rust and Corrosion                | Not built; it is only used by tests                                                                  |
| Terminal panel, external tools | Konsole's KPart, ExifTool, 7-Zip, rclone, rsync and others | The feature says what is missing; see [Optional integrations](../../README.md#optional-integrations) |

## Entry points

How users and other programs reach Plasma Opus, and the tests that drive each
entry point rather than only the code behind it:

| Entry point                             | Automated tests                                                                                                                 | Manual or pending                                                                             |
| --------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------- |
| Menus, toolbars and their actions       | `actionconsistencytest`, `mainwindowtest`, `toolbaritemstest`, `toolbaritemseditortest`, `uiconventionstest`                    | [Workflows](../acceptance/workflows.md)                                                       |
| Context menus and service menus         | `contextmenulayouttest`, `servicemenustest`, `mainwindowtest`                                                                   | Service menus from real packages on Plasma                                                    |
| Keyboard shortcuts and modes            | `keybindingstest`, `shortcutstoragetest`, `navigationshortcutstest`, `doubleshifttest`, `vimnavigationuitest`, `yazimodeuitest` | Global shortcuts need Plasma; see [integrations](../acceptance/integrations.md#not-exercised) |
| Command palette and toolbar reference   | `commandpalettetest`, `toolbarreferencetest`                                                                                    | -                                                                                             |
| Drag and drop                           | `newfolderdroptest`, `moveintonewfolderuitest`, `mainwindowtest`                                                                | Drops from other applications                                                                 |
| Preferences                             | The 24 `settings*test` suites and `integrationsettingstest`                                                                     | [Representative settings coverage](../CAVEATS.md#representative-settings-coverage)            |
| Command line and session restore        | `startuptest`, `sessiontest`, `opusfm-startup-check`                                                                            | Options forwarded to a running instance; see [gaps](#gaps)                                    |
| `org.freedesktop.FileManager1` on D-Bus | `filemanagerservicetest`, `filemanagerrequesttest`                                                                              | Requests from Plasma and other applications                                                   |
| KRunner plugin                          | `opusrunnertest`, `runnermatchestest`                                                                                           | KRunner on Plasma                                                                             |
| System file chooser portal              | `chooserdialogtest`, `filechoosertest`, `portalsetuptest`                                                                       | A real portal request; the portal's `main()` isn't run by tests                               |
| MCP server                              | `mcpservertest`, `mcpsettingstest`                                                                                              | A real MCP client                                                                             |
| Compressed-file KIO worker              | `compressedfiletest`, `archivebrowsingtest`                                                                                     | -                                                                                             |
| KWin script and drop-down window        | `kwinscripttest`, `kwinscriptjstest`, `kwinintegrationtest`                                                                     | KWin on Plasma                                                                                |
| Tray icon                               | `desktoptraytest`, `traypolicytest`                                                                                             | A StatusNotifier host                                                                         |

## Coverage by area

Line coverage of `src/` by the full suite on 2 December 2026, in the dev
container (GCC 16.2, gcovr 8.6), before the archive tests added for this
inventory. "Test files" counts the files in `tests/` that include one of the
area's headers.

| Area                         | Files | Lines | Covered | Test files | Files below 75%                                                                                                                                              |
| ---------------------------- | ----: | ----: | ------: | ---------: | ------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Startup, help and actions    |    15 |  1254 |     85% |         16 | `portal/main.cpp` 0%, `app/main.cpp` 53%                                                                                                                     |
| Settings and Preferences     |    27 | 12048 |     93% |         39 | -                                                                                                                                                            |
| Yazi mode                    |     6 |  2043 |     94% |          9 | -                                                                                                                                                            |
| Search and indexing          |    26 |  3879 |     91% |         26 | `app/indexbackend.cpp` 34%                                                                                                                                   |
| Tagging and metadata         |    31 |  6244 |     89% |         25 | `app/libraryconfirmations.cpp` 61%, `app/librarymovetracker.cpp` 64%, `app/taggingcontroller.cpp` 64%                                                        |
| Archives and packages        |    16 |  2117 |     81% |         13 | `app/diskimagebackend.cpp` 0%, `app/packagetools.cpp` 0%, `core/archives.cpp` 46%                                                                            |
| Preview, gallery and media   |    28 |  5115 |     86% |         33 | `app/mpvvideowidget.cpp` 8%                                                                                                                                  |
| Editor and notes             |     9 |  1760 |     90% |         11 | -                                                                                                                                                            |
| File operations and tools    |    42 |  7826 |     88% |         48 | `app/fileoperations.cpp` 69%                                                                                                                                 |
| Terminals                    |     4 |   638 |     88% |          6 | `app/terminallauncher.cpp` 54%                                                                                                                               |
| Workspaces and Activities    |    23 |  3368 |     93% |         21 | -                                                                                                                                                            |
| Themes and appearance        |    24 |  2602 |     90% |         26 | -                                                                                                                                                            |
| Translations and locales     |     3 |   170 |     93% |          4 | -                                                                                                                                                            |
| Toolbars, menus and keyboard |    38 |  5107 |     91% |         30 | -                                                                                                                                                            |
| Accounts, remote and cloud   |    45 | 12356 |     88% |         37 | `app/mountbackend.cpp` 49%, `core/nextcloudshares.h` 68%, `app/sendbyemaildialog.cpp` 73%, `app/cloudactivitydialog.cpp` 73%, `core/cloudsyncrunner.cpp` 74% |
| Plasma and desktop services  |    26 |  4402 |     88% |         21 | `app/kdeconnectclient.cpp` 0%, `core/filechooser.h` 64%, `runner/opusrunner.cpp` 74%                                                                         |
| Panes, views and navigation  |    41 | 15388 |     86% |         88 | -                                                                                                                                                            |
| **All of `src/`**            |   404 | 86317 |     89% |        276 |                                                                                                                                                              |

## Manual records

Checks that need people, Plasma or real services are documented rather than
automated:

| Record                                                    | What it covers                                                            |
| --------------------------------------------------------- | ------------------------------------------------------------------------- |
| [Edge cases](../EDGE.md)                                  | Scenarios to exercise for each feature, with their automated coverage     |
| [Acceptance: workflows](../acceptance/workflows.md)       | Everyday workflows walked through in M32.01, with friction findings       |
| [Acceptance: integrations](../acceptance/integrations.md) | Each integration's states, the combinations exercised and those not       |
| [Acceptance: consistency](../acceptance/consistency.md)   | Labels, icons and conventions across the interface                        |
| [Acceptance: workloads](../acceptance/workloads.md)       | Large folders, searches and settings, measured                            |
| [Pending tasks](../TODO.md)                               | Checks that need Plasma, KWin or real services, with steps to resume them |
| [Caveats](../CAVEATS.md)                                  | Known limits of implemented features, each with a recommendation          |

## Gaps

Files that tests barely reach, why, and where each gap is followed up:

| Code                                               | Coverage | Why tests don't reach it                                              | Follow-up                                                                               |
| -------------------------------------------------- | -------: | --------------------------------------------------------------------- | --------------------------------------------------------------------------------------- |
| `app/kdeconnectclient.cpp`                         |       0% | Talks to KDE Connect over D-Bus; tests use a fake client              | Manual on Plasma; [KDE Connect settings](../TODO.md#kde-connect-settings-on-plasma-393) |
| `app/diskimagebackend.cpp`, `app/packagetools.cpp` |       0% | Run `udisksctl`, `pkexec` and package tools; tests use fake backends  | Manual; their dialogs are tested with fakes                                             |
| `portal/main.cpp`                                  |       0% | The portal service's `main()`, started by xdg-desktop-portal          | [System file chooser](../TODO.md#system-file-chooser-on-plasma-286)                     |
| `app/mpvvideowidget.cpp`                           |       8% | Draws video through OpenGL, which the offscreen platform lacks        | Manual on Plasma; without OpenGL, playback falls back to Qt Multimedia                  |
| `app/indexbackend.cpp`                             |      34% | Reads a real Baloo index; tests use a fake backend                    | [Baloo search settings](../TODO.md#baloo-search-settings-on-plasma-443)                 |
| `core/archives.cpp`                                |      46% | Tar integrity and protected 7z extraction had no tests                | Tests added in [#470]; unsafe entries in [#473]                                         |
| `app/mountbackend.cpp`                             |      49% | Runs `mount`, FUSE tools and UDisks2                                  | G9 in [integrations](../acceptance/integrations.md#gaps-and-findings); [#471]           |
| `app/main.cpp`                                     |      53% | Options forwarded to a running instance, service and background modes | End-to-end workflows in [#471]                                                          |
| `app/terminallauncher.cpp`                         |      54% | Opens Yakuake over D-Bus and external terminals                       | Manual on Plasma; the providers are tested                                              |
| `app/library*.cpp`, `app/taggingcontroller.cpp`    |   61–64% | Confirmation prompts, and moves tracked while the app runs            | Tagging workflows in [#471]                                                             |
| `app/fileoperations.cpp`                           |      69% | Retrying a failed operation and renames in password-gated folders     | Failure recovery in [#471]; gates in [#473]                                             |
| `core/cloudsyncrunner.cpp`, `app/cloud*.cpp`       |   73–74% | Sync clients and remote servers                                       | G3 and G4 in [integrations](../acceptance/integrations.md#gaps-and-findings)            |

The [archive tests](../../tests/archivestest.cpp) added for this inventory cover
tar integrity through KArchive, truncated and unsupported archives, passwords
containing a NUL character and password-protected 7z extraction. They raise
`core/archives.cpp` from 46% to 80%, measured with the archive, compressed-file
and extraction tests alone. Other gaps are tracked where they were found: the
integration gaps G2 and G4 to G12 in the
[integration acceptance](../acceptance/integrations.md#gaps-and-findings), and
environments the container lacks under
[Not exercised](../acceptance/integrations.md#not-exercised).

## Keeping the matrix current

When a feature ships, add its tests, its edge cases and any manual check, then
rerun the coverage script and update the area table. Extend the area rules in
`tools/testing/coverage-areas.py` when new files land in no area; `--unmatched`
lists them.

## Limits

- **Headless only:** the suite runs offscreen in the dev container, so code that
  needs OpenGL, Plasma, KWin or real services shows as uncovered even when it's
  checked by hand.
- **Lines, not behaviour:** gcov counts executed lines; it says nothing about
  whether their results were checked.
- **One run:** the figures come from one full run. `vimnavigationuitest` failed
  once while another test ran alongside it in the slower instrumented build, and
  passed twice on its own; a flaky test can lower the figures slightly.

[#470]: https://github.com/mikepadiernos/plasma-opus/issues/470
[#471]: https://github.com/mikepadiernos/plasma-opus/issues/471
[#473]: https://github.com/mikepadiernos/plasma-opus/issues/473

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
