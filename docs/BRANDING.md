# Plasma Opus File Manager branding

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](README.md)
[![Milestones M19–M20](https://img.shields.io/badge/milestones-M19%E2%80%93M20-8957e5?style=flat-square)](ROADMAP.md#m19-branding)
![Merged](https://img.shields.io/badge/Merged-8250df?style=flat-square)
[![Caveats](https://img.shields.io/badge/caveats-branding-bf8700?style=flat-square)](CAVEATS.md#branding)
[![Release notes template](https://img.shields.io/badge/release-template-6e7781?style=flat-square)](releases/TEMPLATE.md)

Plasma Opus File Manager has its own name, logo and application icon. File,
device, place and action icons always come from the active desktop icon theme;
only the application's own identity is drawn here.

## Contents

- [Identity](#identity)
- [Mark](#mark)
- [Assets](#assets)
- [Presentation](#presentation)
- [Licence](#licence)

## Identity

| Item           | Value                                                         |
| -------------- | ------------------------------------------------------------- |
| Name           | Plasma Opus File Manager                                      |
| Short name     | `opus-fm`                                                     |
| Project folder | `opus-fm`                                                     |
| Summary        | Dual-pane file manager for KDE Plasma                         |
| Desktop entry  | `org.kde.opusfilemanager.desktop`                             |
| Icon name      | `org.kde.opusfilemanager`, `org.kde.opusfilemanager-symbolic` |
| Executable     | `opus-fm` (`opus-file-manager` remains available)             |
| D-Bus service  | `org.kde.opus-file-manager`                                   |

`src/core/appidentity.cpp` defines the name, summary, desktop file name and
D-Bus service once. The name and summary are translated through the application
catalogue, which also translates the desktop entry (generated from
`src/app/org.kde.opusfilemanager.desktop.in`) and the AppStream metadata; see
the [translation guide](../po/README.md).

The installed launcher, About dialog, tray and KRunner use the full application
name. `opus-fm` is a relative symlink to `opus-file-manager`, so either command
starts the same application. Existing desktop and D-Bus identifiers, settings
paths and helper names remain unchanged; the short command does not create a
second application or a new configuration.

The installer rejects an obsolete launcher name or a missing command instead of
reporting a successful update. It refreshes the desktop and KDE application
caches and reports refresh failures. After upgrading an older **Plasma Opus**
installation, restart the application; if Plasma still caches the old launcher
name, run `kbuildsycoca6 --noincremental`. Do not delete configuration or
recreate default-application associations to rename it.

## Mark

The mark is a folder carrying a golden spiral of nested circles: many documents,
one composed whole. The folder takes the desktop accent colour through the
`ColorScheme-Accent` class, so it follows the Plasma accent when the icon theme
supports colour schemes and falls back to Breeze blue (`#3daee9`) elsewhere. The
spiral is always white.

## Assets

| Asset                      | File                                                            | Installed to                       | Use                                                       |
| -------------------------- | --------------------------------------------------------------- | ---------------------------------- | --------------------------------------------------------- |
| Application icon           | `src/app/org.kde.opusfilemanager.svg`                           | `hicolor/scalable/apps`            | Scalable, 48 px and larger; built-in fallback icon        |
| Small application icons    | `src/app/icons/{16x16,22x22,32x32}/org.kde.opusfilemanager.svg` | `hicolor/{16x16,22x22,32x32}/apps` | Pixel-aligned artwork for small sizes                     |
| Symbolic icon              | `src/app/icons/symbolic/org.kde.opusfilemanager-symbolic.svg`   | `hicolor/symbolic/apps`            | Monochrome, follows the text colour                       |
| Logo for light backgrounds | `src/app/branding/plasma-opus-logo.svg`                         | Not installed; compiled in         | Documentation, release materials and startup presentation |
| Logo for dark backgrounds  | `src/app/branding/plasma-opus-logo-dark.svg`                    | Not installed                      | Documentation and release materials                       |

`src/app/CMakeLists.txt` installs the icons into the `hicolor` theme under the
icon directory, so any icon theme can override them. The scalable icon is also
compiled into the application (`src/app/applicationicon.qrc`), which uses it
when the icon theme provides none. The small sizes simplify the spiral to rings
that stay legible on the pixel grid, because a scaled-down scalable icon would
blur. The symbolic icon cuts the ring out of a monochrome folder and uses
`ColorScheme-Text`, so it follows light and dark palettes.

The logos combine the mark with the full application name on two lines: "Plasma
Opus" above "File Manager". "Plasma" and "File Manager" use the text colour
(`#232629` on light backgrounds, `#fcfcfc` on dark ones); "Opus" uses the accent
colour. Both lines are outlined, so they render without installed fonts. The
existing asset paths and 768 × 160 proportions are preserved. Use the variant
that matches the background. On the web, pick it with `prefers-color-scheme`
(paths relative to the repository root):

```html
<picture>
  <source
    media="(prefers-color-scheme: dark)"
    srcset="src/app/branding/plasma-opus-logo-dark.svg"
  />
  <img
    src="src/app/branding/plasma-opus-logo.svg"
    alt="Plasma Opus File Manager"
    width="384"
    height="80"
  />
</picture>
```

The startup presentation embeds the light-background logo
(`src/app/branding.qrc`) and replaces its `ColorScheme-Text` and
`ColorScheme-Accent` colours at runtime to suit the card.

> [!IMPORTANT] Keep clear space of at least the folder tab's height around the
> logo, and do not recolour, stretch or re-typeset the wordmark.

## Presentation

- **About:** **Help › About Plasma Opus File Manager** shows the application
  icon, name, version and summary from the shared identity.
- **Startup presentation:** an optional card with the logo, version and summary
  appears over the window for two seconds at startup. It is off by default and
  never delays or blocks use: the window opens and accepts input as usual,
  clicks pass through the card, it never takes focus, and any key, click, scroll
  or touch dismisses it. It fades out only when animations are enabled. In high
  contrast it uses the colour scheme's own colours with a solid border. The
  folder and "Opus" always follow the accent colour.

  Turn it on with **Show a brief presentation of the logo and version at
  startup** in **Preferences › Branding › Presentation**, and choose the
  **Logo**: **Match the colour scheme**, **Dark text on a light card** or
  **Light text on a dark card**. The page previews the card for the current
  colour scheme. These options are stored in the `[Branding]` group of
  `~/.config/opus-file-managerrc` (`StartupPresentation` and `LogoVariant`),
  separately from theme settings, and don't change the application name, icon or
  About dialog.

- **Release materials:** release notes start from the
  [release notes template](releases/TEMPLATE.md), which uses the logo variant
  for the reader's colour scheme, the shared name and summary, and the section
  order used by previous releases.

> [!NOTE] The presentation's high-contrast, screen-reader, duration and
> icon-theme limits are listed under [Branding caveats](CAVEATS.md#branding).

## Licence

All Plasma Opus File Manager branding assets are original work, licensed under
GPL-3.0-or-later like the rest of the project, and carry SPDX headers.

The wordmark was set in
[Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans) (Light and Bold)
and converted to outlines, so the logos render identically without the font
installed. Noto Sans is licensed under the SIL Open Font License 1.1, which
permits using the font to create artwork such as logos; the outlined shapes
contain no font software.
