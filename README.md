# Plasma Opus File Manager

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="src/app/branding/plasma-opus-logo-dark.svg">
    <img src="src/app/branding/plasma-opus-logo.svg" alt="Plasma Opus File Manager" width="480" height="100">
  </picture>
</p>

<p align="center">
  <strong>A dual-pane file manager for KDE Plasma</strong><br>
  Power-user workflows with native KDE file operations, Places and settings.
</p>

The short name and preferred command are `opus-fm`; `opus-file-manager` remains
available for existing launchers and scripts.

<p align="center">
  <a href="https://github.com/mikepadiernos/opus-fm/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/mikepadiernos/opus-fm?style=flat-square&color=3daee9"></a>
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus&logoColor=white">
  <img alt="Qt 6.8+" src="https://img.shields.io/badge/Qt-6.8%2B-41CD52?style=flat-square&logo=qt&logoColor=white">
  <img alt="KDE Frameworks 6.20+" src="https://img.shields.io/badge/KDE%20Frameworks-6.20%2B-1D99F3?style=flat-square&logo=kde&logoColor=white">
  <img alt="Linux and KDE Plasma" src="https://img.shields.io/badge/platform-Linux%20%C2%B7%20KDE%20Plasma-FCC624?style=flat-square&logo=linux&logoColor=black">
  <a href="https://github.com/users/mikepadiernos/projects/3"><img alt="Project board" src="https://img.shields.io/badge/project-board-8957e5?style=flat-square&logo=github"></a>
</p>

<p align="center">
  <a href="#build-and-run"><img alt="Get started" src="https://img.shields.io/badge/Get%20started-2ea44f?style=flat-square"></a>
  <a href="#features"><img alt="Features" src="https://img.shields.io/badge/Features-3daee9?style=flat-square"></a>
  <a href="#screenshots"><img alt="Screenshots" src="https://img.shields.io/badge/Screenshots-3daee9?style=flat-square"></a>
  <a href="#customize-the-interface"><img alt="Customize" src="https://img.shields.io/badge/Customize-3daee9?style=flat-square"></a>
  <a href="#safety-and-limitations"><img alt="Safety" src="https://img.shields.io/badge/Safety-bf8700?style=flat-square"></a>
  <a href="docs/ROADMAP.md"><img alt="Roadmap" src="https://img.shields.io/badge/Roadmap-8957e5?style=flat-square"></a>
  <a href="docs/README.md"><img alt="Docs" src="https://img.shields.io/badge/Docs-3daee9?style=flat-square"></a>
  <a href="docs/development/README.md"><img alt="Develop" src="https://img.shields.io/badge/Develop-2ea44f?style=flat-square"></a>
</p>

![Plasma Opus File Manager with stacked Details and Icons panes and an image preview](preview.png)

