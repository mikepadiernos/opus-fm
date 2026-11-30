# M32.01 Review and acceptance

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/28)
![M32.01 Review and acceptance](https://img.shields.io/badge/M32.01-Review%20and%20acceptance-8957e5?style=flat-square)
[![Acceptance records](https://img.shields.io/badge/acceptance-records-3daee9?style=flat-square)](../acceptance/README.md)
![Implemented](https://img.shields.io/badge/Implemented-2ea44f?style=flat-square)

**Goal:** review implemented workflows as a whole, prioritize the remaining
friction and record reproducible acceptance results for every refinement area.

**M32 refinement plans:** **1. Review** → [2. Menus](01-menus.md) →
[3. Layouts](02-layouts.md) → [4. Interaction](03-interaction.md) →
[5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE]
> **Status:** implemented. The review, its findings and the acceptance
> results are recorded in the [acceptance records](../acceptance/README.md).
> The [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.01; its
> issues and the project board track status. This plan is kept as the
> original proposal.

## Contents

- [Problem](#problem)
- [Proposal](#proposal)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

Plasma Opus now spans dual-pane browsing, file operations, previews and
editing, search, tagging, Yazi mode, remote locations, mounts, cloud sync,
Nextcloud and Plasma integrations. Each milestone was verified on its own, but
no pass yet reviews how these workflows behave together, under realistic
workloads, or against the principles that inspired them. Several features also
await checks on a Plasma session or a real Nextcloud server, recorded in
[pending tasks](../TODO.md).

The other M32 subsections refine specific areas, and M32.06 and M32.07 already
plan the startup baseline, workflow inventory, end-to-end exercise,
environment matrix and static analysis. Without a coordinating pass, their
results stay scattered and remaining limitations are easy to lose.

M32.01 asks to:

- review end-to-end file-management workflows and prioritize remaining
  friction;
- refine cross-feature usability, accessibility, keyboard navigation and
  visual consistency;
- tune performance, reliability and resource use across realistic workloads;
- validate KIO, mounts, Plasma, the file chooser portal, Nextcloud, cloud sync
  and any available Plasma Impresario handoff together;
- compare supported workflows with the inspiration principles without assuming
  feature parity;
- record reproducible acceptance results and regression coverage per area;
- classify analyzer findings with the C++ Core Guidelines and KDE/Qt
  conventions, and report analyzer limitations;
- resolve findings and document remaining limitations.

## Proposal

Treat M32.01 as the acceptance layer for M32: it consumes the measurements and
test results of the other subsections and does not repeat them.

| Area                    | Owned elsewhere                                       | M32.01 adds                                            |
| ----------------------- | ----------------------------------------------------- | ------------------------------------------------------ |
| Workflow inventory      | Coverage matrix ([#470][issue-470])                   | Friction review and priorities ([#805][issue-805])     |
| End-to-end exercise     | Success, cancellation, failure ([#471][issue-471])    | Cross-feature consistency ([#806][issue-806])          |
| Startup and performance | Startup baseline ([#477][issue-477])                  | Realistic workloads ([#807][issue-807])                |
| Environments            | Accessibility and desktop matrix ([#472][issue-472])  | Integrations validated together ([#808][issue-808])    |
| Inspirations            | [Inspirations guide](../philosophy/inspirations.md)   | Principle gap comparison ([#809][issue-809])           |
| Acceptance              | Per-plan execution orders                             | Results and regression coverage ([#810][issue-810])    |
| Static analysis         | Tools and security review ([#475][issue-475])         | Guideline mapping, analyzer limits ([#811][issue-811]) |
| Limitations             | [Caveats](../CAVEATS.md) and [edge cases](../EDGE.md) | Resolution and documentation ([#812][issue-812])       |

- Use isolated test data, configuration, home and trash locations and synthetic
  credentials; never use real user data or accounts.
- Record the environment of every result: build type, Qt and KDE Frameworks
  versions, Plasma session or headless container, display scaling and
  available optional dependencies. Report environments that could not be
  exercised rather than treating them as passing.
- Compare with inspirations by principle, such as discoverability, keyboard
  reach or cloud transparency, and adapt gaps to KDE facilities instead of
  copying other interfaces.
- Apply the C++ Core Guidelines where they are compatible with Qt parent
  ownership and KDE conventions. Evaluate open analyzers such as clang-tidy,
  Clazy and Cppcheck, and PVS-Studio only where its licensing and host support
  allow. Testing and analysis reduce risk; they do not prove security.

## Execution order

1. Collect the inventory, startup baseline and environment matrix from M32.06
   and M32.07, then walk through common and experienced workflows. Rank friction
   by frequency and severity and route findings to the owning subsection.
   ([#805][issue-805])
2. Review consistency of labels, shortcuts, focus, states and visuals across
   features, coordinating with the menus, layouts, interaction and settings
   plans. ([#806][issue-806])
3. Exercise realistic workloads, such as large and deep folders, many tabs,
   slow or disconnected remote locations, long transfers, thumbnail-heavy views,
   search indexes and cloud sync. Measure resource use against the baseline.
   ([#807][issue-807])
4. Validate integrations together, including missing, disabled and failing
   components, on Plasma where required. ([#808][issue-808])
5. Compare workflows with the inspiration principles and prioritize gaps.
   ([#809][issue-809])
6. Classify analyzer findings with the guidelines and record each analyzer's
   limitations. ([#811][issue-811])
7. Record reproducible acceptance results and regression coverage for each
   refinement area. ([#810][issue-810])
8. Resolve or triage findings, document remaining limitations in the
   [caveats](../CAVEATS.md) and follow the
   [project workflow](../../CLAUDE.md#project-workflow). ([#812][issue-812])

## Open questions

- Which workflows and workloads are representative enough to accept M32?
- Which Plasma and Nextcloud environments are available for combined
  validation?
- Is PVS-Studio's licensing and host support suitable for this project?

---

[Refinements index](README.md) · Next: [M32.02 Menus](01-menus.md) →

[issue-470]: https://github.com/mikepadiernos/plasma-opus/issues/470
[issue-471]: https://github.com/mikepadiernos/plasma-opus/issues/471
[issue-472]: https://github.com/mikepadiernos/plasma-opus/issues/472
[issue-475]: https://github.com/mikepadiernos/plasma-opus/issues/475
[issue-477]: https://github.com/mikepadiernos/plasma-opus/issues/477
[issue-805]: https://github.com/mikepadiernos/plasma-opus/issues/805
[issue-806]: https://github.com/mikepadiernos/plasma-opus/issues/806
[issue-807]: https://github.com/mikepadiernos/plasma-opus/issues/807
[issue-808]: https://github.com/mikepadiernos/plasma-opus/issues/808
[issue-809]: https://github.com/mikepadiernos/plasma-opus/issues/809
[issue-810]: https://github.com/mikepadiernos/plasma-opus/issues/810
[issue-811]: https://github.com/mikepadiernos/plasma-opus/issues/811
[issue-812]: https://github.com/mikepadiernos/plasma-opus/issues/812
