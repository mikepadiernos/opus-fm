# Startup and settings profiling

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Development guide](https://img.shields.io/badge/guide-development-3daee9?style=flat-square)](README.md)
[![M32.06 Performance](https://img.shields.io/badge/M32.06-Performance%20and%20startup-8957e5?style=flat-square)](../refinements/05-performance.md)
[![Issue #477](https://img.shields.io/badge/issue-%23477-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/477)

Plasma Opus can record how long it takes to start, to open Preferences and to
show each of its pages, with its memory use at each step. This document
explains how to record and compare those profiles, and keeps the baseline
that the [M32.06 performance plan](../refinements/05-performance.md) measures
changes against.

> [!NOTE]
> Recording is off unless `OPUSFM_STARTUP_PROFILE` is set. Otherwise a mark
> does nothing but check whether recording is on, and no file is written.

## Contents

- [Recording a profile](#recording-a-profile)
- [Marks](#marks)
- [Benchmark script](#benchmark-script)
- [Baseline](#baseline)
- [Findings](#findings)
- [Targets](#targets)
- [Changes measured](#changes-measured)
- [Checks](#checks)
- [Limits](#limits)

## Recording a profile

Set these environment variables when starting Plasma Opus. A flag is on for
any value except an empty one or `0`.

| Variable                          | Effect                                                                     |
| --------------------------------- | -------------------------------------------------------------------------- |
| `OPUSFM_STARTUP_PROFILE=FILE`     | Turns recording on; each run appends one line of JSON to `FILE`            |
| `OPUSFM_STARTUP_PROFILE_SETTINGS` | Opens Preferences through its action once the panes have listed folders    |
| `OPUSFM_STARTUP_PROFILE_PAGES`    | Then shows every page of Preferences in turn; needs the settings flag      |
| `OPUSFM_STARTUP_PROFILE_QUIT`     | Quits after the last step; otherwise the run is written when the app quits |
| `OPUSFM_STARTUP_PROFILE_LABEL`    | Recorded with the run, such as the machine or the change being measured    |

Each line holds the run's details and its marks:

```json
{"run":{"label":"laptop","version":"0.2.0","qt":"6.11.2","build":"release",
"platform":"wayland","desktop":"KDE","kernel":"6.8.0","arch":"x86_64",
"cpus":8,"time":"2026-12-02T19:00:46Z","settings":true,"pages":true,
"origin":"process"},
"marks":[{"name":"main","ms":225.4,"rssKiB":31220,"peakKiB":31220},…]}
```

The line is written without breaks; it is wrapped here to fit. Times are in
milliseconds since the process started, read from `/proc/self/stat`, so the
first mark includes loading the shared libraries. When that file can't be
read, `origin` is `main` and times start in `main()`. Memory is the resident
set (`VmRSS`) and its peak (`VmHWM`) from `/proc/self/status`.

Only a normal start that shows the window is profiled in full. A start as the
D-Bus file manager service, or in the background for cloud sync or remote
drives, writes nothing; a start hidden in the system tray writes only the
marks up to `window-constructed`, when the app quits.

## Marks

The marks follow one another in this order. A step's time is the difference
from the previous mark.

| Mark                   | Recorded                                                                     |
| ---------------------- | ---------------------------------------------------------------------------- |
| `main`                 | First in `main()`: everything before it is loading libraries and static data |
| `application`          | After `QApplication` is constructed                                          |
| `command-line`         | After the command line is parsed                                             |
| `settings-read`        | After the configuration is checked and the layout direction applied          |
| `window-requested`     | Before the main window is constructed                                        |
| `window/STEP`          | During the first window's constructor; see below                             |
| `window-constructed`   | After the constructor returns                                                |
| `window-shown`         | After `show()` returns                                                       |
| `window-exposed`       | After the first frame of the window is drawn                                 |
| `window-interactive`   | When the event loop next runs, so input would be handled                     |
| `panes-ready`          | When no visible pane is listing a folder; `panes-timeout` after 30 s         |
| `settings-requested`   | Before Preferences is triggered                                              |
| `settings/…`           | During the dialog's constructor; see below                                   |
| `settings-constructed` | After the action returns with the dialog                                     |
| `settings-exposed`     | After the dialog's first frame is drawn                                      |
| `settings-ready`       | When the event loop next runs; `settings-timeout` after 30 s                 |
| `page:ICON`            | After each page is shown, its layout handled and the dialog repainted        |
| `done`                 | After the last step                                                          |

The window's steps are `begin`, `configuration`, `panes`, `places`, `panels`,
`status-bar`, `actions`, `services`, `workspaces`, `xmlgui`, `panel-layout`
and `settings-applied`. Each is marked after the work it names, so
`window/actions` is the time taken by `setupActions()`.

The dialog's steps are `begin`, then `page:ICON` after each group's tabs are
built, then `notes`, `checks`, `accessibility`, `search` and `end`. A group is
named by its icon, as in `showPage()`: `configure` is General,
`preferences-desktop-locale` Translation, `document-save` Backup, `window`
Interface, `preferences-desktop-theme` Themes, `org.kde.opusfilemanager`
Branding, `view-list-icons` View, `view-file-columns` Yazi Mode,
`input-keyboard` Keyboard, `application-menu` Context Menu,
`package-x-generic` Archives, `folder` Files, `tag` Tagging, `view-grid`
Workspaces, `view-preview` Gallery, `view-pim-notes` Editor,
`utilities-terminal` Tools, `plasma` KDE Plasma, `applications-other`
Applications, `folder-cloud` Remote and Cloud and `security-high` Security.

`StartupProfileTest` covers reading `/proc`, the clock, the file format and a
file that can't be written. `StartupProfilerTest` covers the order of the
marks through a listed folder and every page of Preferences, a missing dialog
and a dialog that never appears.

## Benchmark script

`tools/benchmark/startup.py` runs Plasma Opus repeatedly and summarises the
results. Each run has its own D-Bus session, through `dbus-run-session`, and
its own home, configuration, cache, data and state folders, so it never reads
or changes yours. The profile's home folder, which both panes open, holds
200 small files by default.

```sh
# Ten measured runs of each mode, showing every page of Preferences
tools/benchmark/startup.py --binary build/bin/opus-file-manager \
    --runs 10 --modes first,warm --pages --label laptop \
    --output startup-profile.jsonl
# Medians, 90th percentiles and memory per mode, as Markdown
tools/benchmark/startup.py --summarize startup-profile.jsonl --markdown
```

| Mode    | Each measured run                                                                      |
| ------- | -------------------------------------------------------------------------------------- |
| `first` | Starts with a new profile, as after installing, including building KDE's service cache |
| `warm`  | Reuses one profile, started once before the measured runs                              |
| `cold`  | Like `warm`, after dropping the kernel's page cache; needs `--drop-caches` and sudo    |

Other options: `--settings` opens Preferences without visiting the pages,
`--files N` changes the number of files, `--config DIR` copies a
configuration into each profile, `--no-dbus-session` uses the current session
and `--keep` keeps the profiles. Run `--help` for the full list.

> [!TIP]
> Compare builds of the same type on the same machine and session, with the
> same options, and alternate them when the machine is noisy. Summaries group
> runs by label, mode and build type, so give each build its own label.

## Baseline

Recorded on 2 December 2026 with a Release build of 0.2.0, without ccache, in
the Fedora 44 [dev container](README.md#dev-container): Qt 6.11.2, arm64 Linux
6.8 on 4 CPUs, the `offscreen` platform, no Plasma session, 200 files and 10
measured runs of each mode with `--pages`.

| Mark                 | First run median ms | p90 ms | Warm median ms | p90 ms |
| -------------------- | ------------------: | -----: | -------------: | -----: |
| `main`               |               230.5 |  266.3 |          227.2 |  239.3 |
| `window-constructed` |               433.4 |  478.8 |          388.3 |  411.7 |
| `window-interactive` |               476.3 |  528.3 |          414.5 |  435.9 |
| `panes-ready`        |               523.7 |  575.4 |          461.6 |  490.0 |
| `settings-ready`     |               815.8 |  863.4 |          767.3 |  817.7 |
| `done`               |              1007.7 | 1051.6 |          954.7 |  999.1 |

In a warm run, these steps took longest. Each is the median of the step
across runs, and its share is of the time to an interactive window or of
opening Preferences, from `settings-requested` to `settings-ready`, which took
294.5 ms.

| Step                                                | Median ms | Share                           |
| --------------------------------------------------- | --------: | ------------------------------- |
| Before `main`                                       |     227.2 | 55% of `window-interactive`     |
| `window/actions`                                    |      74.1 | 18% of `window-interactive`     |
| `window/panes`                                      |      28.8 | 7% of `window-interactive`      |
| `panes-ready`, listing 200 files                    |      46.1 | After the window is interactive |
| The dialog's constructor, `begin` to `end`          |     239.6 | 81% of opening Preferences      |
| Translation, `preferences-desktop-locale`           |      64.7 | 22% of opening Preferences      |
| Showing the dialog, `settings-constructed` to ready |      45.3 | 15% of opening Preferences      |
| `settings/checks`                                   |      32.1 | 11% of opening Preferences      |
| Applications, `applications-other`                  |      31.8 | 11% of opening Preferences      |
| Remote and Cloud, `folder-cloud`                    |      20.8 | 7% of opening Preferences       |

Switching to a page took 2.0 to 22.1 ms, a median of 6.3 ms; KDE Plasma
(22.1 ms), Applications (20.6 ms), Keyboard (18.7 ms) and Remote and Cloud
(18.3 ms) took longest. A first run differed from a warm one mainly in
`window/places` (19.4 ms rather than 0.7 ms) and `window-shown` (21.8 ms
rather than 8.2 ms).

| Mark                 | First run resident MiB | Warm resident MiB |
| -------------------- | ---------------------: | ----------------: |
| `window-interactive` |                  154.8 |             152.8 |
| `panes-ready`        |                  162.9 |             161.0 |
| `settings-ready`     |                  189.4 |             189.3 |
| `done`               |                  194.7 |             194.8 |

The Release build took 7 s to configure and 233 s to build the application
with `-j4`. In a two-run trial before the baseline, a Debug build in the same
container reached `window-interactive` in 407 ms and `settings-ready` in
727 ms, close to Release, which is consistent with most of the time being
spent in libraries rather than in Plasma Opus's own code.

## Findings

Ranked by their measured share:

1. **Loading libraries** takes over half of the time to an interactive
   window. The executable links 58 libraries directly and 425 in all, with
   about 190,000 relocations; `opus-file-manager --version`, which exits
   after reading the command line, takes about 225 ms. libmpv, used only for
   embedded playback, depends on 335 libraries, many of them used by nothing
   else. In a separate test that loaded it after all the others, it still
   took about 135 ms. Loading it on first use rather than at startup is the
   largest single saving available ([#478]); it's now
   [loaded on first use](#loading-libmpv-on-first-use).
2. **Creating the window's actions** in `setupActions()` takes about 74 ms,
   the largest step of the window's constructor ([#478]). Finer marks showed
   the time spread across about 50 groups of actions, none over 8 ms: it's
   the cost of each action's text, icon and shortcuts. The actions stay in
   the constructor, because the XMLGUI menus and toolbars and the shortcuts
   need them before the window is shown.
3. **Building every page of Preferences** takes 82% of the time to open it.
   No single group dominates: Translation, which builds language and region
   lists from all of Qt's locales, is the largest at 22%. Building each group
   when it's first shown, with the search index and checks that need every
   page kept intact, addresses the whole cost ([#479]). Targeted fixes
   [made it faster](#opening-preferences-faster) instead, and building each
   group lazily remains a
   [proposed improvement](../CAVEATS.md#preferences-opening-time).
4. **Memory** grows by about 28 MiB when Preferences opens, mostly for its
   pages; lazy creation should reduce that for a dialog that's only partly
   visited.

## Targets

Each target compares the median of 10 warm runs with this baseline, under the
same conditions. They are goals for M32.06, not test thresholds; ordinary
tests never depend on timing.

| Measure                                            | Baseline median | Target               | Issue  |
| -------------------------------------------------- | --------------: | -------------------- | ------ |
| `window-interactive`                               |        414.5 ms | 20% lower, 332 ms    | [#478] |
| Opening Preferences, `settings-requested` to ready |        294.5 ms | 40% lower, 177 ms    | [#479] |
| Each page's first visit, after lazy creation       |     2.0–22.1 ms | Under 100 ms         | [#479] |
| Resident memory at `window-interactive`            |       152.8 MiB | No more than 5% more | [#478] |

A change that misses a target is still worth keeping if it measurably helps,
provided it preserves behaviour; record the result with it. The
[changes measured](#changes-measured) so far meet both of #478's targets.
Opening Preferences is 30% faster than the baseline, short of #479's 40%
target, and pages are still built when it opens, so the first-visit target
doesn't apply yet.

## Changes measured

Each change was measured under the [baseline](#baseline)'s conditions, with
10 warm runs and `--pages`; the full results are summarised below.

### Loading libmpv on first use

Plasma Opus no longer links libmpv ([#478]). `MpvLibrary` in `src/core/`
loads `libmpv.so` with the major version of the headers it was built against
the first time a player is created, resolves the 15 functions it uses and
keeps the library loaded until the app quits. If it can't be loaded, the
player reports why and playback falls back to Qt Multimedia with a notice, as
when mpv can't start. `MpvPlayerTest` checks that libmpv isn't loaded until
a player is created, and `MpvLoadFailureTest` loads a stand-in libmpv without
its functions to check the error, that loading isn't retried, and the
fallback with its notice.

| Measure                                            |  Baseline |     After | Change |
| -------------------------------------------------- | --------: | --------: | -----: |
| Libraries loaded at startup                        |       425 |       178 |   −58% |
| `opus-file-manager --version`                      |    225 ms |     60 ms |   −73% |
| `main`                                             |  227.2 ms |   57.6 ms |   −75% |
| `window-interactive`                               |  414.5 ms |  223.8 ms |   −46% |
| `panes-ready`                                      |  461.6 ms |  263.0 ms |   −43% |
| Opening Preferences, `settings-requested` to ready |  294.5 ms |  257.8 ms |   −12% |
| `settings-ready`                                   |  767.3 ms |  526.0 ms |   −31% |
| Resident memory at `window-interactive`            | 152.8 MiB | 120.8 MiB |   −21% |

The time before `main` fell from 55% of the time to an interactive window to
26%. Opening Preferences also got faster, probably because resolving symbols
when its code first runs searches fewer libraries, but building its pages is
still most of that time. The
window's longest remaining steps are `window/actions` (69.5 ms),
`window/panes` (26.2 ms) and the first frame, `window-exposed` (12.5 ms).

> [!IMPORTANT]
> Because libmpv is loaded at runtime, packaging tools that find dependencies
> from linked libraries no longer see it. A package built with embedded mpv
> playback must depend on the libmpv runtime, such as `mpv-libs` on Fedora
> or `libmpv2` on Debian and Ubuntu, or playback falls back to Qt Multimedia.

### Opening Preferences faster

Three changes shorten opening Preferences ([#479]):

- **The regional format list** in Translation sized itself to the widest of
  about 600 native locale names, many drawn through font fallback. It's now
  sized for 24 characters, so a longer name shown while it's closed may not
  fit.
- **The sidebar's layout** is chosen before the pages are added, and
  applying the sidebar style only changes it when it differs, so the page
  view is no longer built twice.
- **The Apply and Defaults buttons** are checked once after Preferences
  reloads its own editors. Before, each editor's change checked every page's
  settings again, nine times when the dialog opened.

Measured as 20 warm runs of each build, alternating between them so both
saw the same host load:

| Measure                                             |   Before |    After | Change |
| --------------------------------------------------- | -------: | -------: | -----: |
| Opening Preferences, `settings-requested` to ready  | 268.6 ms | 207.6 ms |   −23% |
| The dialog's constructor, `begin` to `end`          | 216.3 ms | 151.1 ms |   −30% |
| Translation, `preferences-desktop-locale`           |  62.5 ms |   4.8 ms |   −92% |
| Showing the dialog, `settings-constructed` to ready |  42.7 ms |  44.0 ms |    +3% |

Against the baseline's 294.5 ms, opening Preferences is 30% faster, short
of the 40% target. Showing the dialog is within the runs' variation. Looking
up the sidebar's symbolic icons when they're first drawn, rather than when
the dialog is built, saved about 20 ms in the constructor but added about
14 ms to the first frame, so it wasn't kept. The remaining time is spread
across all 21 page groups; see
[Preferences opening time](../CAVEATS.md#preferences-opening-time).

## Checks

These checks keep the measured paths working without timing limits, so they
pass or fail the same way on any machine ([#481]):

| Check                                       | What it does                                                                                                                                                 |
| ------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `opusfm-startup-check`                      | Under `ctest`, runs `startup.py --check` once with `--pages`; fails if the app exits with an error or a mark is missing, repeated, out of order or timed out |
| `opusfm-benchmark-tools`                    | Tests the scripts' checks, comparisons and Ninja log parsing on synthetic data                                                                               |
| `StartupProfileTest`, `StartupProfilerTest` | The marks, the file format and timeouts; see [Marks](#marks)                                                                                                 |
| `MpvPlayerTest`, `MpvLoadFailureTest`       | libmpv loads on first use, and a libmpv that can't be used falls back to Qt Multimedia                                                                       |
| `SettingsDialogTest`                        | Reloading the editors leaves **Apply** and **Defaults** matching the settings                                                                                |
| `corebenchmark`                             | The [core benchmarks](core-benchmarks.md) check their results; their timings are only reported                                                               |

The startup check needs Python 3 and `dbus-run-session`; without them it
isn't added. Ordinary tests don't assert how fast something runs, only that
it happens; the few time checks that remain compare with a designed delay,
such as a transfer's speed limit, or catch only a stall of a minute or more.

To compare two builds, give their runs different labels in one file and pass
both to `--compare`. It lists each mark's median before and after, the
change, and whether the change is larger than the wider of the two
interquartile ranges; a smaller change may be noise:

```sh
tools/benchmark/startup.py --binary before/bin/opus-file-manager --runs 10 \
    --modes warm --pages --label before --output compare.jsonl
tools/benchmark/startup.py --binary after/bin/opus-file-manager --runs 10 \
    --modes warm --pages --label after --output compare.jsonl
tools/benchmark/startup.py --summarize compare.jsonl --compare before after --markdown
```

Run the two builds alternately when the host is busy, as for the
[changes measured](#changes-measured), and compare only runs of the same
build type, mode and options.

## Limits

These limits are tracked in the
[startup profiling coverage](../CAVEATS.md#startup-profiling-coverage)
caveat:

- **No cold runs in the container.** Its `/proc/sys` is read-only, so the page
  cache can't be dropped; record cold runs on a real machine.
- **Offscreen only.** The baseline doesn't include a compositor, GPU drivers,
  Wayland or X11 connections, or Plasma's theme, icons and services.
- **Process age resolution.** The time before `main` is read in clock ticks,
  10 ms on most kernels, so `main` and the total are accurate to about 10 ms;
  the steps after it use a monotonic clock.
- **Normal starts only.** Starting hidden in the tray or as the D-Bus service
  isn't profiled, nor are a second window or a restored workspace with many
  panes.

[#478]: https://github.com/mikepadiernos/plasma-opus/issues/478
[#479]: https://github.com/mikepadiernos/plasma-opus/issues/479
[#481]: https://github.com/mikepadiernos/plasma-opus/issues/481

---

[Development guide](README.md) ·
[M32.06 Performance and startup](../refinements/05-performance.md)