> [!NOTE] The latest release is
> [v1.2.0](https://github.com/mikepadiernos/opus-fm/releases/tag/v1.2.0), which
> includes every milestone through M42. Since the v0.2.0 MVP, it adds workspaces
> (M15–M16), themes (M17–M18), branding (M19–M20), advanced search (M21–M22),
> native tagging (M23–M24), Yazi mode (M25–M26), desktop integrations (M27–M28)
> and Nextcloud integration (M29–M30), each followed by a settings milestone,
> keyboard shortcut settings (M31), refinements (M32), downloads (M33–M34),
> applications and AppImages (M35–M36), a password store (M37–M38), download
> capture from browsers and the clipboard (M39–M40) and administrator
> authentication (M41–M42). See the
> [roadmap](docs/ROADMAP.md#at-a-glance) for project status and the
> [release page](https://github.com/mikepadiernos/opus-fm/releases) for
> published versions.

## Features

New windows start with stacked panes, visible tab bars and a preview on the
right. Pane navigation starts linked, and activating most files opens a preview.
Both behaviours can be changed in Preferences.

### Browse and preview

- **Panes and tabs:** side-by-side or stacked panes with tabs, history and
  session restoration.
- **Views:** Details, Icons, Compact, Card or flat views, with filtering and
  per-folder formats. Details view adds audio, video or image columns to folders
  that mostly hold that type of media, set under **Preferences › View › Folder
  Type Columns**. Folder icons for dot-prefixed directories are darker when
  shown, independently of folder colour settings.
- **Preview and edit:** preview documents and media, use the image gallery, edit
  text with drafts and edit supported media metadata. Preview, text and metadata
  panels can be placed in the left or right column or below the panes.
- **Editor buttons:** the editor header uses theme icons. Turn off **Preferences
  › Editor › Show labels on editor buttons** for icon-only controls. Labels are
  enabled by default; **Apply** updates open editors without restarting.
- **Yazi mode**
  [![M25–M26](https://img.shields.io/badge/M25%E2%80%93M26-8957e5?style=flat-square)](docs/ROADMAP.md#m25-yazi-mode):
  an optional, per-pane [column layout](docs/guides/yazi-mode.md) inspired by
  the Yazi terminal file manager, with parent, current and preview columns and
  keyboard-first navigation, including optional Vim-style keys. Toggle it with
  **View › Yazi Mode** and configure it on the **Yazi Mode** page in
  Preferences.

### Manage files

- **File operations:** KDE file actions, queued transfers, undo, batch rename,
  duplicate finding and listing export to CSV or PDF from **File › Export**.
  **Tools › Operations…** lists the session's copies, moves, trash and deletes
  with reports and Retry Failed. **File › Create Symbolic Link…** names the link
  and places it beside its target, in the other pane's folder or in another
  folder, with an absolute or relative target path. Links can also be created on
  remote hosts whose KIO worker supports them, such as SFTP, when the link and
  its target are on the same host.
- **Archives and file tools:** browse and manage archives, including
  AES-encrypted ZIP creation and **File › Archive › Extract Password-Protected
  Archive to Other Pane…**. Extraction checks the space it needs first and asks
  when it may not fit. Single compressed files such as `dump.sql.gz` open like a
  folder holding the decompressed file. **Tools › Checksums › Create SHA-256
  Checksum File…** and **Verify SHA-256 Checksum File** create and check
  checksum files, and **Tools › Split File…** and **Combine Files…** split and
  join large files.
- **Compare and sync:** compare files or folders and preview per-item actions
  before synchronizing local folders.
- **Automate:** save scripts and commands, and preview them before running them.
- **Terminal:** embed Konsole below or beside the panes, with optional
  active-folder following. Hiding the panel retains its sessions.
- **Downloads:** **Tools › Add Download…** downloads into the active folder,
  local or remote, and **Tools › Downloads…** lists downloads with pause,
  resume and **Change Address…** for expired links. It reads plain links,
  Thunder, FlashGet and QQDL links, JSON, and curl, wget, aria2c and axel
  commands with their headers and cookies, and finds the files a web page links
  to. Magnet links open in your BitTorrent client, and HLS and DASH streams
  download with yt-dlp. `opus-fm --downloads` opens the list on its own, and
  **Preferences › Tools › Downloads** sets the folder, the number of
  simultaneous downloads and category folders. The Plasma Opus browser extension
  for Firefox and Chromium-based browsers adds **Download with Plasma Opus** to
  their context menus and can take over their downloads, and copied download
  links can be offered in a notification. See
  the [FileCentipede downloads reference](docs/integrations/filecentipede.md).
- **AppImages and applications:** opening an AppImage that isn't in the
  application menu asks whether to integrate and run it, moving it to
  `~/Applications` and adding it to the menu as AppImageLauncher does, or to run
  it once. **Application Package** updates AppImages from their embedded update
  information and removes them. **Applications** in Places lists every
  installed application, with folders for distribution and AUR packages,
  Flatpak, Snap, AppImages, Homebrew and Nix.
- **Passwords:** **Tools › Passwords…** and `opus-fm --passwords` manage a
  [pass](https://www.passwordstore.org/) store: browse and filter entries, show
  fields and one-time passwords, copy passwords that Klipper doesn't keep and
  that are cleared after a while, generate, edit, rename and remove entries,
  initialize the store for GnuPG keys and pull and push it with Git. `.gpg`
  files in the store open in **Passwords**.

### Find and organize

- **Search**
  [![M21–M22](https://img.shields.io/badge/M21%E2%80%93M22-8957e5?style=flat-square)](docs/ROADMAP.md#m21-advanced-search):
  search local folders or a Baloo index from the toolbar or an embedded search
  panel, combine name, path, type, size, date and content criteria with AND, OR
  and NOT, and save searches and collections.
- **Tagging**
  [![M23–M24](https://img.shields.io/badge/M23%E2%80%93M24-8957e5?style=flat-square)](docs/ROADMAP.md#m23-native-tagging):
  opt-in [tag libraries](docs/guides/tagging.md) in existing folders, with
  hierarchical tags, groups, text and date fields, a tag panel, tag and
  embedded-metadata search criteria, and metadata import, export and restore.
  Use the **Tags** menu and the **Tagging** page in Preferences. Files are never
  moved or renamed.
- **Workspaces**
  [![M15–M16](https://img.shields.io/badge/M15%E2%80%93M16-8957e5?style=flat-square)](docs/ROADMAP.md#m15-workspaces):
  named workspaces with assigned locations, saved layouts, explicit pane and tab
  snapshots, workspace-scoped search, a startup choice, recovery options and
  profile import or export.

### Integrate with Plasma

- **Desktop services**
  [![M27–M28](https://img.shields.io/badge/M27%E2%80%93M28-8957e5?style=flat-square)](docs/integrations/kde-plasma.md):
  register as the default file manager, report progress through Plasma
  notifications, and offer a system tray icon, a global shortcut, a drop-down
  window, KRunner, KDE Connect, Activities and an optional system file chooser.
  Configure each integration on the **KDE Plasma**, **Applications**, **Remote
  and Cloud** and **Security** pages of Preferences.
- **Files and applications:** Ark archives, disk images, AppImage, Flatpak and
  Snap packages, Baloo search, office and ebook previews, editing in suitable
  applications, Markdown vaults with wiki links and tags, and optional embedded
  mpv playback.
- **Nextcloud**
  [![M29–M30](https://img.shields.io/badge/M29%E2%80%93M30-8957e5?style=flat-square)](docs/integrations/nextcloud.md):
  sign in to Nextcloud accounts with Login Flow, browse with the server's
  permissions, see server previews and metadata, search, favourite and tag on
  the server, open Photos albums and places sorted by capture date, manage links
  and shares with confirmation, and find the desktop client's folders with their
  sync status under **Go › Nextcloud**, configured under **Preferences › Remote
  and Cloud › Nextcloud**.
- **Remote and cloud:** named SSH, SFTP, WebDAV, SMB and FTP connections, rclone
  and KDE Online Accounts, remote drives mounted as local folders through KIO
  FUSE, sshfs, davfs2 or CIFS, two-way cloud sync pairs and temporary LAN
  sharing.
- **Security:** administrator mode, **Retry as Administrator** for operations
  that were denied access, with fingerprint authentication through Plasma's
  Polkit agent when the system allows it, Plasma Vault, GnuPG and AES Crypt file
  encryption, and password-gated folders.

### Personalize

- **Themes**
  [![M17–M18](https://img.shields.io/badge/M17%E2%80%93M18-8957e5?style=flat-square)](docs/ROADMAP.md#m17-themes):
  app-local colour schemes, accents and pane tints, blur, opacity and corner
  radius, dividers and coloured tree lines, folder colour rules and
  accent-coloured folder icons, fonts, spacing and motion. Save them as theme profiles with an optional stylesheet, or let
  each workspace apply its own appearance. Pane tabs use a dark accent by
  default; other styling and short transitions follow Plasma, with options to
  customize them.
- **Branding**
  [![M19–M20](https://img.shields.io/badge/M19%E2%80%93M20-8957e5?style=flat-square)](docs/ROADMAP.md#m19-branding):
  an original [name, logo and application icon](docs/BRANDING.md), and an
  optional startup presentation that never blocks use.
- **Languages:** translation catalogues, right-to-left layouts, Jalali dates and
  regional format overrides; see the [translation guide](po/README.md).
- **Keyboard**
  [![M31](https://img.shields.io/badge/M31-8957e5?style=flat-square)](docs/ROADMAP.md#m31-keyboard-shortcut-settings):
  change any action's [shortcuts](docs/guides/keyboard.md), including key
  sequences and alternates, in KDE's shortcut editor; **Preferences › Keyboard**
  lists changed and conflicting shortcuts and resets them. Shortcuts are shared
  by every window, and text fields keep their typing keys.
  - **Find and run:** **Help › Keyboard Map…** finds an action by name or by its
    keys and exports a printable reference; **Help › Command Palette…** runs
    menu, toolbar and saved command actions by name.
  - **Navigate:** optional Vim-style keys (`j`, `k`, `gg`, counts) with a
    NORMAL, FILTER or INSERT mode per pane, and **Go › Keyboard Hints**, which
    labels visible files, segments, tabs and places with home-row keys.
  - **Learn:** a which-key style popup lists what can follow an unfinished
    sequence, and **Help › Shortcut Hints** shows the keys for the focused part
    of the window.
  - **Share:** export shortcuts to a keymap file, and preview changes and
    conflicts before importing one.
  - **Focus:** closing a panel that has the keyboard focus returns it to the
    active pane, coloured file names and tabs stay readable in every colour
    scheme, and icon-only buttons name their shortcut in the tooltip; see
    [workflow accessibility](docs/CAVEATS.md#workflow-accessibility) and
    [icon-only controls](docs/CAVEATS.md#icon-only-controls).

## Screenshots

Captured headless in the dev container with synthetic demo files, so KWin
decorations, blur and the Plasma theme are absent. See the
[screenshot notes](docs/screenshots/README.md).

| Dual panes                     | Card view                        |
| ------------------------------ | -------------------------------- |
| [![Dual panes][s1]][s1]        | [![Card view][s9]][s9]           |
| **Image preview**              | **Code preview**                 |
| [![Image preview][s2]][s2]     | [![Code preview][s3]][s3]        |
| **Embedded terminal**          | **Image gallery**                |
| [![Embedded terminal][s4]][s4] | [![Image gallery][s5]][s5]       |
| **Batch rename**               | **Content chart**                |
| [![Batch rename][s6]][s6]      | [![Content chart][s7]][s7]       |
| **Theme settings**             | **Branding settings**            |
| [![Theme settings][s8]][s8]    | [![Branding settings][s10]][s10] |

[s1]: docs/screenshots/dual-pane.png
[s2]: docs/screenshots/image-preview.png
[s3]: docs/screenshots/code-preview.png
[s4]: docs/screenshots/embedded-terminal.png
[s5]: docs/screenshots/image-gallery.png
[s6]: docs/screenshots/batch-rename.png
[s7]: docs/screenshots/content-chart.png
[s8]: docs/screenshots/settings-themes.png
[s9]: docs/screenshots/card-view.png
[s10]: docs/screenshots/settings-branding.png

## Build and run

### Requirements

Plasma Opus File Manager runs on Linux with KDE Plasma. Building it needs a
C++20 compiler, CMake 3.25+, Ninja, Qt 6.8+ and KDE Frameworks 6.20+. Run
`./install.sh --deps` to print the build and optional feature packages for your
distribution; it does not install them. Run `./install.sh --check` to configure
without building: it reports the toolchain and which optional features the build
will include, and names the packages to install when something is missing.

> [!TIP] To build for development, run the tests, use the headless dev container
> on other hosts such as macOS, run the optional mise tasks or contribute, see
> the [development guide](docs/development/README.md). It also describes the
> project workflow from issue to merge.

### Arguments

Pass folders or URLs as arguments: the first opens in the active pane, the
second in the other pane, and additional arguments in tabs in the active pane.
Without arguments, the configured startup or restored session is used. When
Plasma Opus File Manager is already running, the arguments open in the existing
window.

| Option                      | What it does                                                                                                                                                                                                    |
| --------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--workspace <id>`          | Switches to the saved workspace with this id, asking first as any workspace switch does. KRunner opens workspaces this way; ids are stored in the `Workspaces` group of `opus-file-managerrc`                   |
| `--reset-appearance`        | Resets the global appearance options to their defaults before the window opens, keeping folder colour rules. Use it when a theme makes the window hard to use                                                   |
| `--no-workspace-appearance` | Ignores the appearance options attached to workspaces for this session                                                                                                                                          |
| `--install-portal`          | Makes Plasma Opus the file chooser for portal-enabled applications, then exits                                                                                                                                  |
| `--uninstall-portal`        | Restores the previous file chooser, then exits                                                                                                                                                                  |
| `--background-sync`         | Starts in the system tray without a window and synchronizes cloud sync pairs. Used by **Start Plasma Opus in the system tray at login** in **Preferences › Remote and Cloud › Sync**                            |
| `--background-mount`        | Starts in the system tray without a window and mounts the connections chosen to mount at startup. Used by the matching option in **Preferences › Remote and Cloud › Remote Drives**                             |
| `--file-manager-service`    | Used by D-Bus activation: starts without a window to answer an `org.freedesktop.FileManager1` request, such as **Show in folder**. It isn't meant to be run by hand                                             |
| `--appimage <file>`         | Opens an AppImage as Plasma Opus opens AppImages, without the file manager window. **Open AppImages with Plasma Opus** in **Preferences › Applications › Packages** makes it the default for other applications |
| `--downloads`               | Opens only the Downloads window. Addresses given instead of folders are offered for download; the launcher entry's **Downloads** action uses it                                                                 |
| `--passwords`               | Opens only the Passwords window for the pass password store, showing the entry given instead of a folder; the launcher entry's **Passwords** action uses it                                                     |

`--workspace`, `--reset-appearance`, `--downloads` and `--passwords` also work
while Plasma Opus is running.
`opus-fm --help` lists every option, including the standard Qt and KDE ones.

### Install

Run `./install.sh` to build a release and install it for the current user under
`~/.local`; `./install.sh --help` lists every option, such as `--system` and
`--prefix`. The launcher and About dialog use **Plasma Opus File Manager**;
`opus-fm` is the preferred command, and `opus-file-manager` remains compatible.
The installer checks the installed launcher name and both commands before
reporting success.

Besides the application, an install adds:

- the KRunner plugin and its `opus-file-manager-krunner` helper, which offer
  saved workspaces and Favorites in KRunner and Plasma Search;
- the `opus-file-manager-mcp` server, which lets MCP clients such as AI
  assistants read files in your home folder by default.

Two opt-in flags change desktop defaults; see
[KDE Plasma integration](docs/integrations/kde-plasma.md):

- `--default` makes the application the default folder handler and lets it
  answer **Show in folder** requests through `org.freedesktop.FileManager1`.
- `--file-chooser` lets the application answer the Open and Save dialogs that
  Flatpak, Snap and other portal-enabled applications request through the XDG
  file chooser portal, keeping KDE's chooser as the fallback. Run
  `opus-fm --install-portal` or `--uninstall-portal` to switch it on or off for
  an existing install.

The installer uses `build-plasma` with tests disabled; set `OPUSFM_BUILD_DIR` to
choose another build tree, or pass `--clean` to rebuild it from scratch, for
example after changing the compiler. It runs one compile job per CPU core,
capped by available memory, and retries with one job if the compiler runs out of
memory; use `--jobs N` to choose. Logs are saved in
`build-plasma/install-logs/`. When the build fails, the installer prints the
first errors, the compiler, CMake, Qt and KDE Frameworks versions, and the log
path to include in a bug report.

| Need to…                        | Run                                   |
| ------------------------------- | ------------------------------------- |
| Check dependencies only         | `./install.sh --check`                |
| Rebuild from a fresh build tree | `./install.sh --clean`                |
| Use another compiler            | `./install.sh -DCMAKE_CXX_COMPILER=…` |
| Install system-wide             | `./install.sh --system`               |
| Remove the application          | `./install.sh --uninstall`            |

`./install.sh --uninstall` uses the prefix of the last install from the same
build tree, so run it with the same `OPUSFM_BUILD_DIR`. It restores the previous
file chooser, removes the installed files, and removes the D-Bus activation
file, KWin script and autostart entries the application added; settings and
session state are kept. If it is the folder handler, it hands folders back to
Dolphin when Dolphin is installed.

The app icon, desktop entry and AppStream metadata are installed with the
application; file and action icons follow the active desktop theme. See
[branding](docs/BRANDING.md) for the logo and icon assets.

When updating an older **Plasma Opus** installation, rerun the installer and
restart the application. The installer refreshes Plasma's application cache and
warns if that fails. If the launcher still shows the old name after an update,
run `kbuildsycoca6 --noincremental`. Configuration, shortcuts, desktop
identifiers and existing folder/file-chooser associations are preserved.

### Optional integrations

Baloo provides indexed search, Konsole provides the embedded terminal, ExifTool
supports media metadata editing, and libmpv offers embedded mpv playback in
previews and the gallery. A BitTorrent client such as KTorrent opens magnet
links from Downloads, and yt-dlp with ffmpeg downloads streams. libmpv is loaded the first time media plays rather
than at startup, so packages built with it must depend on the libmpv runtime
explicitly. See the [caveats](docs/CAVEATS.md) for requirements and restrictions
and the [translation guide](po/README.md) for language setup.

## Customize the interface

- **Panes and panels:** arrange the window in a header, three columns and a
  footer: the file panes fill the middle column, navigation and Information
  panels dock in either side column, and the preview, editor, metadata and tag
  panels move to either side column or the footer from their placement menus.
  Swap current tabs or whole pane sides, dim the inactive pane, and save or
  reset splitter sizes by orientation. Double-click a divider to rebalance the
  panes or panels beside it; docked panels regain their size when a maximized
  window is restored and maximized again. Move the second pane into a tab or its
  own window, and lock or inherit folder formats; see
  [panes, tab bars and folder formats](docs/guides/panes-and-folders.md). Change
  the combined panel's section order, visibility and titles with **View ›
  Customize Combined Panel…**; embedded panel titles can be hidden separately
  from navigation-panel titles. Both panes stay side by side in small windows,
  and **Preferences** and other large dialogs scroll rather than outgrow small
  screens, large text or long translations.
- **Toolbars:** configure the main and pane toolbars and hamburger menu, choose
  button appearance and lock editing. Toolbar context menus provide editing and
  settings access; the main toolbar also retains KDE's toolbar options. Saved
  scripts and commands can become buttons on the main toolbar and either pane
  toolbar, each with its own label, icon and button style; running them still
  requires preview and confirmation. A deleted command stays in place as an
  unavailable item until you remove it. **Revert Changes** undoes one toolbar's
  edits from the current customization session, and **Reset This Toolbar…**
  restores one toolbar's defaults after confirmation without changing the others
  or the menus. The **Toolbar Actions** panel is a searchable reference that
  shows each action's menu and shortcut, marks actions added since the last
  customization as **New** and adds the selected action with **Add to Toolbar**
  without dragging. Its **Items on This Toolbar** list moves, removes and
  changes any toolbar's entries from the keyboard, and removing an item never
  deletes its saved command. A pane toolbar's command runs in that pane's folder
  and selection. Buttons that do not fit a narrow window or pane move to the
  toolbar's **More Toolbar Actions** button. Pane toolbar tooltips name the pane
  they affect and the matching shortcut, while main toolbar and **View** menu
  actions apply to the active pane.
- **Tabs and status:** position tab bars per pane and layout, or keep them
  together between stacked panes. Show or hide close buttons and configure
  status-bar indicators and their order.
- **Views:** enable the file-list minimap, which covers every shown item,
  including expanded folders, and follows compact view's columns, and set its
  width. Choose Information panel fields and their order, with optional hover
  information. Set a theme, light, dark or checkerboard background for
  transparent images without changing the image.
- **Appearance:** the **Themes** page sets app-local colours, effects, lines,
  views, folder colours, text and motion, and manages theme profiles
  ([M17](docs/ROADMAP.md#m17-themes),
  [M18](docs/ROADMAP.md#m18-theme-settings)). The **Branding** page turns the
  optional startup presentation on and chooses its logo
  ([M20](docs/ROADMAP.md#m20-branding-settings)). Edit a workspace's theme
  profile and appearance overrides in **View › Workspaces › Manage
  Workspaces…**. Panels and dialogs share KDE's spacing units, bold headings and
  flat header buttons, and new tag and folder colours start from the accent
  colour.
- **Backup:** back up settings and window and panel layouts, or preview a
  restore that applies on the next launch. Review the
  [backup limitations](docs/CAVEATS.md#settings-backups) before sharing or
  relying on an archive.

Preferences also include [tool defaults](docs/ROADMAP.md#m10-tools-settings),
[language and regional formats](docs/ROADMAP.md#m14-translation-settings),
[workspace settings](docs/ROADMAP.md#m16-workspace-settings),
[advanced search settings](docs/ROADMAP.md#m22-advanced-search-settings),
[tagging settings](docs/guides/tagging.md#settings),
[Yazi mode settings](docs/guides/yazi-mode.md#settings) and
[integration settings](docs/integrations/kde-plasma.md) on the **KDE Plasma**,
**Applications**, **Remote and Cloud** and **Security** pages
([M28](docs/ROADMAP.md#m28-integration-settings)).

> [!IMPORTANT] Path-filter, saved-search, collection, rename-preset, automation,
> remote connection, cloud sync pair and password-protected folder management
> changes take effect immediately, even if Preferences is cancelled. KDE File
> Associations changes shared desktop settings.

## Safety and limitations

> [!WARNING] Synchronization is not undoable and can leave partial results;
> automatic transfer overwrite can replace files without asking.

Prompts before deleting, replacing or discarding something name what they
affect, state the action on their button and default to **Cancel**. Deleting
files and moving them to the trash follow the **Confirmations** options in
System Settings › File Management; see
[destructive confirmations](docs/CAVEATS.md#destructive-confirmations). **Copy
to Other Pane** and **Move to Other Pane** name their source and destination
folders in their tooltips and in the status bar; see
[operation source and destination](docs/CAVEATS.md#operation-source-and-destination).
Stopping a batch, such as a synchronization, transfer, rename or encryption,
keeps the work already done and says which items were not attempted; see
[batch outcomes](docs/CAVEATS.md#batch-outcomes). A folder list that shows no
items says why, such as loading, an error, an empty folder or a filter, and
disabled file actions say what they need; see
[application states](docs/CAVEATS.md#application-states). An active name filter
shows its scope and how many items it shows, in the filter bar and the status
bar; see [filter visibility](docs/CAVEATS.md#filter-visibility). Names with
direction, control or invisible characters, or a space at either end, show those
characters as visible marks and explain them in a tooltip, and long names keep
their extension visible; see
[difficult filenames](docs/CAVEATS.md#difficult-filenames). **Help › What's
This?** (<kbd>Shift</kbd>+<kbd>F1</kbd>) explains pane actions, view modes,
customization and the parts of a pane, with their current shortcuts; see
[contextual help](docs/CAVEATS.md#contextual-help). **Help › Plasma Opus
Handbook** (<kbd>F1</kbd>), the Preferences **Help** button and the **Help**
buttons of the keyboard map, keymap import and Nextcloud accounts dialogs open
the installed documentation at the part that matches the window, page or tab,
with the online page as a fallback; see
[context-sensitive help](docs/CAVEATS.md#context-sensitive-help).

See [caveats and limitations](docs/CAVEATS.md) for restrictions and workarounds,
[reported bugs](docs/BUGS.md) for tracked issues, and [edge cases](docs/EDGE.md)
for possible scenarios that are not confirmed bugs.

## Documentation

| Area      | Guide                                                              | What it covers                                                |
| --------- | ------------------------------------------------------------------ | ------------------------------------------------------------- |
| Index     | [Documentation index](docs/README.md)                              | All guides, plans, integrations and upstream references       |
| Features  | [Panes and folders](docs/guides/panes-and-folders.md)              | Pane arrangement, tab bars, folder formats and folder sizes   |
| Features  | [Native tagging](docs/guides/tagging.md)                           | Library format, tags, fields, search, backups and settings    |
| Features  | [Yazi mode](docs/guides/yazi-mode.md)                              | Per-pane column browsing, keys, persistence and settings      |
| Features  | [Keyboard](docs/guides/keyboard.md)                                | Shortcuts, key sequences, hints, Vim-style keys and keymaps   |
| Features  | [Translations](po/README.md)                                       | Catalogues, languages and regional formats                    |
| Features  | [Branding](docs/BRANDING.md)                                       | Name, logo, icons and startup presentation                    |
| Features  | [Screenshots](docs/screenshots/README.md)                          | Captured views and how they were made                         |
| Integrate | [KDE Plasma](docs/integrations/kde-plasma.md)                      | Desktop services, applications, remote drives and security    |
| Integrate | [Nextcloud](docs/integrations/nextcloud.md)                        | Accounts, previews, Photos, shares and desktop client folders |
| Integrate | [Plasma Impresario](docs/integrations/plasma-impresario.md)        | Shared conventions and handoffs with the companion app        |
| Integrate | [Plasma Opus Mail Client](docs/integrations/opus-mc.md)            | File and mail handoffs, shared notes and suite proposals      |
| Integrate | [Plasma Opus Kandies](docs/integrations/plasma-opus-kandies.md)    | Themes, Starkly, launcher and panel widgets                   |
| Integrate | [FileCentipede downloads](docs/integrations/filecentipede.md)      | Downloads, their entry points and File Centipede feature map  |
| Planning  | [Roadmap](docs/ROADMAP.md)                                         | Architecture, milestone status and planned features           |
| Planning  | [Project board](https://github.com/users/mikepadiernos/projects/3) | Issue status from Backlog to Merged                           |
| Planning  | [Status legend](legend.md)                                         | Board badge meanings and colors                               |
| Planning  | [Pending tasks](docs/TODO.md)                                      | Blocked work and handoffs                                     |
| Tracking  | [Caveats](docs/CAVEATS.md)                                         | Limitations, dependencies and workarounds                     |
| Tracking  | [Reported bugs](docs/BUGS.md)                                      | Bug reports and their status                                  |
| Tracking  | [Edge cases](docs/EDGE.md)                                         | Possible scenarios worth testing                              |
| Develop   | [Development guide](docs/development/README.md)                    | Building, testing, dev container and project workflow         |
