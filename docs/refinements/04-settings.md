# M32.05 Settings

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/28)
![M32.05 Settings](https://img.shields.io/badge/M32.05-Settings-8957e5?style=flat-square)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

**Goal:** make preferences searchable, understandable and safe to change,
without promising rollback of changes owned by other components.

In **View › Details**, **Open files and folders from anywhere in their row** is
off by default. When enabled, it follows the desktop's single- or double-click
policy; dragging from an empty part of a row still selects with a rectangle
unless **Drag files and folders from anywhere in their row** is on.

In **View › Cards**, **Show selection markers in Cards view** is off by default.
It applies to Cards in both panes without enabling markers in other views. The
pane's selection-marker action and selection mode can still show markers in all
view modes. The setting is saved as `Views/CardSelectionMarkers` and applies
when preferences are applied.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
[2. Menus](01-menus.md) → [3. Layouts](02-layouts.md) →
[4. Interaction](03-interaction.md) → **5. Settings** →
[6. Performance](05-performance.md) → [7. Testing](06-testing.md)

> [!NOTE] **Status:** merged.
> [Persistence and save failures](#persistence-and-save-failures)
> ([#397](https://github.com/mikepadiernos/opus-fm/issues/397)) and
> [dismissal with pending changes](#dismissal-with-pending-changes)
> ([#490](https://github.com/mikepadiernos/opus-fm/issues/490)) and
> [Apply, OK and Cancel](#apply-ok-and-cancel)
> ([#222](https://github.com/mikepadiernos/opus-fm/issues/222)),
> [inline validation](#inline-validation)
> ([#224](https://github.com/mikepadiernos/opus-fm/issues/224)) and
> [page and all-page defaults](#page-and-all-page-defaults)
> ([#223](https://github.com/mikepadiernos/opus-fm/issues/223)) and
> [immediate and shared effects](#immediate-and-shared-effects)
> ([#396](https://github.com/mikepadiernos/opus-fm/issues/396)) and
> [reset, backup and restore boundaries](#reset-backup-and-restore-boundaries)
> ([#398](https://github.com/mikepadiernos/opus-fm/issues/398)) and
> [keyboard and screen readers](#keyboard-and-screen-readers)
> ([#225](https://github.com/mikepadiernos/opus-fm/issues/225)) and
> [small windows and long translations](#small-windows-and-long-translations)
> ([#226](https://github.com/mikepadiernos/opus-fm/issues/226)) and
> [settings search](#settings-search)
> ([#220](https://github.com/mikepadiernos/opus-fm/issues/220)) and
> [list filters](#list-filters)
> ([#545](https://github.com/mikepadiernos/opus-fm/issues/545)) and
> [scope and precedence](#scope-and-precedence)
> ([#395](https://github.com/mikepadiernos/opus-fm/issues/395)) and
> [consistency and later effects](#consistency-and-later-effects)
> ([#221](https://github.com/mikepadiernos/opus-fm/issues/221)) and
> [contextual help](#contextual-help)
> ([#227](https://github.com/mikepadiernos/opus-fm/issues/227)) and
> [favourite pages](#favourite-pages)
> ([#544](https://github.com/mikepadiernos/opus-fm/issues/544)) and
> [responsive status](#responsive-status)
> ([#399](https://github.com/mikepadiernos/opus-fm/issues/399)) and
> [remote folders](#remote-folders)
> ([#748](https://github.com/mikepadiernos/opus-fm/issues/748)) and
> [the thumbnail cache](#thumbnail-cache)
> ([#749](https://github.com/mikepadiernos/opus-fm/issues/749)) and
> [page conventions](#page-conventions)
> ([#400](https://github.com/mikepadiernos/opus-fm/issues/400)) and
> [focused tests](#focused-tests)
> ([#401](https://github.com/mikepadiernos/opus-fm/issues/401)) are implemented;
> the rest is a proposal for review. The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.05; its
> issues and the project board track status.

## Contents

- [Problem](#problem)
- [Persistence and save failures](#persistence-and-save-failures)
- [Dismissal with pending changes](#dismissal-with-pending-changes)
- [Apply, OK and Cancel](#apply-ok-and-cancel)
- [Inline validation](#inline-validation)
- [Page and all-page defaults](#page-and-all-page-defaults)
- [Immediate and shared effects](#immediate-and-shared-effects)
- [Reset, backup and restore boundaries](#reset-backup-and-restore-boundaries)
- [Keyboard and screen readers](#keyboard-and-screen-readers)
- [Small windows and long translations](#small-windows-and-long-translations)
- [Settings search](#settings-search)
- [List filters](#list-filters)
- [Scope and precedence](#scope-and-precedence)
- [Consistency and later effects](#consistency-and-later-effects)
- [Contextual help](#contextual-help)
- [Favourite pages](#favourite-pages)
- [Responsive status](#responsive-status)
- [Remote folders](#remote-folders)
- [Thumbnail cache](#thumbnail-cache)
- [Page conventions](#page-conventions)
- [Focused tests](#focused-tests)
- [Proposal](#proposal)
  - [Proposed settings layout](#proposed-settings-layout)
  - [Mapping and behaviour](#mapping-and-behaviour)
  - [Further consolidation](#further-consolidation)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

The Preferences dialog (`src/app/settingsdialog.cpp`) has a sidebar of 21
groups, each with one or more tabs: **General**, **Translation**, **Backup**,
**Interface**, **Themes**, **Branding**, **View**, **Yazi Mode**, **Keyboard**,
**Context Menu**, **Archives**, **Files**, **Tagging**, **Workspaces**,
**Gallery**, **Editor**, **Tools**, **KDE Plasma**, **Applications**, **Remote
and Cloud** and **Security**. Several groups hold many tabs (**Tools** has 15,
**Themes** 12, **KDE Plasma** 11 and **Workspaces** 10), and related settings
are spread across groups: the embedded terminal and search defaults sit under
**Tools** while the terminal component sits under **Applications › Terminal**,
and previews appear under **Interface** and **Yazi Mode**, with office document
previews under **Applications › Office**. There is no settings search or list of
favourite pages.

| Groups added since the tree below was drafted | Tabs                                                                                                                               |
| --------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| **Keyboard** (M31)                            | Shortcuts, Navigation, Vim Mode, Hints, Command Palette, Keyboard Hints                                                            |
| **KDE Plasma** (M28)                          | File Manager, Notifications, System Tray, Shortcuts, Activities, KDE Connect, KRunner, Online Accounts, Mount Manager, KWin, Baloo |
| **Applications** (M28)                        | Terminal, Editor, Office, Media, Ebooks and Fonts, Packages, Mail                                                                  |
| **Remote and Cloud** (M28, M30)               | Connections, rclone, Remote Drives, Sync, Nextcloud, Transfers and Cache, LAN Sharing                                              |
| **Security** (M28)                            | MCP, Password-Gated Folders, Encryption                                                                                            |

M32.05 asks to:

- make persistence and recovery reliable, and report save failures and
  conflicting external changes;
- clarify Apply, OK, Cancel, dismissal with pending changes, page and all-page
  defaults, and the boundaries of reset, backup and restore;
- validate inputs inline, explain scope and precedence, and add contextual help;
- search settings, filter long lists and mark favourite pages;
- support keyboard, screen-reader, small-window, high-DPI, long-translation and
  right-to-left use;
- classify network FUSE mounts consistently for previews and folder sizes, and
  show and clear the thumbnail cache;
- make grouping, labels and terminology consistent, establish conventions for
  future pages and add focused tests.

## Persistence and save failures

[#397](https://github.com/mikepadiernos/opus-fm/issues/397) checks that
**Apply** and **OK** reach the settings files and handles changes made to those
files by something else, such as a text editor, a file sync tool or a settings
restore from another program, while Preferences is open.

- **Saved when applied:** **Apply** and **OK** write the settings to
  `opus-file-managerrc` and the shared KIO settings to `kiorc` at once, rather
  than when Plasma Opus quits. All windows belong to one process, so they take
  the new values together, and the next start reads them from the file.
- **Save failures:** When a file can't be written, for example because its
  folder is read-only or the disk is full, a message at the bottom of
  Preferences names the file. The new values stay in effect until Plasma Opus
  quits, and **OK** keeps Preferences open so the failure isn't missed. **Try
  Again** saves again once the problem is fixed and says when the preferences
  are saved.
- **Changes made elsewhere:** When **Apply** or **OK** is pressed, Preferences
  compares the settings file with how it was when Preferences opened or last
  saved.
  - A setting changed elsewhere but not in Preferences keeps the other program's
    value: Plasma Opus loads it, Preferences shows it and a message lists it.
  - A setting changed both elsewhere and in Preferences keeps the value set in
    Preferences, which replaces the other one. A warning lists these settings,
    and **OK** keeps Preferences open to show it; pressing **OK** again closes
    Preferences.

`SettingsPersistence` in `src/core/` reads the stored entries, finds changes
made elsewhere and reports files that couldn't be written;
`SettingsPersistenceTest` covers it. `SettingsPersistenceUiTest` covers
reopening Preferences and reloading the file as on a restart, a file that can't
be written followed by **Try Again**, and both kinds of external change. Only
the Plasma Opus settings file is checked for external changes, and only when
**Apply** or **OK** is pressed; see
[preferences saving](../CAVEATS.md#preferences-saving).

## Dismissal with pending changes

[#490](https://github.com/mikepadiernos/opus-fm/issues/490) makes closing
Preferences safe while changes aren't applied or couldn't be saved. **Cancel**,
**Esc**, the window's close button and closing the main window that Preferences
was opened from all ask first.

- **Changes not applied:** When **Apply** is enabled, Preferences asks whether
  to apply or discard the changes.
  - **Apply** saves them as **OK** does and closes Preferences. If the save
    fails, Preferences stays open and shows the failure.
  - **Discard** closes Preferences, and the next time it opens it shows the
    saved settings.
  - **Keep Editing** leaves Preferences open with the edits in place.
- **Preferences not saved:** After a save failure, Preferences says that the
  applied changes are lost when Plasma Opus quits.
  - **Try Again** saves again. Preferences stays open while saving still fails;
    once it succeeds, Preferences asks about any changes made since.
  - **Close Anyway** closes Preferences. The applied values stay in effect until
    Plasma Opus quits.
  - **Keep Editing** leaves Preferences open.
- **Nothing pending:** With nothing to apply and nothing unsaved, Preferences
  closes without asking.
- **Immediate actions stay:** Actions that take effect at once, such as adding a
  library, aren't part of the question, and the message says that they stay
  either way.

The edited settings are shown again only once Preferences is sure to close, not
as soon as **Cancel** is pressed, so **Keep Editing** loses nothing.

While this was built, **Apply** turned out to be enabled as soon as Preferences
opened. The list of preview plugins gave the installed plugins in display order,
which differs from the stored order, and dropped stored plugins that aren't
installed, so it always looked edited. It now keeps the stored order and those
plugins, and **Apply** stays disabled until something is edited.

`SettingsDismissalTest` covers each answer, the failed-save question, closing
the main window and **Apply** being disabled when Preferences opens; see
[Preferences dismissal](../CAVEATS.md#preferences-dismissal).

## Apply, OK and Cancel

[#222](https://github.com/mikepadiernos/opus-fm/issues/222) explains what the
buttons at the bottom of Preferences do. Each has a tooltip, also shown by
**What's This?**, that says it acts on every page, not only the one shown.

| Button       | What it does                                                                                                                                                           |
| ------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **OK**       | Applies and saves the changes on every page, then closes Preferences.                                                                                                  |
| **Apply**    | Applies and saves the changes on every page, and keeps Preferences open.                                                                                               |
| **Cancel**   | Closes Preferences without applying the changes, asking first while there are any. Actions that take effect immediately, such as adding a library, stay.               |
| **Defaults** | Asks whether to show the defaults of the tab shown or of every page. Nothing changes until **Apply** or **OK** is pressed, and **Cancel** asks before discarding them. |

- **Pending changes:** While changes aren't applied, **Changes not applied** is
  shown to the left of the buttons, so it's visible on every page. It goes once
  the changes are applied or discarded.
- **Input that can't be applied:** An [inline error](#inline-validation)
  disables **OK** and **Apply**, but the changes still count as pending, so
  **Cancel** still asks. Choosing **Apply** in the question shows the page with
  the first field in error focused, and Preferences stays open until the input
  is corrected or discarded.
- **Live previews:** Previews before **Apply** happen only inside Preferences:
  the sidebar style, the colour editor, the stylesheet sample and the theme
  options. They follow the edited values, so **Cancel** and **Discard** show the
  saved settings again. Nothing outside Preferences, such as the file manager
  window or its palette, changes before **Apply**.

**Defaults** asks which settings it acts on; see
[page and all-page defaults](#page-and-all-page-defaults).
`SettingsDismissalTest` covers the tooltips, the note following pending changes,
invalid input still asking and showing the field, **Defaults** reaching a page
that isn't shown, and **Discard** restoring the sidebar preview; see
[Preferences dismissal](../CAVEATS.md#preferences-dismissal).

## Inline validation

[#224](https://github.com/mikepadiernos/opus-fm/issues/224) checks typed input
as it's edited and says how to fix it, in a message directly below the field.
The message is also the field's accessible description, so a screen reader reads
it with the field.

| Field                                                                 | Rule                                                                                                                                   |
| --------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------- |
| **Translation › Dates:** Date format                                  | Empty, or includes d, M or y outside single quotes.                                                                                    |
| **Translation › Dates:** Time format                                  | Empty, or includes h, H, m or s outside single quotes.                                                                                 |
| **Translation › Language and Layout:** Custom digits                  | Ten distinct printable characters.                                                                                                     |
| **Tools › File Tools:** Symbolic link name suffix                     | No slash.                                                                                                                              |
| **Tools › File Tools:** Checksum file name                            | A name other than `.` or `..`, with no slash.                                                                                          |
| **Interface › Folders and Tabs:** Home folder, left and right folders | A folder is required. A typed path must be full, starting with `/` or `~`. A file is an error and a missing local folder is a warning. |
| **Gallery › Image Conversion:** Default batch destination             | Empty for the source folder, or a full path starting with `/`. A file is an error and a missing folder is a warning.                   |
| **Tagging › Privacy:** Library backup folder                          | Empty for the default, or a full path. A file is an error; a missing folder is a warning that says it's created when first needed.     |

- **Errors and warnings:** An error, shown in the colour scheme's negative text
  colour, disables **OK** and **Apply** until it's corrected. A warning, in the
  neutral text colour, only informs; the setting can still be applied.
- **Finding the error:** While there's an error, the note beside the buttons
  reads **A setting needs correcting** with a **Show** link, reachable from the
  keyboard, that opens the page and tab with the first field in error and
  focuses it. Choosing **Apply** when closing does the same.
- **Unavailable fields:** A field that's disabled, such as the left and right
  folders unless **On startup** is **Open fixed folders**, isn't checked and
  can't block **Apply**. Its check runs again when it becomes available.
- **Remote folders:** Addresses such as `sftp://` aren't checked, since the
  server may be slow or offline; they're checked when opened.

Options that depend on another setting say why they're unavailable. While
disabled, the option's tooltip and accessible description read, for example,
**Available when Density is Custom** or **Available when Show an icon in the
system tray is on**; its own tooltip returns once it's enabled. This covers the
options that another setting disables on the Interface, Themes, Branding, View,
Archives, Tagging, Workspaces, Editor, Tools and Translation pages and on **KDE
Plasma › System Tray**.

`SettingsValidationTest` covers the rules, and `SettingsValidationUiTest` covers
the message placement, **Apply** being blocked, **Show** focusing the field,
warnings, unchecked unavailable fields and the unavailable-option tooltips; see
[Preferences validation](../CAVEATS.md#preferences-validation).

## Page and all-page defaults

[#223](https://github.com/mikepadiernos/opus-fm/issues/223) makes **Defaults**
ask which settings to restore, rather than restoring every page at once.

| Choice                | What it does                                                                         |
| --------------------- | ------------------------------------------------------------------------------------ |
| **Only** _page › tab_ | Shows the defaults of the tab shown, such as **Translation › Dates**, and no others. |
| **All Pages**         | Shows the defaults of every setting on every page, as **Defaults** did before.       |
| **Cancel**            | Leaves every setting as it is.                                                       |

- **Named by page and tab:** The question and the **Only** button name the page
  and tab, or only the page when it has a single tab.
- **Replaced edits:** The question says when changes that aren't applied would
  be replaced: those on the tab shown by either choice, and those on other pages
  by **All Pages**.
- **Shown, not saved:** Either choice only shows the defaults. **Apply** or
  **OK** saves them, and **Cancel** asks before showing the saved settings
  again.
- **Settings without entries:** Settings that Preferences keeps itself follow
  the choice too: the selection filters, the shared KIO options, the global
  shortcut on **KDE Plasma › System Tray** and the drop-down terminal shortcut.

`SettingsWidgetValues` in `src/app/settingsdefaults.cpp` shows the defaults of
the settings bound to the tab, using the same value conversions as
`KConfigDialogManager`. `SettingsDefaultsTest` covers the question, each choice,
the replaced-edits wording, the settings without entries and **Cancel**
afterwards; see [Preferences defaults](../CAVEATS.md#preferences-defaults).

## Immediate and shared effects

[#396](https://github.com/mikepadiernos/opus-fm/issues/396) says, before a
button is pressed, when it acts outside **Apply**, **OK** and **Cancel**: when
it changes something at once, or opens a window that saves its own changes. The
explanation follows the button's tooltip, so it's shown on hover, by **What's
This?** and as the button's accessible description.

| Kind                  | Explanation                                                                                               | Examples                                                                                                                                                               |
| --------------------- | --------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **At once**           | Takes effect at once, without **Apply** or **OK**, and **Cancel** doesn't undo it.                        | **Clear Search History**, **Restore Backup…**, adding or removing a tag library, saving or removing a theme profile, the KWin script and password-gated folder buttons |
| **Manager**           | Changes made in the window it opens take effect at once, and **Cancel** in Preferences doesn't undo them. | Managing workspaces, path filters, saved searches and collections, batch rename presets, commands and Nextcloud accounts                                               |
| **Another component** | Opens the named window, which saves its own changes; **Cancel** in Preferences doesn't undo them.         | System Settings modules, KDE Wallet Manager, KTextEditor's settings window and the Configure Keyboard Shortcuts window                                                 |
| **Saved settings**    | Uses the saved settings, without changes that aren't applied.                                             | **Create Backup…**, the keyboard maps and **Export…** on **Keyboard › Shortcuts**                                                                                      |
| **After Preferences** | Closes Preferences first, asking about changes that aren't applied; the editor saves its own changes.     | The toolbar editors, **Restore Default Toolbars…** and the combined panel's section order                                                                              |

- **Partly at once:** **Import…** on **Keyboard › Shortcuts** says that the
  shortcuts take effect as soon as the import is accepted, while the keyboard
  settings it changes wait for **Apply** or **OK**.
- **Editors after Preferences:** The toolbar and combined panel editors used to
  close Preferences without applying or asking about changes that weren't
  applied. They now close it as **Cancel** does: Preferences asks first, and the
  editor opens only once Preferences has closed. **Keep Editing** leaves
  Preferences open without opening the editor, and a failed save keeps
  Preferences open.
- **Pages with notes:** Pages whose every list changes at once, such as **Remote
  and Cloud › Connections** and **Sync**, keep the note on the page rather than
  on each button.

`SettingsEffect` in `src/app/settingseffect.h` is the convention for new pages:
`SettingsEffect::mark()` stores the kind in the button's `settingsEffect`
property and adds the explanation. `SettingsEffectTest` covers the explanation
following later tooltip changes, the kind of each button, a check that buttons
starting with words such as **Open**, **Configure**, **Manage** or **Clear** are
marked, and each answer when an editor is opened with changes pending; see
[Preferences effects](../CAVEATS.md#preferences-effects).

## Reset, backup and restore boundaries

[#398](https://github.com/mikepadiernos/opus-fm/issues/398) says what
**Defaults**, **Create Backup…** and **Restore Backup…** change, and what they
leave as it is.

- **Restore preview:** **Restore Backup…** on **General › Backup** no longer
  asks with a message box. After a backup is chosen, a window lists what it
  replaces before anything changes:
  - **Replaced from the Backup:** each group of `opus-file-managerrc`
    (**Settings**) or `opus-file-managerstaterc` (**Layouts**) that differs from
    the saved settings, with how many settings change, are added or are removed.
    The summary counts the groups, or says the backup matches the saved
    settings.
  - **In the Backup:** the size and number of groups of the settings and layouts
    it holds.
  - **Kept as They Are Now:** the data every backup leaves out, which a restore
    keeps: current tabs and folder locations, saved custom commands and
    credentials.
  - **Not in the Backup and Not Changed:** data shared with KDE or other
    applications: the KIO settings, Places and its sections, service menu
    actions, global shortcuts and KDE Wallet passwords.
- **Compared as restored:** The comparison merges the backup with the current
  kept data, as the restore does, so kept data isn't listed as replaced. Changes
  in Preferences that aren't applied aren't compared; a note says that the
  restore replaces them too if they're applied first.
- **Staged for the next launch:** **Restore on Next Launch** stages the restore,
  which waits until Plasma Opus starts again, and then offers to quit.
  **Cancel**, the default button, changes nothing. The button is marked as
  acting [at once](#immediate-and-shared-effects): **Cancel** in Preferences
  doesn't undo a staged restore.
- **Backup page:** The page says what a backup holds, lists the kept and shared
  data, and says that **Defaults** leaves saved lists as they are while
  **Restore Default Toolbars…** and **Reset All Shortcuts…** reset the toolbars
  and shortcuts.
- **Defaults:** The [Defaults](#page-and-all-page-defaults) question adds that
  saved lists such as workspaces, searches and commands stay as they are. When
  the tab shown has settings shared with other KDE applications, such as KIO
  confirmations, it says their defaults apply there too once saved; otherwise,
  when other pages have them, it says **All Pages** restores them.

`SettingsBackup::inspect()` in `src/core/settingsbackup.cpp` compares the backup
with the saved settings, and `SettingsBackup::keptData()` and `sharedData()`
give the lists shown by the Backup page and the preview. `SettingsRestoreDialog`
in `src/app/settingsrestoredialog.cpp` shows the preview. `SettingsBackupTest`
covers the comparison and lists, `SettingsRestoreTest` covers the preview,
staging, the note about changes that aren't applied and the Backup page, and
`SettingsDefaultsTest` covers the added **Defaults** sentences; see
[Preferences defaults](../CAVEATS.md#preferences-defaults) and
[settings restore preview](../CAVEATS.md#settings-restore-preview).

## Keyboard and screen readers

[#225](https://github.com/mikepadiernos/opus-fm/issues/225) makes every page of
Preferences usable from the keyboard and with a screen reader.

- **Pages and tabs:** <kbd>Ctrl</kbd>+<kbd>Page Down</kbd> and
  <kbd>Ctrl</kbd>+<kbd>Page Up</kbd>, and any other keys set for KDE's
  **Activate Next Tab** and **Activate Previous Tab**, show the next or previous
  tab. After a page's last tab comes the next page's first, wrapping around at
  the end. Focus moves to the tab, so a screen reader reads its name, unless
  it's in the sidebar, which keeps it. <kbd>Tab</kbd> and
  <kbd>Shift</kbd>+<kbd>Tab</kbd> still move between the sidebar, the page and
  the buttons.
- **Names:** Every control has an accessible name.
  - The parts of a field, such as the text field and button of a folder field or
    the button of a font field, take the field's label, as in **Home folder**
    and **Home folder, Open file dialog**.
  - A form label whose row holds several controls names the first, as in
    **Gallery › Image Conversion**.
  - Lists inside a group or a list editor take its title, the
    [search field](#settings-search) is **Search settings**, and the sidebar is
    **Preferences pages**.
- **Errors and reasons:** An [inline error](#inline-validation), and the reason
  an option is unavailable, are now also the description of the text field
  inside a folder field, which is what has focus; before, only the field around
  it had them. A new error is announced once when it appears, without moving
  focus, and typing on with the same error doesn't repeat it. A message at the
  bottom of Preferences, such as a save failure, is announced too, interrupting
  other speech for a failure or conflict.
- **Focus:** Every control is in the <kbd>Tab</kbd> order and shows focus as the
  widget style draws it. The colour and stylesheet previews are samples only, so
  their controls are left out, as the stylesheet preview's already were.

`SettingsAccessibility` in `src/app/settingsaccessibility.h` is the convention
for new pages: `nameControls()` runs once Preferences is built,
`setDescription()` reaches a field's focus proxy and `announce()` sends a
screen-reader announcement. `SettingsAccessibilityTest` checks that every
control on every page has a name and is in the <kbd>Tab</kbd> order, and covers
the naming rules, errors and reasons on folder fields, announcements and the
page and tab keys; see
[Preferences accessibility](../CAVEATS.md#preferences-accessibility).

## Small windows and long translations

[#226](https://github.com/mikepadiernos/opus-fm/issues/226) checks every page
and tab of Preferences at the dialog's smallest size and fixes what was cut off.
[Small windows, large text and right-to-left](02-layouts.md#small-windows-large-text-and-right-to-left)
already made the pages scroll.

- **One scroll area per page:** KDE Frameworks wraps each page in a scroll area
  of its own, which let the dialog shrink below the smallest useful page, 40
  characters by 10 lines, and scrolled each page inside a second scroll area.
  Each page's own scroll area now takes the wrapper's place, so a page scrolls
  once, in both directions, and the dialog stops at that size. This also drops
  the minimum page height newer KDE Frameworks versions set.
- **Wrapped text:** A page with tabs didn't get the height its wrapped text
  needs at the width it's given, so the bottom lines of long descriptions, and
  the controls below them, were squeezed or cut off, as on **Translation**,
  **Backup** and **Keyboard**. A page now grows to fit and scrolls instead.
- **Messages:** A wrapped message, such as the contrast warning beside the
  colour palette, now shows all its lines in a narrow column; KDE Frameworks
  keeps its text at the height it would have at its preferred width.
- **Tabs:** A page's tabs always scroll with arrow buttons when they don't fit,
  whatever the widget style prefers, so a long translation of a page with many
  tabs, such as **Tools**, doesn't widen the dialog.

The smallest size is now 594 × 255 with the default font, in a right-to-left
layout and with every text half as long again, and 714 × 344 with text 1.5 times
larger. `SettingsLayoutTest` opens Preferences at that size with the default
font, text 1.5 times larger, a right-to-left layout and a pseudo-translation
that lengthens every label, button, group, tab, list item and page name by half,
in both directions. On every page and tab it checks that the page gets at least
its minimum size, that no control is cut off by its parent or squeezed below the
size its layout gives it, that the current tab is shown in full and that the
page names fit the sidebar. CTest runs it again at scale factors of 1.5 and 2.
See [Preferences small windows](../CAVEATS.md#preferences-small-windows).

## Settings search

[#220](https://github.com/mikepadiernos/opus-fm/issues/220) finds settings by
what they're called and what they do, and opens the one found. The field above
the sidebar, which KDE Frameworks provides, now runs this search instead of its
own; <kbd>Ctrl</kbd>+<kbd>F</kbd>, or any other key set for KDE's **Find**,
moves focus to it and selects its text.

- **What it searches:** The names of pages and tabs, group titles, notes and
  every control, as a screen reader names it. A control's tooltip, What's This
  help, accessible description, choices and placeholder describe it. Controls
  hidden for other reasons than being on another tab, such as the Wayland note
  on X11, aren't found, nor are disabled pages and tabs.
- **How it matches:** Every word must match, ignoring case and accents, so
  `fólders` finds **folders**. A word at the start of a word in a control's name
  counts most, then anywhere in its name, its group, tab and page, and last its
  description. A name that starts with the search ranks higher, and so does a
  search of several words found together in a name or description.
- **Results:** The sidebar lists only the pages with a match, or says that
  nothing matches, and the best match's page and tab open as you type. A frame
  marks each control, group or note that matches, and each tab holding one; one
  that matches only by its page or tab isn't marked. Choosing a listed page
  opens the tab of its best match. A screen reader hears how many pages match
  once typing pauses.
- **Keys:** <kbd>Return</kbd> moves focus to the best match on the current page,
  scrolling it into view, and never presses **OK**. A page or tab takes focus on
  its tab. <kbd>Down</kbd> moves to the listed pages, and <kbd>Esc</kbd> clears
  the search, then closes Preferences as before.
- **Edits stay:** Searching only hides sidebar rows and switches pages and tabs,
  so unsaved edits stay pending. Clearing the search lists every page again and
  leaves the current one open.

`SettingsSearch` in `src/core/settingssearch.h` scores the entries, and
`SettingsSearchField` in `src/app/settingssearchfield.h` indexes the pages and
shows the results; `TextMatch` in `src/core/textmatch.h` folds case and accents
for it and for the toolbar reference. `SettingsSearchTest` covers the scoring
and `SettingsSearchUiTest` the field, the keys and a sidebar replaced when its
page titles move. See [Preferences search](../CAVEATS.md#preferences-search).

## List filters

[#545](https://github.com/mikepadiernos/opus-fm/issues/545) adds a filter field
above the long lists of Preferences that people search through:

| Page › tab                      | List                 | Filters by                                        |
| ------------------------------- | -------------------- | ------------------------------------------------- |
| **Tagging › Embedded Metadata** | Properties to read   | Property and the files it's read from             |
| **Tagging › Embedded Metadata** | Properties to import | Property                                          |
| **Keyboard › Shortcuts**        | Customized shortcuts | Action, shortcut, default key or where it applies |
| **Keyboard › Navigation**       | Navigation shortcuts | Area, action, shortcut, extra key or status       |
| **Yazi Mode › Keyboard**        | Preset keys          | Key or command                                    |

- **How it matches:** Every word must appear in a row, in any of its columns,
  ignoring case and accents, as in the settings search. A heading that matches
  shows all its rows, and a heading holding a match stays shown and expands to
  show it.
- **Results:** When nothing matches, the list says so, and a screen reader hears
  how many entries match once typing pauses. A list that is filled again, such
  as the preset keys after choosing another preset or the customized shortcuts
  after **Configure Keyboard Shortcuts** saves, is filtered again.
- **Keys:** <kbd>Down</kbd> and <kbd>Return</kbd> move focus to the list, onto
  the first match when the current row is hidden, without changing the
  selection; <kbd>Return</kbd> never presses **OK**. <kbd>Esc</kbd> clears the
  filter, then closes Preferences as before.
- **Edits stay:** Filtering only hides rows, so checks and import targets
  changed while a list is filtered are kept, stay pending and are listed again
  when the filter is cleared. A property that isn't read stays out of the import
  list whatever the filter, and a mapping filtered out of view still lets new
  items' metadata be imported when a library is refreshed.

`ListFilter` in `src/core/listfilter.h` decides which rows are shown, and
`ListFilterField` in `src/app/listfilterfield.h` is the field; the lists add one
each. `ListFilterTest` covers the matching and `SettingsListFilterTest` the five
fields, their keys and edits made while filtering. See
[Preferences list filters](../CAVEATS.md#preferences-list-filters).

## Scope and precedence

[#395](https://github.com/mikepadiernos/opus-fm/issues/395) says on each setting
whose saved value is only a default what can take its place, and in which order.
The tooltip, What's This help and accessible description of the control end with
"This is a default. The first of these that applies is used instead:" and the
list below; the settings search finds controls by it too. Nothing about the
rules changes; Preferences only describes them.

| Settings                                                                                  | What takes their place, first to last                            |
| ----------------------------------------------------------------------------------------- | ---------------------------------------------------------------- |
| View mode, sorting, hidden files, grouping, columns and automatic folder sizes            | A pane's locked format, then the folder's saved or inherited one |
| Folder colour rules                                                                       | A colour chosen for the folder itself                            |
| Yazi preview, its content, the parent column and column widths                            | The pane's own choice                                            |
| Yazi mode for the left and right panes                                                    | The active workspace's Yazi mode, then the restored session      |
| Location bar presentation of each pane                                                    | The pane's own choice, then the restored session                 |
| Transfer conflicts, drop action, archive destination and search scope                     | A choice made for one operation or search                        |
| Folder synchronization comparison and copy policy                                         | A choice made for one run, then a loaded comparison profile      |
| Default remote protocol, user and authentication                                          | A saved connection's own settings                                |
| Remote drive back ends, read-only mounting and mount folder                               | A connection's own Mount Options                                 |
| Defaults for new workspaces                                                               | A workspace's own behaviors, once it is created                  |
| Appearance a workspace can override, such as the colour scheme, fonts, tabs and view mode | The active workspace's overrides, then its theme profile, last   |

- **Order:** A workspace's appearance comes after a folder's own format and
  colour, as the window applies it, so a locked or saved folder format still
  wins over a workspace's view mode.
- **What applies now:** While the active workspace overrides appearance, each
  overridden control also says, by name, that the workspace overrides it now,
  that it shows the saved default and that the window uses the workspace's
  value. A notice at the top of each tab holding one says how many it overrides
  there, and that changing them changes the defaults, not the workspace. They
  follow the workspace when the catalog changes and go when it no longer
  overrides appearance.
- **Unavailable controls:** A control that is unavailable keeps the reason
  first, then the notes, and its own tooltip again when available.

`SettingsScope` in `src/core/settingsscope.h` lists the settings and their
sources, keeping only those the settings have, and `SettingsScopeNotes` in
`src/app/settingsscopenotes.h` adds the notes and notices. `TooltipNote` in
`src/app/tooltipnote.h` keeps named notes after a tooltip, as the effect notes
of [immediate and shared effects](#immediate-and-shared-effects) now do too.
`SettingsScopeTest` covers the table and its order, and `SettingsScopeUiTest`
the notes on every listed control, the workspace notices and notes on
unavailable controls. See
[Preferences scope and precedence](../CAVEATS.md#preferences-scope-and-precedence).

## Consistency and later effects

[#221](https://github.com/mikepadiernos/opus-fm/issues/221) says on each setting
that doesn't take effect at once in every window, or that is saved where other
applications read it, when it takes effect or where it is saved. The note
follows the control's tooltip, so it's shown on hover, by **What's This?** and
as the control's accessible description, and the settings search finds controls
by it too.

| Note                                                                                               | Settings                                                                         |
| -------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------- |
| Takes effect when Plasma Opus starts again                                                         | Interface language, regional locale and text direction                           |
| Applies to new windows, and to open panes when they next open a folder without a format of its own | Default view mode, sorting and hidden files                                      |
| Applies to windows opened after it is applied                                                      | Previews                                                                         |
| Applies to galleries opened after it is applied                                                    | The gallery's initial zoom, thumbnails, image information and slideshow interval |
| Takes effect at your next login                                                                    | Starting in the system tray to mount remote drives or synchronize cloud pairs    |
| Saved in KIO's settings, so it also applies to Dolphin and other KDE applications                  | The preview size limit and the trash and delete confirmations                    |
| Saved in KDE's service menu settings, so it also applies to Dolphin and other KDE applications     | Each service menu on **Context Menu › Service Menus**                            |
| Saved with the Places panel, so it also applies to Dolphin and KDE file dialogs                    | The Places sections                                                              |
| Saved in Plasma's global shortcuts, which Plasma's Shortcuts settings also list and change         | The global shortcut and its key, and the drop-down window's shortcut             |

- **Restore Defaults:** **Restore Defaults** says that a tab holds settings
  shared with other KDE applications only when it holds one that they read:
  KIO's settings, service menus or the Places sections. The toolbar search field
  and the Mount Points menu, which only change Plasma Opus's toolbar, no longer
  count, and the preview size limit now does.
- **KWin:** The note on **KDE Plasma › KWin** said that Plasma Opus never
  changes KWin's settings, though **Install and Enable**, **Enable** and
  **Disable** turn its script on or off in KWin's plugins. It now says so.
- **Style:** Form labels end with a colon, options don't end with a full stop,
  group and tab titles use title case without punctuation, and labels write
  "file name" and an ellipsis character. "Checksum filename:" and "filename
  patterns" now read "file name". UI names such as "behaviors" and "Favorites"
  keep their spelling.
- **Grouping:** The sidebar groups and tabs keep their places; the
  [proposed settings layout](#proposed-settings-layout) remains a proposal.

`SettingsImpact` in `src/core/settingsimpact.h` lists the settings and their
notes, keeping only those the settings have, and
`SettingsScopeNotes::explainImpact()` adds them to their controls.
`SettingsScopeNotes::noteImpact()` marks controls kept outside the settings, and
`addSharedToggle()` takes where its setting is saved, or none for a setting only
Plasma Opus uses. `SettingsImpactTest` covers the list,
`SettingsConsistencyTest` the style rules and the notes on every listed control,
and `SettingsDefaultsTest` the **Restore Defaults** wording. See
[Preferences consistency](../CAVEATS.md#preferences-consistency).

## Contextual help

[#227](https://github.com/mikepadiernos/opus-fm/issues/227) gives settings whose
effect their label and options don't make obvious one or two sentences of help,
written from the code that reads them. The help comes first in the control's
tooltip, before any precedence or later-effect note, so it's shown on hover, by
**What's This?** and as the control's accessible description, and the settings
search finds controls by it too.

| Area                 | Settings with help                                                                                                                                 |
| -------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| Dates and names      | Calendar, symbolic link name suffix                                                                                                                |
| Listings             | Default column widths, inline folder expansion, opening or dragging from anywhere, pinned items first, ignored names, previews in remote folders   |
| Navigation           | Following symbolic links, restoring the selection, focusing the pane after panel navigation, following the folder in the tree, Tab switching panes |
| Filters              | Default filter scope, keeping filters, highlighting matches                                                                                        |
| Tabs                 | Keeping stacked pane tab bars together                                                                                                             |
| Opening and transfer | Opening executable files, the Copy To and Move To menus, KDE's Copy To and Move To submenus, limiting concurrent transfers                         |
| Previews             | Maximum text in the preview panel                                                                                                                  |
| Tagging              | Indexing hidden items, matching child tags, writing embedded metadata                                                                              |
| Plasma               | Reporting usage to Plasma Activities                                                                                                               |

- **Corrections in help:** **Allow writing library values into files' embedded
  metadata** only turns on **Edit Embedded Metadata…** in the **Import Embedded
  Metadata** window, and its help says so; the label is unchanged.
- **No help:** Settings whose label says enough, and those whose page already
  has a note, such as the system tray, the terminal panel and digit shapes, have
  none.

`SettingsHelp` in `src/core/settingshelp.h` lists the settings and their help,
keeping only those the settings have, and `SettingsScopeNotes::explainHelp()`
adds it to their controls before the other notes. `SettingsHelpTest` covers the
list, its length and a few facts against the code, `SettingsConsistencyTest` the
help on every listed control and its order, and `SettingsSearchUiTest` a search
by help text. See
[Preferences contextual help](../CAVEATS.md#preferences-contextual-help).

## Favourite pages

[#544](https://github.com/mikepadiernos/opus-fm/issues/544) lets you mark the
Preferences pages you use most and open them directly, and reopens Preferences
where it last closed. Marking or opening a page never changes a setting, and
none of it is a change to apply.

| Where                   | How                                                                                                                                                  |
| ----------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| Star beside the buttons | Click it to mark or unmark the page and tab shown; it is checked while they are a favourite. Its menu marks or unmarks them and lists the favourites |
| KDE's Add Bookmark keys | **Ctrl+B** by default, as set in Plasma's shortcuts, marks or unmarks the page and tab shown                                                         |
| Settings menu           | **Settings › Favorite Preferences Pages** opens Preferences at a favourite, or shows it in the open Preferences                                      |
| Reopening               | Preferences opens at the page and tab where it last closed, unless it is opened for a tab, as **Toolbar Settings…** opens Interface › Toolbars       |

- **Stable references:** A favourite is a page and tab, stored as `page/tab`:
  the page's id, its icon name, as the help topics use, and the tab's key, from
  its English title, such as `window/previews`. Neither changes with the
  language or the order of pages and tabs.
- **Session state:** The favourites, their titles and the last page are kept in
  the `[PreferencesPages]` group of `opus-file-managerstaterc`, not in the
  settings, so **Restore Defaults** leaves them as they are. A settings backup
  saves them with the rest of the window state, and restoring it brings them
  back.
- **Limits:** Up to 24 favourites are kept, in the order they were marked,
  without repeats. Invalid references are ignored when read.
- **Missing tabs:** A favourite whose tab no longer exists isn't offered but
  stays stored. Opening one, or a last page that no longer exists, leaves
  Preferences at its first page.
- **During a search:** Opening a favourite clears the settings search first, so
  the page and tab are shown whatever was searched for.
- **Titles in the main window:** Preferences stores the titles of the favourites
  it has a tab for when it opens and when they change, and the Settings menu
  lists those titles, so it doesn't need to build Preferences.

`SettingsPages` in `src/core/settingspages.h` reads, cleans and stores the
references, favourites, titles and last page. `SettingsDialog` gives each tab
its key, adds the star and the shortcut, and saves the last page when it closes;
`MainWindow` fills the Settings menu. `SettingsPagesTest` covers the references
and their storage, and `SettingsFavoritesTest` the keys of every tab, marking
without changing settings, the shortcut, both menus, a search and the last page.
See [Preferences favourite pages](../CAVEATS.md#preferences-favourite-pages).

## Responsive status

[#399](https://github.com/mikepadiernos/opus-fm/issues/399) keeps Preferences
responsive while a page reads a status that can be slow, such as a D-Bus service
that doesn't answer or a folder on a disconnected drive. The status is read off
the GUI thread, so the dialog keeps redrawing and responding to input, and the
label says what is being checked until the answer arrives.

| Page › tab                             | Status                                | How it is read                                                                                   |
| -------------------------------------- | ------------------------------------- | ------------------------------------------------------------------------------------------------ |
| KDE Plasma › Baloo                     | The indexer's state                   | Over D-Bus on a worker thread when the group is shown; KDE File Search settings are read at once |
| Remote and Cloud › Transfers and Cache | Remotes with files waiting to upload  | The rclone cache is scanned on a worker thread when the group is shown, not on every change      |
| Remote and Cloud › LAN Sharing         | Whether the upload folder is writable | On a worker thread, 250 ms after the folder stops changing                                       |
| Applications › Editor                  | Whether the vault folder can be read  | On a worker thread, 250 ms after the folder stops changing                                       |
| Security › Encryption                  | Plasma Vault's vaults                 | With an asynchronous D-Bus call when the list is shown or **Refresh List** is clicked            |

- **Latest answer only:** Each new check drops the answers of earlier ones still
  running, so a slow answer for a folder typed earlier never replaces the status
  of the folder typed now. A vault list requested before the menu was turned
  off, or before a later **Refresh List**, is dropped too.
- **While checking:** The first check of a status, and of each new folder, says
  so, for example "Checking the vault folder …". Checking the same status again,
  as showing the group does, keeps the last answer until the new one arrives.
- **Failures:** A service that doesn't answer is reported in the same label as
  before, such as "Plasma Vault is not available", and a vault list that fails
  keeps the vaults it last showed.
- **Saved choices:** Checking never changes a setting. A missing provider is
  still listed as "(not installed)", and hidden vaults or interfaces that aren't
  listed now stay hidden, as before.
- **Closing:** Answers that arrive after Preferences closes are discarded. A
  check still running finishes in the background: a D-Bus check within its
  timeout, and a folder check when the drive answers.

`StatusReader` in `src/core/statusreader.h` runs a read on Qt's thread pool,
applies only the latest result on the GUI thread, and can wait for input to
settle first. `VaultClient::fetchVaults` asks Plasma Vault without waiting, and
`SystemIndexBackend::readService` reads the indexer from any thread.
`StatusReaderTest` covers a read that doesn't block, stale and cancelled
results, the delay and destroying the reader during a read;
`IntegrationSettingsTest` covers the folder checks and vault replies that arrive
late, out of order, after the menu is turned off and with an error. Some
statuses are still read on the GUI thread; see
[Preferences responsive status](../CAVEATS.md#preferences-responsive-status).

## Folder type columns

**Preferences › View › Folder Type Columns** chooses and orders the additional
Details columns for audio, video, and image folders. The usual Details settings
provide the general columns. On opening a local folder, Opus identifies a media
type when at least 80% of its non-directory items have that MIME type; empty and
mixed folders use the general columns. A locked, local, or inherited folder
format takes precedence. Detection does not create a folder format.

The columns use metadata supplied by installed KDE extractors, so unavailable
properties stay blank. Embedded metadata is read asynchronously for local
regular files, not symbolic links or remote URLs. Changes to the defaults apply
to open folders without an explicit format.

## Remote folders

[#748](https://github.com/mikepadiernos/opus-fm/issues/748) applies the
remote-folder settings to local folders that read like remote ones, because
making previews or adding up folder sizes there means reading over a network or
through a slow FUSE file system. A note under each setting says which folders
count as remote.

| Setting                                                    | Where                                |
| ---------------------------------------------------------- | ------------------------------------ |
| **Show previews in remote folders**                        | Preferences › Interface › Previews   |
| **Automatically calculate remote folder sizes**            | Preferences › View › Folder Formats  |
| **Automatically Calculate Remote Folder Sizes by Default** | View › Folder Sizes, the same option |

| Folder                                                                                                      | Counts as |
| ----------------------------------------------------------------------------------------------------------- | --------- |
| A location that isn't a local folder, such as `sftp:/`, `smb:/` or the trash                                | Remote    |
| A local folder on a network file system, such as NFS or CIFS                                                | Remote    |
| A local folder on a FUSE mount whose source isn't a device under `/dev`, such as sshfs, rclone or gocryptfs | Remote    |
| A local folder on a FUSE file system on a disk, such as NTFS-3G                                             | Local     |
| Any other local folder, including system mounts such as the document portal                                 | Local     |

- **Which mount:** The folder belongs to the mount with the longest mount point
  containing its path, compared after removing `.` and `..`, so
  `/home/user/cloudy` isn't on a mount at `/home/user/cloud`.
- **When:** The folder is classified from `/proc/self/mountinfo` when it is
  opened or redirected. The kernel lists the mounts without asking their file
  systems, so a remote drive that doesn't answer doesn't delay it.
- **Precedence:** A locked folder format and a folder rule's folder-size policy
  still decide folder sizes before the local or remote default, as before.

`MountTable::isRemote`, `mountOf`, `isRemotePath` and `currentMounts` in
`src/core/mounttable.h` classify the mounts, and `FolderView::isRemoteFolder`
applies them. `MountTableTest` covers network, FUSE, disk-backed FUSE, local and
system mounts, mount-point prefixes and the table set for tests, and
`SettingsTest` a folder on an rclone mount, the settings applied to it and both
notes. See
[Remote folder classification](../CAVEATS.md#remote-folder-classification).

## Thumbnail cache

[#749](https://github.com/mikepadiernos/opus-fm/issues/749) shows how much space
the thumbnail cache uses on **Interface › Previews** and offers to clear it. The
cache is the freedesktop.org one in `$XDG_CACHE_HOME/thumbnails`, usually
`~/.cache/thumbnails`, which Dolphin and other applications share, and a note
under the size says so and that thumbnails are made again as folders are viewed.

| State     | Shown                                                                      |
| --------- | -------------------------------------------------------------------------- |
| Measuring | "Measuring the thumbnail cache…", before the first size and after clearing |
| Measured  | The size and number of thumbnails, or that the cache is empty              |
| Clearing  | "Clearing the thumbnail cache…", with **Clear Cache…** unavailable         |
| Cleared   | How much was freed, and how many files couldn't be removed, if any         |

- **Measuring:** The cache is measured off the GUI thread each time the tab is
  shown. Measuring again keeps the last size until the new one arrives.
- **Clearing:** **Clear Cache…** is available when the cache has files. It asks
  first, giving the number of thumbnails and their size, then removes the files
  off the GUI thread and measures the cache again.
- **What is removed:** Every file under the folder, at any depth, including
  failed-thumbnail markers. The folders stay, so applications writing thumbnails
  still find them. Symbolic links are removed, not followed.
- **Not a setting:** Clearing happens at once, so **Apply** stays as it was and
  **Cancel** doesn't undo it; the button says so in its tooltip, as other
  buttons that act at once do.

`ThumbnailCache` in `src/core/thumbnailcache.h` finds, measures and clears the
cache, and `ThumbnailCacheWidget` in `src/app/thumbnailcachewidget.h` shows it
with `StatusReader`. `ThumbnailCacheTest` covers the folder, missing and empty
caches, every size folder, symbolic links and files that can't be removed;
`ThumbnailCacheWidgetTest` measuring when shown, declining, clearing and an
empty cache; and `SettingsTest` the row on **Interface › Previews** and that
clearing doesn't enable **Apply**. See
[Thumbnail cache](../CAVEATS.md#thumbnail-cache).

## Page conventions

[#400](https://github.com/mikepadiernos/opus-fm/issues/400) gathers the
conventions above into a contributor guide,
[Settings pages](../development/settings-pages.md). It lists each convention,
the helper that applies it and the test that enforces it across the dialog. New
pages follow it, and pages for features that aren't available yet follow it when
they ship.

Reviewing the pages against the guide found one gap: controls that other options
turn off didn't always say why. 35 settings and three **Refresh List** buttons
gained a reason, such as "Available when Allow uploads is on".

| Area         | Pages reviewed                                                       | Change                                                                                                        |
| ------------ | -------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------- |
| Shortcuts    | **Keyboard**                                                         | **Show hints after** on **Hints** says why it's unavailable                                                   |
| Search       | **Tagging › Search**, **Workspaces › Search**, **Tools › Search**    | None needed                                                                                                   |
| Tagging      | **Tagging**                                                          | **Import the metadata of new items when a library is refreshed** says it needs a property to import           |
| Integrations | **KDE Plasma**, **Applications**, **Remote and Cloud**, **Security** | Every control turned off by another option says which, including the nine of the drop-down window on **KWin** |
| Themes       | **Themes**                                                           | None needed; tint, corner, line and tab options already gave reasons                                          |
| Branding     | **Branding › Presentation**                                          | None needed; the presentation variant already gave its reason                                                 |

- **Reasons:** "Available when _option_ is on" names the option as it's
  labelled, shortened to its first clause when long. A list that needs two
  options names the nearer one.
- **Shortcut field:** The drop-down window's shortcut field gives no reason,
  since its status already says when the shortcut can't be changed from
  Preferences.
- **Fallbacks:** A field whose value has a safe fallback, such as **Mount in**
  on **Remote Drives**, explains the fallback in its status rather than blocking
  **Apply**.

`SettingsValidationUiTest::everyUnavailableFieldSaysWhy` checks the fields that
are unavailable when the dialog opens, then toggles each option and checks the
fields it turns off. See
[Unavailable-reason coverage](../CAVEATS.md#unavailable-reason-coverage).

## Focused tests

[#401](https://github.com/mikepadiernos/opus-fm/issues/401) follows single
settings through every step on representative tabs, one or two from each area.
The tests above check each convention across the whole dialog;
`SettingsRepresentativePagesTest` checks that the steps work together on pages
of different kinds.

| Step       | Check boxes                                                         | Checked text and folder fields                                  |
| ---------- | ------------------------------------------------------------------- | --------------------------------------------------------------- |
| Search     | Typing part of the label opens the tab; Return focuses it           | Not walked; the tab is opened directly                          |
| Keyboard   | Space changes it                                                    | The value is typed                                              |
| Validation | Not applicable                                                      | An invalid value is explained beside the field and read with it |
| Blocking   | Apply waits for the change and the setting is unchanged             | OK and Apply are unavailable; the note leads back to the field  |
| Defaults   | The tab's defaults restore it and Apply has nothing to do           | The tab's defaults clear the problem                            |
| Apply      | The change is used and saved for the next start                     | A valid value is used and saved                                 |
| Cancel     | Escape drops an edit that isn't applied                             | Escape drops an invalid edit and keeps the saved value          |
| Save fails | Preferences stays open with an error; Retry saves the change        | Preferences stays open with an error; Retry saves the change    |
| Notes      | Later effects and overrides are noted in the tooltip, and only then | Not walked                                                      |

| Area            | Tabs with a check box                                                              | Tabs with a checked field                          |
| --------------- | ---------------------------------------------------------------------------------- | -------------------------------------------------- |
| Interface       | **Interface › Previews**, **Context Menu › Actions**, **Folders › Metadata**       | **Interface › Folders and Tabs** (home folder)     |
| Appearance      | **Themes › Motion and Accessibility**, **Branding › Presentation**                 | **Translation › Dates** (custom date format)       |
| Views and tools | **View › General**, **Yazi Mode › Columns**, **Keyboard › Hints**, **Tools › Search**, **Archives › Defaults**, **Editor › Editor** | **Tools › File Tools** (checksum file name)        |
| Workspaces      | **Workspaces › Search**                                                            | None                                               |
| Tagging         | **Tagging › Privacy**                                                              | None                                               |
| Gallery         | None                                                                               | **Gallery › Image Conversion** (batch destination) |
| Integrations    | **KDE Plasma › KRunner**, **Remote and Cloud › Remote Drives** and **LAN Sharing** | None                                               |
| Security        | **Security › Encryption**                                                          | None                                               |

- **Save failures:** The test replaces the settings file with a folder, so
  writing it fails, then removes the folder before Retry. Check boxes, checked
  fields and arrow-key controls all walk it.
- **Arrow-key controls:** **Tagging › Privacy** changes the new-library storage
  combo box, **Applications › Media** the playback combo box, **Tools › File
  Tools** raises the split part size spin box and **Preferences › Preferences
  Window** the sidebar icon size. Each is found by search, changed with Down or
  Up, and walked through Apply, defaults, Cancel and a failed save.
- **Notes:** Five of the check boxes must carry a note and the rest must not:
  **Show previews in new windows** and **Show hidden files in new windows**,
  which apply later and, for hidden files, can be overridden by a folder's saved
  format, **Start Plasma Opus in the system tray at login…**, which applies at
  the next login, and **Show the parent column** and **Limit new searches to
  the active workspace's locations**, which a workspace can override.
- **Every page:** `everyTopLevelPageHasARow` fails when a top-level page has no
  row. **Backup and Restore** is the one exception: it has actions rather than
  stored settings, and `SettingsDialogTest` and `SettingsRestoreTest` cover it.
  A new page adds a row for one of its settings, as the
  [settings pages guide](../development/settings-pages.md#checklist-for-a-new-page)
  says ([#879](https://github.com/mikepadiernos/opus-fm/issues/879)).

Shared settings that aren't check boxes, such as KIO's, the Places panel's and
global shortcuts, are covered by `SettingsConsistencyTest` and the tests of
their own sections above. See
[Representative settings coverage](../CAVEATS.md#representative-settings-coverage).

## Proposal

### Proposed settings layout

> [!NOTE] This tree is a design proposal, not the current dialog. The current
> dialog has sidebar groups with tabs; see
> [Mapping and behaviour](#mapping-and-behaviour). The tree predates the **KDE
> Plasma**, **Applications**, **Remote and Cloud**, **Security** and
> **Keyboard** groups. It reserves places for some of their settings, now marked
> as merged, but tabs such as **KWin**, **Mount Manager**, **Command Palette**,
> **Keyboard Hints**, **Office**, **Media**, **rclone**, **Remote Drives**,
> **LAN Sharing** and **Encryption** still need mapping.

Inspired by KDE System Settings, add a second navigation column while retaining
Plasma Opus's existing visual style, theme icons and sidebar customization. This
changes navigation, not the application's colours, theme or styling.

1. **Sidebar:** select a category, such as File or Panels. Provide a
   preference-search entry point here; a proposed **General › Favorites** page
   manages favourite settings pages.
2. **Subcolumn:** select a page within the category, such as Views or Operations
   under File, or Terminal under Panels.
3. **Content:** display the selected page's controls, using scoped tabs where
   they help group related settings. Simple pages need no tabs. Keep Apply, OK,
   Cancel, defaults and help accessible across navigation.

For example:

```text
Category sidebar       Subcolumn             Content
─────────────────      ─────────────────     ────────────────────────────
File                   Views                 [General] [Details] [Icons] ...
                       Operations            Default view
                                             Sorting
                                             Hidden files
                                             ...
```

In the tree, `(category)` entries appear in the sidebar, `(subpage)` entries
appear in the subcolumn, and `(tab)` entries appear in the content area.
Unmarked descendants are sections, controls or links, not extra tabs. Existing
tabs are mapped into these destinations; unmarked entries are not necessarily
new features. Names, grouping and ordering can be changed. Subpages start with
general or frequently used controls, followed by related specialized features
and import/export or advanced integrations.

- `[proposed]` identifies M32 navigation or controls not yet established.
- `[merged: M##]` marks settings from a merged milestone that already exist in
  the current dialog, possibly under different group and tab names; the tree
  records where this proposal would place them. The marker also applies to
  descendants.
- `[future: M##]` reserves a place for planned roadmap work; the marker also
  applies to descendants. It does not claim the feature exists or make it a
  prerequisite for M32. No entry uses it now: the M28, M30 and M31 places it
  reserved are merged and marked as such.

```text
Settings
├── General (category)
│   ├── Favorites (subpage) [proposed]
│   │   └── User-selected settings pages
│   ├── Sidebar (subpage)
│   │   └── Sidebar icon size and title position
│   ├── Language and Dates (subpage)
│   │   ├── Language and Layout (tab)
│   │   │   ├── Interface language
│   │   │   ├── Regional formats
│   │   │   ├── Layout direction
│   │   │   └── Numerals
│   │   └── Dates (tab)
│   │       └── Calendar and date/time formats
│   ├── Branding (subpage) [merged: M20]
│   │   ├── Startup Branding (tab)
│   │   │   └── Enable or disable the optional startup branding
│   │   └── Branding Variants (tab)
│   │       └── Choose an available variant without changing app identity
│   └── Data (subpage)
│       ├── Backup and Restore (tab)
│       │   ├── App-owned configuration and layout backup
│       │   ├── Preview
│       │   └── Restore
│       └── Portability (tab) [merged: M16]
│           ├── Workspace import
│           ├── Workspace export
│           └── Conflict review
├── Appearance (category)
│   ├── Toolbars (subpage)
│   │   └── Main and pane toolbar configuration and custom items
│   ├── Menus (subpage)
│   │   ├── Context Menu Actions (tab)
│   │   └── Automation (tab)
│   ├── Folders and Tabs (subpage)
│   │   ├── Behaviour (tab)
│   │   └── Appearance (tab)
│   ├── Status and Location Bars (subpage)
│   ├── Motion (subpage) [proposed]
│   │   └── Desktop motion preferences and app-level animation disable
│   └── Themes (subpage) [merged: M18]
│       ├── Appearance (tab)
│       ├── Colours (tab)
│       ├── Stylesheet (tab)
│       └── Theme Profiles (tab)
├── Panels (category)
│   ├── General (subpage) [proposed]
│   │   ├── Panel appearance
│   │   ├── Title visibility
│   │   └── Layout behaviour
│   ├── Explorer (subpage)
│   │   ├── Combined Places and Folders
│   │   ├── Visible sections
│   │   └── Focus behaviour
│   ├── Linked Panes (subpage)
│   │   └── Startup linking and local roots
│   ├── Preview (subpage)
│   │   ├── General (tab)
│   │   │   └── Preview limits
│   │   ├── Text and Presentation (tab)
│   │   └── Media (tab)
│   ├── Metadata (subpage)
│   │   ├── Information panel fields
│   │   ├── Field ordering
│   │   └── Hover behaviour
│   ├── Text Editor (subpage)
│   │   ├── General (tab)
│   │   │   ├── Opening and placement
│   │   │   └── Text
│   │   ├── Markdown (tab)
│   │   │   └── PDF export
│   │   ├── Drafts and Recovery (tab)
│   │   └── KTextEditor (tab)
│   ├── Terminal (subpage)
│   │   └── Placement and following the active pane's local folder
│   └── Search (subpage) [merged: M22]
│       └── Panel placement and restoring its visibility
├── File (category)
│   ├── Views (subpage)
│   │   ├── General (tab)
│   │   ├── Details (tab)
│   │   ├── Icons (tab)
│   │   ├── Compact (tab)
│   │   ├── Cards (tab)
│   │   ├── Listing Selection and Filters (tab)
│   │   ├── Folder Formats (tab)
│   │   ├── Folder Type Columns (tab)
│   │   └── Listing Previews (tab)
│   └── Operations (subpage)
│       ├── Confirmations (tab)
│       ├── Archives (tab)
│       │   └── Defaults
│       ├── Rules (tab)
│       ├── Metadata (tab)
│       ├── Saved Selection Filters (tab)
│       ├── Transfer Queue (tab)
│       └── Applications (tab)
├── Modes (category)
│   ├── Default (subpage) [proposed]
│   │   ├── Normal dual-pane browsing
│   │   ├── Default view and listing settings (link to File › Views)
│   │   └── Startup folders and session (link to Appearance › Folders and Tabs)
│   ├── Gallery (subpage)
│   │   ├── Opening (tab)
│   │   ├── Information and Display (tab)
│   │   ├── Slideshow (tab)
│   │   └── Image Conversion (tab)
│   └── Yazi (subpage) [merged: M26]
│       ├── Activation (tab)
│       ├── Columns and Preview (tab)
│       ├── Keyboard (tab)
│       └── Workspace Behaviour (tab)
├── Tools (category)
│   ├── Analysis (subpage)
│   │   ├── Duplicate Finder (tab)
│   │   └── Content Chart (tab)
│   ├── Comparison and Sync (subpage)
│   │   ├── File Diff (tab)
│   │   ├── Pane Comparison (tab)
│   │   └── Folder Sync (tab)
│   └── Utilities (subpage)
│       ├── Batch Rename (tab)
│       ├── Listing Export (tab)
│       ├── File Tool Defaults (tab)
│       └── Metadata Editor (tab)
├── Search (category)
│   ├── Defaults (subpage)
│   │   ├── General (tab)
│   │   │   └── Scope and filename or content search
│   │   ├── Filters (tab)
│   │   │   ├── Paths
│   │   │   ├── Subtrees
│   │   │   └── Recursion depth
│   │   └── Saved Searches and Collections (tab)
│   ├── Advanced Search (subpage) [merged: M22]
│   │   ├── Toolbar (tab)
│   │   └── Results (tab)
│   └── Results (subpage) [proposed]
│       ├── Page
│       ├── Matching setting
│       └── Direct navigation
├── Workspaces (category)
│   ├── Management (subpage) [merged: M16, M28]
│   │   ├── Workspaces (tab) [merged: M16]
│   │   │   ├── Locations
│   │   │   └── Exclusive location assignments
│   │   ├── Vault (tab) [merged: M28]
│   │   │   ├── Assigned local vault root
│   │   │   └── Editor, preview and note navigation
│   │   ├── Startup (tab) [merged: M16]
│   │   │   └── Startup workspace or last-used workspace
│   │   ├── Recovery (tab) [merged: M16]
│   │   │   └── Unavailable locations and providers
│   │   ├── Features (tab) [merged: M16]
│   │   │   ├── Workspace features
│   │   │   ├── Theme application [merged: M18]
│   │   │   └── Activity overrides [merged: M28]
│   │   └── Password-gated Folders (tab) [merged: M28]
│   │       └── Folder access managed inside Plasma Opus
│   ├── Layouts (subpage) [merged: M16]
│   │   ├── Layouts (tab)
│   │   │   ├── Restored components
│   │   │   ├── Workspace theme [merged: M18]
│   │   │   ├── Pane location bars
│   │   │   └── Overwrite confirmation
│   │   ├── Indicators (tab)
│   │   │   ├── Active workspace
│   │   │   ├── Unsaved layout
│   │   │   └── Selector placement
│   │   └── Snapshots (tab)
│   │       ├── Restored pane state
│   │       ├── Restored tab state
│   │       └── Restored Yazi mode state [merged: M26]
│   └── Search (subpage) [merged: M16]
│       └── Workspace or all-location default scope
├── Tagging (category) [merged: M24]
│   ├── Libraries (subpage)
│   │   ├── Locations (tab)
│   │   │   ├── Roots
│   │   │   └── Exclusions
│   │   ├── Scanning (tab)
│   │   │   ├── Refresh
│   │   │   └── Scanning limits
│   │   └── Privacy (tab)
│   │       ├── Metadata storage
│   │       ├── Backups
│   │       └── Consent for file writes
│   ├── Tags (subpage)
│   │   ├── Groups (tab)
│   │   │   ├── Stable identities
│   │   │   ├── Names and aliases
│   │   │   └── Relationships
│   │   ├── Display (tab)
│   │   │   ├── Colours
│   │   │   └── Display options
│   │   └── Search (tab)
│   │       ├── Search scope
│   │       └── Parent-tag matching
│   └── Metadata (subpage)
│       ├── Fields (tab)
│       │   └── Text and date fields
│       └── Embedded Metadata (tab)
│           ├── EXIF and ID3 mappings
│           ├── Refresh
│           └── Conflicts
├── Shortcuts (category) [merged: M31]
│   ├── Bindings (subpage)
│   │   ├── Actions
│   │   ├── Alternative bindings
│   │   ├── Key chords
│   │   ├── Contexts
│   │   └── Conflicts
│   ├── Keyboard Map (subpage)
│   │   └── Searchable bindings and printable reference
│   ├── Vim-style Navigation (subpage)
│   │   ├── Mode
│   │   ├── File-list navigation
│   │   └── Text-input behaviour
│   ├── Hints (subpage)
│   │   ├── Sliding or floating key-sequence panel
│   │   ├── Delay
│   │   └── On-demand reference
│   ├── Global Shortcuts (subpage)
│   │   ├── Optional KDE-managed global bindings
│   │   └── Integration shortcut (link to Integrations › KDE Plasma)
│   └── Import and Export (subpage)
│       └── Bindings and conflict preview
└── Integrations (category)
    ├── KDE Plasma (subpage)
    │   ├── Service Menus (tab)
    │   │   └── Installed service actions and plugins
    │   ├── System Tray (tab) [merged: M28]
    │   │   └── Minimize and close behaviour
    │   ├── Activities (tab) [merged: M28]
    │   │   └── Workspace associations and Activity-specific choices
    │   ├── Notifications (tab) [merged: M28]
    │   │   └── Plasma Opus operation events and KDE notification settings
    │   ├── Global Shortcuts (tab) [merged: M28]
    │   │   └── Integration shortcut and KDE shortcut configuration
    │   ├── Online Accounts (tab) [merged: M28]
    │   │   └── Opt-in access and account visibility
    │   ├── Baloo (tab) [merged: M28]
    │   │   └── Search integration and shared indexing controls
    │   ├── KDE Connect (tab) [merged: M28]
    │   │   └── Sharing and remembered device
    │   └── KRunner (tab) [merged: M28]
    │       └── Optional runner and exposed workspaces and locations
    ├── File Manager (subpage) [merged: M28]
    │   └── File chooser portal and default file manager
    ├── Terminal (subpage) [merged: M28]
    │   └── Embedded and separate terminal providers
    ├── Editor (subpage) [merged: M28]
    │   └── Editor provider and terminal session type
    ├── Application Packages (subpage) [merged: M28]
    │   ├── AppImage actions
    │   ├── Flatpak actions
    │   └── Snap actions
    ├── Remote Connections (subpage) [merged: M28]
    │   └── Connection profiles and KDE credential facilities
    ├── Nextcloud (subpage) [merged: M30]
    │   └── Account, asset, sharing and sync integration
    ├── rsync (subpage) [merged: M28]
    │   └── Optional backend and sync defaults
    ├── Atuin (subpage) [merged: M28]
    │   └── Terminal history action and session
    └── MCP (subpage) [merged: M28]
        ├── Access level
        ├── Token
        └── Audit log
```

### Mapping and behaviour

- The current **General › Settings Dialog** tab (page titles and sidebar icon
  size) moves to General › Sidebar. **Translation** tabs move to General ›
  Language and Dates, and **Backup** moves to General › Data; workspace
  portability has a separate tab there and reuses the backup controls.
- Current **Interface** tabs are split between Appearance, Panels and the File
  category's Views and Operations destinations. Current **View** tabs move into
  File › Views.
- **Context Menu › Actions** and **Tools › Automation** move to Appearance ›
  Menus; **Context Menu › Service Menus** moves to Integrations › KDE Plasma.
  Service-menu settings stay under **Context Menu › Service Menus** until this
  reorganization lands. **Archives** and **Files** tabs move to File ›
  Operations. **Gallery** tabs move to Modes › Gallery. The **Editor** and
  **KTextEditor** tabs move to Panels › Text Editor, and **Tools › Embedded
  Terminal** moves to Panels › Terminal. **Tools › Search** becomes its own
  Search category below Tools. **Tools › Linked Panes** moves to Panels;
  remaining tools are grouped by scope under Tools, except Automation,
  Applications and Transfer Queue, which move as shown above.
- **Themes**, **Branding**, **Yazi Mode**, **Tagging** and **Workspaces** are
  merged groups whose current tabs differ from the tree. For example, **Yazi
  Mode** has Activation, Columns, Keyboard, Preview and Workspace Layouts tabs,
  and **Themes** has 12 tabs, including **Motion and Accessibility**,
  **Stylesheet** and **Profiles**. Map each current tab into the proposed
  destinations before adopting the tree. The proposed Appearance › Motion
  subpage partly duplicates **Themes › Motion and Accessibility**, which already
  offers Animations: Follow Plasma, Reduced or Off.
- Favourites are a proposed General subpage. Language and Dates share a subpage,
  as do Folders and Tabs behaviour and appearance. Modes groups normal browsing,
  Gallery and Yazi settings; Default links to the authoritative view and startup
  settings rather than introducing competing values.
- The Metadata page refers to the Information panel, not the Metadata Editor
  tool or file metadata settings. Explorer covers the combined Places/Folders
  panel and any separate panel choices where supported. General panel controls
  include title visibility. Existing embedded-title behaviour is described in
  the [resolved bug report](../BUGS.md#hide-embedded-panel-titles); its
  placement in this tree is proposed.
- Keep each setting owned in one place. Listing preview settings belong under
  File › Views; panel-specific preview settings belong under Panels › Preview.
  Shared preview providers and limits should have one authoritative control with
  links from related pages, not independent values. Similarly, keep editor-wide
  settings under Panels › Text Editor and search defaults under Search ›
  Defaults; link to the latter from Panels › Search. Make clear which editor
  settings also affect standalone windows. Separate embedded areas must not
  replace either file pane; an embedded pane placed in the middle column must
  preserve the file-pane state it temporarily occupies. Coordinate pane
  placement controls with the [interface design](../philosophy/designs.md).
- Listing filters and saved selection filters serve different purposes and stay
  distinct. Advanced Search links to the shared search defaults instead of
  creating a second copy. The integration shortcut arrived with M28 under **KDE
  Plasma › Shortcuts**; keyboard pages link to it rather than adding a
  conflicting binding.
- Integration, keyboard, workspace and tagging pages reuse shared settings where
  applicable. Link to the authoritative controls instead of creating conflicting
  values. Workspace profiles can select features, layout and theme, with
  optional Activity associations and per-Activity choices, which M27 and M28
  provide under **KDE Plasma › Activities**; keep KDE-owned accounts,
  credentials and desktop settings under KDE's control.
- Until M28, the M27 integrations had interim tabs: **General › System Tray**
  held the tray icon and hiding choices, **Workspaces › Activities** turned
  Activity associations and their offers on, while the associations themselves
  were edited in a separate **View › Workspaces › Activity Associations…**
  dialog, and **General › Plasma Search** turned KRunner's workspaces and
  Favorites on or off. The tray choices moved to **KDE Plasma › System Tray**
  with M28 ([#290](https://github.com/mikepadiernos/opus-fm/issues/290)), the
  Activities tab moved to **KDE Plasma › Activities**, which now edits the
  associations too; **View › Workspaces › Activity Associations…** opens it
  ([#391](https://github.com/mikepadiernos/opus-fm/issues/391)), and the Plasma
  Search tab moved to **KDE Plasma › KRunner**, which also turns the results off
  and chooses each workspace and Favorite offered
  ([#394](https://github.com/mikepadiernos/opus-fm/issues/394)). **Terminal
  component** moved from **Tools › Embedded Terminal** to **Embedded terminal**
  under **Applications › Terminal**, beside the terminal that **Open Terminal
  Here** opens; the panel's placement and folder following stay under **Tools ›
  Embedded Terminal**
  ([#295](https://github.com/mikepadiernos/opus-fm/issues/295)).
- Integrations › KDE Plasma groups desktop-specific controls; provider choices
  shared with non-KDE applications remain separate. Password-gated folders are
  placed under Workspaces › Management in this tree; today they are the M28
  **Security › Password-Gated Folders** tab. The gate applies only inside Plasma
  Opus, not as filesystem security.
- Search and favourites navigate to the same underlying pages, not duplicate
  settings. The sidebar search entry point and Search › Results use the same
  preference-search results, separately from file search. A result opens its
  category, page and tab and focuses the control; list filters preserve hidden
  entries and unsaved edits.
- Preserve selection and pending changes when switching categories, pages or
  tabs; select the last visited page within a category when returning to it. On
  narrow windows, collapse or navigate between columns without making pages
  inaccessible; support keyboard focus, screen readers and right-to-left
  layouts. Keep current icon sizing and title placement choices effective.
- Keep Apply, OK, Cancel, page/all defaults and help available independently of
  navigation. Explain scope, effective-value precedence, external KDE ownership
  and immediately applied actions where relevant; do not imply that Cancel
  reverses changes owned by another component.
- Preserve existing saved values, customizations and direct-entry actions when
  reorganizing pages. Keep stable page identities for favourites and links;
  clarify how old links are mapped and report unavailable pages.

### Further consolidation

These are options for review, not changes to the tree above:

- **Applications and integrations:** link File › Operations › Applications with
  the M28 **Applications** group; keep desktop-wide associations distinct from
  Plasma Opus-specific preferences.

## Execution order

1. Inventory existing pages, labels, dependencies, shared KDE settings, restart
   requirements and immediately applied actions. Agree on consistent grouping
   and conventions for existing and future pages. Implement the category
   sidebar, scoped subcolumn and content tabs while preserving the existing
   visual styling, settings and navigation state; test narrow and accessible
   layouts. ([#221](https://github.com/mikepadiernos/opus-fm/issues/221),
   [#400](https://github.com/mikepadiernos/opus-fm/issues/400))
2. Add settings search by name and description, direct navigation to a matching
   control, favourite pages and clearable keyboard-accessible filters for
   suitable long lists. Preserve hidden entries and unsaved edits.
   ([#220](https://github.com/mikepadiernos/opus-fm/issues/220),
   [#544](https://github.com/mikepadiernos/opus-fm/issues/544),
   [#545](https://github.com/mikepadiernos/opus-fm/issues/545))
3. Clarify Apply, OK, Cancel and dismissal with pending edits; restore live
   previews when cancellation can actually do so. Explain immediately applied
   actions and external KDE changes separately.
   ([#222](https://github.com/mikepadiernos/opus-fm/issues/222),
   [#396](https://github.com/mikepadiernos/opus-fm/issues/396),
   [#490](https://github.com/mikepadiernos/opus-fm/issues/490))
4. Add actionable inline validation and contextual help. Explain unavailable
   dependencies, setting scope and effective-value precedence without changing
   the underlying rules.
   ([#224](https://github.com/mikepadiernos/opus-fm/issues/224),
   [#227](https://github.com/mikepadiernos/opus-fm/issues/227),
   [#395](https://github.com/mikepadiernos/opus-fm/issues/395))
5. Implement explicit page or all-page defaults and clarify backup, restore and
   reset boundaries, including a preview of affected app-owned settings,
   excluded credentials and shared KDE data. Preserve M12 confirmations and
   restart requirements.
   ([#223](https://github.com/mikepadiernos/opus-fm/issues/223),
   [#398](https://github.com/mikepadiernos/opus-fm/issues/398))
6. Verify persistence, save failures and conflicting external changes across
   windows and restarts. Keep large lists and provider data responsive;
   coordinate lazy loading and measurement with
   [performance](05-performance.md).
   ([#397](https://github.com/mikepadiernos/opus-fm/issues/397),
   [#399](https://github.com/mikepadiernos/opus-fm/issues/399))
7. Make previews on mounted locations predictable: classify FUSE mounts without
   a local disk, such as sshfs and rclone, as remote for remote previews and
   automatic folder sizes, and show and clear the shared thumbnail cache after
   confirmation, as in
   [Luciole](../philosophy/inspirations.md#luciole--interaction-details).
   ([#748](https://github.com/mikepadiernos/opus-fm/issues/748),
   [#749](https://github.com/mikepadiernos/opus-fm/issues/749))
8. Check keyboard access, focus, accessible errors, small windows, high DPI,
   long translations and right-to-left layouts. Add focused tests for search,
   validation, cancellation, defaults, persistence and shared effects.
   ([#225](https://github.com/mikepadiernos/opus-fm/issues/225),
   [#226](https://github.com/mikepadiernos/opus-fm/issues/226),
   [#401](https://github.com/mikepadiernos/opus-fm/issues/401))

## Open questions

- Which pages and lists need favourites, direct links or filtering first?
- What does each reset affect, and which changes cannot be undone?
- How should external changes be reported when local edits are pending?
- How should the subcolumn collapse or be reached in small windows?
- Are Confirmations, Applications and Transfer Queue easier to find under File ›
  Operations, or should they remain closer to their current locations?
- Are the proposed tool scopes intuitive and are individual tools easy to find?
- Which future categories should be visible only once their features ship?
- Should the merged Themes, Yazi Mode, Tagging and Workspaces groups keep their
  current tabs inside the new structure rather than the regrouped tabs above?
- Where should the M27 to M31 groups (**KDE Plasma**, **Applications**, **Remote
  and Cloud**, **Security** and **Keyboard**) and their unmapped tabs go in the
  tree?

---

[Refinements index](README.md) · ← Previous:
[M32.04 Interaction](03-interaction.md) · Next:
[M32.06 Performance and startup](05-performance.md) →
