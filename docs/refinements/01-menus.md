# M32.02 Menus

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/28)
![M32.02 Menus](https://img.shields.io/badge/M32.02-Menus-8957e5?style=flat-square)
![Development](https://img.shields.io/badge/Development-1f6feb?style=flat-square)

**Goal:** make actions easy to find and accurately scoped without replacing
KDE integration or user-customized menus and toolbars.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
**2. Menus** → [3. Layouts](02-layouts.md) → [4. Interaction](03-interaction.md)
→ [5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE]
> **Status:** in development. Action-state synchronization
> ([#482](https://github.com/mikepadiernos/plasma-opus/issues/482)) and the menu
> reorganization ([#458](https://github.com/mikepadiernos/plasma-opus/issues/458))
> are implemented; see [Implemented menu layout](#implemented-menu-layout).
> Toolbar discovery and context-menu customization remain. The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.02; its
> issues and the project board track status. The [Proposal](#proposal) is kept
> as the original design.

## Contents

- [Problem](#problem)
- [Implemented menu layout](#implemented-menu-layout)
  - [Inventory](#inventory)
  - [Main menus](#main-menus-as-implemented)
  - [Selected-item context menu](#selected-item-context-menu)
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

[#458](https://github.com/mikepadiernos/plasma-opus/issues/458) reorganized the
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

The test also fixes the menu order and limits each menu to 36 top-level
entries, so a new action has to be placed in a group rather than appended to a
long flat list. Top-level entries, counting each submenu once:

| Menu         | Top level | Actions | Submenus                                                                              |
| ------------ | --------- | ------- | ------------------------------------------------------------------------------------- |
| **File**     | 19        | 34      | Archive, Disk Images and Packages, Send and Share, Password Protection, Export        |
| **Edit**     | 14        | 14      | None                                                                                  |
| **View**     | 31        | 57      | Folder Format, Folder Sizes, Pane Arrangement, Tab Bar, Yazi Mode Options, Workspaces |
| **Go**       | 28        | 30      | Yazi Columns, plus the lazily populated location submenus                             |
| **Tags**     | 11        | 11      | None                                                                                  |
| **Tools**    | 21        | 24      | Compare, Checksums                                                                    |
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
│   └── Mount Manager, Cloud Sync, Cloud Activity, Transfer Queue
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

`MainWindowTest::itemContextMenuSeparatesGroups` checks the grouping.

## Proposal

### Proposed menu layout

> [!NOTE]
> This is the original proposal, not the current menu order; see
> [Implemented menu layout](#implemented-menu-layout). Branches labelled
> _group_ organize actions visually and do not necessarily require nested
> submenus. Names and order can change; offer only actions supported by the
> current location, selection and provider. Future features are not required.
> The tree predates the **Tags** menu, the workspace and Yazi mode actions in
> **View**, the search and tag panel toggles, and the M27 integration actions
> in **File**; see [Open questions](#open-questions).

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
│   ├── Compare Pane Folders
│   ├── Compare Folders with Filters
│   ├── Checksums
│   ├── Split or Combine Files
│   ├── Export Listing
│   ├── Transfer Queue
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
├── Fit All Columns
└── Group By
```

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
  duplicating command implementations or overriding their customized
  contents. Keep KDE/KXmlGui actions, Open With, service menus and Places
  device actions under their existing providers.
- File-item context menus target the items for which the menu opened; empty
  space actions target that pane's location. Apply selection, locality,
  capability and user-visibility rules, and preserve KIO error and conflict
  handling, confirmation policies and pinned or locked tab protections.
- Preserve provider-owned editor and terminal menus. Review whether other
  panel headers need context actions without assuming a menu already exists.
  Customization, hiding a panel and destructive actions must remain
  distinguishable and accessible.

## Execution order

1. Inventory main, pane and context menus, toolbar actions and shortcuts;
   record duplicate labels, confusing groups and actions supplied by KDE.
   Include customized layouts and both pane orientations.
2. Propose consistent names, grouping and placement for existing actions.
   Review menu changes against keyboard access, translations, active-pane
   context and destructive-action confirmations before implementing them.
   ([#458](https://github.com/mikepadiernos/plasma-opus/issues/458))
3. Improve toolbar and pane-action discovery and narrow-window overflow.
   Preserve shortcut bindings, current toolbar configuration and an obvious
   indication of which pane an action affects.
   ([#460](https://github.com/mikepadiernos/plasma-opus/issues/460))
4. Synchronize enabled, checked and visible action state after selection,
   navigation and tab changes. Keep an open context menu tied to the
   selection for which it was invoked.
   ([#482](https://github.com/mikepadiernos/plasma-opus/issues/482))
5. Let users reorder, hide and restore Plasma Opus actions in context menus,
   extending the M02 action choices, with a reset to defaults. Keep KDE
   service-menu order and Dolphin-shared visibility separate. (MiXplorer)
   ([#673](https://github.com/mikepadiernos/plasma-opus/issues/673))
6. Exercise mouse and keyboard menu use, empty and mixed selections, remote
   locations, pane changes while a menu is open and restored customizations.
   Add focused regression tests alongside the changes.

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
