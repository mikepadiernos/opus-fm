# Screenshots

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Project README](https://img.shields.io/badge/project-README-3daee9?style=flat-square)](../../README.md#screenshots)
[![Branding](https://img.shields.io/badge/branding-assets-3daee9?style=flat-square)](../BRANDING.md)

The screenshots shown in the [project README](../../README.md#screenshots), with
what each one shows and how they were captured.

> [!NOTE] The gallery screenshots below were captured headless in the
> [dev container](../development/README.md#dev-container), so they show no KWin
> decorations, blur or Plasma theme. They use the Plasma Opus Dark colour scheme
> with Breeze widgets and icons, and synthetic demo files. The Card view and
> settings pages were recaptured after the M18 and M20 merges. On 2026-12-18 the
> logo preview in the Branding settings screenshot was replaced with a headless
> capture of the current logo, which carries the definitive application icon;
> the rest of that page is unchanged.

## Gallery

| Screenshot                                 | Shows                                                      | In AppStream |
| ------------------------------------------ | ---------------------------------------------------------- | ------------ |
| [Dual panes](dual-pane.png)                | Side-by-side panes with the Places and folder tree sidebar | Yes, default |
| [Card view](card-view.png)                 | Both panes in Card view with thumbnails and file details   | No           |
| [Image preview](image-preview.png)         | The preview panel showing the selected image               | Yes          |
| [Code preview](code-preview.png)           | Syntax-highlighted source in the preview panel             | No           |
| [Embedded terminal](embedded-terminal.png) | A Konsole terminal tab below the panes                     | Yes          |
| [Image gallery](image-gallery.png)         | The gallery with image information and thumbnails          | No           |
| [Batch rename](batch-rename.png)           | A numbered rename template and its preview                 | No           |
| [Content chart](content-chart.png)         | Folder sizes as a treemap and a list                       | No           |
| [Theme settings](settings-themes.png)      | The **Themes** page and its tabs in Preferences            | No           |
| [Branding settings](settings-branding.png) | The startup presentation option with a live logo preview   | No           |

The hero image in the [project README](../../README.md) is
[`preview.png`](../../preview.png): stacked Details and Icons panes with a live
image preview, toolbar-matched inactive tabs and dark-accent active tabs.
Refreshed on 2026-12-18, it is a 1600 × 960 capture of the current native Linux
build using Qt's offscreen platform, Breeze Light colours, and Breeze widgets
and icons. Its demo folders contain sample documents and generated Mandelbrot
images. The capture used an isolated temporary home and private D-Bus session;
it does not show personal files or the running user session. Like the gallery,
it does not include KWin decorations or effects.

There are no screenshots yet of features added from M21 onwards, such as
advanced search, native tagging and Yazi mode (M21–M26).

## Updating screenshots

- The repository has no capture script in `tools/` or `scripts/`. The dev
  container provides Qt's offscreen platform but no Plasma session, so a
  recapture there matches the gallery conditions in the note above. The hero was
  captured from the native build through a temporary QtTest harness using
  `QWidget::grab()` after the file listings, thumbnails and image preview
  loaded.
- Use synthetic files and isolate the home, XDG directories and D-Bus session
  when capturing. Do not capture an existing user window or alter its settings.
- Keep the file names. The AppStream metadata in
  `src/app/org.kde.opusfilemanager.metainfo.xml` links `dual-pane.png`,
  `image-preview.png` and `embedded-terminal.png` on `main` by URL, so software
  centres show them.
- When adding or replacing a screenshot, update the table above and the gallery
  in the [project README](../../README.md#screenshots).
