# M32.04 Interaction

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/28)
![M32.04 Interaction](https://img.shields.io/badge/M32.04-Interaction-8957e5?style=flat-square)
![Development](https://img.shields.io/badge/Development-1f6feb?style=flat-square)

**Goal:** make the application's state and consequences understandable,
accessible and responsive across pane and panel workflows.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
[2. Menus](01-menus.md) → [3. Layouts](02-layouts.md) → **4. Interaction** →
[5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE]
> **Status:** in development. Protection against
> [late results](#late-results)
> ([#489](https://github.com/mikepadiernos/plasma-opus/issues/489)) is
> implemented; the rest of this page is a proposal for review. The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.04; its
> issues and the project board track status.

## Contents

- [Problem](#problem)
- [Late results](#late-results)
- [Proposal](#proposal)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

Plasma Opus runs many asynchronous and multi-pane workflows: two panes with
tabs, embedded panels, KIO operations, searches and previews. Users need to
know which pane an action affects, what happened to each item and why an action
is unavailable, whether they use a mouse, a keyboard or a screen reader.

M32.04 asks to:

- prevent late listing, preview and search results from updating the wrong
  pane, tab or dialog;
- make destructive confirmations, pane source and destination, batch results
  and loading, empty and error states clear;
- review keyboard navigation, focus, screen-reader names, contrast and
  tooltips, reusing M31 shortcuts and KDE accessibility facilities;
- show active filters and their scope, and display long, similar and
  bidirectional filenames clearly;
- improve contextual help and discovery, including keyboard-accessible custom
  toolbar items;
- smooth small workflows such as selection after deleting, moving dropped
  items into a new folder, tab detaching and partial folder sizes, and add an
  operations panel, archive extraction checks and an evaluation of redo;
- compare images side by side and hand documents to an external viewer at
  the previewed page;
- add subtle, optional animations and focused interaction tests.

## Late results

[#489](https://github.com/mikepadiernos/plasma-opus/issues/489) audited the
asynchronous work that reports back to a pane, panel or dialog: listings,
folder sizes, previews, the gallery, searches, checksums, the font preview and
Nextcloud requests. Most of it already ignored results for a folder, item or
request that is no longer shown. These paths did not:

- **Secondary folder errors:** unreadable folder metadata, a folder format that
  can't be saved or a folder size that can't be calculated was reported as a
  listing failure. The pane then dropped a pending reveal, so items it was
  asked to select, for example by **Show in Folder** in the search panel or by
  another application, were not selected. These errors now only appear in the
  status bar; a folder that can't be listed is still treated as before.
- **Live search offer:** after an indexed search, **Search Current Folder
  Live** ran in whichever folder the search panel followed by then. Moving the
  panel to another folder now withdraws the offer. The workspace offer is
  unaffected, because it doesn't depend on the folder.
- **Yazi search status:** the Yazi status row kept reporting a search started
  with its keys after the pane moved to another folder. Leaving the folder now
  clears the row and stops it following that search; the search panel still
  shows the outcome.
- **Occupied space:** **Calculate Occupied Space** now names the item, or
  counts the items, it measured, since the result can arrive after the
  selection or folder changes. Errors name them too.
- **Font installer:** a failure to start the font installer is shown only if
  the same font is still previewed.
- **Cancellation:** progress from a search or checksum operation that is being
  canceled no longer replaces **Canceling…** before the work stops.
- **Deleted folder check:** when KIO reports the shown folder deleted, the view
  checks whether it still exists. A check still running for a folder the view
  has left no longer holds back the check for the new folder.

`MainWindowTest`, `SearchWidgetTest` and `YaziModeUiTest` cover the first four.
See [late results](../CAVEATS.md#late-results) for the limits.

## Proposal

Treat clarity of state as the shared theme: every pane, panel and dialog should
show what it is doing, what it will affect and how to undo or cancel it, without
relying on colour, animation or a pointing device alone.

- Reuse KDE facilities (KIO job reporting, KDE confirmation policies, KDE help
  and accessibility) rather than adding parallel mechanisms.
- Keep user customizations, shortcuts and existing settings unchanged; add
  hints and indicators without mandatory onboarding.
- Coordinate pane targeting and toolbar keyboard access with
  [layouts](02-layouts.md), and broader walkthroughs and accessibility coverage
  with [testing](06-testing.md).

## Execution order

1. Audit keyboard navigation, focus restoration, screen-reader names and
   contrast. Provide configurable bindings to reach or activate each
   [interface region and pane](../philosophy/designs.md), including sliding
   and floating panes. Reuse M31 and KDE facilities without intercepting text
   entry or terminal input. Cover both mouse and keyboard workflows.
   ([#463](https://github.com/mikepadiernos/plasma-opus/issues/463))
2. Clarify pane source and destination using labels rather than colour alone.
   Show active filters, their scope and visible or hidden item counts where
   available. Allow pane switching without losing selection; distinguish
   filtering the listing from searching elsewhere and make quick-filter
   clearing distinct from removal of other filters.
   ([#542](https://github.com/mikepadiernos/plasma-opus/issues/542),
   [#543](https://github.com/mikepadiernos/plasma-opus/issues/543))
3. Improve loading, empty, unavailable and error states, including progress,
   cancellation, skipped items, partial completion and disabled actions. Avoid
   duplicate KIO notifications and never imply cancellation rolls back
   completed work.
   ([#465](https://github.com/mikepadiernos/plasma-opus/issues/465),
   [#488](https://github.com/mikepadiernos/plasma-opus/issues/488))
4. Review confirmations for destructive work and the display of long,
   similar and bidirectional filenames, with a way to inspect the full original
   name. Identify affected items and targets, use safe defaults and avoid
   redundant prompts; preserve real names, KDE policies and operation semantics.
   ([#486](https://github.com/mikepadiernos/plasma-opus/issues/486),
   [#487](https://github.com/mikepadiernos/plasma-opus/issues/487))
5. Improve contextual discovery and accessible tooltips, and provide
   context-sensitive local help where available. Explain missing help and
   respect user-configured shortcuts.
   ([#467](https://github.com/mikepadiernos/plasma-opus/issues/467),
   [#485](https://github.com/mikepadiernos/plasma-opus/issues/485),
   [#541](https://github.com/mikepadiernos/plasma-opus/issues/541))
6. Make custom toolbar items accessible by keyboard and drag and drop. Ensure
   pane actions target the intended pane, retain command preview and
   confirmation, and do not delete the underlying saved command.
   ([#493](https://github.com/mikepadiernos/plasma-opus/issues/493))
7. Prevent late listing, preview and search results from updating the wrong
   context. Retain focus and selection where possible after navigation,
   cancellation or dialog closure.
   ([#489](https://github.com/mikepadiernos/plasma-opus/issues/489))
8. Add subtle transitions only where useful. **Preferences › Themes › Motion
   and Accessibility** already offers **Animations: Follow Plasma, Reduced or
   Off**; build on it rather than adding a separate switch, honour desktop
   motion settings and keep state clear without animation.
   ([#469](https://github.com/mikepadiernos/plasma-opus/issues/469))
9. Add small workflow refinements adapted from
   [Luciole](../philosophy/inspirations.md#luciole--interaction-details):
   select the next item after deleting, sort hidden items last, move dropped
   items into a new folder, open Properties with Alt, drag a tab into a new
   window and mark partial folder sizes. Add an operations panel built on KIO
   jobs, a free-space check before extraction and single compressed files.
   Prototype redo before committing to it, because KIO's undo manager has
   none.
   ([#738](https://github.com/mikepadiernos/plasma-opus/issues/738),
   [#739](https://github.com/mikepadiernos/plasma-opus/issues/739),
   [#740](https://github.com/mikepadiernos/plasma-opus/issues/740),
   [#741](https://github.com/mikepadiernos/plasma-opus/issues/741),
   [#742](https://github.com/mikepadiernos/plasma-opus/issues/742),
   [#743](https://github.com/mikepadiernos/plasma-opus/issues/743),
   [#744](https://github.com/mikepadiernos/plasma-opus/issues/744),
   [#745](https://github.com/mikepadiernos/plasma-opus/issues/745),
   [#746](https://github.com/mikepadiernos/plasma-opus/issues/746),
   [#747](https://github.com/mikepadiernos/plasma-opus/issues/747))
10. Add document and image refinements adapted from
    [Lektra](../philosophy/inspirations.md#lektra--document-viewer-and-keyboard-control):
    compare two images side by side in the gallery with linked zoom and pan,
    and open the previewed document in an external viewer at its current page
    or two documents side by side. Use the page only where the preview
    provider reports it, and launch Lektra only as a separate application.
    ([#763](https://github.com/mikepadiernos/plasma-opus/issues/763),
    [#764](https://github.com/mikepadiernos/plasma-opus/issues/764))
11. Add focused interaction regressions for menu actions, layouts, navigation,
    responsiveness, errors and preserved customizations. Coordinate broader
    walkthroughs and accessibility coverage with [testing](06-testing.md).
    ([#468](https://github.com/mikepadiernos/plasma-opus/issues/468))

## Open questions

- Which pane, filter and partial-result indicators should be persistent?
- Where should context help live, and what should happen when it is missing?
- Which transitions are useful enough to animate?
- Can a custom redo layer stay reliable alongside KIO's undo history and
  remote locations?
- Which preview providers can report the current page, and which external
  viewers accept a page or a side-by-side layout on the command line?

---

[Refinements index](README.md) · ← Previous: [M32.03 Layouts](02-layouts.md) ·
Next: [M32.05 Settings](04-settings.md) →
