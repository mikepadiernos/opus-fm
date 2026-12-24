# M32.03 Layouts

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/28)
![M32.03 Layouts](https://img.shields.io/badge/M32.03-Layouts-8957e5?style=flat-square)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

**Goal:** improve first-run layouts and customization without losing existing
window, panel, toolbar or session choices.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
[2. Menus](01-menus.md) → **3. Layouts** → [4. Interaction](03-interaction.md) →
[5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE] **Status:** merged. Window restore across display changes
> ([#483](https://github.com/mikepadiernos/opus-fm/issues/483)) and pane and
> panel recovery ([#484](https://github.com/mikepadiernos/opus-fm/issues/484))
> are implemented; see
> [Window restore after display changes](#window-restore-after-display-changes)
> and [Pane and panel recovery](#pane-and-panel-recovery). Small windows, large
> text and right-to-left layouts
> ([#464](https://github.com/mikepadiernos/opus-fm/issues/464)), the
> [five-region layout](#five-region-layout)
> ([#583](https://github.com/mikepadiernos/opus-fm/issues/583)) and the
> [first-run defaults review](#first-run-defaults-review)
> ([#461](https://github.com/mikepadiernos/opus-fm/issues/461)) are implemented
> too, and so are [toolbar custom items](#toolbar-custom-items)
> ([#492](https://github.com/mikepadiernos/opus-fm/issues/492)),
> [toolbar revert and reset](#toolbar-revert-and-reset)
> ([#540](https://github.com/mikepadiernos/opus-fm/issues/540)) and the
> [built-in action reference](#built-in-action-reference)
> ([#539](https://github.com/mikepadiernos/opus-fm/issues/539)), and the
> [visual conventions](#visual-conventions)
> ([#462](https://github.com/mikepadiernos/opus-fm/issues/462)). The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.03; its
> issues and the project board track status. The [Proposal](#proposal) is kept
> as the original design.

## Contents

- [Problem](#problem)
- [Window restore after display changes](#window-restore-after-display-changes)
- [Pane and panel recovery](#pane-and-panel-recovery)
- [Small windows, large text and right-to-left](#small-windows-large-text-and-right-to-left)
- [Five-region layout](#five-region-layout)
- [First-run defaults review](#first-run-defaults-review)
- [Toolbar custom items](#toolbar-custom-items)
- [Toolbar widgets and edge placement](#toolbar-widgets-and-edge-placement)
- [Toolbar revert and reset](#toolbar-revert-and-reset)
- [Built-in action reference](#built-in-action-reference)
- [Visual conventions](#visual-conventions)
- [Proposal](#proposal)
  - [Regions](#regions)
  - [Customization mode](#customization-mode)
  - [Proposed toolbar layouts](#proposed-toolbar-layouts)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

Plasma Opus already restores window geometry, pane layouts, sessions and
customized toolbars. Sidebar panels dock on the left or right, and embedded
tools such as the preview, editor, terminal, search and tag panels open below or
beside the file panes. M11 added drag-and-drop editing of the main and pane
toolbars, including the search and location-bar widgets.

The current main toolbar, defined in `src/app/opus-file-managerui.rc`, starts
with **Create New**, copy and move to the other pane, rename and trash, then
undo and a new tab, then view controls (view mode, compact, editor and preview
panel) and **Mount Points**. After an expanding space come folder search, the
filter, the dual and stacked layout toggles and the application menu.

M32.03 asks to:

- restore windows to a usable position after monitor, resolution or scale
  changes, and review splitter and panel behaviour after orientation, maximize,
  hide and swap;
- adapt panes, panels, dialogs and menus to small windows, high DPI, long
  translations and right-to-left layouts;
- implement the five-region [interface design](../philosophy/designs.md) and
  review first-run defaults
  ([#583](https://github.com/mikepadiernos/opus-fm/issues/583));
- extend the toolbar customizer with custom items, per-toolbar revert and reset,
  and a searchable reference of built-in actions;
- harmonize spacing, alignment, icons, labels and visual hierarchy.

## Window restore after display changes

[#483](https://github.com/mikepadiernos/opus-fm/issues/483) keeps restored
windows visible when the displays have changed since a placement was saved: a
display was disconnected, or its resolution or scale changed. Saved placements
are kept for when the display returns, and KWin keeps deciding where windows go
on Wayland.

| Window                | Saved by                                      | Restored on a changed display                                                                                       |
| --------------------- | --------------------------------------------- | ------------------------------------------------------------------------------------------------------------------- |
| Main window size      | KDE Frameworks, for each screen configuration | Unchanged: KDE restores the size saved for the current configuration, and KWin places the window                    |
| Main window placement | The KWin script, for each workspace           | Placed on its current output when the saved output is missing, then moved and shrunk to fit that output's work area |
| Detached second pane  | The workspace layout                          | Moved onto the screen it overlaps most, or the first screen, and shrunk to fit; on Wayland only the size applies    |

- **Fitting:** a window that already lies inside a work area is restored
  unchanged. Otherwise it keeps its size where it fits, moves just far enough to
  lie inside the area and shrinks only when it is larger than the area. A tile
  saved on a missing output is not applied.
- **Saved placements are kept.** While a restored window keeps its fitted
  geometry, saving the workspace keeps the original geometry, so it applies
  again on the next restore once the display is back. Moving or resizing the
  window saves its new geometry.
- **Disconnected displays:** when KWin moves the main window off a display that
  was removed, the KWin script no longer records that move as the workspace's
  placement. Until the user moves or resizes the window, the script keeps
  reporting the saved output and geometry, while virtual desktop and keep-above
  changes are still saved. When KWin moves the window back to its saved output,
  its placement there is recorded again.
- **Window manager placement:** Plasma Opus does not move windows when a display
  returns, and only sets the size of the detached pane window on Wayland, where
  KWin owns window positions.

The KWin script package is now version 2. An installed version 1 is reported
under **Preferences › KDE Plasma › KWin**, where **Update** installs the new
version.

`WindowFit` in `src/core/` fits a rectangle to the available work areas and
decides which geometry to save; it is covered by `WindowFitTest`.
`KWinScriptJsTest` covers fitted restores and disconnected displays against a
simulated KWin, and `MainWindowTest::fitsTheDetachedPaneToAvailableScreens`
restores a detached pane saved off-screen. Behaviour on a real Plasma session,
with physical displays, X11 and Wayland, has not been verified; see the
[KWin script caveat](../CAVEATS.md#devices-packages-and-kwin).

## Pane and panel recovery

[#484](https://github.com/mikepadiernos/opus-fm/issues/484) reviews how pane and
panel sizes behave when the layout changes, and adds ways to recover a pane or
panel that has become too small to use without resetting every size.

| Change                         | Behaviour                                                                                                                                  |
| ------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------ |
| Side-by-side and stacked       | Sizes are saved separately for each orientation, so switching restores the sizes saved for the new one                                     |
| Maximize and restore           | Docked panels squeezed by a smaller window get the size the user gave them back when the window grows again, in proportion to its new size |
| Hiding and showing a panel     | Embedded panels keep their saved share while hidden; the panes keep at least 60% of the space they share with embedded panels              |
| Swapping pane sides            | The panes change places and the dividers stay where they were                                                                              |
| Double-clicking a divider      | The two widgets beside it return to their default balance: panes split evenly, the panes take three quarters beside the terminal or search |
| **Reset Pane and Panel Sizes** | Also returns docked navigation panels to a fifth of the window and the Information panel to a quarter                                      |

- **User choices win.** A panel's remembered size is forgotten as soon as the
  user resizes, moves or floats it, or the sizes are reset, so recovery never
  undoes a deliberate change.
- **Minimum sizes:** rebalancing never shrinks a widget below its minimum size;
  when the space is too small for both, the first widget keeps its minimum.
- **Saved layouts are unchanged.** Rebalancing and recovery change only the
  current sizes; **Save Pane and Panel Sizes** stores them as before.

`PanelExtent` in `src/core/` computes the recovered and rebalanced sizes and is
covered by `PanelExtentTest`. `DockExtentKeeper` and `RebalancingSplitter` in
`src/app/` apply them; `MainWindowTest` covers recovery after the window grows,
double-clicking dividers, swapping pane sides and resetting docked panels.
Maximizing and restoring through KWin on a real Plasma session has not been
verified; the tests resize the window directly.

## Small windows, large text and right-to-left

[#464](https://github.com/mikepadiernos/opus-fm/issues/464) checks that the main
window and dialogs stay usable on small screens, with large text and in
right-to-left layouts. The target is a minimum size that fits 800 × 600 with the
default font and 1024 × 600 with text 1.5 times larger.

| Window                  | Default font, before | Default font, now | Text 1.5×, before  | Text 1.5×, now |
| ----------------------- | -------------------- | ----------------- | ------------------ | -------------- |
| Main window, two panes  | 265 × 375            | Unchanged         | 322 × 422 at 1.75× | Unchanged      |
| **Preferences**         | 924 × 473            | 594 × 255         | 1164 × 660         | 714 × 344      |
| Compare and Synchronize | 560 × 563            | 560 × 407         | 754 × 704          | 754 × 517      |
| Custom Command          | 599 × 478            | Unchanged         | 737 × 555          | Unchanged      |

- **Main window:** at 480 × 400 both panes stay side by side and at least 147
  pixels wide, and toolbar actions that do not fit move to the overflow menu.
  Docked panels raise the minimum by their own minimum size; the widest, the
  Tags panel, needs 695 × 303. Right-to-left layouts have the same sizes.
- **Preferences:** each page now scrolls in both directions when the dialog is
  smaller than the page, instead of holding the dialog at the size of its widest
  and tallest pages. The dialog still opens large enough to show the pages
  without scrolling when the screen allows. While the page shown doesn't fit
  beside the page list, the list collapses to its icons, with the page names as
  tooltips, and expands again once the page fits beside the full list
  ([#824](https://github.com/mikepadiernos/opus-fm/issues/824)). The sizes for
  **Preferences** are those after
  [#226](https://github.com/mikepadiernos/opus-fm/issues/226), which stopped
  pages shrinking below 40 characters by 10 lines; see
  [small windows and long translations](04-settings.md#small-windows-and-long-translations).
- **Compare and Synchronize:** the options and help text scroll in a short
  window, so the results list keeps its room.
- **Other dialogs:** the 18 other dialogs that open without a backend or account
  already fit and are smaller than Custom Command. Dialogs for Nextcloud,
  packages, remote connections, workspaces and keymaps were checked for fixed
  sizes in the code rather than measured.
- **Menus** are left to Qt and the Plasma style, which fit them to the screen.

`AdaptiveScrollArea` in `src/app/` is the scroll area both dialogs use; it is
covered by `AdaptiveLayoutTest`, which also checks the minimum sizes of the main
window, **Preferences**, Compare and Synchronize and Custom Command with the
default font, text 1.5 times larger and a right-to-left layout. Fractional
scaling on real high-DPI displays and real translations on a Plasma session have
not been verified; the tests scale the font instead. See the
[small windows caveat](../CAVEATS.md#small-windows-and-large-text).

## Five-region layout

[#583](https://github.com/mikepadiernos/opus-fm/issues/583) maps the five-region
[interface structure](../philosophy/designs.md#interface-structure) onto the
main window:

- **Header:** the menu bar and main toolbar.
- **Left and right columns:** the window's left and right dock areas.
- **Middle column:** the file panes, with the terminal, search panel, the
  preview in a pane and the editor side panel beside or below them.
- **Footer:** the bottom dock area. It now takes both bottom corners, so a panel
  placed there spans the window under all three columns instead of stopping at
  the side columns.

| Pane            | Left column | Middle column   | Right column | Footer | Outside the regions            |
| --------------- | ----------- | --------------- | ------------ | ------ | ------------------------------ |
| File panes      | No          | Yes             | No           | No     | The second pane pops out       |
| Navigation      | Yes         | No              | Yes          | No     | No                             |
| Information     | Yes         | No              | Yes          | No     | No                             |
| Preview         | **New**     | Yes, in a pane  | Yes          | Yes    | No                             |
| Text editor     | **New**     | Yes, side panel | Yes          | Yes    | Maximized or a separate window |
| Metadata editor | **New**     | No              | Yes          | Yes    | A separate window              |
| Terminal        | No          | Yes             | No           | No     | No                             |
| Search          | No          | Yes             | No           | No     | No                             |
| Tag panel       | **New**     | No              | Yes          | Yes    | No                             |

- **Left of Panes:** the preview, editor, metadata editor and tag panel gain a
  left-column placement in their **Placement** menus and in **Preferences**.
  Dragging the tag panel into the left column saves that placement, as it
  already did for the right column and footer.
- **Saved placements are kept.** The new placement is appended to each stored
  choice, so existing values keep their meaning, and each docked panel's size is
  saved separately for the left column, right column and footer.
- **Sliding and floating panes:** the shortcut hints slide over the active pane,
  and the second file pane, the editor and the metadata editor can open in
  windows of their own.
- **Not changed:** the terminal and search panel stay in the middle column,
  beside or below the file panes, and the metadata editor and tag panel cannot
  replace a file pane. See the
  [region placement caveat](../CAVEATS.md#region-placement-varies-by-pane).

`LayoutRegions` in `src/core/` defines the regions, which regions each pane can
use and the dock area and size key for each; it is covered by
`LayoutRegionsTest`. `FiveRegionLayoutTest` places each of these panels in the
left column and checks that the footer spans the window, that each column and
the footer keep their own panel sizes, that earlier placements keep their
regions and that dragging the tag panel saves its placement. The
[customization mode](#customization-mode) proposal stays outside this roadmap
item.

## First-run defaults review

[#461](https://github.com/mikepadiernos/opus-fm/issues/461) reviewed the layout
a new configuration starts with against the five regions. The defaults were last
set deliberately, so the review keeps them; no saved configuration is changed.

| Part            | Default                                                      | Why it stays                                                     |
| --------------- | ------------------------------------------------------------ | ---------------------------------------------------------------- |
| File panes      | Two panes, stacked, in the middle column                     | Both panes stay wide enough for detailed views on most screens   |
| Navigation      | The Explorer, docked in the left column                      | Keeps Favorites, Places and the Tree together in one panel       |
| Information     | Hidden; opens in the right column                            | Keeps the panes wide until details are needed                    |
| Preview         | Hidden; opens in the right column                            | Sits opposite the navigation, beside the selected files          |
| Text editor     | Opens as a side panel in the middle column                   | Keeps the file panes in view while editing                       |
| Metadata editor | Opens in a separate window                                   | Editing metadata is occasional and needs room for its fields     |
| Tag panel       | Hidden; opens in the right column                            | Groups the supporting panels on the side opposite the navigation |
| Terminal        | Automatic: beside stacked panes and below side-by-side panes | Gives the terminal the longer free edge of the panes             |
| Search          | Shares the terminal's place                                  | Keeps a single tool area beside the panes                        |
| Header          | Menu bar and main toolbar shown                              | Keeps every command discoverable on first run                    |

`FiveRegionLayoutTest::firstRunLayout` pins these defaults, so a later change
has to be deliberate. A future change would apply only to new configurations or
an explicit reset, as the [execution order](#execution-order) requires.

## Toolbar custom items

[#492](https://github.com/mikepadiernos/opus-fm/issues/492) extends the toolbar
customizer to custom items: the scripts and commands saved in **Scripts and
Custom Commands…**. Choose **Customize Main Toolbar** to edit the main toolbar
and both pane toolbars.

- **Adding:** Drag a saved command from the **Toolbar Actions** list onto the
  main toolbar or either pane toolbar. A command can be on the main toolbar and
  on each pane toolbar at once, and dragging it between toolbars moves it.
  Running it still opens its preview first.
- **Arranging and removing:** Drag items along a toolbar to reorder them. To
  remove one, drag it to the **Toolbar Actions** list or right-click it and
  choose **Remove from Toolbar**, which now works on pane toolbars too. A pane
  toolbar's **Customize Toolbar** dialog lists custom items with its other
  entries. To do this from the keyboard, see
  [toolbar items by keyboard](03-interaction.md#toolbar-items-by-keyboard).
- **Labels, icons and styles:** Right-click an item while customizing to choose
  its icon, change or reset its label, or set its button style. Each pane
  toolbar keeps its own choices. Choices made before this change still apply to
  a pane toolbar until it gets its own, and the main toolbar keeps its existing
  ones.
- **Unavailable items:** When a saved command is deleted, or is missing when a
  window opens, its items keep their places as “Name (Unavailable)” with a
  warning icon. Clicking one explains what happened instead of running anything.
  The saved toolbars keep the item, and it works again when a command with the
  same name is saved.

Each toolbar's choices are stored separately in `opus-file-managerrc`:

| Choice                                | Stored in                                                                |
| ------------------------------------- | ------------------------------------------------------------------------ |
| Main toolbar items and order          | `[ToolbarCustomization]` `Actions`                                       |
| Main toolbar labels, icons and styles | `[ToolbarCustomization][Entries][<action>]`                              |
| Pane toolbar items, order and display | `[PaneToolbars][<pane>]` `Actions`, `Visible` and `Hidden`               |
| Pane toolbar labels, icons and styles | `[PaneToolbars][<pane>][Entries][<action>]`, then the main toolbar entry |
| Names shown for unavailable items     | `[ToolbarCustomization][Labels]`                                         |

`ToolbarItemsTest` covers the stored choices.
`MainWindowTest::savedCommandsKeepTheirPlaceOnEveryToolbar` covers adding a
command to the main and a pane toolbar, per-toolbar labels, restarts, deleting
and saving the command again, and removing it from a pane toolbar. See
[toolbar custom items](../CAVEATS.md#toolbar-custom-items) for the limits,
including renamed commands and other open windows.

## Toolbar widgets and edge placement

[#921](https://github.com/mikepadiernos/opus-fm/issues/921) makes each pane's
**Location Bar** an entry in **Customize Main Toolbar**. Add, remove or reorder
it using **Add to Toolbar** and **Items on This Toolbar**, or drag it between
its pane toolbar and the main toolbar. A location bar remains bound to its
original pane. In narrow panes, it temporarily takes the first position so it
remains reachable while navigation buttons overflow; the saved order is
unchanged and is shown while customizing. Full breadcrumbs are centered with the
toolbar controls, with a small edge gap and slightly smaller text.

**Search Field** and saved commands remain in the available-actions list after
placement, so they can be added to the main toolbar and both pane toolbars. Each
pane search field has independent visibility and text, and focusing it activates
its pane before searching. Its scope, filters, history and saved searches still
come from the shared search panel.

Right-click the main toolbar and choose **Toolbar Position** to place it at the
top, bottom, left edge or right edge of the application. Edge placement makes
the toolbar vertical. **Toolbar Labels** offers **Icons Only**, **Labels Beside
Icons**, or **Use Global Setting**. Per-button style overrides still apply.
Placement changes are unavailable while toolbars are locked.

These choices apply immediately and persist in `[ToolbarCustomization]` as
`ToolbarArea` and `ToolbarButtonStyle`. Without overrides, the toolbar uses its
existing KDE placement and the global button style. Resetting the main toolbar
restores top placement and removes the style override; reverting restores the
choices captured when customization began. Pane widget order and visibility use
the existing `[PaneToolbars][<pane>]` entries, so no migration is needed.

`MainWindowTest::paneLocationCanBeReorderedAndRestored`,
`searchFieldCanBeAddedToMultipleToolbars`, `mainToolbarPositionAndLabelsPersist`
and `narrowWindowsOverflowToolbarActions` cover transfers, independent fields,
restarts, placement, reset and narrow panes.

## Toolbar revert and reset

[#540](https://github.com/mikepadiernos/opus-fm/issues/540) adds ways to undo
toolbar edits one toolbar at a time. Toolbar edits are saved as they are made,
and the **Toolbar Actions** panel now says so.

| Action             | Where                                                                                                       | Restores                                                                           |
| ------------------ | ----------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------- |
| **Revert Changes** | The **Toolbar Actions** panel's **Revert Changes** menu, or **Revert Changes to This Toolbar** on a toolbar | The toolbar as it was when **Customize Main Toolbar** was chosen                   |
| **Reset Toolbar**  | The **Toolbar Actions** panel's **Reset Toolbar** menu, or **Reset This Toolbar…** on a toolbar             | The toolbar's default items, labels, icons and button styles, after a confirmation |

- **One toolbar at a time:** each menu lists the main toolbar and both pane
  toolbars. **Revert Changes** is available only for toolbars changed since
  customizing began, and only while customizing. **Reset This Toolbar…** is also
  on a toolbar's context menu outside customization, and is unavailable while
  toolbars are locked. The confirmation defaults to **No**.
- **Other choices are kept:** menu customizations, the names kept for
  unavailable items, the other toolbars and saved commands are not changed.
- **Shared choices:** pane toolbar items that still use the main toolbar's
  labels, icons or styles keep their appearance when the main toolbar is
  reverted or reset, because those choices are copied to the pane toolbar first.
  Resetting a pane toolbar gives its items their own default appearance rather
  than the main toolbar's choices.
- **Pane buttons on the main toolbar** stay there when their pane toolbar is
  reverted or reset. Pane buttons that a main toolbar revert or reset removes go
  back to their pane toolbar.
- **The session ends** when customization does: closing the panel or choosing
  **Customize Main Toolbar** again makes the current toolbars the starting point
  for the next session.

`ToolbarItems::Snapshot` in `src/core/` captures and restores a toolbar's saved
settings; `ToolbarItemsTest` covers it and the shared choices.
`MainWindowTest::toolbarEditsCanBeRevertedAndResetPerToolbar` reverts and resets
the main and a pane toolbar and checks that the other toolbar, the menus and the
shared choices are kept. See
[toolbar revert and reset](../CAVEATS.md#toolbar-revert-and-reset) for the
limits.

## Built-in action reference

[#539](https://github.com/mikepadiernos/opus-fm/issues/539) turns the **Toolbar
Actions** list into a searchable reference of the built-in actions that are not
on a toolbar yet, so they can be added to customized toolbars without resetting
them. Choose **Customize Main Toolbar** to open it.

- **Labelled entries:** each action shows its label and, below it, the menu that
  contains it, such as **Go**, and its shortcut. Its tooltip adds the action's
  description. Actions are sorted by label.
- **Search:** the search field matches every word typed against the label, menu,
  shortcut, description and internal name, ignoring case and accents.
- **New actions:** actions that were not available the last time the toolbars
  were customized, such as those introduced by an update, are listed first in
  bold and marked **New**, and a note above the list counts them. They stay
  marked until customization ends. A first run marks nothing new.
- **Adding without dragging:** select an action and choose **Add to Toolbar**,
  or right-click it, to add it to the end of the main toolbar or a pane toolbar.
  Pressing <kbd>Enter</kbd> or double-clicking adds it to the main toolbar. A
  pane toolbar takes only actions that have a pane counterpart, such as **Back**
  or **Reload**, its **Location Bar**, **Search Field** and saved commands;
  separators and expanding spaces go on the main toolbar only. Toolbars that
  cannot take the selected item are unavailable in the menu.
- **Sliding or floating:** the panel docks on the left or right of the window
  and can be detached as a floating window.
- **Saved layouts are unchanged:** the reference adds an action only when it is
  chosen, and never rearranges or resets a toolbar.

The actions known at the end of each customization session are kept in the
`[ToolbarCustomization]` `KnownActions` entry of the state file
`opus-file-managerstaterc`, not with the toolbar settings.

`ToolbarReference` in `src/core/` matches searches, finds new actions and sorts
entries; it is covered by `ToolbarReferenceTest`.
`MainWindowTest::builtInActionsCanBeFoundAndAddedWithoutDragging` marks an
action new, searches by menu, adds actions to the main and a pane toolbar and a
separator by keyboard, and checks that ending the session remembers the new
action. See [built-in action reference](../CAVEATS.md#built-in-action-reference)
for the limits.

## Visual conventions

[#462](https://github.com/mikepadiernos/opus-fm/issues/462) gives panels,
dialogs and bars one set of spacing, heading and header conventions, taken from
KDE rather than chosen per widget. Fonts, colours and icons still come from the
active style, colour scheme and icon theme.

- **Spacing:** margins and gaps use Kirigami's units, which Plasma applications
  share: 4 logical pixels between closely related controls, 6 in compact rows
  and 8 around panel contents and between status bar items. Single-line bars
  below a view use half the small unit, and groups of buttons in a column are 12
  apart. The values are unchanged; they now come from one place.
- **Headings:** panel titles in the preview, editor, search, terminal and tag
  panels, the Information panel's **Nextcloud server** group, the Yazi preview's
  information title, the shortcut hints title, the font preview's name and the
  synchronization review heading use the bold variant of the current font, so
  titles stand apart from the content below them.
- **Panel headers:** each panel's options or placement menu uses the theme's
  application menu icon, and its hide button the window close icon. Both are
  flat buttons whose tooltip is also their accessible name. The preview panel's
  placement button no longer uses the configure icon, and its close button is
  now **Hide preview panel**, like the other panels.
- **Labels:** ellipses are written as `…`, including on the **Add…** and
  **Edit…** buttons of the ignored names, extension colours and selection filter
  lists in **Preferences**.
- **Colours:** new tags, tag groups and folder colour rules suggest the accent
  colour rather than Breeze's blue, and colour swatches are outlined with the
  colour scheme's mid tone. Image backdrops remain neutral greys.

`UiConventions` in `src/app/uiconventions.h` holds the units and helpers.
`UiConventionsTest` checks that the panels share the header conventions and
scans `src/app/*.cpp` for literal spacing, literal colours and `...`. See
[visual conventions](../CAVEATS.md#visual-conventions) for the limits.

## Proposal

### Regions

Implement the five-region [interface structure](../philosophy/designs.md). Keep
file panes in the middle column, sidebar panes in either side column, and
embedded panes configurable across the side columns, middle column and footer.
Support sliding and floating panes outside the fixed regions.

Preserve existing placements and saved layouts, including file-pane state when
an embedded pane occupies the middle column. Bring the existing search (M21) and
tag (M23) panels into the region model, and integrate later panes as they become
available without blocking this work. M27 shipped office documents as a
read-only preview in the preview panel plus **Open in Office Application**, not
as a separate embedded pane. Track this work in
[#583](https://github.com/mikepadiernos/opus-fm/issues/583).

### Customization mode

Introduce the unified
[customization mode](../philosophy/designs.md#toolbars-and-customization)
separately from application and view modes. While enabled, allow interface parts
and toolbar items to be rearranged by drag and drop without individual toolbar
or panel locks. When disabled, prevent layout and toolbar-content changes while
preserving normal use. Provide keyboard-accessible alternatives and preserve
saved customizations.

Allow toolbars in every region, including above or below each column separately
from file panes. Keep file-pane toolbars customizable, including the movable
search and address-bar widgets that M11 introduced.

### Proposed toolbar layouts

> [!NOTE] These editable defaults do not replace saved toolbars. Brackets mark
> widgets and layout items: `[Separator]` is a divider, and `[Expanding space]`
> pushes following items toward the trailing edge.

#### Toolbars

```text
Main toolbar
├── Create New
├── Copy to Other Pane
├── Move to Other Pane
├── Rename
├── Move to Trash
├── [Separator]
├── Undo
├── New Tab
├── [Separator]
├── Pane Layout
├── View Mode
├── Previews
├── Preview Panel
├── Hidden Files
├── [Expanding space]
├── Open Terminal
├── Open Editor
└── Application Menu
```

```text
Pane toolbar
├── Back
├── Forward
├── Up
├── Reload
├── [Separator]
├── View Mode
├── Zoom
├── Sort
├── Previews
├── Hidden Files
├── Filter
├── [Expanding space]
├── [Address Bar]
├── [Search]
└── Toolbar Customization
```

#### Embedded pane toolbars

These are proposed layouts, not a description of current controls. Show
context-specific actions only when applicable. The search and tag panels already
exist; the toolbars below propose how their controls could be arranged.

```text
Preview toolbar
├── Previous Image
├── Next Image
├── Open Gallery
├── Open
├── Render Text
├── Autoplay
├── [Expanding space]
├── Placement
└── Hide Preview
```

```text
Text editor toolbar
├── Open
├── Save
├── Save As
├── [Separator]
├── Source
├── Visual
├── Markdown Preview
├── Export PDF
├── [Expanding space]
├── Placement
└── Hide Editor
```

```text
Metadata editor toolbar
├── Preview Changes
├── Apply Changes
├── [Expanding space]
├── Placement
└── Close Editor
```

```text
Terminal toolbar
├── New Session
├── Close Session
├── [Expanding space]
├── Terminal Panel Options
└── Hide Terminal
```

```text
Advanced search toolbar
├── [Search Query]
├── [Search Scope]
├── Search
├── Cancel Search
├── [Separator]
├── Open Result
├── Reveal Result
├── [Expanding space]
├── Placement
└── Hide Search
```

```text
Tagging toolbar
├── [Tag Search]
├── Create Tag
├── Edit Tag
├── [Separator]
├── Assign Tags
├── Remove Tags
├── [Expanding space]
├── Placement
└── Hide Tagging
```

Keep metadata preview and confirmation safeguards, editor drafts and terminal
sessions intact when changing placement or hiding a pane. Closing a terminal
session remains distinct from hiding the terminal.

The pane toolbar divider and expanding space are proposed for review; verify
their support in the existing customizer before adopting them as defaults.
Preserve existing main and pane toolbar order, custom items and shortcuts. Keep
overflow keyboard accessible and make action target panes clear.

## Execution order

1. Inventory defaults and saved layouts for both pane orientations, panels, tabs
   and toolbars. Agree on revised defaults and apply them only to new
   configurations or explicitly confirmed resets.
   ([#461](https://github.com/mikepadiernos/opus-fm/issues/461))
2. Establish KDE-native spacing, alignment, icons and visual hierarchy; check
   small windows, high DPI, long translations and right-to-left layouts.
   Preserve theme choices and keep both panes and essential controls usable.
   ([#462](https://github.com/mikepadiernos/opus-fm/issues/462),
   [#464](https://github.com/mikepadiernos/opus-fm/issues/464))
3. Review restore behaviour after monitor, resolution and scale changes, and
   splitter or panel changes after orientation, maximize, hide and swap. Provide
   recovery for unusably small panels without discarding saved geometry or
   overriding window-manager placement.
   ([#483](https://github.com/mikepadiernos/opus-fm/issues/483),
   [#484](https://github.com/mikepadiernos/opus-fm/issues/484))
4. Implement the [five-region layout](#regions) and
   [customization mode](#customization-mode), preserving existing placements and
   saved layouts. ([#583](https://github.com/mikepadiernos/opus-fm/issues/583))
5. Extend the existing customizer for custom items on the main and each pane
   toolbar. Preserve per-toolbar order, labels and icons across restarts, and
   report unavailable items without silently deleting saved choices. Coordinate
   pane targeting and keyboard access with [interaction](03-interaction.md).
   ([#492](https://github.com/mikepadiernos/opus-fm/issues/492),
   [#493](https://github.com/mikepadiernos/opus-fm/issues/493))
6. Provide a searchable, labelled reference for built-in actions, including
   newly introduced actions, as a sliding or floating pane without resetting
   customized toolbars. Add session-level toolbar edit reversion and confirmed
   individual-toolbar reset without changing other toolbars, menus or saved
   commands. ([#539](https://github.com/mikepadiernos/opus-fm/issues/539),
   [#540](https://github.com/mikepadiernos/opus-fm/issues/540))
7. Test restored and new layouts, placements and pane state, missing actions,
   customization mode on and off, keyboard access and reset, screen changes,
   large text and both pane orientations. Keep previous user settings intact in
   regression fixtures.

## Open questions

- ~~Which first-run defaults should change, and which should remain as they
  are?~~ All remain; see the
  [first-run defaults review](#first-run-defaults-review).
- ~~What should toolbar edit reversion include after an explicit save?~~ Edits
  are saved as they are made, so reversion covers the current customization
  session; see [toolbar revert and reset](#toolbar-revert-and-reset).
- How should unavailable custom items be presented without losing them?
- Should the proposed search and tag panel toolbars replace or extend the
  controls those panels already have?

---

[Refinements index](README.md) · ← Previous: [M32.02 Menus](01-menus.md) · Next:
[M32.04 Interaction](03-interaction.md) →
