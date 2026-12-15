# M32.01 Acceptance records

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Review and acceptance plan](https://img.shields.io/badge/plan-M32.01-8957e5?style=flat-square)](../refinements/00-review-and-acceptance.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Project board](https://img.shields.io/badge/project-board-6e7781?style=flat-square&logo=github)](https://github.com/users/mikepadiernos/projects/3)

These records hold the results of the M32.01 review and acceptance pass: what
was reviewed, how to reproduce it, what was fixed, and what remains open or
could not be exercised ([#810][issue-810]).

> [!IMPORTANT]
> Every result here comes from the headless dev container. Nothing was
> exercised on a Plasma session, with KWin, xdg-desktop-portal, Baloo, a real
> server or a real Plasma Impresario install. Each record lists what it could
> not exercise, the [pending tasks](../TODO.md#m32-refinements) hold the
> handoffs, and none of it is counted as passing.

## Records

| Record                                          | Issue             | Covers                                                                                  |
| ----------------------------------------------- | ----------------- | --------------------------------------------------------------------------------------- |
| [Workflow review](workflows.md)                 | [#805][issue-805] | Workflow inventory, 27 friction findings ranked and routed                              |
| [Consistency and accessibility](consistency.md) | [#806][issue-806] | Label, shortcut, icon and accessible-name checks, and their fixes                       |
| [Realistic workloads](workloads.md)             | [#807][issue-807] | Opt-in benchmark, environment, results and the listing fix                              |
| [Integration validation](integrations.md)       | [#808][issue-808] | Integrations in available, missing, disabled and failing states, and combined scenarios |
| [Inspirations gap comparison](inspirations.md)  | [#809][issue-809] | Supported workflows against the inspiration principles                                  |
| [Static analysis](analysis.md)                  | [#811][issue-811] | clang-tidy, Clazy and Cppcheck results, triage and limitations                          |

## Environment

| Item      | Value                                                                 |
| --------- | --------------------------------------------------------------------- |
| Date      | 2026-11-30                                                            |
| Branch    | `feature/M32-refinements`, based on `main` at `2d04b28`               |
| Host      | Dev container (Fedora 44), arm64, 4 CPUs, 8 GiB, in a Colima VM       |
| Toolchain | GCC 16.2.1, Debug build                                               |
| Libraries | Qt 6.11.2, KDE Frameworks 6.32                                        |
| Platform  | `QT_QPA_PLATFORM=offscreen`; no Plasma session, KWin, portal or Baloo |
| User      | `root` inside the container, so permission-based tests skip           |

## Reproducing

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build-container'
tools/dev-container/run.sh ctest --test-dir build-container --output-on-failure -j4
tools/dev-container/run.sh ctest --test-dir build-container -R 'actionconsistency|filtertest|sessiontest|chooserdialog|mainwindowtest|cloudsyncrunner'
tools/dev-container/run.sh sh -c 'OPUSFM_WORKLOADS=1 QT_QPA_PLATFORM=offscreen build-container/bin/workloadbenchmark'
tools/dev-container/run.sh tools/analysis/run.sh all build-container
```

The test suite ran with 213 of 213 tests passing. A passing CTest test can
contain skipped functions; the
[integration record](integrations.md#container-results) lists every skip and
why. `cloudsyncrunnertest::unreachableRemoteEndsOffline`
is an expected failure that tracks bug [#817][issue-817].

## Results by area

| Area                          | Issue             | Result                                                                                                                         | Status in this pass                                                                                         |
| ----------------------------- | ----------------- | ------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------- |
| Workflow friction             | [#805][issue-805] | 27 findings ranked; F14, F16 and F27 fixed; the rest routed to M32.02–M32.07 or new issues [#818][issue-818]–[#821][issue-821] | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |
| Consistency and accessibility | [#806][issue-806] | 8 automated checks pass; pane views, side panel lists and folder trees named; trash tooltip explains remote locations          | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |
| Realistic workloads           | [#807][issue-807] | First listing of 20,000 files from 38–69 s to about 1.1 s; Compact view switch still 1.4 s ([#821][issue-821])                 | ![Partial](https://img.shields.io/badge/partial-bf8700?style=flat-square) no [#477][issue-477] baseline yet |
| Integrations together         | [#808][issue-808] | Chooser and pane listing failures now reported and tested; unreachable sync remote misreported (bug [#817][issue-817])         | ![Partial](https://img.shields.io/badge/partial-bf8700?style=flat-square) Plasma combinations pending       |
| Inspirations gaps             | [#809][issue-809] | Principles compared and gaps routed without assuming parity                                                                    | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |
| Acceptance and coverage       | [#810][issue-810] | This index; regression tests listed below                                                                                      | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |
| Static analysis               | [#811][issue-811] | 3 analyzers run and triaged; 10 Clazy findings fixed; PVS-Studio not evaluated                                                 | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |
| Findings and limitations      | [#812][issue-812] | Defects fixed with tests; open findings filed or routed; caveats and pending tasks updated                                     | ![Reviewed](https://img.shields.io/badge/reviewed-2ea44f?style=flat-square)                                 |

### Regression coverage added

| Test                                                                | Guards                                                                    |
| ------------------------------------------------------------------- | ------------------------------------------------------------------------- |
| `actionconsistencytest` (8 functions)                               | Labels, shortcuts, toolbar icons and accessible names ([#806][issue-806]) |
| `filtertest::onlyGroupedDetailsUseVariableRowHeights`               | The quadratic listing fix ([#807][issue-807])                             |
| `sessiontest::sanitizedKeepsTheCurrentTabWhenEarlierTabsAreDropped` | Restored sessions keep the current tab (F27)                              |
| `chooserdialogtest::reportsALocationThatCannotBeListed`             | The portal chooser explains a failed listing (G1)                         |
| `mainwindowtest::aFolderThatCannotBeListedIsReportedInTheStatusBar` | A pane reports a failed listing (G5)                                      |
| `cloudsyncrunnertest::unreachableRemoteEndsOffline`                 | Expected failure until bug [#817][issue-817] is fixed (G3)                |
| `workloadbenchmark` (opt-in)                                        | Functional checks for every workload ([#807][issue-807])                  |

### Linked M32 work

M32.01 links these items instead of repeating them. None is complete yet, so
their results are not part of this acceptance pass.

| Item                                         | Issue             | Plan                                                   |
| -------------------------------------------- | ----------------- | ------------------------------------------------------ |
| Workflow and edge-case coverage matrix       | [#470][issue-470] | [M32.07 Testing](../refinements/06-testing.md)         |
| End-to-end operation exercise                | [#471][issue-471] | [M32.07 Testing](../refinements/06-testing.md)         |
| Accessibility and desktop environment matrix | [#472][issue-472] | [M32.07 Testing](../refinements/06-testing.md)         |
| Startup baseline                             | [#477][issue-477] | [M32.06 Performance](../refinements/05-performance.md) |

The [workflow inventory](workflows.md#workflow-inventory) feeds #470, the
[workload results](workloads.md#results) are the first data point to compare
with #477, and the not-exercised lists in each record feed #472.

---

[Docs index](../README.md) ·
[M32.01 Review and acceptance](../refinements/00-review-and-acceptance.md)

[issue-470]: https://github.com/mikepadiernos/plasma-opus/issues/470
[issue-471]: https://github.com/mikepadiernos/plasma-opus/issues/471
[issue-472]: https://github.com/mikepadiernos/plasma-opus/issues/472
[issue-477]: https://github.com/mikepadiernos/plasma-opus/issues/477
[issue-805]: https://github.com/mikepadiernos/plasma-opus/issues/805
[issue-806]: https://github.com/mikepadiernos/plasma-opus/issues/806
[issue-807]: https://github.com/mikepadiernos/plasma-opus/issues/807
[issue-808]: https://github.com/mikepadiernos/plasma-opus/issues/808
[issue-809]: https://github.com/mikepadiernos/plasma-opus/issues/809
[issue-810]: https://github.com/mikepadiernos/plasma-opus/issues/810
[issue-811]: https://github.com/mikepadiernos/plasma-opus/issues/811
[issue-812]: https://github.com/mikepadiernos/plasma-opus/issues/812
[issue-817]: https://github.com/mikepadiernos/plasma-opus/issues/817
[issue-818]: https://github.com/mikepadiernos/plasma-opus/issues/818
[issue-821]: https://github.com/mikepadiernos/plasma-opus/issues/821
