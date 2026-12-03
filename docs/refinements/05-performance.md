# M32.06 Performance and startup

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/28)
![M32.06 Performance and startup](https://img.shields.io/badge/M32.06-Performance%20and%20startup-8957e5?style=flat-square)
![Development](https://img.shields.io/badge/Development-1f6feb?style=flat-square)

**Goal:** measurably improve startup and settings responsiveness while
preserving behaviour and avoiding unproven language rewrites.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
[2. Menus](01-menus.md) → [3. Layouts](02-layouts.md) →
[4. Interaction](03-interaction.md) → [5. Settings](04-settings.md) →
**6. Performance** → [7. Testing](06-testing.md)

> [!NOTE]
> **Status:** in development. The [baseline](#baseline)
> ([#477](https://github.com/mikepadiernos/plasma-opus/issues/477)) is
> recorded, and loading libmpv on first use
> ([#478](https://github.com/mikepadiernos/plasma-opus/issues/478)) cut the
> time to an interactive window by 46%. Targeted fixes
> ([#479](https://github.com/mikepadiernos/plasma-opus/issues/479)) made
> opening Preferences 30% faster than the baseline, short of its 40% target.
> Opt-in [build options](../development/build-performance.md)
> ([#677](https://github.com/mikepadiernos/plasma-opus/issues/677)) made a
> Debug build after changing one source file about 72% faster in the dev
> container. [Core benchmarks](../development/core-benchmarks.md)
> ([#480](https://github.com/mikepadiernos/plasma-opus/issues/480)) found
> ranking search results to be the only slow per-item path; it is now 6 to
> 14 times faster in C++, and no hotspot showed enough benefit to integrate
> Rust. Reproducible [checks](../development/performance.md#checks)
> ([#481](https://github.com/mikepadiernos/plasma-opus/issues/481)) profile a
> start through every Preferences page under `ctest`, test a libmpv that
> can't be used, and compare labelled runs, all without timing thresholds.
> The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.06; its
> issues and the project board track status.

## Contents

- [Problem](#problem)
- [Proposal](#proposal)
- [Execution order](#execution-order)
- [Baseline](#baseline)
- [Open questions](#open-questions)

## Problem

Plasma Opus restores sessions, panes, panels and workspaces at startup, and its
Preferences dialog builds all 21 groups of tabbed pages in its constructor
each time it opens. No reproducible baseline yet records how long startup,
opening settings or switching pages take, or how long builds take, so there is
no evidence of where time goes.

The [slow startup and Preferences](../BUGS.md#slow-startup-and-preferences)
bug ([#752](https://github.com/mikepadiernos/plasma-opus/issues/752)) recorded
one-off timings for a Debug build in the headless dev container, not on
Plasma: the main window was shown in about 150 ms and Preferences in about
260 ms. Its fix reads slow settings statuses only when their tab is shown and
skips an unneeded tray probe at startup; building pages when first shown is
left to this plan.

M32.06 asks to:

- profile and benchmark cold and warm startup, settings opening and first-page
  readiness, and set targets against that baseline;
- reduce GUI-thread startup work and speed up settings with measured changes
  such as deferred initialization and lazy page creation;
- measure clean and incremental build times and evaluate improvements;
- prototype Rust for profiled, self-contained core hotspots where benchmarks
  show a benefit;
- add reproducible performance checks and functional regression tests.

## Proposal

Measure first, then change only what the measurements justify, and compare
every change against the same baseline under matching conditions.

- Keep widgets, settings and KIO operations in Qt/KDE. Rust is a candidate only
  for self-contained core logic; the M21 query-parser pilot in
  `rust/searchquery/` (built only with the `OPUSFM_RUST_PROTOTYPE` CMake
  option) and its [evaluation](../development/rust-prototype.md) inform that work.
- Preserve restored sessions, pane readiness, error reporting, unsaved settings
  edits and user-selected startup behaviour.
- Keep ordinary test pass/fail criteria independent of hardware-specific timing.

## Execution order

1. Define reproducible cold and warm runs for first interactive window,
   settings opening and first-page readiness. Record machine, build, session,
   input data, sample counts, timing distributions and memory use. Establish
   targets from the observed baseline rather than inventing thresholds.
   ([#477](https://github.com/mikepadiernos/plasma-opus/issues/477))
2. Profile the baseline, separate GUI-thread work from I/O and external
   dependencies, and rank bottlenecks by measured impact. Record regressions
   and noise before deciding what to change.
3. Defer nonessential startup work where safe, preserving restored sessions,
   pane readiness, error reporting and user-selected startup behaviour.
   Compare results against the same baseline.
   ([#478](https://github.com/mikepadiernos/plasma-opus/issues/478))
4. Improve settings opening and page switching with measured lazy creation
   or safe background loading. Preserve search, validation, unsaved edits,
   Apply/Cancel and immediate effects even on unopened pages.
   ([#479](https://github.com/mikepadiernos/plasma-opus/issues/479))
5. Measure clean and incremental build times, identify bottlenecks and evaluate
   improvements against the same baseline without compromising build
   correctness or the existing CMake workflow.
   ([#677](https://github.com/mikepadiernos/plasma-opus/issues/677))
6. Prototype Rust for suitable profiled, self-contained core hotspots and
   integrate where benchmarks show a benefit. Use a narrow safe interface;
   account for build, packaging and dependency costs. The M21 pilot can inform
   this work. Keep widgets, settings and KIO operations in Qt/KDE.
   ([#480](https://github.com/mikepadiernos/plasma-opus/issues/480))
7. Repeat measurements under matching conditions and add functional regression
   tests for optimized paths, errors and cancellation. Keep ordinary test
   pass/fail criteria independent of hardware-specific timing.
   ([#481](https://github.com/mikepadiernos/plasma-opus/issues/481))

## Baseline

Plasma Opus records a startup profile when `OPUSFM_STARTUP_PROFILE` names a
file: marks from the process start to an interactive window, listed panes,
an open Preferences dialog and each of its pages, with resident memory at
each. `tools/benchmark/startup.py` runs first, warm and cold starts, each
with its own home folder and D-Bus session, and summarises them.
[Startup and settings profiling](../development/performance.md) documents
the marks, the script, the baseline and the targets.

In the headless dev container, a warm Release start reached an interactive
window in a median 414.5 ms and opening Preferences took 294.5 ms. Ranked by
their share:

- loading shared libraries before `main()` took 55% of the time to an
  interactive window, and libmpv alone accounts for much of it;
- `setupActions()` took 18%;
- building every page in the dialog's constructor took 81% of opening
  Preferences, led by Translation at 22%.

The targets are a 20% lower `window-interactive` for
[#478](https://github.com/mikepadiernos/plasma-opus/issues/478), and for
[#479](https://github.com/mikepadiernos/plasma-opus/issues/479) a 40% faster
Preferences with every page's first visit under 100 ms, without timing
thresholds in the ordinary tests. Cold, compositor and Plasma runs aren't
part of the baseline; see
[startup profiling coverage](../CAVEATS.md#startup-profiling-coverage).

## Open questions

- Which hardware, session sizes and environments are representative?
- What improvement targets are justified by the measured baseline?
- Which Rust candidates deliver enough benefit to justify their costs? None
  so far; see the
  [M32 hotspot evaluation](../development/rust-prototype.md#m32-hotspot-evaluation).

---

[Refinements index](README.md) · ← Previous: [M32.05 Settings](04-settings.md)
· Next: [M32.07 Functional and security testing](06-testing.md) →
