# M32 Refinements

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![M32 issue](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/28)
[![Project board](https://img.shields.io/badge/project-board-6e7781?style=flat-square&logo=github)](https://github.com/users/mikepadiernos/projects/3)

![Milestone M32](https://img.shields.io/badge/milestone-M32-8957e5?style=flat-square)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

Design and execution records for the merged
[M32 Refinements](../ROADMAP.md#m32-refinements): review and acceptance, menus,
layouts, interaction, settings, performance and testing, guided by the
[interface design](../philosophy/designs.md).

> [!IMPORTANT] M32 and its feature issues are merged into `main`. These
> documents preserve the proposals, implementation notes and evidence; the
> roadmap defines the completed scope, and [pending tasks](../TODO.md) records
> residual verification.
>
> The M32.01 review and acceptance results are in the
> [acceptance records](../acceptance/README.md). The seven subsection plans
> preserve their implementation details and original proposals.

The cross-cutting code-health plans are outside the merged M32 scope. Check
current issue and board state before starting any follow-up, and follow the
[project workflow](../../CLAUDE.md#project-workflow).

## Contents

- [Plans](#plans)
- [Cross-cutting plans](#cross-cutting-plans)
- [M32 execution outline](#m32-execution-outline)

## Plans

Each plan follows the same structure: **Problem**, **Proposal**, **Execution
order** (with issue references) and **Open questions**.

| #   | Plan                                                 | Covers                                                                   | Roadmap                                 | Status                                                                  |
| --- | ---------------------------------------------------- | ------------------------------------------------------------------------ | --------------------------------------- | ----------------------------------------------------------------------- |
| 1   | [Review and acceptance](00-review-and-acceptance.md) | Cross-workflow review, integrations, acceptance results and analyzers    | [M32.01](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 2   | [Menus](01-menus.md)                                 | Menu organization, action state, toolbar discovery, context-menu editing | [M32.02](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 3   | [Layouts](02-layouts.md)                             | Five-region layout, defaults, toolbar customization, restore and scaling | [M32.03](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 4   | [Interaction](03-interaction.md)                     | Accessibility, pane context, states, confirmations, help and motion      | [M32.04](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 5   | [Settings](04-settings.md)                           | Settings navigation, search, validation, defaults and persistence        | [M32.05](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 6   | [Performance and startup](05-performance.md)         | Startup, settings and build-time measurement; Rust evaluation            | [M32.06](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |
| 7   | [Functional and security testing](06-testing.md)     | Coverage matrix, end-to-end, accessibility, security, sanitizers and CI  | [M32.07](../ROADMAP.md#m32-refinements) | ![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square) |

## Cross-cutting plans

These plans improve maintainability and execution safety across implemented
features. They are engineering plans, not roadmap completion markers.

- [Code health refactor plan](07-code-health-refactor-plan.md): staged
  decomposition of large UI coordinators, shared validation helpers and
  traceable edge-case verification, with its baseline, refactor guardrails and
  the result of each phase. Merged under
  [#775](https://github.com/mikepadiernos/opus-fm/issues/775).
- [Code health refactor issue drafts](08-code-health-issue-drafts.md):
  board-ready parent and child issue drafts with acceptance criteria and test
  commands.
- [December 2026 code review](09-code-review-2026-12.md): verified findings
  across the application, build, tests and documentation, the board
  reconciliation and the quick-win plan, each linked to its issue.

## M32 execution outline

This sequence is retained as a record of the original proposal, not as active
work. The [roadmap](../ROADMAP.md#m32-refinements) and project board record
completion.

```mermaid
flowchart TD
    A[1. Establish the baseline] --> B[2. Agree on interaction and layout rules]
    B --> C[3. Implement in vertical slices]
    C --> D[4. Optimize measured bottlenecks]
    D --> E[5. Run cross-feature validation]
    E --> F[6. Close out]
```

1. **Establish the baseline:** inventory existing workflows, tests,
   customizations and dependencies; measure startup and settings performance.
   Record the environment and known limitations before changing behaviour. See
   [review and acceptance](00-review-and-acceptance.md),
   [testing](06-testing.md) and [performance](05-performance.md).
2. **Agree on interaction and layout rules:** map action ownership, pane
   context, defaults, accessibility and existing customizations. Review these
   choices together before changing menus, layouts or controls.
3. **Implement in vertical slices:** start with action state and menus, then
   layout and toolbar customization, followed by interaction and settings.
   Coordinate shared action, help and customization work across the plans;
   include focused tests in each slice rather than waiting until the end.
4. **Optimize measured bottlenecks:** compare with the baseline, apply startup
   and settings improvements, and evaluate Rust only for suitable measured core
   hotspots. The M21 pilot can inform the decision but is not a reason to block
   unrelated refinements if unavailable.
5. **Run cross-feature validation:** execute the functional, accessibility,
   environment and security plan, then validate integrations together and record
   acceptance results per area; investigate findings, retest changes and
   document remaining issues. Testing cannot prove the absence of defects.
6. **Close out:** verify each feature, then follow the
   [project workflow](../../CLAUDE.md#project-workflow) and record blockers or
   caveats as required.

The order was a recommendation, not a requirement to serialize independent work.
Cross-cutting design and testing were intended to happen throughout. Features
outside M32 were excluded and remain subject to future planning.
