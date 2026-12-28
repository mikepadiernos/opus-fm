# Plasma Opus File Manager documentation

[![Project README](https://img.shields.io/badge/project-README-3daee9?style=flat-square)](../README.md)
[![Roadmap](https://img.shields.io/badge/roadmap-M01%E2%80%93M34-8957e5?style=flat-square)](ROADMAP.md)
[![Project board](https://img.shields.io/badge/project-board-6e7781?style=flat-square&logo=github)](https://github.com/users/mikepadiernos/projects/3)
[![Caveats](https://img.shields.io/badge/caveats-limitations-bf8700?style=flat-square)](CAVEATS.md)

![Guides](https://img.shields.io/badge/guides-3daee9?style=flat-square)
![Planning](https://img.shields.io/badge/planning-8957e5?style=flat-square)
![Verified records](https://img.shields.io/badge/verified%20records-2ea44f?style=flat-square)
![Caveats and open checks](https://img.shields.io/badge/limitations-bf8700?style=flat-square)

Find the right guide for using, building, planning and contributing to Plasma
Opus File Manager (`opus-fm`). Every document under `docs/` and the translation
guide is listed here. Start with the [project README](../README.md) for
installation and everyday use, or the [development guide](development/README.md)
to build and contribute.

> [!NOTE] M01–M32 are merged into `main`. The latest published version remains
> v0.2.0; use the [roadmap](ROADMAP.md) for merged scope and the
> [release page](https://github.com/mikepadiernos/opus-fm/releases) for
> published versions. Badges use the project palette as a visual aid; status is
> also stated in text. See the [status legend](../legend.md) for board badges.

## Contents

- [User guides](#user-guides)
- [Planning and tracking](#planning-and-tracking)
- [Integrations](#integrations)
- [Behaviour references](#behaviour-references)
- [Contributor material](#contributor-material)
- [Acceptance evidence](#acceptance-evidence)
- [Testing evidence](#testing-evidence)

## User guides

How Plasma Opus File Manager works today and how to set it up.

| Guide                                            | What it covers                                                                      | Milestones                                                                                      |
| ------------------------------------------------ | ----------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------- |
| [Project README](../README.md)                   | Features, installation, customization and safety                                    | [M01–M32](ROADMAP.md#at-a-glance)                                                               |
| [Panes and folders](guides/panes-and-folders.md) | Pane arrangement, moving the second pane, tab bars, folder formats and folder sizes | [M01](ROADMAP.md#m01-core-dual-pane)–[M04](ROADMAP.md#m04-listing-depth-settings)               |
| [Native tagging](guides/tagging.md)              | Library format, tags, fields, search, backups and settings                          | [M23](ROADMAP.md#m23-native-tagging)–[M24](ROADMAP.md#m24-tagging-settings)                     |
| [Yazi mode](guides/yazi-mode.md)                 | Per-pane column browsing, keys, what it keeps, persistence                          | [M25](ROADMAP.md#m25-yazi-mode)–[M26](ROADMAP.md#m26-yazi-mode-settings)                        |
| [Keyboard shortcuts](guides/keyboard.md)         | Shortcut editor, conflicts, defaults, global keys, keyboard map                     | [M31](ROADMAP.md#m31-keyboard-shortcut-settings)                                                |
| [Translations](../po/README.md)                  | Language settings, catalogue extraction, installation, fallback                     | [M13](ROADMAP.md#m13-translations)–[M14](ROADMAP.md#m14-translation-settings)                   |
| [Branding](BRANDING.md)                          | Name, logo, icons, startup presentation and asset licensing                         | [M19](ROADMAP.md#m19-branding)–[M20](ROADMAP.md#m20-branding-settings)                          |
| [Screenshots](screenshots/README.md)             | Captured views and how they were made                                               | Captured after [M18](ROADMAP.md#m18-theme-settings) and [M20](ROADMAP.md#m20-branding-settings) |

## Planning and tracking

The roadmap defines milestone scope and completion; the
[project board](https://github.com/users/mikepadiernos/projects/3) tracks issue
status. The other documents record what the board's issues leave open.

```mermaid
flowchart TD
    Direction["Scope, inspirations and interface design"] --> Roadmap
    Refinements["M32 refinement records"] -.->|design and implementation| Roadmap
    Roadmap["Roadmap: milestones and features"] --> Board["Project board: issue status"]
    Board -->|Completed or Merged| Roadmap
    Board --> TODO["Pending tasks: blocked work and handoffs"]
    Board --> BUGS["Reported bugs: [bug] issues"]
    Board --> CAVEATS["Caveats: [caveat] issues"]
    EDGE["Edge cases: test candidates"] -.->|if confirmed| BUGS
```

### Direction and plans

| Document                                      | What it covers                                      |
| --------------------------------------------- | --------------------------------------------------- |
| [Scope and objective](philosophy/scope.md)    | Product direction and boundaries                    |
| [Inspirations](philosophy/inspirations.md)    | Sources and their influence                         |
| [Interface design](philosophy/designs.md)     | Target structure, panes, toolbars and workspaces    |
| [Roadmap](ROADMAP.md)                         | Architecture, milestone status and planned features |
| [M32 refinement plans](refinements/README.md) | Merged milestone design and implementation records  |

#### M32 refinement plans and related proposals

1. [Review and acceptance](refinements/00-review-and-acceptance.md)
2. [Menus](refinements/01-menus.md)
3. [Layouts](refinements/02-layouts.md)
4. [Interaction](refinements/03-interaction.md)
5. [Settings](refinements/04-settings.md)
6. [Performance and startup](refinements/05-performance.md)
7. [Functional and security testing](refinements/06-testing.md)

Related proposals:
[Code health refactor plan](refinements/07-code-health-refactor-plan.md) ·
[Code health issue drafts](refinements/08-code-health-issue-drafts.md) ·
[December 2026 code review](refinements/09-code-review-2026-12.md)

### Status and tracking

| Document                                                           | What it tracks                                              |
| ------------------------------------------------------------------ | ----------------------------------------------------------- |
| [Project board](https://github.com/users/mikepadiernos/projects/3) | Issue status from Backlog to Merged                         |
| [Status legend](../legend.md)                                      | Shared badge meanings and colors                            |
| [Pending tasks](TODO.md)                                           | Blocked work and handoffs                                   |
| [Reported bugs](BUGS.md)                                           | Bug reports and completion status                           |
| [Caveats and limitations](CAVEATS.md)                              | Restrictions, dependencies and workarounds                  |
| [Edge cases](EDGE.md)                                              | Potential boundary conditions and test scenarios            |
| [Acceptance records](acceptance/README.md)                         | Historical M32.01 review, workload and integration evidence |
| [Testing records](testing/README.md)                               | Completed M32.07 coverage, security and privacy evidence    |

> [!IMPORTANT] Refinement plans preserve design proposals; pending tasks are
> residual verification handoffs; edge cases are test candidates, not confirmed
> bugs. Development branches can contain work not yet on `main`.

## Integrations

![Integration plans](https://img.shields.io/badge/integration-plans-3daee9?style=flat-square)

These plans extend [M27](ROADMAP.md#m27-integrations),
[M28](ROADMAP.md#m28-integration-settings) and the Nextcloud milestones
[M29](ROADMAP.md#m29-nextcloud-integration) and
[M30](ROADMAP.md#m30-nextcloud-settings). Each plan marks what is already
implemented, such as the KDE foundations, the M27 integrations and their M28
settings, and the M29 Nextcloud integration and its M30 settings. The shared
Plasma Impresario workflows are still planned.

| Plan                                                         | What it covers                                                   |
| ------------------------------------------------------------ | ---------------------------------------------------------------- |
| [KDE Plasma](integrations/kde-plasma.md)                     | Desktop integration plans and boundaries                         |
| [Plasma Impresario](integrations/plasma-impresario.md)       | Mail, calendar, notes and shared file workflows                  |
| [Plasma design system](integrations/plasma-design-system.md) | Cross-app appearance tokens, profile safety and interop contract |
| [Nextcloud](integrations/nextcloud.md)                       | Nextcloud app workflows and considered features                  |
| [Plasma Opus Mail Client](integrations/opus-mc.md)           | File and mail handoffs, shared notes and suite proposals         |
| [Plasma Opus Kandies](integrations/plasma-opus-kandies.md)   | Themes, Starkly, launcher and panel widgets with Plasma Opus     |
| [FileCentipede downloads](integrations/filecentipede.md)     | Download manager features, entry points and design decisions     |

## Behaviour references

These inventories describe a reviewed Max File Manager checkout, not current
Plasma Opus File Manager behaviour or necessarily the latest upstream version.
The application adapts the reference to KDE; use the roadmap for implementation
status.

| Reference                                        | What it covers                                                                   |
| ------------------------------------------------ | -------------------------------------------------------------------------------- |
| [User interface](parity/ui.md)                   | Upstream layout, views, commands, dialogs, preference defaults and visual design |
| [Backend and file operations](parity/backend.md) | Upstream storage, modules, IPC surface and known quirks                          |

## Contributor material

| Document                                                | What it covers                                                                                    |
| ------------------------------------------------------- | ------------------------------------------------------------------------------------------------- |
| [Development guide](development/README.md)              | Building, testing, dev container, mise tasks, conventions and workflow                            |
| [Documentation structure](development/documentation.md) | Page templates, status badges, colors and link conventions                                        |
| [Project instructions](../CLAUDE.md)                    | Authoritative conventions, project workflow, branches and issue handling                          |
| [Release notes template](releases/TEMPLATE.md)          | Starting point for GitHub release notes                                                           |
| [Rust prototype](development/rust-prototype.md)         | M21 query-parser pilot, M23 tagging and M32 hotspot evaluations, and criteria for later Rust work |
| [Qt Widgets and Qt Quick](development/qt-quick.md)      | Toolkit decision, Qt Quick embedding rules and criteria for candidates                            |
| [Settings pages](development/settings-pages.md)         | Conventions for Preferences pages, their helpers and the tests that enforce them                  |
| [Startup profiling](development/performance.md)         | Profiling startup and Preferences, the baseline and M32.06 results                                |
| [Build performance](development/build-performance.md)   | Build-time baseline, bottlenecks and options for faster development builds                        |
| [Core benchmarks](development/core-benchmarks.md)       | Benchmarks of per-item core code and the faster search ranking                                    |
| [Translations](../po/README.md)                         | Extracting messages and updating language catalogues                                              |
| [Screenshots](screenshots/README.md)                    | Capture conditions and file names to keep when updating screenshots                               |

## Acceptance evidence

The acceptance index describes the M32.01 headless review. Its dated records
remain useful as historical evidence; later M32.07 verification is in the
testing records.

| Record                                                     | What it covers                                                 |
| ---------------------------------------------------------- | -------------------------------------------------------------- |
| [Acceptance overview](acceptance/README.md)                | Scope, environment, outcomes and links to follow-on testing    |
| [Static analysis](acceptance/analysis.md)                  | M32.01 analyzer evaluation and findings                        |
| [Consistency and accessibility](acceptance/consistency.md) | Labels, icons, interface conventions and accessibility checks  |
| [Inspirations comparison](acceptance/inspirations.md)      | Supported workflows compared with product principles           |
| [Integration validation](acceptance/integrations.md)       | Available, missing, disabled and failing integration scenarios |
| [Workflow review](acceptance/workflows.md)                 | M32.01 workflow inventory, findings and their resolution       |
| [Workloads](acceptance/workloads.md)                       | Large-folder, search and settings measurements                 |

## Testing evidence

| Record                                           | What it covers                                                     |
| ------------------------------------------------ | ------------------------------------------------------------------ |
| [Testing overview](testing/README.md)            | M32.07 scope and links to completed verification records           |
| [Coverage](testing/coverage.md)                  | Feature map, automated tests, historical line coverage and gaps    |
| [Trust boundaries](testing/security.md)          | Security-sensitive inputs, findings and residual limits            |
| [Privacy](testing/privacy.md)                    | Synthetic credentials, storage, backups and privacy limitations    |
| [Analysis and dependencies](testing/analysis.md) | Static analyzers, dependency checks and unavailable tooling        |
| [Sanitizers](testing/sanitizers.md)              | ASan, UBSan and ThreadSanitizer runs and limits                    |
| [Continuous integration](testing/ci.md)          | CI jobs, required checks and candidates for further jobs           |
| [Workflow walkthroughs](testing/workflows.md)    | Native desktop, keyboard, accessibility and usability observations |
