# M32 Refinements

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![M32 issue](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/28)
[![Project board](https://img.shields.io/badge/project-board-6e7781?style=flat-square&logo=github)](https://github.com/users/mikepadiernos/projects/3)

![Milestone M32](https://img.shields.io/badge/milestone-M32-8957e5?style=flat-square)
![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

Editable plans for [M32 Refinements](../ROADMAP.md#m32-refinements): review and
acceptance, menus, layouts, interaction, settings, performance and testing,
guided by the [interface design](../philosophy/designs.md).

> [!IMPORTANT]
> These are proposals for review, not implementation or completion
> reports. The roadmap defines scope; the issue and board track status.
> Reconcile accepted scope changes with the roadmap and issues; plan text alone
> does not change their status.
>
> M32.01 is implemented; its results are in the
> [acceptance records](../acceptance/README.md).
> M32.02 is completed; the
> [menus plan](01-menus.md#implemented-menu-layout) records what is implemented.
> M32.03 is in development; the
> [layouts plan](02-layouts.md#window-restore-after-display-changes) records
> what is implemented so far.
> M32.04 is in development; the
> [interaction plan](03-interaction.md#late-results) records what is
> implemented so far, including
> [destructive confirmations](03-interaction.md#destructive-confirmations),
> [operation source and destination](03-interaction.md#operation-source-and-destination),
> [batch outcomes](03-interaction.md#batch-outcomes),
> [application states](03-interaction.md#application-states),
> [workflow accessibility](03-interaction.md#workflow-accessibility),
> [icon-only controls](03-interaction.md#icon-only-controls),
> [filter visibility](03-interaction.md#filter-visibility),
> [difficult filenames](03-interaction.md#difficult-filenames),
> [contextual help](03-interaction.md#contextual-help),
> [context-sensitive help](03-interaction.md#context-sensitive-help),
> [toolbar items by keyboard](03-interaction.md#toolbar-items-by-keyboard),
> [animations](03-interaction.md#animations), the
> [next item after removal](03-interaction.md#next-item-after-removal),
> [hidden items last](03-interaction.md#hidden-items-last),
> [move into new folder](03-interaction.md#move-into-new-folder),
> [Alt opens Properties](03-interaction.md#alt-opens-properties),
> [tabs in new windows](03-interaction.md#tabs-in-new-windows),
> [incomplete folder sizes](03-interaction.md#incomplete-folder-sizes), the
> [operations panel](03-interaction.md#operations-panel), the
> [space before extraction](03-interaction.md#space-before-extraction) check,
> [single compressed files](03-interaction.md#single-compressed-files), the
> [redo evaluation](03-interaction.md#redo-evaluation),
> [image comparison](03-interaction.md#image-comparison),
> [external document viewers](03-interaction.md#external-document-viewers) and
> [interaction regressions](03-interaction.md#interaction-regressions).

Before starting, check issue and board state and follow the
[project workflow](../../CLAUDE.md#project-workflow).

## Contents

- [Plans](#plans)
- [Cross-cutting plans](#cross-cutting-plans)
- [Proposed execution order](#proposed-execution-order)

## Plans

Each plan follows the same structure: **Problem**, **Proposal**, **Execution
order** (with issue references) and **Open questions**.

| #   | Plan                                                 | Covers                                                                   | Roadmap                                 | Status                                                                            |
| --- | ---------------------------------------------------- | ------------------------------------------------------------------------ | --------------------------------------- | --------------------------------------------------------------------------------- |
| 1   | [Review and acceptance](00-review-and-acceptance.md) | Cross-workflow review, integrations, acceptance results and analyzers    | [M32.01](../ROADMAP.md#m32-refinements) | ![Implemented](https://img.shields.io/badge/Implemented-2ea44f?style=flat-square) |
| 2   | [Menus](01-menus.md)                                 | Menu organization, action state, toolbar discovery, context-menu editing | [M32.02](../ROADMAP.md#m32-refinements) | ![Completed](https://img.shields.io/badge/Completed-2ea44f?style=flat-square)     |
| 3   | [Layouts](02-layouts.md)                             | Five-region layout, defaults, toolbar customization, restore and scaling | [M32.03](../ROADMAP.md#m32-refinements) | ![Development](https://img.shields.io/badge/Development-1f6feb?style=flat-square) |
| 4   | [Interaction](03-interaction.md)                     | Accessibility, pane context, states, confirmations, help and motion      | [M32.04](../ROADMAP.md#m32-refinements) | ![Development](https://img.shields.io/badge/Development-1f6feb?style=flat-square) |
| 5   | [Settings](04-settings.md)                           | Settings navigation, search, validation, defaults and persistence        | [M32.05](../ROADMAP.md#m32-refinements) | ![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)       |
| 6   | [Performance and startup](05-performance.md)         | Startup, settings and build-time measurement; Rust evaluation            | [M32.06](../ROADMAP.md#m32-refinements) | ![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)       |
| 7   | [Functional and security testing](06-testing.md)     | Coverage matrix, end-to-end, accessibility, security, sanitizers and CI  | [M32.07](../ROADMAP.md#m32-refinements) | ![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)       |

## Cross-cutting plans

These plans improve maintainability and execution safety across implemented
features. They are engineering plans, not roadmap completion markers.

- [Code health refactor plan](07-code-health-refactor-plan.md): staged
  decomposition of large UI coordinators, shared validation helpers and
  traceable edge-case verification.
- [Code health refactor issue drafts](08-code-health-issue-drafts.md):
  board-ready parent and child issue drafts with acceptance criteria and test
  commands.

## Proposed execution order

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
   environment and security plan, then validate integrations together and
   record acceptance results per area; investigate findings, retest changes and
   document remaining issues. Testing cannot prove the absence of defects.
6. **Close out:** verify each feature, then follow the
   [project workflow](../../CLAUDE.md#project-workflow) and record blockers or
   caveats as required.

The order is a recommendation, not a requirement to serialize independent work.
Cross-cutting design and testing should happen throughout. Review currently
implemented features first; unavailable later features do not block M32 and
should be revisited when they ship.
