# M32.02 Menus

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/28)
![M32.02 Menus](https://img.shields.io/badge/M32.02-Menus-8957e5?style=flat-square)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

**Goal:** make actions easy to find and accurately scoped without replacing KDE
integration or user-customized menus and toolbars.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) → **2.
Menus** → [3. Layouts](02-layouts.md) → [4. Interaction](03-interaction.md) →
[5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE] **Status:** merged. Action-state synchronization
> ([#482](https://github.com/mikepadiernos/opus-fm/issues/482)), the menu
> reorganization ([#458](https://github.com/mikepadiernos/opus-fm/issues/458)),
> toolbar discovery
> ([#460](https://github.com/mikepadiernos/opus-fm/issues/460)) and context-menu
> customization ([#673](https://github.com/mikepadiernos/opus-fm/issues/673))
> are implemented; see [Implemented menu layout](#implemented-menu-layout),
> [Toolbar and pane actions](#toolbar-and-pane-actions) and
> [Context-menu customization](#context-menu-customization). The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.02; its
> issues and the project board track status. The [Proposal](#proposal) is kept
> as the original design.

## Contents

- [Problem](#problem)
- [Implemented menu layout](#implemented-menu-layout)
  - [Inventory](#inventory)
  - [Main menus](#main-menus-as-implemented)
  - [Selected-item context menu](#selected-item-context-menu)
- [Toolbar and pane actions](#toolbar-and-pane-actions)
- [Context-menu customization](#context-menu-customization)
- [Proposal](#proposal)
  - [Proposed menu layout](#proposed-menu-layout)
  - [Behaviour and boundaries](#behaviour-and-boundaries)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

Before M32.02, the menu bar had **File**, **Edit**, **View**, **Go**, **Tags**
and **Settings** menus, plus KDE's **Help** menu, defined in
`src/app/opus-file-managerui.rc`; the file also adds the keyboard map and
shortcut hints toggle to **Help**. Counting the actions listed there at the
time:

| Menu     | Actions | Contents                                                                                                                                                                                                                                       |
| -------- | ------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **File** | 58      | File operations, tools and exports, plus the M27 integrations: mount manager, cloud sync and activity, encryption, network sharing, KDE Connect, email, administrator mode, disk images, app packages and a password-gated folder submenu of 5 |
| **Edit** | 14      | Undo, clipboard, selection (including Yazi mode selection) and filter actions                                                                                                                                                                  |
| **View** | 58      | View modes, workspaces, layout, Yazi mode and panel toggles                                                                                                                                                                                    |
| **Go**   | 28      | Navigation, locations (including Online Accounts, Nextcloud and Plasma Vaults), pane focus, keyboard hints and tabs                                                                                                                            |
| **Tags** | 11      | Tag assignment, fields, the tag panel and library management                                                                                                                                                                                   |

M32.02 reviews this organization as a whole.

M32.02 asks to:

- review main, pane and context menus for logical groups, consistent action
  names and discoverable shortcuts;
- keep menu and toolbar action state synchronized with the active pane,
  selection and location;
- make toolbar and pane actions consistent and discoverable, with overflow in
  narrow windows;
- let users reorder, hide and restore Plasma Opus actions in context menus.

## Implemented menu layout

[#458](https://github.com/mikepadiernos/opus-fm/issues/458) reorganized the
menus in `src/app/opus-file-managerui.rc` (version 82) without renaming any
action. Shortcuts and main toolbar customization are stored outside the menu
layout, so they are kept; because the version increased, KXmlGui replaces a
saved copy of the older menu layout with the new one.

### Inventory

Walking the menu bar of a running window
(`MainWindowTest::menuBarGroupsEveryAction`) shows that every action in the
action collection is reachable from a menu, except these:

- `activate_tab_1` to `activate_tab_9`: shortcut-only tab switching.
- `hamburger_menu`, `search_toolbar` and `reset_toolbar_customization`: toolbar
  and toolbar-context actions.
- `toggle_window_visibility`: the system tray action.
- `manage_remote_connections`, `manage_online_accounts` and
  `manage_nextcloud_accounts`: entries of the lazily populated **Go** submenus.

The test also fixes the menu order and limits each menu to 36 top-level entries,
so a new action has to be placed in a group rather than appended to a long flat
list. Top-level entries, counting each submenu once:

| Menu         | Top level | Actions | Submenus                                                                              |
| ------------ | --------- | ------- | ------------------------------------------------------------------------------------- |
| **File**     | 19        | 34      | Archive, Disk Images and Packages, Send and Share, Password Protection, Export        |
| **Edit**     | 14        | 14      | None                                                                                  |
| **View**     | 31        | 57      | Folder Format, Folder Sizes, Pane Arrangement, Tab Bar, Yazi Mode Options, Workspaces |
| **Go**       | 28        | 30      | Yazi Columns, plus the lazily populated location submenus                             |
| **Tags**     | 11        | 11      | None                                                                                  |
| **Tools**    | 21        | 26      | Compare, Checksums                                                                    |
| **Settings** | 3         | 3       | KDE adds its own configuration actions                                                |
| **Help**     | 2         | 2       | KDE adds its own help and About actions                                               |

Label changes: **Show Places Panel**, **Show Search Panel** and **Show Embedded
Terminal** became **Places Panel**, **Search Panel** and **Embedded Terminal**,
matching the other panel toggles, and the workspace dialog action became
**Manage Workspaces…** inside **View › Workspaces**. Submenus no longer carry
icons of their own.

### Main menus as implemented

```text
Main menus
├── File
│   ├── Create New, New Folder
│   ├── Copy or Move to Other Pane, Rename, Batch Rename,
│   │   Create Symbolic Link, Move to Trash, Delete Permanently
│   ├── Archive
│   │   ├── Compress, Add to Archive
│   │   └── Extract to Other Pane, Extract Protected Archive,
│   │       Test Archive Integrity, Open in Ark
│   ├── Disk Images and Packages
│   ├── Send and Share
│   │   └── Send to Device, Send by Email, Share on Local Network
│   ├── Password Protection
│   ├── Encryption, Act as Administrator
│   ├── Export
│   │   └── Export Listing, as CSV, as PDF
│   ├── Edit Metadata, Properties
│   └── Quit
├── Edit
│   ├── Undo
│   ├── Cut, Copy, Paste, Copy Path
│   ├── Selection actions and Selection Mode
│   ├── Yazi mode selection
│   └── Filter Bar, Clear Filter
├── View
│   ├── View modes and file display toggles
│   ├── Folder Format
│   ├── Folder Sizes
│   ├── Pane layout, swap, link and dimming
│   ├── Pane Arrangement
│   ├── Tab Bar
│   ├── Panel layout and panel toggles, including Tag Panel
│   ├── Yazi Mode, Yazi Mode Options, Vim-style navigation
│   ├── Workspaces
│   │   └── Workspace selector, Restore Layout, Manage Workspaces,
│   │       Activity associations
│   ├── Show or Hide Drop-Down Window
│   └── Open Gallery, Reload
├── Go
│   ├── History, Up, Home, Jump Back, Popular Folders
│   ├── Mount Points, remote, cloud, Online Accounts, Nextcloud,
│   │   Plasma Vaults and Network locations
│   ├── Edit Location, Add to Favorites
│   ├── Pane and panel focus, Keyboard Hints, Yazi Columns
│   └── Tabs
├── Tags
├── Tools
│   ├── Search Folder, Indexing Status
│   ├── Find Duplicates, Content Chart, Calculate Occupied Space,
│   │   Compare, Checksums, Split File, Combine Files
│   ├── Terminal, Atuin history and Custom Commands
│   ├── Editors and office applications
│   └── Mount Manager, Cloud Sync, Cloud Activity, Transfer Queue,
│       Operations
├── Settings
└── Help
```

### Selected-item context menu

The file-listing menu for selected items keeps the KDE-provided open, Open With
and clipboard sections, then separates the Plasma Opus actions into groups.
Actions appear only when they apply to the selection, as before:

1. Folder tools: terminal, Content Chart, favorites, Folder Look and Calculate
   Occupied Space.
2. Archives, disk images and application packages.
3. Tags, metadata and Nextcloud actions for remote items.
4. Password protection, encryption and Send by Email.
5. Copy Path, KDE service actions and Properties.

`MainWindowTest::itemContextMenuSeparatesGroups` checks the grouping. This is
the default order; [Context-menu customization](#context-menu-customization)
lets users change it.

## Toolbar and pane actions

**Settings** keeps **Show Toolbar** after **Customize Main Toolbar** and before
**Show Statusbar**. The XMLGUI layout provides KDE's
`StandardToolBarMenuHandler` merge point so the dynamically rebuilt toolbar
action stays in that group. Standard configuration actions come from KDE's
layout, without duplicating them in the application layout and shifting dynamic
insertion positions. Layout version 88 upgrades older saved menu copies; toolbar
customization and shortcuts remain intact.

`MainWindowTest::toolbarVisibilityKeepsItsSettingsMenuGroup` checks placement
and visibility toggling across menu rebuilds.
`MainWindowTest::legacyUiLayoutKeepsToolbarVisibilityInItsGroup` checks
migration from the previous layout, as tracked in
[#998](https://github.com/mikepadiernos/opus-fm/issues/998).

[#460](https://github.com/mikepadiernos/opus-fm/issues/460) started from a
review of the main and pane toolbars at window widths from 1,100 down to 300
pixels:

- **Overflow already worked.** Both toolbars are `QToolBar`s, which move the
  buttons that do not fit into an overflow button, and a pane narrower than its
  toolbar plus 180 pixels already moves its location bar below the toolbar. The
  overflow button had no tooltip or accessible name, so a screen reader
  announced an unnamed button. `ToolbarOverflow::describe()` now names it **More
  Toolbar Actions** on the main toolbar and on each pane toolbar.
- **The affected pane was not always clear.** Pane toolbar buttons act on their
  own pane, even when it is inactive, while main toolbar and menu actions act on
  the active pane; their tooltips repeated their labels. Pane toolbar tooltips
  now say "this pane", and main toolbar and **View** and **Go** actions say "the
  active pane".
- **Shortcuts were hidden on pane toolbars.** KXmlGui adds an action's shortcut
  to its toolbar tooltip, but pane toolbar actions have no shortcuts of their
  own. Their tooltips now show the matching window shortcut, such as "Go back in
  this pane (Alt+Left)", and follow shortcut changes once they are saved.
- **Names differed.** Pane toolbar **Parent Folder**, **Reload** and **Show
  Previews** are now **Up**, **Refresh** and **Previews**, as in the menus.
  Saved pane toolbars keep working because they store action names, not labels.
  The pane toolbar's **Customize Toolbar** dialog shows each entry's icon.
- **View menu toggles were out of step.** **View › Previews** turned previews on
  or off in both panes but showed neither pane's state, and **View › Show Hidden
  Files** did not follow the pane toolbar's button. Both now apply to and show
  the active pane, as **Show Hidden Files** already applied.

`MainWindowTest` covers these in `paneToolbarsNameTheirPaneAndShortcuts`,
`narrowWindowsOverflowToolbarActions` and `viewTogglesFollowTheActivePane`.
Toolbar placement, per-region toolbars and reset are part of the
[layouts plan](02-layouts.md).

## Context-menu customization

[#673](https://github.com/mikepadiernos/opus-fm/issues/673) extends the M02
action choices on **Preferences › Context Menu › Actions**. The list of entries
is now in menu order:

- **Show or hide:** check an entry to show it. Hidden entries are stored in
  `HiddenContextActions`, as before, so existing choices are kept.
- **Reorder:** drag an entry, or select it and use **Move Up** or **Move Down**.
  The order is stored in `ContextMenuOrder`; an empty value is the default
  order, so later releases can change the default for users who have not
  customized it.
- **Reset:** restores the default order and shows every entry. **Defaults** in
  the dialog also resets them, together with the rest of the page.

One order serves both file-listing menus. Each menu shows the entries that apply
to it, such as **Create New** and **Reload** on empty space or **Cut** and
**Rename** for selected items, in the saved order. Entries keep their group, and
a separator is shown wherever consecutive entries belong to different groups, so
moving **Properties** to the top gives it a separator of its own. The other
options on the page, such as **Delete Permanently** or the **Copy To** and
**Move To** menus, still decide whether an entry has anything to show.

Boundaries:

- **KDE service menus move as one block.** The **KDE Service Menus and Plugins**
  entry can be moved but not hidden here. Its contents keep the order KDE gives
  them, and the **Service Menus** tab keeps choosing which of them Plasma Opus
  shows, separately from Dolphin's settings.
- **Entries are groups of related actions** where those actions always appear
  together: **Open Terminal Here** with **Open Terminal With**, the archive
  actions, and the password-protection actions, for example. Each KDE-provided
  section, such as **Open With** or the **Metadata** submenu, stays intact.
- **Edit is now its own entry.** **Edit** and **Edit With** were shown or hidden
  with **Open With**; they now have an entry of their own, so a saved choice to
  hide **Open With** no longer hides them.
- **The locked-folder menu is fixed.** A password-gated folder that is locked
  shows only its unlock and password actions, plus **Rename** and **Properties**
  when they are shown, in a fixed order.
- **Other context menus are unchanged.** Tab, header, panel, toolbar, terminal
  and editor menus are not customized here.

`ContextMenuLayout` in `src/core/` owns the entry ids, their groups and the
handling of saved orders: unknown or repeated ids are dropped, and an entry
added by a later release appears next to its default neighbour. It is covered by
`ContextMenuLayoutTest`. `SettingsTest::contextMenuOrderAndVisibilityApply`
checks both menus, and `SettingsTest::contextMenuEditorReordersAndResets` checks
the editor, Reset and **Defaults**.

## Proposal

### Proposed menu layout

> [!NOTE] This is the original proposal, not the current menu order; see
> [Implemented menu layout](#implemented-menu-layout). Branches labelled _group_
> organize actions visually and do not necessarily require nested submenus.
> Names and order can change; offer only actions supported by the current
> location, selection and provider. Future features are not required. The tree
> predates the **Tags** menu, the workspace and Yazi mode actions in **View**,
> the search and tag panel toggles, and the M27 integration actions in **File**;
> see [Open questions](#open-questions).

#### Main menus

```text
Main menus
├── File
│   ├── Create and open (group)
│   │   ├── Create New
│   │   ├── New Folder
│   │   ├── Open
│   │   └── Open With
│   ├── File operations (group)
│   │   ├── Copy to Other Pane
│   │   ├── Move to Other Pane
│   │   ├── Rename
│   │   ├── Batch Rename
│   │   ├── Create Symbolic Link
│   │   ├── Move to Trash
│   │   └── Delete Permanently
│   ├── Archives (group)
│   │   ├── Compress
│   │   ├── Extract to Other Pane
│   │   ├── Extract Protected Archive
│   │   └── Test Archive Integrity
│   ├── Metadata and properties (group)
│   │   ├── Edit Metadata
│   │   ├── Properties
│   │   └── Calculate Occupied Space
│   └── Quit
├── Edit
│   ├── Undo
│   ├── Cut
│   ├── Copy
│   ├── Paste
│   ├── Copy Path
│   ├── Select All
│   ├── Selection actions
│   ├── Selection Mode
│   └── Filter Bar
├── View
│   ├── File display (group)
│   │   ├── View Mode
│   │   ├── Folder Format
│   │   ├── Folder Size Policy
│   │   ├── Selection Markers
│   │   ├── Previews
│   │   ├── Hidden Files
│   │   └── Show Flat
│   ├── Panes and tabs (group)
│   │   ├── Pane Layout and Orientation
│   │   ├── Swap Panes or Tabs
│   │   ├── Move or Restore Second Pane
│   │   ├── Splitter Sizes
│   │   ├── Tab Bar Options
│   │   ├── Dim Inactive Pane
│   │   └── Link Panes
│   ├── Panels (group)
│   │   ├── Explorer and Places
│   │   ├── Preview
│   │   ├── Information
│   │   └── Embedded Terminal
│   ├── Open Gallery
│   └── Reload
├── Go
│   ├── Back
│   ├── Forward
│   ├── Up
│   ├── Home
│   ├── Jump Back
│   ├── Popular Folders
│   ├── Mount Points
│   ├── Remote Connections
│   ├── Cloud Storage
│   ├── Network
│   ├── Edit Location
│   ├── Add to Favorites
│   ├── Switch Pane
│   └── Tabs (group)
│       ├── New Tab
│       ├── Close Tab
│       ├── Reopen Closed Tab
│       ├── Next Tab
│       └── Previous Tab
├── Tools
│   ├── Search Folder
│   ├── Find Duplicates
│   ├── Content Chart
│   ├── Compare Files
│   ├── Compare Images
│   ├── Compare Documents
│   ├── Compare Pane Folders
│   ├── Compare Folders with Filters
│   ├── Checksums
│   ├── Split or Combine Files
│   ├── Export Listing
│   ├── Transfer Queue
│   ├── Operations
│   ├── Open Terminal
│   ├── Open Terminal With
│   ├── Search Command History with Atuin
│   ├── Open Editor
│   ├── Edit
│   ├── Edit With
│   ├── Open in Office Application
│   └── Custom Commands
├── Settings
│   ├── Configure Plasma Opus
│   ├── Configure Shortcuts
│   └── Customize Main Toolbar and Menu
└── Help
    └── KDE-provided help and About actions
```

#### Context menus by area

Each tree is scoped to the surface where the menu opens. Entries are proposed
organization, not a promise that every action is available in every context.

##### File listing: selected items

```text
File listing: selected items
├── Open
├── Open With
├── Edit
├── Edit With
├── Open in Office Application
├── Open Folder in New Tab
├── Open Folder in Other Pane
├── Cut
├── Copy
├── Paste into Selected Folder
├── Copy To
├── Move To
├── Rename
├── Batch Rename
├── Create Symbolic Link
├── Move to Trash
├── Delete Permanently
├── Open Terminal Here
├── Open Terminal With
├── Content Chart
├── Add to Favorites
├── Folder Look
├── Metadata
├── Archive actions
├── Copy Path
├── Properties
└── KDE service and plugin actions
```

##### File listing: empty space

```text
File listing: empty space
├── Create New
├── Paste
├── New Tab
├── Reload
├── Open Terminal Here
├── Open Terminal With
├── Calculate Occupied Space
├── Content Chart
├── Folder Look
├── Copy Path
└── Properties
```

##### Listing column header

```text
Listing column header
├── Visible Columns
├── Group Column
├── Fit Column
├── Fill Remaining Space
├── Fit All Columns
├── Column Presets
└── Group By
```

**Fill Remaining Space** makes the selected column stretch with the pane. Other
visible columns retain their widths; fitting a column to its contents turns off
stretching for that column.

**Column Presets** saves the current column visibility, order, widths, sizing
modes and Group or Rating choice under a name. Presets can be applied or deleted
from the same menu; applying one leaves the current sort unchanged. Presets are
shared between panes and stored in the application configuration.

The column menu also offers supported embedded audio, video, and image metadata.
Availability depends on the file and installed KDE metadata extractors.

Column changes are also remembered per folder in application state, including
for remote folders. Panes showing the same folder share its last saved layout.
Existing per-folder format metadata continues to store the visible columns and
order; the remembered layout supplies widths and sizing modes as well.

##### Pane tab

```text
Pane tab
├── New Tab
├── Duplicate Tab
├── Rename Tab
├── Pin or Unpin Tab
├── Lock or Unlock Tab
├── Tab Colour
├── Copy Path
├── Close Tab
├── Close Other Tabs
└── Close Tabs to the Right
```

##### Explorer: folder tree

```text
Explorer: folder tree
├── Open in New Tab
├── Open in Other Pane
├── Add to Favorites
└── Properties
```

##### Explorer: favorite

```text
Explorer: favorite
├── Open in New Tab
├── Rename
└── Remove from Favorites
```

##### Places and devices

```text
Places and devices
└── KDE Places actions appropriate to the item
```

##### Main or pane toolbar

```text
Main or pane toolbar
└── Customization and item appearance actions
```

##### Terminal panel header or session tab

```text
Terminal panel header or session tab
├── Dismiss Message
├── Hide Terminal Panel
├── Search Command History with Atuin
└── Terminal Component
```

##### Terminal content

```text
Terminal content
└── Terminal provider's context menu
```

##### Text editor content

```text
Text editor content
└── KTextEditor-provided editing actions
```

### Behaviour and boundaries

- See the [layouts plan](02-layouts.md#proposed-toolbar-layouts) for toolbar
  order, customization and overflow.
- Make actions discoverable from the menu bar and hamburger menu without
  duplicating command implementations or overriding their customized contents.
  Keep KDE/KXmlGui actions, Open With, service menus and Places device actions
  under their existing providers.
- File-item context menus target the items for which the menu opened; empty
  space actions target that pane's location. Apply selection, locality,
  capability and user-visibility rules, and preserve KIO error and conflict
  handling, confirmation policies and pinned or locked tab protections.
- Preserve provider-owned editor and terminal menus. Review whether other panel
  headers need context actions without assuming a menu already exists.
  Customization, hiding a panel and destructive actions must remain
  distinguishable and accessible.

## Execution order

1. Inventory main, pane and context menus, toolbar actions and shortcuts; record
   duplicate labels, confusing groups and actions supplied by KDE. Include
   customized layouts and both pane orientations.
2. Propose consistent names, grouping and placement for existing actions. Review
   menu changes against keyboard access, translations, active-pane context and
   destructive-action confirmations before implementing them.
   ([#458](https://github.com/mikepadiernos/opus-fm/issues/458))
3. Improve toolbar and pane-action discovery and narrow-window overflow.
   Preserve shortcut bindings, current toolbar configuration and an obvious
   indication of which pane an action affects.
   ([#460](https://github.com/mikepadiernos/opus-fm/issues/460))
4. Synchronize enabled, checked and visible action state after selection,
   navigation and tab changes. Keep an open context menu tied to the selection
   for which it was invoked.
   ([#482](https://github.com/mikepadiernos/opus-fm/issues/482))
5. Let users reorder, hide and restore Plasma Opus actions in context menus,
   extending the M02 action choices, with a reset to defaults. Keep KDE
   service-menu order and Dolphin-shared visibility separate. (MiXplorer)
   ([#673](https://github.com/mikepadiernos/opus-fm/issues/673))
6. Exercise mouse and keyboard menu use, empty and mixed selections, remote
   locations, pane changes while a menu is open and restored customizations. Add
   focused regression tests alongside the changes.

## Open questions

The menu reorganization answered the placement questions:

- **Tags** stays a top-level menu after **Go**, and **Tag Panel** is also listed
  with the other panels in **View**.
- Workspace actions are grouped in **View › Workspaces**; Yazi mode stays in
  **View** with its options in **View › Yazi Mode Options**, and its column
  focus actions in **Go › Yazi Columns**.
- The M27 integrations are split by what they act on: selection-based actions
  stay in **File** submenus (**Archive**, **Disk Images and Packages**, **Send
  and Share**, **Password Protection**), while Mount Manager, cloud sync and
  activity, and the transfer queue moved to **Tools**.

These remain open:

- Which current actions are hard to find or named inconsistently?
- Which menu changes should be defaults for new users only, rather than
  modifications to saved layouts?
- Which KDE-provided menus must remain untouched?

---

[Refinements index](README.md) · ← Previous:
[M32.01 Review and acceptance](00-review-and-acceptance.md) · Next:
[M32.03 Layouts](02-layouts.md) →
