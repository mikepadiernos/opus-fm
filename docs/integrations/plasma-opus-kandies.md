# Plasma Opus Kandies integration

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Roadmap: M27 integrations](https://img.shields.io/badge/roadmap-M27%20integrations-8957e5?style=flat-square)](../ROADMAP.md#m27-integrations)
[![Roadmap: M17 themes](https://img.shields.io/badge/roadmap-M17%20themes-8957e5?style=flat-square)](../ROADMAP.md#m17-themes)

How Plasma Opus (`opus-fm`) works with Plasma Opus Kandies (`opus-kandies`), the
KDE Plasma part of the Plasma Opus Application Suite: the A Mole Name Ed themes
and icons, the Starkly application style, Stark Launcher and panel widgets.

**Integration plans:** [KDE Plasma](kde-plasma.md) · [Nextcloud](nextcloud.md) ·
[Plasma Opus Mail Client](opus-mc.md) · **Plasma Opus Kandies** ·
[Plasma Impresario](plasma-impresario.md)

> [!NOTE]
>
> **Available today:** the connections under
> [What works through the desktop](#what-works-through-the-desktop). They follow
> from Plasma's standard interfaces and were checked by reading both projects'
> source, not in a combined session test. **Proposal:** everything under
> [Proposed integration](#proposed-integration), which is not on the roadmap.

## Contents

- [Setup](#setup)
- [What works through the desktop](#what-works-through-the-desktop)
- [Locked activities](#locked-activities)
- [Proposed integration](#proposed-integration)
- [Interfaces](#interfaces)
- [Boundaries](#boundaries)
- [Acceptance](#acceptance)

## Setup

1. Install Plasma Opus and make it the default file manager.
2. Install Kandies with its `setup.sh`, adding `--with-launcher` for Stark
   Launcher.
3. In System Settings, select the **A Mole Name Ed** global theme, which also
   selects the Starkly application style.
4. Keep Plasma Opus's theme options at their Plasma defaults. An app-local theme
   takes precedence over the desktop's.

## What works through the desktop

| Kandies part         | With Plasma Opus                                                                                    |
| -------------------- | --------------------------------------------------------------------------------------------------- |
| Colors and accent    | Followed by default                                                                                 |
| Icon theme           | Used for folders, files and actions; it includes its own Plasma Opus application icon               |
| Starkly              | Draws controls as the active style; corner, divider and tab options set to follow the style keep it |
| Stark Launcher       | Uses KRunner, so it can show saved workspaces and Favorites from the Plasma Opus plugin             |
| Plasma Global Menu   | Shows the window's menus in a panel; its desktop menu opens folders in the default file manager     |
| Plasma System Tray   | Shows the Plasma Opus tray icon and its menu                                                        |
| Window Title/Buttons | Show and control the active Plasma Opus window                                                      |
| Plasma Workspaces    | Locks an Activity and its Plasma Opus windows; see [Locked activities](#locked-activities)          |

> [!TIP]
>
> By default, Plasma Opus tints folder icons with the accent, which replaces the
> A Mole Name Ed folder colors. To see the theme's own folders, turn off
> **Folder icons follow the accent colour**; see
> [Accent-coloured folder icons](../CAVEATS.md#accent-coloured-folder-icons).

## Locked activities

The Plasma Workspaces widget locks Plasma Activities with a password or
fingerprint ([#1371](https://github.com/mikepadiernos/opus-fm/issues/1371)).
Plasma Opus follows it when it is installed:

- **Protected folders lock too:** when any Activity is locked, Plasma Opus locks
  every password-gated folder, because gates apply to all its windows. Unlocking
  the Activity does not unlock the folders.
- **Lock This Activity:** **File › Password Protection** locks the current
  Activity. The command is hidden when the widget is not installed.

The windows themselves are hidden by the widget. It is a privacy screen, like
the [password-gated folders](../CAVEATS.md#password-gated-folders): it does not
encrypt files, and Plasma Opus windows in other Activities can still open the
same folders.

## Proposed integration

![Proposal](https://img.shields.io/badge/Proposal-6e7781?style=flat-square)

In suggested order:

1. **Check the pairing:** test Plasma Opus with Starkly and the A Mole Name Ed
   themes at different radii, with dividers off, and at fractional scaling.
2. **Launcher prefix:** a Stark Launcher prefix that shows only Plasma Opus
   results, like the one it has for widgets.
3. **Open results in a pane:** launcher file results open in a new tab of the
   running window, with an action that shows the file in its folder.
4. **Follow Starkly live:** update corners and dividers in open windows when
   Starkly's settings change.
5. **Files from the Nextcloud widget:** attachments and note files open in the
   matching synced folder or Nextcloud account instead of the browser.
6. **Transfers in the panel:** a widget that shows running transfers without
   repeating Plasma's own job notifications.

## Interfaces

| Interface                                  | Provider  | Use                                                 |
| ------------------------------------------ | --------- | --------------------------------------------------- |
| `org.kde.opusfilemanager.krunner`          | `opus-fm` | Workspaces and Favorites in KRunner-based launchers |
| `org.freedesktop.FileManager1`             | `opus-fm` | Show a launcher or widget result in its folder      |
| `io.github.mikepadiernos.StarkLauncher`    | Kandies   | Open the launcher, or open it with a query          |
| `~/.config/starklyrc`                      | Starkly   | Style settings, read by the style itself            |
| `io.github.mikepadiernos.PlasmaWorkspaces` | Kandies   | Follow locked Activities, or lock the current one   |

## Boundaries

- Plasma Opus works with any Plasma theme, style and launcher. Do not require
  Kandies or special-case its names in core code.
- Change the desktop's theme only from System Settings or Kandies' setup, never
  from Plasma Opus.
- Never write `starklyrc` or a widget's settings.
- Keep locations and credentials out of launcher results, as the KRunner plugin
  does now.

## Acceptance

Test on a Plasma session with Kandies installed, partly installed and missing,
and with Breeze as a comparison. Check light and dark schemes, square and round
corners, keyboard focus, contrast, and icons at common sizes. Record the results
here and in [pending tasks](../TODO.md).
