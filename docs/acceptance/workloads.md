# M32.01 Realistic workloads

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Acceptance index](https://img.shields.io/badge/acceptance-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #807](https://img.shields.io/badge/issue-%23807-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/807)
![M32.01 Realistic workloads](https://img.shields.io/badge/M32.01-Realistic%20workloads-8957e5?style=flat-square)

**Goal:** measure performance, reliability and resource use across realistic
workloads, fix what the measurements expose and record the environment, so later
runs can be compared ([#807][issue-807]).

> [!IMPORTANT] There is no startup baseline from [#477][issue-477] yet, so these
> numbers are compared only with the same benchmark run before the fixes. They
> come from a headless container, not a Plasma session, and from one machine.
> Read them as relative measurements, not as targets.

## Contents

- [Running the benchmark](#running-the-benchmark)
- [Environment](#environment)
- [Results](#results)
- [Fixed: quadratic listing in the details view](#fixed-quadratic-listing-in-the-details-view)
- [Fixed: repeated selection reads on every selection change](#fixed-repeated-selection-reads-on-every-selection-change)
- [Fixed: folder metadata parsed on every sort comparison](#fixed-folder-metadata-parsed-on-every-sort-comparison)
- [Fixed: Compact view laid out every name at once](#fixed-compact-view-laid-out-every-name-at-once)
- [Remaining findings](#remaining-findings)
- [Not measured](#not-measured)

## Running the benchmark

The measurements are `tests/workloadbenchmark.cpp`. CTest runs it as
`opusfm-workloadbenchmark`, which skips unless `OPUSFM_WORKLOADS=1` is set, so
the normal suite stays fast. Run it directly to see the results:

```bash
OPUSFM_WORKLOADS=1 build/bin/workloadbenchmark
OPUSFM_WORKLOADS=1 OPUSFM_WORKLOAD_SCALE=0.25 build/bin/workloadbenchmark   # smaller fixtures
OPUSFM_WORKLOADS=1 OPUSFM_WORKLOADS_OUT=results.md build/bin/workloadbenchmark
```

| Variable                | Effect                                                          |
| ----------------------- | --------------------------------------------------------------- |
| `OPUSFM_WORKLOADS`      | `1` runs the measurements; anything else skips them             |
| `OPUSFM_WORKLOAD_SCALE` | Multiplies the item counts of the fixtures, for slower machines |
| `OPUSFM_WORKLOADS_OUT`  | Also writes the results table, in Markdown, to the given file   |

- Fixtures are created in a `QTemporaryDir` with
  `QStandardPaths::setTestModeEnabled(true)`, so the benchmark never touches the
  real home folder, trash or configuration.
- The WebDAV workloads use a local `QTcpServer` that refuses or never answers,
  not a real server; they skip when the `webdav` KIO worker is missing.
- A **window stall** is the longest gap between ticks of a 5 ms timer while the
  workload runs, which approximates how long the interface stops responding.
- Values are reported, not compared with thresholds, because they depend on the
  hardware. Functional checks, such as every item being listed or the sync plan
  stopping for review, still fail the test.

In the dev container:

```bash
tools/dev-container/run.sh sh -c 'OPUSFM_WORKLOADS=1 QT_QPA_PLATFORM=offscreen build-container/bin/workloadbenchmark'
```

## Environment

| Item           | Value                                                           |
| -------------- | --------------------------------------------------------------- |
| Date           | 2026-11-30                                                      |
| Host           | Dev container (Fedora 44) in a Colima VM, arm64, 4 CPUs, 8 GiB  |
| Kernel         | 6.8.0-117                                                       |
| Build          | Debug, GCC 16.2.1                                               |
| Qt             | 6.11.2, `QT_QPA_PLATFORM=offscreen`                             |
| KDE Frameworks | 6.32 (`kf6-kio` 6.32.0)                                         |
| Plasma session | None; no KWin, Baloo or thumbnail cache from a previous session |
| Scale          | `OPUSFM_WORKLOAD_SCALE` unset (1)                               |

## Results

Times are wall-clock milliseconds measured inside the test process after the fix
described below.

| Workload                         | Measure                                                         | Result                              |
| -------------------------------- | --------------------------------------------------------------- | ----------------------------------- |
| Main window, warm                | Construct and show                                              | 138 ms                              |
| Main window, warm                | First folder listed                                             | 208 ms                              |
| Main window, warm                | Resident memory added                                           | 76 MiB                              |
| **Preferences**                  | Construct and show                                              | 231 ms                              |
| 20,000 files                     | `KDirModel` alone, for comparison                               | 608 ms                              |
| 20,000 files                     | `FolderView` alone, all items                                   | 351 ms                              |
| 20,000 files                     | Window pane, all items shown                                    | 262 ms                              |
| 20,000 files                     | Apply a name filter                                             | 19 ms                               |
| 20,000 files                     | Switch to Icons, Cards, Details                                 | 225, 224, 232 ms                    |
| 20,000 files                     | Switch to Compact                                               | 229 ms ([#821][issue-821])          |
| 20,000 files                     | Group the details view by type                                  | 1,574 ms ([#1393][issue-1393])      |
| 20,000 files                     | Sort by size                                                    | 193 ms                              |
| 20,000 files                     | 200 selection moves; select all                                 | 37 ms; 129 ms ([#1032][issue-1032]) |
| 20,000 files with metadata       | Sort by name; filter by label or rating                         | 100 ms; 9 ms ([#1033][issue-1033])  |
| 20,000 files with metadata       | Select by Query: collect paths; `meta:` match in the background | 6 ms; 30 ms ([#818][issue-818])     |
| 5,000 subfolders                 | All shown, one hidden by its metadata                           | 354 ms; longest stall 44 ms         |
| 20,000 files, first listing      | All items shown; longest window stall                           | 1,122 ms; 29 ms                     |
| 64 nested folders                | Open the deepest; folder tree reveals it                        | 76 ms; 227 ms                       |
| 40 tabs of 200 files             | Open and list; longest window stall                             | 359 ms; 308 ms                      |
| 40 tabs of 200 files             | Switch through every tab                                        | 238 ms                              |
| 600 images, Icons view           | Longest stall in 5 s of previews                                | 17 ms; +16 MiB                      |
| Refusing WebDAV server           | Failure reported; longest stall                                 | 20 ms; 7 ms                         |
| Unanswering WebDAV server        | Navigate away to a local folder                                 | 7 ms; longest stall 20 ms           |
| 256 MB copy to the other pane    | Complete; longest stall                                         | 157 ms; 17 ms                       |
| 20,000 files in 100 folders      | File-name and contents search, no index                         | 40 ms; 34 ms                        |
| 5,000 files, local KIO sync pair | Plan the first run (preview)                                    | 36 ms; stops for review             |

### Before and after

The first run, before the fix, on the same container:

| Workload                                   | Before       | After                          |
| ------------------------------------------ | ------------ | ------------------------------ |
| 20,000 files, first listing                | 38–69 s      | about 1.1 s                    |
| 20,000 files, longest window stall         | 1.5–2.7 s    | about 30 ms                    |
| 20,000 files, warm listing                 | about 1.25 s | 262 ms                         |
| 20,000 files, switching between view modes | 1.6–3.7 s    | about 230 ms, Compact included |

## Fixed: quadratic listing in the details view

**Symptom:** the first listing of a folder with 20,000 files took 38 to 69
seconds, with the window frozen for up to 2.7 seconds at a time. This matched
the Yazi mode caveat's "first listing of very large folders is slow" and finding
F16 in the [workflow review](workflows.md).

**Cause:** profiling with gdb showed that `FolderView` set
`setUniformRowHeights(false)` on its details view so group headers could be
taller. `KFilePreviewGenerator::orderItems` calls `visualRect` for each new
batch of items, and without uniform row heights `QTreeView` asks the delegate's
`sizeHint` for every row above it. Each `newItems` batch therefore cost time
proportional to the rows already listed, making the listing quadratic.

**Fix:** `FolderView::applyGroupBy` in `src/app/folderview.cpp` now sets the
grouping and turns uniform row heights on unless the view is grouped. Every
place that changes grouping goes through it. Grouped details views still use
per-row heights, so grouping a very large folder remains slower.

**Regression test:** `filtertest::onlyGroupedDetailsUseVariableRowHeights`.

## Fixed: repeated selection reads on every selection change

**Symptom:** selecting all 20,000 files took about 590 ms before the window
responded again.

**Cause:** each selection change updates the window's actions, status bar and
information panel synchronously, and about eight of those steps each asked
`FolderView::selectedItems()` for the selection, which rebuilt the full item
list every time. `MainWindow::updateActions` also checked each selected file's
archive support twice through `Archives::browseUrl`.

**Fix:** `FolderView` keeps the selected item list until the selection or the
listed items change, and `updateActions` looks archive support up once per MIME
type through `Archives::browseKind`. Action updates stay synchronous, so
actions read or triggered right after a selection change see it. Select all now
takes about 130 ms, and a selection move about 0.2 ms.

**Regression tests:** `filtertest::selectedItemsFollowChangesToTheItems` and
`compressedfiletest::browseUrlPrefersArchiveWorkers`.

## Fixed: folder metadata parsed on every sort comparison

**Symptom:** sorting 20,000 files whose folder has pins, labels and ratings took
about 725 ms.

**Cause:** the folder view's proxy model converted the folder's `.mfm.json`
object on every use: each sort comparison rebuilt two pin lists from JSON
arrays, and each filtered row and painted cell looked labels, ratings, colours
and notes up through nested JSON objects. Finding the item's folder also built a
`QFileInfo` for both sides of every comparison.

**Fix:** `FolderMetadata::Marks` turns a folder's metadata into a pin set and
label, colour, note and rating lookups once, when the metadata loads or is
first needed for another folder. The proxy model uses those lookups and finds
the item's folder from its path text. Sorting now takes about 100 ms.

**Regression tests:** `foldermetadatatest::metadataRoundTripsAndClears`, and
the existing pin, label and rating sorting and filtering tests in `filtertest`.

**Not changed:** a folder's own metadata can hide it from its parent, so the
first listing of a folder reads one metadata file per local subfolder. 5,000
subfolders take about 350 ms in total, spread over the listing with a longest
stall of 44 ms, and folders on remote storage are already skipped, so these
reads stay on the interface thread.

## Fixed: Compact view laid out every name at once

**Symptom:** switching a pane that lists 20,000 files to the Compact view
stalled the window for about 1.3 to 1.4 seconds, against about 200 ms for the
other views.

**Cause:** the Compact view is a wrapping `QListView` whose column widths
depend on every item name, and `QListView` measured all of them in one layout
pass.

**Fix:** the Compact view uses `QListView::Batched` layout with batches of 500
items, so the layout continues between events. Names keep their full widths.
The longest stall after switching is now about 230 ms.

**Regression test:** `filtertest::compactViewLaysOutLargeFoldersInBatches`.

## Remaining findings

| Finding                                                                                                                         | Severity | Routing                                    |
| ------------------------------------------------------------------------------------------------------------------------------- | -------- | ------------------------------------------ |
| Switching 20,000 files to the Compact view took about 1.4 s; fixed: it lays items out in batches                                | Medium   | Fixed, [#821][issue-821]                   |
| Opening 40 tabs at once stalls the window for about 300 ms                                                                      | Low      | M32.06, startup baseline [#477][issue-477] |
| Grouping 20,000 files in the details view by type stalls the window for about 1.6 s; grouped views keep per-row heights         | Medium   | [#1393][issue-1393]                        |
| **Select by Query** with `meta:` criteria read files on the interface thread; fixed: they run in the background with **Cancel** | High     | Fixed, [#818][issue-818]                   |
| An unreachable WebDAV sync remote is reported missing rather than Offline                                                       | Medium   | Bug [#817][issue-817]                      |

## Not measured

- Cold start of the process, startup modes and settings readiness on a Plasma
  session belong to the startup baseline ([#477][issue-477]); the window and
  **Preferences** times above are measured warm, in process.
- Real network latency and bandwidth, SFTP, SMB and Nextcloud servers, and
  `rclone` remotes; the WebDAV workloads use a local socket.
- Baloo indexed search; the container has no Baloo daemon, so only unindexed
  searches are measured.
- Thumbnailers beyond those in the container, GPU rendering, high DPI and
  multiple monitors.
- Long transfers over slow disks; the 256 MB copy runs on the container's
  overlay file system.

See [Not exercised](workflows.md#not-exercised) in the workflow review and the
[pending tasks](../TODO.md#m32-refinements) for the checks that need a Plasma
session.

---

[Acceptance index](README.md) ·
[M32.01 Review and acceptance](../refinements/00-review-and-acceptance.md)

[issue-477]: https://github.com/mikepadiernos/opus-fm/issues/477
[issue-807]: https://github.com/mikepadiernos/opus-fm/issues/807
[issue-817]: https://github.com/mikepadiernos/opus-fm/issues/817
[issue-818]: https://github.com/mikepadiernos/opus-fm/issues/818
[issue-821]: https://github.com/mikepadiernos/opus-fm/issues/821
[issue-1032]: https://github.com/mikepadiernos/opus-fm/issues/1032
[issue-1033]: https://github.com/mikepadiernos/opus-fm/issues/1033
[issue-1393]: https://github.com/mikepadiernos/opus-fm/issues/1393
