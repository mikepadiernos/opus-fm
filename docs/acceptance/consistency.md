# M32.01 Consistency and accessibility

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Acceptance index](https://img.shields.io/badge/acceptance-index-3daee9?style=flat-square)](README.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)
[![Issue #806](https://img.shields.io/badge/issue-%23806-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/806)
![M32.01 Consistency and accessibility](https://img.shields.io/badge/M32.01-Consistency%20and%20accessibility-8957e5?style=flat-square)

**Goal:** check labels, shortcuts, icons and accessible names consistently
across the main window, panes, dialogs and **Preferences**, fix what breaks
the conventions and route larger changes to the menus, layouts, interaction
and settings plans ([#806][issue-806]).

> [!NOTE]
> These checks run headlessly. They verify what Qt exposes to assistive
> technology, not what a screen reader announces, and not how anything looks
> on Plasma. Orca, high contrast, display scaling and right-to-left layouts
> stay with the environment matrix ([#472][issue-472]).

## Automated checks

`tests/actionconsistencytest.cpp` (`opusfm-actionconsistencytest`) builds the
main window and **Preferences** with default settings in an isolated
configuration. Each check collects every violation before failing, so one run
lists them all.

| Check                                          | What it enforces                                                                                                                                                                                                          |
| ---------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `actionsHaveConsistentLabels`                  | Every action has text; uses an ellipsis character (…) rather than three dots; has no stray whitespace; has at most one accelerator marker; and follows KDE HIG title capitalization, except the folder format status line |
| `defaultShortcutsDoNotConflict`                | No two window-wide actions share a default shortcut; shortcuts scoped to one widget are excluded                                                                                                                          |
| `menusDoNotRepeatLabels`                       | No menu shows the same visible label twice                                                                                                                                                                                |
| `toolbarActionsHaveIcons`                      | Every action on a default toolbar has an icon                                                                                                                                                                             |
| `mainWindowIconButtonsHaveAccessibleNames`     | Icon-only buttons in the main window, with two panes open, have an accessible name or tooltip                                                                                                                             |
| `mainWindowViewsAndInputsHaveAccessibleNames`  | Item views and text fields in the main window have an accessible name, tooltip, placeholder or label buddy                                                                                                                |
| `preferencesIconButtonsHaveAccessibleNames`    | The same for icon-only buttons in **Preferences**                                                                                                                                                                         |
| `preferencesViewsAndInputsHaveAccessibleNames` | The same for views and text fields on every **Preferences** page, including pages not shown; it also checks that more than 20 fields and 10 views exist, so it cannot pass vacuously                                      |

Widgets that name themselves are skipped: line-edit clear buttons, the
editors inside combo and spin boxes, views inside other views and private
KDE Frameworks widgets such as the `KPageDialog` page list.

## Fixes

| Problem                                                                    | Fix                                                                                                                              |
| -------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| Pane views had no accessible name, so screen readers announced a bare list | `FolderView` names its views "Folder contents" (`src/app/folderview.cpp`)                                                        |
| Lists in the combined side panel were unnamed                              | Each section's list takes the section header's name, and keeps it when the title changes (`src/app/combinedpanel.cpp`)           |
| Folder trees were unnamed                                                  | Each tree is named "Folders in Home", "Folders in Root" or "Folders in" its root location (`src/app/foldertree.cpp`)             |
| **Move to Trash** was disabled on remote locations without a reason        | Its tooltip says "Remote locations have no trash. Use Delete Permanently instead." (`src/app/mainwindow.cpp`, [#465][issue-465]) |
| **File › Archive › Compress…** did nothing for remote items                | The status bar says "Select local files or folders to compress.", as **Add to Archive…** already did (finding F14)               |

## Routed to other subsections

These consistency findings need design work in the plan that owns the area,
so they are routed there instead of being changed here.

| Finding                                                                                 | Owner                                 |
| --------------------------------------------------------------------------------------- | ------------------------------------- |
| The File menu is long and weakly grouped; destructive entries aren't set apart          | M32.02 Menus, [#458][issue-458]       |
| The **Search Field** isn't on a default toolbar and has no default focus shortcut (F20) | M32.03 Layouts, [#461][issue-461]     |
| Other disabled actions, such as those in flat view (F25), still give no reason          | M32.04 Interaction, [#465][issue-465] |
| Vim-style keys take over type-ahead, the gallery and <kbd>Ctrl</kbd>+<kbd>D</kbd> (F22) | M32.04 Interaction, [#463][issue-463] |
| Contextual help and per-setting help                                                    | [#467][issue-467], [#227][issue-227]  |

The full list, with frequency and severity, is in the
[workflow review](workflows.md#friction-findings).

## Not covered

- Keyboard focus order and focus return after dialogs close, beyond the
  per-feature tests listed in the [workflow review](workflows.md).
- What Orca reads, and whether names are useful in context rather than only
  present.
- Visual consistency: spacing, icon sizes, colour schemes, blur, density and
  branding, which need a Plasma session.
- Dialogs created on demand, such as the Nextcloud, cloud sync and mount
  dialogs, are not scanned by `actionconsistencytest`; their own dialog tests
  exercise them, but not against these rules.

---

[Acceptance index](README.md) ·
[M32.01 Review and acceptance](../refinements/00-review-and-acceptance.md)

[issue-227]: https://github.com/mikepadiernos/plasma-opus/issues/227
[issue-458]: https://github.com/mikepadiernos/plasma-opus/issues/458
[issue-461]: https://github.com/mikepadiernos/plasma-opus/issues/461
[issue-463]: https://github.com/mikepadiernos/plasma-opus/issues/463
[issue-465]: https://github.com/mikepadiernos/plasma-opus/issues/465
[issue-467]: https://github.com/mikepadiernos/plasma-opus/issues/467
[issue-472]: https://github.com/mikepadiernos/plasma-opus/issues/472
[issue-806]: https://github.com/mikepadiernos/plasma-opus/issues/806
