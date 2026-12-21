# Panes, tab bars and folder formats

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Project README](https://img.shields.io/badge/project-README-3daee9?style=flat-square)](../../README.md)
[![Keyboard](https://img.shields.io/badge/guide-keyboard-3daee9?style=flat-square)](keyboard.md)
[![Caveats](https://img.shields.io/badge/caveats-limitations-bf8700?style=flat-square)](../CAVEATS.md)

This guide covers the **View** menu's pane, tab bar, folder format and folder
size actions: how to rearrange the two panes, move the second pane into a tab or
its own window, resize the panes from the keyboard, place the tab bars, and
control which view each folder opens in.

## Contents

- [Arranging the panes](#arranging-the-panes)
  - [Swapping panes](#swapping-panes)
  - [Moving the second pane](#moving-the-second-pane)
  - [Resizing panes and panels](#resizing-panes-and-panels)
- [Tab bars](#tab-bars)
- [Folder formats](#folder-formats)
  - [What a format holds](#what-a-format-holds)
  - [Which format applies](#which-format-applies)
  - [Folder Format menu](#folder-format-menu)
- [Folder sizes](#folder-sizes)
- [Limitations](#limitations)

## Arranging the panes

**View › Dual Pane** shows the second pane and **View › Stacked Panes** places
it below the first rather than beside it. The **View › Pane Arrangement**
submenu holds the other pane actions. Each can be given a shortcut in **Settings
› Configure Keyboard Shortcuts…**.

### Swapping panes

| Action                | What it does                                                                                                                                               |
| --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Swap Panes**        | In the **View** menu. Swaps the current tabs or the whole pane sides, as chosen in **Default pane swap** in **Preferences › Interface › Folders and Tabs** |
| **Swap Current Tabs** | Exchanges the two panes' current tabs, including their history, names and pinned or locked state. The other tabs stay where they are                       |
| **Swap Pane Sides**   | Moves the first pane, with all its tabs, to the second position and the second pane to the first. Each position keeps its size                             |

**Swap Current Tabs** is the default for **Swap Panes**. **Swap Pane Sides**
needs both panes in the window: it is unavailable while the second pane is in a
tab or its own window.

### Moving the second pane

The second pane can leave the side-by-side or stacked layout, so the first pane
uses the whole window.

| Action                                | What it does                                                                                                                                           |
| ------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Move Second Pane**                  | Moves the second pane to the destination chosen in **Default second-pane destination**: a tab (the default) or a separate window                       |
| **Move Second Pane to Tab**           | Shows the second pane as a **Second Pane** tab beside the first pane. A tab bar above the panes switches between them, and **Dual Pane** is turned off |
| **Pop Out Second Pane**               | Opens the second pane in its own **Second Pane** window. Closing that window returns the pane to the main window                                       |
| **Return Second Pane to Dual Layout** | Puts a moved second pane back beside or below the first pane. It is available only while the pane is in a tab or its own window                        |

**Display style when moving**, also in **Preferences › Interface › Folders and
Tabs**, chooses whether a moved pane keeps its current view (the default) or
returns to the default view mode. Workspaces save and restore a popped-out
pane's window position; see
[window restore after display changes](../refinements/02-layouts.md#window-restore-after-display-changes).

### Resizing panes and panels

| Action                              | Default shortcut                                                                                                                    |
| ----------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------- |
| **Move Pane Divider Left or Up**    | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>Left</kbd> or <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>Up</kbd>    |
| **Move Pane Divider Right or Down** | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>Right</kbd> or <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>Down</kbd> |
| **Save Pane and Panel Sizes**       | None                                                                                                                                |
| **Reset Pane and Panel Sizes**      | None                                                                                                                                |

- **Keyboard resizing:** Each press moves the divider between the file panes by
  a twentieth of their combined size, and never makes a pane smaller than it can
  be shown. It works whether the divider is visible or hidden. In right-to-left
  languages, the left and right directions are reversed.
- **Saving and resetting:** **Save Pane and Panel Sizes** remembers the sizes of
  the panes and embedded panels for the current orientation, side by side or
  stacked, so each orientation keeps its own. **Reset Pane and Panel Sizes**
  returns them, and the docked side panels, to their defaults.
- **Dividers:** Double-click a divider to return the panes or panels beside it
  to their default balance.
- **Docked panels:** A docked panel that the window squeezes when it is restored
  from maximized, or moved to a smaller display, regains its size when the
  window grows again.

## Tab bars

The **View › Tab Bar** submenu places the pane tab bars:

- **Active Pane Tab Bar Position** puts the active pane's tab bar **Above**,
  **Below**, to the **Left** or to the **Right** of its folder. Each pane and
  each layout, side by side or stacked, keeps its own position.
- **Keep Stacked Tab Bars Together**, on by default, keeps both panes' tab bars
  together between stacked panes. Choosing a position for a stacked pane turns
  it off.
- **Show Tab Close Buttons** shows or hides the close button on each tab.

The tabs' look is set in **Preferences › Themes › Tabs and Status Bars**:

| Setting                  | Choices                                                                                   |
| ------------------------ | ----------------------------------------------------------------------------------------- |
| **Tab shape**            | **Dark accent** (the default), **Follow widget style**, **Rounded**, **Square**, **Flat** |
| **Active tab indicator** | **Line** (the default), **Thick line**, **None**                                          |
| **Tab colours**          | **Coloured text** (the default), **Light tint**, **Strong fill**                          |
| **Status bars**          | **Follow widget style** (the default), **Separated**, **Shaded**                          |

The active tab indicator applies to the custom tab shapes other than **Dark
accent**, and when a custom corner radius is used.

## Folder formats

A folder format records how a local folder is shown, so it opens the same way
next time.

### What a format holds

A format records the view mode, the shown columns, the sort column and order,
grouping, whether hidden items are listed last, and the folder-size policy. It
is stored with the folder's other metadata in a `.mfm.json` file inside the
folder, the same per-folder file Max File Manager uses.

Plasma Opus saves a format for a local folder whenever its sorting or view
changes there. Remote locations have no folder formats and use the defaults. The
media columns that Details view adds to audio, video and image folders, chosen
in **Preferences › View › Folder Type Columns**, are applied without creating a
format.

### Which format applies

When a folder opens, the first of these that exists applies:

1. The pane's locked format, while **Lock Current Pane Format** is on.
2. The folder's own format.
3. The format of the nearest parent folder whose format applies to its
   descendants.
4. The defaults from **Preferences › View**.

### Folder Format menu

The first entry of **View › Folder Format** shows which format the active pane
uses: **Format locked in this pane**, **Folder format:** followed by the folder
whose format applies, or **Folder format: defaults**.

| Action                                 | What it does                                                                                                                                                                                                  |
| -------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Go to Folder Format Source**         | Opens the folder whose format applies, such as the parent folder a format is inherited from                                                                                                                   |
| **Lock Current Pane Format**           | Keeps the active pane's current view, columns and sorting while you browse, including remote locations, instead of loading each folder's format. While it is on, changes are not saved to any folder's format |
| **Apply Folder Format to Descendants** | Makes the current folder's format apply to its subfolders that have no format of their own                                                                                                                    |
| **Remove This Folder's Format…**       | After confirmation, removes the current folder's saved format, so it follows an inherited format or the defaults. Other supported metadata, such as labels and notes, is kept                                 |

**Apply Folder Format to Descendants** and **Remove This Folder's Format…** work
only on local folders, and not while the pane's format is locked.

## Folder sizes

Details view shows the size of a folder's contents only after it has been
calculated. The **View › Folder Sizes** submenu controls when that happens:

| Action                                                     | What it does                                                                                                                      |
| ---------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| **Calculate Folder Sizes**                                 | Calculates the sizes of the selected folders, or of every folder shown when nothing is selected                                   |
| **Automatically Calculate Folder Sizes for This Format**   | Saves in the folder's format whether its folder sizes are calculated automatically                                                |
| **Use Location Default for This Format's Folder Sizes**    | Removes that choice from the folder's format, so it follows the local or remote default below                                     |
| **Automatically Calculate Local Folder Sizes by Default**  | Calculates folder sizes automatically in local folders without their own choice. Off by default                                   |
| **Automatically Calculate Remote Folder Sizes by Default** | Does the same in remote folders, and in local folders that read like remote ones, such as network and FUSE mounts. Off by default |

The two defaults are also in **Preferences › View › Folder Formats**. Which
folders count as remote is explained in
[remote folders](../refinements/04-settings.md#remote-folders). A locked pane
format or a folder's own choice takes precedence over the defaults.

## Limitations

- **Metadata limits:** A `.mfm.json` file is limited to 4,096 bytes, and an edit
  that would exceed it or replace a value Plasma Opus doesn't support is
  refused; see
  [folder metadata and listings](../CAVEATS.md#folder-metadata-and-listings).
- **Hidden items last:** A saved format keeps its own **Hidden items last**
  choice; see [hidden items last](../CAVEATS.md#hidden-items-last).
- **Workspaces:** Workspace layouts restore the pane arrangement with the limits
  in [workspace layouts](../CAVEATS.md#workspace-layouts).
- **Linked panes:** **Link Panes**, also in the **View** menu, keeps the second
  pane following the first; see
  [linked pane navigation](../CAVEATS.md#linked-pane-navigation).

---

[Documentation index](../README.md) · [Project README](../../README.md) ·
[Keyboard shortcuts](keyboard.md)
