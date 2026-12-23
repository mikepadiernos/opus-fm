# M32.04 Interaction

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Refinements index](https://img.shields.io/badge/refinements-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #28](https://img.shields.io/badge/issue-%2328-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/28)
![M32.04 Interaction](https://img.shields.io/badge/M32.04-Interaction-8957e5?style=flat-square)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)

**Goal:** make the application's state and consequences understandable,
accessible and responsive across pane and panel workflows.

**M32 refinement plans:** [1. Review](00-review-and-acceptance.md) →
[2. Menus](01-menus.md) → [3. Layouts](02-layouts.md) → **4. Interaction** →
[5. Settings](04-settings.md) → [6. Performance](05-performance.md) →
[7. Testing](06-testing.md)

> [!NOTE] **Status:** merged. Protection against [late results](#late-results)
> ([#489](https://github.com/mikepadiernos/opus-fm/issues/489)) and the review
> of [destructive confirmations](#destructive-confirmations)
> ([#487](https://github.com/mikepadiernos/opus-fm/issues/487)) and
> [operation source and destination](#operation-source-and-destination)
> ([#542](https://github.com/mikepadiernos/opus-fm/issues/542)) and
> [batch outcomes](#batch-outcomes)
> ([#488](https://github.com/mikepadiernos/opus-fm/issues/488)) and
> [application states](#application-states)
> ([#465](https://github.com/mikepadiernos/opus-fm/issues/465)) and
> [workflow accessibility](#workflow-accessibility)
> ([#463](https://github.com/mikepadiernos/opus-fm/issues/463)) and
> [icon-only controls](#icon-only-controls)
> ([#485](https://github.com/mikepadiernos/opus-fm/issues/485)) and
> [filter visibility](#filter-visibility)
> ([#543](https://github.com/mikepadiernos/opus-fm/issues/543)) and
> [difficult filenames](#difficult-filenames)
> ([#486](https://github.com/mikepadiernos/opus-fm/issues/486)) and
> [contextual help](#contextual-help)
> ([#467](https://github.com/mikepadiernos/opus-fm/issues/467)) and
> [context-sensitive help](#context-sensitive-help)
> ([#541](https://github.com/mikepadiernos/opus-fm/issues/541)) and
> [toolbar items by keyboard](#toolbar-items-by-keyboard)
> ([#493](https://github.com/mikepadiernos/opus-fm/issues/493)) and
> [animations](#animations)
> ([#469](https://github.com/mikepadiernos/opus-fm/issues/469)) and the
> [next item after removal](#next-item-after-removal)
> ([#738](https://github.com/mikepadiernos/opus-fm/issues/738)) and
> [hidden items last](#hidden-items-last)
> ([#739](https://github.com/mikepadiernos/opus-fm/issues/739)) and
> [move into new folder](#move-into-new-folder)
> ([#740](https://github.com/mikepadiernos/opus-fm/issues/740)) and
> [Alt opens Properties](#alt-opens-properties)
> ([#741](https://github.com/mikepadiernos/opus-fm/issues/741)) and
> [tabs in new windows](#tabs-in-new-windows)
> ([#742](https://github.com/mikepadiernos/opus-fm/issues/742)) and
> [incomplete folder sizes](#incomplete-folder-sizes)
> ([#743](https://github.com/mikepadiernos/opus-fm/issues/743)) and the
> [operations panel](#operations-panel)
> ([#744](https://github.com/mikepadiernos/opus-fm/issues/744)) and the
> [space before extraction](#space-before-extraction) check
> ([#745](https://github.com/mikepadiernos/opus-fm/issues/745)) and
> [single compressed files](#single-compressed-files)
> ([#746](https://github.com/mikepadiernos/opus-fm/issues/746)) are implemented,
> and the [redo evaluation](#redo-evaluation)
> ([#747](https://github.com/mikepadiernos/opus-fm/issues/747)) is recorded, and
> [image comparison](#image-comparison)
> ([#763](https://github.com/mikepadiernos/opus-fm/issues/763)),
> [external document viewers](#external-document-viewers)
> ([#764](https://github.com/mikepadiernos/opus-fm/issues/764)) and
> [interaction regressions](#interaction-regressions)
> ([#468](https://github.com/mikepadiernos/opus-fm/issues/468)) are implemented;
> the rest of this page is a proposal for review. The
> [roadmap](../ROADMAP.md#m32-refinements) defines the scope of M32.04; its
> issues and the project board track status.

## Contents

- [Problem](#problem)
- [Late results](#late-results)
- [Destructive confirmations](#destructive-confirmations)
- [Operation source and destination](#operation-source-and-destination)
- [Batch outcomes](#batch-outcomes)
- [Application states](#application-states)
- [Workflow accessibility](#workflow-accessibility)
- [Icon-only controls](#icon-only-controls)
- [Filter visibility](#filter-visibility)
- [Difficult filenames](#difficult-filenames)
- [Contextual help](#contextual-help)
- [Context-sensitive help](#context-sensitive-help)
- [Toolbar items by keyboard](#toolbar-items-by-keyboard)
- [Animations](#animations)
- [Next item after removal](#next-item-after-removal)
- [Hidden items last](#hidden-items-last)
- [Move into new folder](#move-into-new-folder)
- [Alt opens Properties](#alt-opens-properties)
- [Tabs in new windows](#tabs-in-new-windows)
- [Incomplete folder sizes](#incomplete-folder-sizes)
- [Operations panel](#operations-panel)
- [Space before extraction](#space-before-extraction)
- [Single compressed files](#single-compressed-files)
- [Redo evaluation](#redo-evaluation)
- [Image comparison](#image-comparison)
- [External document viewers](#external-document-viewers)
- [Interaction regressions](#interaction-regressions)
- [Proposal](#proposal)
- [Execution order](#execution-order)
- [Open questions](#open-questions)

## Problem

Plasma Opus runs many asynchronous and multi-pane workflows: two panes with
tabs, embedded panels, KIO operations, searches and previews. Users need to know
which pane an action affects, what happened to each item and why an action is
unavailable, whether they use a mouse, a keyboard or a screen reader.

M32.04 asks to:

- prevent late listing, preview and search results from updating the wrong pane,
  tab or dialog;
- make destructive confirmations, pane source and destination, batch results and
  loading, empty and error states clear;
- review keyboard navigation, focus, screen-reader names, contrast and tooltips,
  reusing M31 shortcuts and KDE accessibility facilities;
- show active filters and their scope, and display long, similar and
  bidirectional filenames clearly;
- improve contextual help and discovery, including keyboard-accessible custom
  toolbar items;
- smooth small workflows such as selection after deleting, moving dropped items
  into a new folder, tab detaching and partial folder sizes, and add an
  operations panel, archive extraction checks and an evaluation of redo;
- compare images side by side and hand documents to an external viewer at the
  previewed page;
- add subtle, optional animations and focused interaction tests.

## Late results

[#489](https://github.com/mikepadiernos/opus-fm/issues/489) audited the
asynchronous work that reports back to a pane, panel or dialog: listings, folder
sizes, previews, the gallery, searches, checksums, the font preview and
Nextcloud requests. Most of it already ignored results for a folder, item or
request that is no longer shown. These paths did not:

- **Secondary folder errors:** unreadable folder metadata, a folder format that
  can't be saved or a folder size that can't be calculated was reported as a
  listing failure. The pane then dropped a pending reveal, so items it was asked
  to select, for example by **Show in Folder** in the search panel or by another
  application, were not selected. These errors now only appear in the status
  bar; a folder that can't be listed is still treated as before.
- **Live search offer:** after an indexed search, **Search Current Folder Live**
  ran in whichever folder the search panel followed by then. Moving the panel to
  another folder now hides the offer, and returning to the folder searched shows
  it again ([#830](https://github.com/mikepadiernos/opus-fm/issues/830)). A new
  search or a change of scope withdraws it for good. The workspace offer is
  unaffected, because it doesn't depend on the folder.
- **Yazi search status:** the Yazi status row kept reporting a search started
  with its keys after the pane moved to another folder. Leaving the folder now
  clears the row; returning to it shows the search's latest status again (#830).
  The search panel shows the outcome throughout.
- **Late folder results:** a folder error or occupied space result that arrives
  after its pane left the folder starts with the folder's name, such as
  "In Documents: …", so it doesn't look like the current folder's (#830).
- **File chooser:** the chooser showed a secondary folder error, such as
  unreadable metadata, and then hid it at once when the view reported the new
  folder. It now keeps a message about the folder shown, and hides only one
  about a previous folder (#830).
- **Occupied space:** **Calculate Occupied Space** now names the item, or counts
  the items, it measured, since the result can arrive after the selection or
  folder changes. Errors name them too.
- **Font installer:** a failure to start the font installer is shown only if the
  same font is still previewed.
- **Cancellation:** progress from a search or checksum operation that is being
  canceled no longer replaces **Canceling…** before the work stops.
- **Deleted folder check:** when KIO reports the shown folder deleted, the view
  checks whether it still exists. A check still running for a folder the view
  has left no longer holds back the check for the new folder.

`MainWindowTest`, `SearchWidgetTest` and `YaziModeUiTest` cover the first four.
See [late results](../CAVEATS.md#late-results) for the limits.

## Destructive confirmations

[#487](https://github.com/mikepadiernos/opus-fm/issues/487) reviewed the prompts
shown before work that deletes, replaces or discards something. Each one now
names the affected item or target, uses a button that states the action, such as
**Remove Pair**, **Replace Original** or **Synchronize**, instead of a generic
**Yes** or **Continue**, and keeps **Cancel** as the default, so pressing Return
doesn't confirm.

- **Shared prompt:** `ConfirmPrompt::ask()` in `src/app/confirmprompt.cpp` shows
  a plain-text warning with a named action button and **Cancel** as the default.
  Workspaces, path filters, batch renaming, metadata editing and cloud
  synchronization pairs use it.
- **Dangerous actions:** KDE message boxes for irreversible actions are marked
  dangerous, which makes **Cancel** their default. This covers closing the
  window with queued transfers, adding to an archive in place, removing a folder
  format, uninstalling an application package, replacing an image's original or
  discarding its edits, discarding editor drafts and visual edits, deleting
  tags, tag groups and tag fields, forgetting library entries, resetting
  shortcuts, removing remote connections and replacing files from the file
  chooser.
- **Named targets:** prompts name the file, folder, image, workspace, connection
  or pair they affect, and count items where several are affected, for example
  the number of pending transfers or open tabs when closing the window and the
  number of files a batch rename changes.
- **New confirmations:** removing a remote connection, removing a cloud
  synchronization pair and discarding a saved editor draft now ask first.
  Removing a pair keeps both folders; adding it again treats the next run as a
  first synchronization.
- **Synchronization plans:** folder synchronization names both folders and
  confirms with **Synchronize**. The cloud synchronization review makes
  **Cancel** the default when the plan deletes items.
- **Completed file names:** when a backup, keymap or keyboard map export adds a
  missing suffix, it asks before replacing an existing file with the completed
  name, which the file dialog didn't check.
- **Unchanged:** deleting and moving files to the trash still follow KIO's
  confirmation settings in System Settings › File Management, and the duplicate
  finder keeps its own prompt because KIO doesn't ask before moving items to the
  trash by default.

`ConfirmPromptTest`, `CloudSyncDialogTest`, `EditorPanelTest`,
`RemoteProfilesDialogTest` and `IntegrationSettingsTest` cover the new prompts
and safe defaults. See
[destructive confirmations](../CAVEATS.md#destructive-confirmations) for the
limits.

## Operation source and destination

[#542](https://github.com/mikepadiernos/opus-fm/issues/542) made the pane that
supplies items and the folder that receives them clear before **Copy to Other
Pane** (F5) or **Move to Other Pane** (F6) runs, without relying on colour.

- **Named folders:** the tooltip and status bar tip of both actions name the
  number of selected items, the source folder and pane, and the destination
  folder and pane, for example _Copy 2 items from “Photos” (First Pane) to
  “Backup” (Second Pane)_. Without a selection they name the destination.
- **Hidden other pane:** in the single-pane layout, the tooltip adds that the
  other pane is hidden, since the operations still use its folder.
- **Start message:** when the operation starts, the status bar names the item
  count and both folders and panes. KIO's progress and conflict handling are
  unchanged.
- **Screen readers:** each pane's folder list is named “Folder contents, First
  Pane” or “Folder contents, Second Pane”. Its description says whether it is
  the active pane, whose selection operations use, or the other pane, which
  **Copy to Other Pane** and **Move to Other Pane** use as their destination.
- **Selection kept:** switching panes with **Switch Pane** or a click keeps each
  pane's selection, so switching back restores the items an operation uses.

`MainWindowTest` covers the tooltips, accessible names and descriptions, and the
kept selection. See
[operation source and destination](../CAVEATS.md#operation-source-and-destination)
for the limits.

## Batch outcomes

[#488](https://github.com/mikepadiernos/opus-fm/issues/488) reviewed how batch
work reports partial completion, skipped items and stopping. Stopping a batch is
not a rollback: work already done stays done. Each batch now says so, and says
which items were not attempted.

- **Shared wording:** `BatchOutcome` in `src/core/batchoutcome.cpp` provides the
  shared texts: _Changes made before stopping were kept; stopping doesn't undo
  them_, _Stopped after 3 of 10 items_ and _…and N more_ for long lists.
- **Cloud synchronization:** a partly synchronized run adds its reason to the
  summary, and a canceled run says whether it changed anything. The skipped
  items label gives examples such as symbolic links, and **Run Details…** lists
  every error and skipped item from the last run. The status tooltip caps the
  error list.
- **Batch rename:** each row reads **Renamed**, **Unchanged**, **Failed** with
  the error, or **Not attempted**. The summary counts the renamed items and says
  the rest were not attempted.
- **Encryption:** stopping marks the remaining files **Not processed** and
  counts the files already done and those that failed.
- **Checksums:** verification states how many files failed, and canceling it
  says no files were changed.
- **Transfers:** stopping a queued transfer asks first, with **Stop Transfer**
  and **Cancel** as the default, and says that copied or moved items stay at the
  destination.
- **Folder synchronization and custom commands:** stopping rsync or a custom
  command says that changes already made are kept; a crashed command is reported
  as a crash.
- **Compression:** a failed archive no longer leaves an incomplete file behind,
  unless the file existed before. The error names the archive and shows the
  details separately.

`BatchOutcomeTest`, `CloudSyncRunnerTest`, `CloudSyncDialogTest`,
`BatchRenameTest`, `FileEncryptionTest`, `TransferQueueDialogTest`,
`CustomCommandDialogTest`, `ArchiveWriterTest` and `MainWindowTest` cover these
messages. See [batch outcomes](../CAVEATS.md#batch-outcomes) for the limits.

## Application states

[#465](https://github.com/mikepadiernos/opus-fm/issues/465) made a folder list
that shows no items say why, and made disabled file actions say what they need.

- **Folder list states:** instead of a blank list, the pane says that the folder
  is loading, can't be opened, is locked, is empty, or hides everything it
  contains. A folder that can't be opened keeps KIO's error and suggests
  **Reload**, so the failure stays visible after the status bar message
  disappears. An empty folder notes when hidden files aren't shown.
- **Filtered and hidden items:** when the filter bar hides every item, the
  message names the filter and suggests clearing it. When Ignored names, the
  **Hide in parent folder** option or a locked password-protected folder hides
  everything, the message counts the hidden items and names those causes. A flat
  list says that the folder and its subfolders have no files.
- **Quick listings:** the loading message appears only after 300 ms, so quick
  listings don't flash it.
- **Pointer and screen readers:** the message doesn't take clicks, drops or
  context menus from the list below it, and it is added to the folder list's
  accessible description.
- **Disabled actions:** file actions that need a selection, such as **Rename**,
  **Delete Permanently**, **Compress**, checksums, encryption and archive tools,
  say in their tooltip and status bar tip what to select, for example _Select
  one or more items first_ or _Select a single file first_. Actions that need a
  local folder, such as **Open Terminal Here** and **Find Duplicate Files**, say
  so. The default tips return once the action is available.
- **Unchanged:** KIO still reports copying, moving and deleting through Plasma's
  notifications; Plasma Opus doesn't add a second progress display.

`ListingStateTest` covers the messages and their order, and `MainWindowTest`
covers the folder list states and the disabled action reasons. See
[application states](../CAVEATS.md#application-states) for the limits.

## Workflow accessibility

[#463](https://github.com/mikepadiernos/opus-fm/issues/463) reviewed keyboard
focus, screen-reader names and contrast across the pane and panel workflows,
building on the M31 navigation actions and the
[M32.01 consistency checks](00-review-and-acceptance.md).

- **Focus after closing a panel:** closing the Places, Tags, Information,
  preview, editor, search or terminal panel while it has the keyboard focus,
  with its action or its close button, moves the focus to the active pane's file
  view. Before, Qt moved it to the next control in the window, such as a
  location bar button or the Yazi mode status button. The active pane stays the
  same.
- **Region shortcuts:** **Focus First Pane**, **Focus Second Pane**, **Focus
  Preview Panel** and **Focus Embedded Terminal** reach each region, and the
  last two give the focus back to the active pane when pressed again. They are
  unchanged and still never take keys from text fields or the terminal.
- **Screen-reader names:** with every panel shown, in Yazi mode and with the
  command palette open, every control that takes the keyboard focus has a name.
  The Places panel, the search results and collection lists, the saved searches
  list and the saved path filter list had none and now do.
- **Contrast:** coloured file names, from **File Colour**, file type colour
  rules or labels, and coloured tab text keep their hue but are darkened or
  lightened to at least 4.5:1 against the view or tab bar background, as folder
  name colours already were. The chosen colour is stored unchanged, so it reads
  well again in another colour scheme.

`WorkflowAccessibilityTest` covers the focus return for each panel and for a
dock's close button, the region shortcuts, the names in every panel and in the
keyboard modes, and the name contrast. See
[workflow accessibility](../CAVEATS.md#workflow-accessibility) for the limits.

## Icon-only controls

[#485](https://github.com/mikepadiernos/opus-fm/issues/485) reviewed the
controls that show only an icon. KDE's main toolbar buttons already add their
action's shortcut to the tooltip, and the pane toolbars did the same for the
window actions they share. Buttons that do what a window action does without
being its button didn't.

- **Shortcuts in tooltips:** the new tab button beside each pane's tabs and the
  preview panel's **Open gallery** button, and the close buttons of the preview,
  search and terminal panels, now add the shortcut of **New Tab**, **Open
  Gallery**, **Preview Panel**, **Search Panel** or **Embedded Terminal**, for
  example _Open a new tab (Ctrl+T)_. A shortcut changed in **Settings ›
  Configure Keyboard Shortcuts…** replaces the old one, and a removed shortcut
  leaves the plain tooltip.
- **Screen-reader names:** the new tab button and the preview panel's previous
  image, next image and gallery buttons are named after their tooltip, without
  the shortcut. The **Open** button in the preview panel has a tooltip.
- **Pane context:** each pane's toolbar and tab bar are named “First Pane
  toolbar” and “First Pane tabs”, or “Second Pane …”, so a screen reader can
  tell apart buttons that both panes label the same way.
- **Shared wording:** `ShortcutToolTip` in `src/core/shortcuttooltip.cpp`
  formats _tooltip (shortcut)_ for the pane toolbars and these buttons, and
  `UiConventions::showShortcutInToolTip()` keeps a button's tooltip in step with
  its action.

`ShortcutToolTipTest` covers the wording and `WorkflowAccessibilityTest` covers
the tooltips, their updates and the names. See
[icon-only controls](../CAVEATS.md#icon-only-controls) for the limits.

## Filter visibility

[#543](https://github.com/mikepadiernos/opus-fm/issues/543) made a pane's name
filter, its scope and what it hides visible in the pane, and separated clearing
it from the other filters and from Search.

- **Counts:** while the filter bar has text, a count beside the field shows how
  many items it shows out of those it would show without it, for example _2 of
  3_. Its tooltip, also the field's accessible description, says what the filter
  matches, which kinds of items it applies to, how many more items Ignored
  names, the **Hide in parent folder** option or a locked password-protected
  folder hide, and whether hidden files are shown.
- **Status bar:** without a selection, the item count reads _2 of 3 items shown_
  while the filter has text, in the shared status bar and in each pane's own
  one. A selection still shows _1 of 2 selected_.
- **Scope:** the scope button shows **Files**, **Folders** or **Files and
  Folders** beside its icon, so the scope is visible without opening its menu.
- **Restored filters:** a filter restored with the session or a workspace now
  shows the filter bar. Before, the bar could stay hidden while the filter still
  hid items.
- **Clearing:** the close button is named **Clear name filter**, and its tooltip
  says that hidden files and ignored names stay hidden. **Clear Filter** and
  <kbd>Esc</kbd> are unchanged.
- **Filtering and Search:** the placeholder reads _Filter this folder by name…_,
  and the field's tooltip points to Search for subfolders and other locations.
- **Shared wording:** `FilterSummary` in `src/core/filtersummary.cpp` builds the
  counts, the status bar text and the description.

`FilterSummaryTest` covers the wording, and `FilterTest` covers the counts, the
scope button, the status bar text and the restored filter bar. See
[filter visibility](../CAVEATS.md#filter-visibility) for the limits.

## Difficult filenames

[#486](https://github.com/mikepadiernos/opus-fm/issues/486) made names that are
hard to read, or that could pass for another name, readable in listings, search
results and the batch rename preview, without changing the names themselves.

- **Marks:** characters that change the text direction, invisible characters and
  C1 control characters show as their code point, for example
  _photo[U+202E]gpj.exe_ rather than a name that reads _photoexe.jpg_. Other
  control characters, such as a line break, show as control pictures such as
  _␊_, and a space at the start or end of a name shows as _␣_. Zero-width
  joiners stay as they are, because scripts such as Persian and Devanagari, and
  emoji sequences, need them.
- **Explanations:** the tooltip of such a name shows its marked form and says
  what is unusual: direction, control or invisible characters, a space at the
  start or end, an unusual or repeated space, or Latin, Greek and Cyrillic
  letters mixed within a word, which can look alike.
- **Long names:** folder lists, search results, the search collection and the
  batch rename preview elide long names in the middle, so the end of a name, and
  with it the extension, stays visible. The batch rename preview's tooltips show
  each full path.
- **Real names:** renaming, **Copy Path**, drag and drop, file operations and
  listing exports keep the actual name. The inline rename editor shows it
  unchanged.
- **Sentences:** **Copy to Other Pane** and **Move to Other Pane** isolate the
  folder names in their tooltips and status bar text, so a right-to-left name
  doesn't reorder the sentence around it.
- **Shared rules:** `FileNameDisplay` in `src/core/filenamedisplay.cpp` builds
  the marked form, the isolated form and the explanations.

`FileNameDisplayTest` covers the marks and explanations, and
`FileNameDisplayUiTest` covers the folder list, its export, search results and
the batch rename preview. See
[difficult filenames](../CAVEATS.md#difficult-filenames) for the limits.

## Contextual help

[#467](https://github.com/mikepadiernos/opus-fm/issues/467) made pane actions,
view modes and customization explain themselves when asked, without onboarding,
new prompts or changes to any setting.

- **What's This?:** KDE's **Help › What's This?**,
  <kbd>Shift</kbd>+<kbd>F1</kbd> by default, now explains what was previously
  silent. Choose it, then click a menu action or a part of a pane.
- **Actions:** the view modes, **Show Flat (No Folders)**, **Yazi Mode**, the
  pane layout, switching, focusing, swapping and linking actions, **Copy to
  Other Pane** and **Move to Other Pane**, **Dim Inactive Pane**, **Filter…**,
  **New Tab**, the panel layout, **Customize Main Toolbar**, **Keyboard Hints**,
  **Keyboard Map…** and **Shortcut Hints** say what they do and, where it
  applies, which setting changes their default.
- **Shortcuts:** each action's help ends with its current shortcut and follows a
  saved change to it, as the tooltips of icon-only controls do.
- **Pane parts:** the folder list, the tab bar, the location bar and the filter
  bar explain what they show and where their options are. The help reaches the
  widgets inside them, such as the list of a view.
- **Shared wording:** `ActionHelp` in `src/core/actionhelp.cpp` holds the help.

`ActionHelpTest` covers the help and its shortcut line, and
`WorkflowAccessibilityTest` covers the actions, the pane parts and a changed
shortcut. See [contextual help](../CAVEATS.md#contextual-help) for the limits.

## Context-sensitive help

[#541](https://github.com/mikepadiernos/opus-fm/issues/541) opens the user
documentation at the part that matches where the user is, from the main window,
Preferences and the dialogs, without building a separate handbook.

- **Main window:** **Help › Plasma Opus Handbook** (<kbd>F1</kbd> by default)
  opens the help viewer at the features overview. With the focus in the tag
  panel it opens the tagging guide, and with the active pane in Yazi mode it
  opens the Yazi mode guide.
- **Preferences:** the **Help** button, or <kbd>F1</kbd>, opens the help for the
  current page and, where one has its own section, the current tab, such as the
  keyboard guide for **Keyboard** or the Nextcloud guide for its tab in **Remote
  and Cloud**. Pages without a section of their own open the interface
  customization section.
- **Dialogs:** **Keyboard Map…**, the keymap import dialog and **Nextcloud
  Accounts** have a **Help** button that opens their section.
- **Help viewer:** shows the documentation as formatted text, with **Back** to
  return from a followed link and **Open Online** for the same page on GitHub.
  Links to other installed documents open in the viewer; other links open in the
  browser only when clicked.
- **Local documentation:** the README, the caveats and the user guides are
  installed under the data folder (`opus-file-manager/help/`). When they are
  missing, as when running from a build folder, the viewer says so and offers
  the online page instead of opening it.
- **Shared mapping:** `HelpTopics` in `src/core/helptopics.cpp` maps the
  windows, pages and tabs to their documents and sections.

`HelpTopicsTest` checks that every topic names an installed document and an
existing section, and that CMake installs each document. `HelpViewerTest` covers
the main window, Preferences pages and tabs, the dialog buttons, links and the
missing-help page. See
[context-sensitive help](../CAVEATS.md#context-sensitive-help) for the limits.

## Toolbar items by keyboard

[#493](https://github.com/mikepadiernos/opus-fm/issues/493) makes the
[toolbar custom items](02-layouts.md#toolbar-custom-items) and the other toolbar
entries usable without dragging. Choose **Customize Main Toolbar** to open the
**Toolbar Actions** panel.

- **Adding:** Select an action or saved command in the list and choose **Add to
  Toolbar** for the main toolbar or either pane toolbar. <kbd>Enter</kbd> adds
  the selected entry to the main toolbar.
- **Items on This Toolbar:** Below the list, choose a toolbar to list its
  entries in order. **Earlier** and **Later** (<kbd>Ctrl</kbd>+<kbd>Up</kbd> and
  <kbd>Ctrl</kbd>+<kbd>Down</kbd>, or <kbd>Ctrl</kbd>+<kbd>Left</kbd> and
  <kbd>Ctrl</kbd>+<kbd>Right</kbd>) move the selected entry one place.
  **Remove** (<kbd>Delete</kbd>) takes it off the toolbar. **Options** (the
  <kbd>Menu</kbd> key or <kbd>Shift</kbd>+<kbd>F10</kbd>) opens the same menu as
  right-clicking its button, to change its icon, label or button style. The list
  follows changes made by dragging, and the new order is saved at once.
- **Saved commands are kept:** Removing an item, by any of these ways or by
  dragging, only takes it off that toolbar. The command stays in **Scripts and
  Custom Commands…** and on the other toolbars.
- **The intended pane:** A command on a pane toolbar runs in that pane: the pane
  becomes the active one first, so the command uses its folder and selection. It
  still opens its preview and asks before running. When that pane can't run
  commands, such as for a remote folder or a password-protected folder that is
  still locked, the status bar says why instead.

`ToolbarItemsEditorTest` covers the keys, the buttons and keeping the selection,
and that a pane's item activates its pane and reports when it can't run.
`MainWindowTest::toolbarItemsCanBeArrangedFromTheKeyboard` covers moving and
removing entries on the main and a pane toolbar, the options menu, the saved
command surviving removal and a pane item running in its pane. See
[toolbar items by keyboard](../CAVEATS.md#toolbar-items-by-keyboard) for the
limits.

## Animations

[#469](https://github.com/mikepadiernos/opus-fm/issues/469) keeps motion short,
consistent and optional. Plasma Opus animates only where motion shows where
something came from, and every state stays clear without it.

- **One setting:** **Animations** in **Preferences › Themes › Motion and
  Accessibility** controls every transition. **Follow Plasma** allows movement
  and fades, **Reduced** keeps only fades, at half their usual length, and
  **Off** turns both off. There is no separate switch.
- **Plasma's preference:** Durations come from the widget style. When
  **Animation speed** in System Settings is set to **Instant**
  (`AnimationDurationFactor` of 0 in `kdeglobals`), Plasma Opus turns its motion
  off as well. A change in System Settings applies to open windows at once.
- **Movement:** The filter bar grows open, messages such as those in Preferences
  and the mount manager slide in and out, docked panels animate when they are
  moved or resized, and the shortcut hint popup slides in.
- **Fade:** The startup splash fades out.
- **Short and responsive:** No transition lasts longer than 400 ms. Hiding a bar
  is instant, and a bar that is closed while it grows open closes at once.
  Nothing animates in a window that isn't shown yet.
- **Dialogs:** Plasma Opus doesn't animate dialogs; KWin's window effects open
  and close them.

`MotionTest` covers the durations for each setting and Plasma's animation speed,
including unreadable values. `MotionEffectsTest` covers the filter bar growing
open and closing at once, messages and the setting and Plasma's speed turning
motion off. See [animations](../CAVEATS.md#animations) for the limits.

## Next item after removal

[#738](https://github.com/mikepadiernos/opus-fm/issues/738) keeps keyboard work
going after items leave a listing, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **Operations:** **Move to Trash** (<kbd>F8</kbd> or <kbd>Delete</kbd>),
  **Delete Permanently** (<kbd>Shift</kbd>+<kbd>Delete</kbd>), **Move to Other
  Pane** (<kbd>F6</kbd>) and the **Move To** menu follow the removal, whether
  they're started from a menu, a toolbar, a shortcut or Yazi keys. So do **Cut**
  and **Paste** moves and items dragged from the pane and dropped anywhere in
  Plasma Opus with a move.
- **What is selected:** When the items leave the listing, the item that followed
  the first of them in view order is selected and made current, so the arrow
  keys continue from it. When nothing follows, the nearest item before them is
  selected instead. Items inside a removed folder aren't candidates.
- **Originating pane only:** Only the pane where the operation started changes
  its selection. The other pane, and items that disappear because of another
  application or an external change, keep the selection as it is.
- **Leaving the selection alone:** Nothing changes when the operation is
  cancelled at KIO's confirmation or fails before any item leaves, when you
  select something else while it runs, or when the pane lists another folder
  first.
- **When KIO reports late:** Removed items are followed until the folder reports
  them, not for a fixed time after the operation ends. Local items that still
  exist when it ends weren't removed, so they aren't followed; a folder that
  never reports a removal stops being followed after a minute.

`RemovalSelectionTest` covers the choice of item, including gaps, the last item,
items inside removed folders, trailing slashes and remote URLs.
`RemovalSelectionUiTest` covers deleting through KIO, external removals, a
failed job, items the job left, items reported only after the job ends,
drag-and-drop moves and copies, a
selection changed meanwhile and another folder listed meanwhile;
its KIO cases run under a private session bus. See
[next item after removal](../CAVEATS.md#next-item-after-removal) for the limits.

## Hidden items last

[#739](https://github.com/mikepadiernos/opus-fm/issues/739) lets shown hidden
items step aside, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details), so the
items you usually work with stay at the top while hidden files are shown.

- **Option:** **Hidden Items Last** in each pane's sort menu lists hidden files
  and folders after the visible ones. It applies only while hidden files are
  shown (<kbd>Ctrl</kbd>+<kbd>H</kbd>).
- **What counts as hidden:** Names that start with a dot, names listed in the
  folder's `.hidden` file and folders marked **Hide in parent folder**.
- **Order:** Each part keeps the pane's sort column and direction, and **Folders
  First** applies within each part, so visible folders come first, then visible
  files, hidden folders and hidden files. Reversing the order keeps hidden items
  last. With **Sort pinned items first** on, pinned items stay at the top, and
  with grouping on, hidden items go last within each group.
- **Every view:** The details, icons, compact and cards views and the current
  Yazi column share the order.
- **Remembered:** A folder format saves the choice with the other sort settings,
  under the Plasma Opus key `hiddenLast`. Folders without a format, or with a
  format saved before this option, follow **Hidden files and folders after
  visible ones** under **Sorting** in **Preferences › View › General**, which is
  off by default.

`FolderMetadataTest` covers saving, clearing and refusing the format key.
`SortHiddenLastUiTest` covers the order in each direction, with and without
folders first, by size and within groups, the folder format, the setting and the
pane's sort menu. See [hidden items last](../CAVEATS.md#hidden-items-last) for
the limits.

## Move into new folder

[#740](https://github.com/mikepadiernos/opus-fm/issues/740) groups dropped items
in one step, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **Action:** **Move into New Folder…** in KIO's drop menu, after **Move Here**,
  **Copy Here** and **Link Here**, asks for a folder name in the drop target,
  creates the folder and moves the dropped items into it. The name starts as
  **New Folder**, or a free variant of it when that name is taken.
- **When it's offered:** The drop menu appears when **Dropping files without a
  modifier key** in **Preferences › Interface › Confirmations** is **Ask what to
  do**, the default, and no modifier key is held. The action is disabled when
  the items can't be moved, when the drop target can't hold new folders, or when
  a folder would be moved into a new folder inside itself.
- **Never an existing folder:** A name that is already used, including by a file
  or a broken link, is refused and asked for again, so items are never merged
  into an existing folder. Empty names, `.`, `..` and names containing `/` are
  refused the same way.
- **Same as other moves:** The move goes through the transfer queue with its
  conflict policy, password-gated folders are refused as for other moves, and
  tag libraries follow the moved items. The action is also offered for remote
  drop targets where KIO can create folders.
- **Undo:** KIO's undo history records both steps, so **Undo** first moves the
  items back and then removes the folder.
- **KIO's own entry:** KIO 6.11 and later add a local-only **Move Into New
  Folder** entry from a drop plugin that bypasses the transfer queue. Plasma
  Opus hides that entry in favour of its own, and keeps other drop plugins.

`NewFolderDropTest` covers the name checks, folders moved into themselves and
the folder URL. `MoveIntoNewFolderUiTest` covers the move and both undo steps,
an existing folder, unusable names, the drop menu with KIO's entry hidden, and
the disabled action for a folder dropped into its own subfolder. See
[move into new folder](../CAVEATS.md#move-into-new-folder) for the limits.

## Alt opens Properties

[#741](https://github.com/mikepadiernos/opus-fm/issues/741) opens an item's
properties from the pointer, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **Gesture:** Holding <kbd>Alt</kbd> with the usual open gesture, a
  double-click or a single click in single-click mode, opens **Properties** for
  the item under the pointer instead of opening it. Folders aren't entered and
  files aren't launched. The pane becomes the active pane, as for its context
  menu.
- **Only Alt:** With <kbd>Ctrl</kbd>, <kbd>Shift</kbd> or <kbd>Meta</kbd> also
  held, the gesture opens the item as before.
- **Selection and dragging unchanged:** In double-click mode an
  <kbd>Alt</kbd>+click selects as a plain click does. Dragging and dropping with
  <kbd>Alt</kbd> held work as before.
- **Keyboard:** <kbd>Alt</kbd>+<kbd>Return</kbd>, the default **Properties**
  shortcut, still shows the properties of the selection.
- **Where it applies:** The details, icons, compact and cards views and the
  current Yazi column. The Yazi parent column, folder previews and search
  results open items as before.

`AltPropertiesUiTest` covers <kbd>Alt</kbd>+double-click on a folder without
entering it, a plain double-click, <kbd>Ctrl</kbd>+<kbd>Alt</kbd>, selection
with <kbd>Alt</kbd>+click and single-click mode. See
[Alt opens Properties](../CAVEATS.md#alt-opens-properties) for the limits.

## Tabs in new windows

[#742](https://github.com/mikepadiernos/opus-fm/issues/742) moves a tab into a
window of its own, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **Dragging:** Drag a tab clearly away from the tab bar, on any side, and
  release it. The pointer changes to a move cursor once releasing would move the
  tab. Dragging along the bar still reorders tabs.
- **Menu:** **Move Tab to New Window** in the tab's context menu, after
  **Duplicate Tab**, does the same.
- **What moves:** The new window shows the tab with its location, back and
  forward history, name, pin and lock. It opens in single-pane mode with the
  pane's view mode, location presentation, hidden files and folders-first
  options, at the size of the first window. Where the platform lets applications
  place windows, it opens under the pointer. The filter is not carried over.
- **The original tab:** The tab leaves the first window without being added to
  **Reopen Closed Tab**, since it's still open.
- **Last tab:** A pane keeps its last tab. The menu entry is disabled, and
  dragging the last tab out leaves it in place with a status message.
- **Several windows:** The first window keeps the tray icon, the D-Bus service,
  the drop-down window and global shortcuts, and only it saves the session.
  While other windows are open, closing it hides it, and the transfers and
  uploads warnings appear only when the last window closes. Changes in
  **Preferences** apply to every window.

`TabModelTest` covers taking a tab out with its state, keeping it out of the
closed tabs, and inserting it again. `TabWindowUiTest` covers the moved tab's
history, name and pin, the last tab, the context menu, dragging a tab off the
bar, the shared services and closing the windows. See
[tabs in new windows](../CAVEATS.md#tabs-in-new-windows) for the limits.

## Incomplete folder sizes

[#743](https://github.com/mikepadiernos/opus-fm/issues/743) marks a recursive
folder size that leaves something out, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **The problem:** KIO measures a folder by listing everything inside it. When a
  subfolder can't be listed, for example because it has no read permission, KIO
  still reports success and leaves that subfolder out, so the total looked
  final.
- **Size column:** A folder size from **Calculate Folder Sizes**, or from
  automatic folder sizes, that left out folders is shown as a lower bound, such
  as **≥ 1.2 GiB**. Its tooltip says how many folders couldn't be read, lists
  the first three relative to the measured folder, and gives the first error.
  Complete sizes are shown as before. Sorting by Size puts an incomplete size
  after a complete one of the same value, since it is at least that large.
- **Calculate Occupied Space:** The status message marks the total the same way
  and adds how many folders weren't included.
- **Folder Content Chart:** Each incomplete entry and the total are marked, the
  entry's tooltip explains why, and the status line adds how many folders
  weren't included.
- **Folders that fail entirely:** A folder that can't be listed at all still
  reports an error instead of a size, as before. When **Calculate Occupied
  Space** measures several items, one that can't be listed is now counted as
  left out instead of being silently skipped.

`FolderSizesTest` covers the marker, the tooltip, folders recorded once, a
complete size, a subfolder too deep to list, a folder without read permission
when not run as root, and a measured item that can't be listed. `FilterTest`,
`ContentChartTest` and `MainWindowTest` cover the Size column, including the
order of equal complete and incomplete sizes, the chart and
**Calculate Occupied Space**. See
[incomplete folder sizes](../CAVEATS.md#incomplete-folder-sizes) for the limits.

## Operations panel

[#744](https://github.com/mikepadiernos/opus-fm/issues/744) adds **Tools ›
Operations…**, a list of the session's file operations, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details).

- **What it lists:** Copies and moves from the transfer queue, paste, drag and
  drop, archive extraction, **Move to Trash** and **Delete Permanently**, newest
  last, with their status, progress, start time and result. Plasma's job
  notifications still show progress as before.
- **Cancel Operation:** Stops a waiting, running or paused operation after
  asking. The prompt says that finished items stay as they are, and that moved,
  trashed or deleted items aren't restored.
- **Details… and Copy Report:** Show or copy a plain-text report: the status,
  times, destination, files transferred, any error, the sources and the items
  not fully transferred. For a trash or delete that didn't finish, every item is
  listed as one that may remain.
- **Retry Failed:** Runs the operation again, once, for the items that weren't
  fully transferred, trashed or deleted and still exist. KIO doesn't say which
  item inside a folder was skipped, so a folder that may be incomplete is
  retried whole: the retry writes into the folder the first run created, skips
  the files it already transferred and asks about any other conflict, whatever
  the **Existing destination** setting. If the destination folder no longer
  exists, nothing is retried and the panel says so.
- **Clear Finished:** Removes finished entries. The list is kept for the current
  session only, and beyond 100 finished entries the oldest are dropped.

`OperationHistoryTest` covers skipped files, a skip inside a folder, a failed
copy, a move by renaming, a canceled waiting transfer, a failed delete, a
completed trash, cancelling, the limit, and a retry that skips transferred files
and asks about others. `OperationsDialogTest` covers the list, retrying, the
report, details, cancelling, clearing and a missing destination, and
`MainWindowTest` covers opening the panel once. See
[operations panel](../CAVEATS.md#operations-panel) for the limits.

## Space before extraction

[#745](https://github.com/mikepadiernos/opus-fm/issues/745) checks the space an
extraction needs before it starts, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details). **Extract
to Other Pane**, through KIO or Ark, and **Extract Password-Protected Archive to
Other Pane…** estimate the need in the background, then compare it with the
destination's free space.

- **Estimate:** The sizes the archive records, read from its headers with
  libarchive. Each file is rounded up to 4 KiB, each folder counts 4 KiB and
  hard links count nothing. A margin of 1% plus 16 MiB covers file system
  overhead.
- **Temporary copy:** KIO's tar worker first writes the whole tar archive,
  decompressed, to the temporary folder. For tar archives extracted through KIO,
  that copy is checked against the temporary folder, or added to the
  destination's need when both are on the same file system.
- **Time limit:** Reading a compressed tar archive means decompressing it, so
  the estimate stops after 5 seconds and says that more space may be needed.
  Archives that don't record some sizes are treated the same way.
- **When space may run out:** **Space May Run Out** names the archive, the space
  needed and the space free, with **Cancel** as the default and **Extract
  Anyway** to continue. Cancelling extracts nothing.
- **When nothing can be concluded:** If the archive can't be read or the free
  space is unknown, the status bar says so and the extraction goes ahead.
- **Failures:** A KIO extraction that fails, for example when space runs out,
  now reports the error in the status bar and says a partial folder may remain,
  as protected extraction already did.

A remote destination's free space is asked of its KIO worker.
`ExtractionSpaceTest` covers zip, compressed and plain tar estimates, the time
limit, an unreadable file, a missing destination folder and the assessment
wording, including a temporary folder on the same or another file system.
`ArchiveBrowsingTest` covers cancelling and continuing from the prompt. See
[space before extraction](../CAVEATS.md#space-before-extraction) for the limits.

## Single compressed files

[#746](https://github.com/mikepadiernos/opus-fm/issues/746) browses and extracts
single compressed files that aren't tar archives, such as `dump.sql.gz`. KIO's
archive workers only list archives, and kio-extras' `filter` worker can read
such a file but not list it, so opening one used to hand it to another
application.

- **Formats:** gzip, bzip2, xz, zstd and lzip files, and since
  [#855](https://github.com/mikepadiernos/opus-fm/issues/855) `.lzma` and Unix
  `compress` (`.Z`) files, recognized by MIME type and its aliases. Compressed
  tar archives keep their tar handling, and subclasses such as compressed SVG
  images keep theirs.
- **Browsing:** Opening the file shows it as a folder holding one file named
  without the compression suffix, so `dump.sql.gz` holds `dump.sql`. That file
  can be opened, previewed or copied like any other. **Up** returns to the
  folder holding the compressed file.
- **Size:** The decompressed size is known only after reading the whole file, so
  the Size column shows **Unknown** for it.
- **Extraction:** **Extract to Other Pane** decompresses the file into the other
  pane as one file, not a folder. An existing file is never replaced: the new
  file takes a suggested name such as `dump (1).sql`. The copy is listed in the
  operation history and can be undone.
- **Space check:** The [space check](#space-before-extraction) decompresses the
  file to measure it, within the same 5 second limit, and otherwise says that
  more space may be needed.
- **Damaged data:** Damaged or truncated data is reported as an error, both when
  extracting and by **Test Archive Integrity**, rather than producing a shorter
  file. Gzip files are checked against their stored checksum and length; the
  other formats use their own integrity checks.
- **Other actions:** **Extract Password-Protected Archive to Other Pane…**
  doesn't apply to these files, and **Open in Ark** stays available.

Plasma Opus serves these folders with its own read-only KIO worker, under the
`opus-compressed` scheme. The worker doesn't claim these MIME types, so Dolphin
and other applications are unaffected. `CompressedFileTest` covers recognition,
naming, each compression, empty files, damaged, truncated and mismatched data,
gzip checksums and joined gzip members, and the worker through KIO.
`ExtractionSpaceTest` covers the size estimate, and `ArchiveBrowsingTest` covers
browsing, the Size column and extracting twice without overwriting. See
[single compressed files](../CAVEATS.md#single-compressed-files) for the limits.

## Redo evaluation

[#747](https://github.com/mikepadiernos/opus-fm/issues/747) evaluated redo for
undone file operations, as in
[Luciole](../philosophy/inspirations.md#luciole--interaction-details). The
roadmap allows it only if it repeats an operation after checking that the
affected items haven't changed, and refuses otherwise.

- **KIO's redo:** KDE Frameworks 6.17 added `FileUndoManager::redo()`, and
  Plasma Opus requires 6.20, so no custom layer is needed to repeat an
  operation. Redo runs each recorded step again with KIO jobs that never
  overwrite, so an item that now exists at a destination, or a source that is
  gone, stops it with an error.
- **What works:** Copies, moves, renames, batch renames, new folders and
  trashing are redone after an undo, and a redone operation can be undone again.
  A new operation clears the redo history. Undoing a redone copy still asks
  before deleting a file that was changed since.
- **What doesn't:** Redoing the move of a symbolic link across file systems
  deletes whatever is at the link's original path without checking that it's
  still the link, so a file saved there after the undo is lost. Redo doesn't
  check that the items it moves, renames, copies or trashes are the ones that
  were undone. A step that fails leaves the earlier steps done and drops the
  operation from both histories, so Undo can't reverse them.
- **No guard:** A check before redoing would need the steps KIO recorded. KIO
  keeps them private, and paste, drop, rename, batch rename and trash record
  them inside KIO's own jobs, so Plasma Opus can't see them all reliably.
- **Decision:** Plasma Opus doesn't offer Redo. **Edit › Undo** is unchanged,
  except that its prompts and errors now belong to the window it was chosen in,
  and a stale trigger with nothing left to undo is ignored instead of reaching
  KIO's assertion.

`UndoRedoTest` runs each operation as the application records it, undoes it and
redoes it with KIO. It pins the behaviour above, including the deleted
replacement, so it fails when KIO changes and the decision should be revisited.
It also checks that the window offers Undo without Redo. Remote locations
weren't checked; the decision doesn't depend on them. See
[redo for file operations](../CAVEATS.md#redo-for-file-operations) for the
limits.

## Image comparison

[#763](https://github.com/mikepadiernos/opus-fm/issues/763) compares two images
side by side in the gallery, as in
[Lektra](../philosophy/inspirations.md#lektra--document-viewer-and-keyboard-control)'s
synchronized views.

- **Starting:** The gallery's **Compare** button or <kbd>C</kbd> shows the two
  marked images when exactly two are marked, and otherwise the current image and
  the next, or the one before the last. **Tools › Compare › Compare Images**
  opens the gallery on the selected images and starts comparing; with one image
  selected, the gallery shows it alone until **Compare** pairs it with the next
  in its folder. Videos are skipped, and an animation shows its first frame.
- **Each side:** Each side has its own title, with the image's name, position
  and size, and **Previous** and **Next** buttons. The left side is the
  gallery's current image: the filmstrip chooses it, and the pane's selection
  follows it. The right side steps on its own.
- **Linked views:** With **Link Views** on, the default, zooming with the
  toolbar, keys or wheel, panning by dragging, fitting and rotating one side
  does the same to the other. Zoom is relative to fitting each image and the
  centre is relative to each image's size, so two sizes of the same photo line
  up. Turning **Link Views** off lets each side move alone; the toolbar and keys
  act on the side last used, whose title is bold. Turning it on again matches
  the other side to that one.
- **Rotation:** **Rotate View Left**, **Rotate View Right** and <kbd>R</kbd>
  turn the view only; the files are never changed.
- **Gallery tools:** While comparing, the information panel, edits, marked-image
  operations and slideshow are unavailable. Starting asks to discard unsaved
  edits. **Compare** or <kbd>C</kbd> again returns to the single image, showing
  the left side's image.

`ImageComparisonTest` covers the shared geometry: fitting turned images, mapping
centres between sizes and the zoom limits. `GalleryComparisonUiTest` covers
choosing the pair, refusing a single image or video, linked zoom, rotation and
pan between differently sized images, unlinking and relinking, stepping each
side by button and key, leaving comparison, the **Compare Images** action and
that the files are unchanged. See
[gallery image comparison](../CAVEATS.md#gallery-image-comparison) for the
limits.

## External document viewers

[#764](https://github.com/mikepadiernos/opus-fm/issues/764) hands documents to a
separate viewer, as
[Lektra](../philosophy/inspirations.md#lektra--document-viewer-and-keyboard-control)
does with its page and split options.

- **At the previewed page:** While the preview panel shows a PDF, e-book, comic
  book, DjVu or help file, **Open in Viewer** beside **Open** opens it in
  Okular, or in Lektra when Okular isn't installed. When the preview part
  reports the page it shows, as Okular's part does through its scriptable
  `currentPage()` slot, the viewer opens at that page with `--page`; otherwise
  no page is passed. The button is disabled for documents that aren't on this
  computer.
- **Side by side:** **Tools › Compare › Compare Documents** opens two selected
  documents, or one selected in each pane, in Lektra with `--vsplit` and
  `--sync-views`, so they share one window and scroll together. Without Lektra,
  or for a format only Okular opens, both open in Okular, which shows them in
  tabs or windows as its own settings decide. The action is disabled until two
  such documents on this computer are selected.
- **Launching:** Viewers are found as `okular` and `lektra` in `PATH` and
  started with KIO's command launcher. Paths are passed as separate absolute
  arguments, never through a shell, so spaces, quotes and other shell syntax in
  names stay part of the path. Lektra is only ever started as a separate
  application, because it is AGPL-licensed.
- **Errors:** The status bar reports a document that isn't on this computer, a
  format neither viewer opens, a missing viewer, naming the ones to install, and
  a viewer that fails to start.

`DocumentViewersTest` covers the formats each viewer opens, the viewer order,
the arguments, each error and reading the page from a part.
`DocumentViewersUiTest` runs stand-in viewers to check the arguments that
**Compare Documents** and the preview's request pass, including a name with
shell syntax, the Okular fallback, the errors in the status bar and the button
staying hidden for other files. See
[external document viewers](../CAVEATS.md#external-document-viewers) for the
limits.

## Interaction regressions

[#468](https://github.com/mikepadiernos/opus-fm/issues/468) adds
`InteractionRegressionTest` (`opusfm-interactionregressiontest`), which pins
interactions that cross several features. It sits beside the existing checks
rather than repeating them: `ActionConsistencyTest` covers labels, shortcuts and
accessible names in the default window, `WorkflowAccessibilityTest` covers
keyboard reach and focus, and `MainWindowTest` covers the menu bar's groups,
session restore, toolbar editing and shortcut migration.

- **Disabled actions:** With nothing selected, **Compress…**, **Create Symbolic
  Link…**, **Compare Documents** and **Edit With** say to select items first in
  their tooltip and status tip. Two items make **Create Symbolic Link…** ask for
  a single item, two text files make **Compare Documents** name the formats it
  compares, and a folder makes **Edit With** ask for files only. Enabled actions
  get their own tips back.
- **Preview messages:** The preview panel asks for one file when nothing or more
  than one item is selected, and the compact panel says there is nothing to
  preview.
- **Narrow windows:** With the places, preview, tag and information panels open,
  every visible icon-only button keeps an accessible name or tooltip, both at
  1200 × 700 and at 420 × 600.
- **Restored layouts:** A menu bar hidden with **Show Menubar** stays hidden in
  the next window, with the hamburger menu on the main toolbar and **Show
  Menubar** unchecked, and a hidden main toolbar stays hidden. The test found
  that KXmlGui restored the hidden menu bar but left **Show Menubar** checked,
  so its first use did nothing; the window now matches the action to the menu
  bar after loading its layout.
- **Preserved customizations:** A ui.rc file saved by an earlier release, with
  its own toolbar and menus, doesn't override the stored toolbar, hidden menu
  entries or shortcuts, and newer menu entries such as **Compare Documents**
  still appear. **Restore Default Toolbars** restores the toolbars but keeps the
  context menu order, hidden context menu entries and stored shortcuts.

The checks run on Qt's offscreen platform, so they test names and states rather
than what Orca announces or how Plasma draws the window; see
[icon-only controls](../CAVEATS.md#icon-only-controls) for checking with a
screen reader. Error states for remote listings and a tooltip for every action
aren't covered: there is no remote listing fixture, and not every action needs a
tooltip.

## Proposal

Treat clarity of state as the shared theme: every pane, panel and dialog should
show what it is doing, what it will affect and how to undo or cancel it, without
relying on colour, animation or a pointing device alone.

- Reuse KDE facilities (KIO job reporting, KDE confirmation policies, KDE help
  and accessibility) rather than adding parallel mechanisms.
- Keep user customizations, shortcuts and existing settings unchanged; add hints
  and indicators without mandatory onboarding.
- Coordinate pane targeting and toolbar keyboard access with
  [layouts](02-layouts.md), and broader walkthroughs and accessibility coverage
  with [testing](06-testing.md).

## Execution order

1. Audit keyboard navigation, focus restoration, screen-reader names and
   contrast. Provide configurable bindings to reach or activate each
   [interface region and pane](../philosophy/designs.md), including sliding and
   floating panes. Reuse M31 and KDE facilities without intercepting text entry
   or terminal input. Cover both mouse and keyboard workflows.
   ([#463](https://github.com/mikepadiernos/opus-fm/issues/463))
2. Clarify pane source and destination using labels rather than colour alone.
   Show active filters, their scope and visible or hidden item counts where
   available. Allow pane switching without losing selection; distinguish
   filtering the listing from searching elsewhere and make quick-filter clearing
   distinct from removal of other filters.
   ([#542](https://github.com/mikepadiernos/opus-fm/issues/542),
   [#543](https://github.com/mikepadiernos/opus-fm/issues/543))
3. Improve loading, empty, unavailable and error states, including progress,
   cancellation, skipped items, partial completion and disabled actions. Avoid
   duplicate KIO notifications and never imply cancellation rolls back completed
   work. ([#465](https://github.com/mikepadiernos/opus-fm/issues/465),
   [#488](https://github.com/mikepadiernos/opus-fm/issues/488))
4. Review confirmations for destructive work and the display of long, similar
   and bidirectional filenames, with a way to inspect the full original name.
   Identify affected items and targets, use safe defaults and avoid redundant
   prompts; preserve real names, KDE policies and operation semantics.
   ([#486](https://github.com/mikepadiernos/opus-fm/issues/486),
   [#487](https://github.com/mikepadiernos/opus-fm/issues/487))
5. Improve contextual discovery and accessible tooltips, and provide
   context-sensitive local help where available. Explain missing help and
   respect user-configured shortcuts.
   ([#467](https://github.com/mikepadiernos/opus-fm/issues/467),
   [#485](https://github.com/mikepadiernos/opus-fm/issues/485),
   [#541](https://github.com/mikepadiernos/opus-fm/issues/541))
6. Make custom toolbar items accessible by keyboard and drag and drop. Ensure
   pane actions target the intended pane, retain command preview and
   confirmation, and do not delete the underlying saved command.
   ([#493](https://github.com/mikepadiernos/opus-fm/issues/493))
7. Prevent late listing, preview and search results from updating the wrong
   context. Retain focus and selection where possible after navigation,
   cancellation or dialog closure.
   ([#489](https://github.com/mikepadiernos/opus-fm/issues/489))
8. Add subtle transitions only where useful. **Preferences › Themes › Motion and
   Accessibility** already offers **Animations: Follow Plasma, Reduced or Off**;
   build on it rather than adding a separate switch, honour desktop motion
   settings and keep state clear without animation.
   ([#469](https://github.com/mikepadiernos/opus-fm/issues/469))
9. Add small workflow refinements adapted from
   [Luciole](../philosophy/inspirations.md#luciole--interaction-details): select
   the next item after deleting, sort hidden items last, move dropped items into
   a new folder, open Properties with Alt, drag a tab into a new window and mark
   partial folder sizes. Add an operations panel built on KIO jobs, a free-space
   check before extraction and single compressed files. Evaluate redo before
   offering it; KIO added one in KDE Frameworks 6.17, and the
   [evaluation](#redo-evaluation) records why Plasma Opus doesn't offer it.
   ([#738](https://github.com/mikepadiernos/opus-fm/issues/738),
   [#739](https://github.com/mikepadiernos/opus-fm/issues/739),
   [#740](https://github.com/mikepadiernos/opus-fm/issues/740),
   [#741](https://github.com/mikepadiernos/opus-fm/issues/741),
   [#742](https://github.com/mikepadiernos/opus-fm/issues/742),
   [#743](https://github.com/mikepadiernos/opus-fm/issues/743),
   [#744](https://github.com/mikepadiernos/opus-fm/issues/744),
   [#745](https://github.com/mikepadiernos/opus-fm/issues/745),
   [#746](https://github.com/mikepadiernos/opus-fm/issues/746),
   [#747](https://github.com/mikepadiernos/opus-fm/issues/747))
10. Add document and image refinements adapted from
    [Lektra](../philosophy/inspirations.md#lektra--document-viewer-and-keyboard-control):
    compare two images side by side in the gallery with linked zoom and pan, and
    open the previewed document in an external viewer at its current page or two
    documents side by side. Use the page only where the preview provider reports
    it, and launch Lektra only as a separate application.
    [Image comparison](#image-comparison) and
    [external document viewers](#external-document-viewers) are implemented.
    ([#763](https://github.com/mikepadiernos/opus-fm/issues/763),
    [#764](https://github.com/mikepadiernos/opus-fm/issues/764))
11. Add focused interaction regressions for menu actions, layouts, navigation,
    responsiveness, errors and preserved customizations. Coordinate broader
    walkthroughs and accessibility coverage with [testing](06-testing.md).
    [Interaction regressions](#interaction-regressions) are implemented.
    ([#468](https://github.com/mikepadiernos/opus-fm/issues/468))

## Open questions

- Which pane, filter and partial-result indicators should be persistent?
- Where should context help live, and what should happen when it is missing?
- Which transitions are useful enough to animate?

---

[Refinements index](README.md) · ← Previous: [M32.03 Layouts](02-layouts.md) ·
Next: [M32.05 Settings](04-settings.md) →
