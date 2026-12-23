# Plasma design system

**[Documentation](../README.md)** ·
**[Integrations](../README.md#integrations)** ·
**[Plasma Impresario integration](plasma-impresario.md)** ·
**[Interface design](../philosophy/designs.md)** ·
**[Roadmap (themes)](../ROADMAP.md#m17-themes)**

Design-system contract snapshot recorded on 2026-11-28; interop verified from the Plasma Opus side on 2026-12-23.

## Purpose

Define one shared, implementation-backed design system for **Plasma Impresario**
and **Plasma Opus** so users can keep a coherent appearance and interaction feel
across mail and file workflows without changing global Plasma settings.

## Sources of truth

This contract is based on current implementation in both repositories.

### Plasma Impresario

The Plasma Impresario repository is archived and read-only; its last commit,
`7c69d639`, is the reference for its side of this contract.

- `src/UiUtils/Theme.h` and `src/UiUtils/Theme.cpp`
- `src/UiUtils/ThemeProfiles.h` and `src/UiUtils/ThemeProfiles.cpp`
- `src/Gui/AppearanceManager.h` and `src/Gui/AppearanceManager.cpp`

### Plasma Opus

- `src/core/opusfilemanager.kcfg`
- `src/core/themeprofiles.h` and `src/core/themeprofiles.cpp`
- `src/core/stylesheets.h` and `src/core/stylesheets.cpp`
- `src/app/appearancestyle.cpp`
- `src/app/customstylesheet.cpp`
- `src/app/mainwindow.cpp`
- `tests/themeprofilestest.cpp`

## Status

- **Defined in Plasma Impresario:** yes
- **Defined in Plasma Opus:** yes
- **Export/import profile interop implemented:** verified from the Plasma Opus
  side on 2026-12-23 ([#792](https://github.com/mikepadiernos/opus-fm/issues/792)):
  Plasma Opus imports Plasma Impresario's Opus-target export without warnings.
  Plasma Impresario refuses Plasma Opus's default exports because of
  `TabShape=Accent`; see [Verification](#verification).
- **Shared contract fully implemented in both apps:** no; the Plasma Impresario
  repository is archived, so its copy can't be updated and the gap above can't
  be fixed there

## Design principles

1. **Plasma-first defaults:** if all options are default, the app follows
   Plasma.
2. **Opt-in divergence:** custom app appearance must be explicit and reversible.
3. **Tokenized settings:** appearance is represented as validated tokens, not ad
   hoc styling.
4. **Safe profile exchange:** profile files are data-only JSON; no code
   execution.
5. **Graceful fallback:** unknown values are ignored safely; invalid values are
   rejected.
6. **Accessibility over effects:** readability wins when high contrast is
   requested.

Plasma Opus intentionally uses dark-accent pane tabs by default. Choose **Follow
widget style** for Plasma's tab appearance. When high-contrast effect suspension
is enabled, Opus also follows the widget style for these tabs.

## Foundation tokens (shared)

The token names below are canonical keys used in profile data.

### 1) Color and semantic roles

| Token              | Type        | Notes                                                        |
| ------------------ | ----------- | ------------------------------------------------------------ |
| `ColorScheme`      | string      | Plasma scheme name or preset (`preset:light`, `preset:dark`) |
| `AccentColor`      | string      | `plasma`, empty, or explicit color                           |
| `CustomColors`     | string list | Role-based overrides (`Role=#RRGGBB`)                        |
| `PaneTint`         | choice      | `None`, `AllPanes`, `ActivePane`, `InactivePane`             |
| `PaneTintColor`    | color       | Tint color                                                   |
| `PaneTintStrength` | int         | 1–50                                                         |

### 2) Surface effects and opacity

| Token                          | Type | Notes                                                                |
| ------------------------------ | ---- | -------------------------------------------------------------------- |
| `BackgroundBlur`               | bool | Uses KWin blur when available                                        |
| `WindowOpacity`                | int  | 20–100                                                               |
| `PaneOpacity`                  | int  | 20–100                                                               |
| `PanelOpacity`                 | int  | 20–100                                                               |
| `SuspendEffectsInHighContrast` | bool | Disables blur/tints/translucency/radius adjustments in high contrast |

### 3) Shape, dividers and tree lines

| Token                   | Type        | Notes                                                       |
| ----------------------- | ----------- | ----------------------------------------------------------- |
| `CornerRadius`          | choice      | `FollowStyle`, `None`, `Small`, `Medium`, `Large`, `Custom` |
| `CustomCornerRadius`    | int         | 0–24                                                        |
| `Dividers`              | choice      | `FollowStyle`, `Thin`, `Hidden`                             |
| `RevealDividersOnHover` | bool        | Divider visibility behavior                                 |
| `TreeLines`             | choice      | `FollowStyle`, `Hidden`, `Solid`, `Dotted`                  |
| `TreeLineColors`        | choice      | `Neutral`, `Single`, `Depth`, `Folder`                      |
| `TreeLineColor`         | color       | Single tree-line color                                      |
| `TreeLinePalette`       | string list | 1–8 colors for depth mode                                   |

### 4) Density and spacing

| Token          | Type | Notes               |
| -------------- | ---- | ------------------- |
| `SpacingScale` | int  | 50–200, default 100 |

Shared spacing intent:

- 100 = match widget style spacing exactly.
- 50–200 = compact-to-comfortable range shared with Plasma Opus.

### 5) Typography

| Token             | Type   | Notes                                    |
| ----------------- | ------ | ---------------------------------------- |
| `MessageListFont` | string | In Opus export, mapped to `FileListFont` |
| `FolderTreeFont`  | string | Optional override                        |
| `TabFont`         | string | Optional override                        |
| `StatusBarFont`   | string | Optional override                        |

Mail-specific typography tokens (Impresario-only):

- `MessageHeaderFont`
- `PlainTextFont`

### 6) Tabs and motion

| Token              | Type   | Notes                                                |
| ------------------ | ------ | ---------------------------------------------------- |
| `TabShape`         | choice | `FollowStyle`, `Rounded`, `Square`, `Flat`, `Accent` |
| `TabIndicator`     | choice | `Line`, `ThickLine`, `None`                          |
| `TabColorStrength` | choice | `Text`, `Tint`, `Strong`                             |
| `Animations`       | choice | `FollowPlasma`, `Reduced`, `Off`                     |

`Accent` is the Opus default: idle, unselected pane tabs match the toolbar's
palette-derived grey surface in light schemes and remain black in dark schemes.
Hover and active tabs use distinct darkened accent backgrounds in both schemes.
Text is adjusted for contrast, including folder-coloured text. Explicit folder
colour fills and saved `TabShape` choices remain in effect; no settings
migration is needed. The separate active-tab indicator setting applies to the
other custom shapes, not `Accent`. Other applications may not accept the
`Accent` value in imported profiles; select `FollowStyle` for a shared profile
when necessary.

### 7) Optional stylesheet

| Token                 | Type   | Notes                              |
| --------------------- | ------ | ---------------------------------- |
| `UseCustomStyleSheet` | bool   | Enables custom QSS                 |
| `CustomStyleSheet`    | string | Must pass stylesheet safety checks |

### 8) View-highlight and status style (Opus parity recommendations)

These tokens are implemented in Plasma Opus and recommended for shared parity:

| Token               | Type   | Notes                                                       |
| ------------------- | ------ | ----------------------------------------------------------- |
| `SelectionStyle`    | choice | `FollowStyle`, `Filled`, `Outlined`, `Rounded`, `AccentBar` |
| `HoverHighlight`    | bool   | Highlights rows/items under pointer                         |
| `StripeDetailsRows` | bool   | Alternate row backgrounds in details/list views             |
| `StatusBarStyle`    | choice | `FollowStyle`, `Separated`, `Shaded`                        |

Interop alias:

- `StripeRows` ↔ `StripeDetailsRows`

## Component-level intent

The shared design system applies to these component classes across both apps:

- Navigation trees and list/detail panes
- Tab strips and status surfaces
- Toolbars and action surfaces
- Selection, hover and focus treatment
- Divider, corner-radius and spacing rhythm

At icon sizes of 24 px and below, use symbolic icons where supported to preserve
cross-theme readability.

## Toolbar customization parity

Shared toolbar behavior should follow Plasma Opus customization principles where
applicable:

- Toolbars support direct customization of both **items** (actions, separators,
  spacers, custom buttons) and **widgets** (for example, location/search
  controls where relevant).
- Users can move entries on, off and between compatible toolbars and menu
  surfaces without losing configuration unexpectedly.
- Pane- or view-specific widgets keep their intended context when reused in
  another toolbar surface.
- Customization remains explicit and reversible, with clear defaults/restore
  behavior.

This defines shared interaction expectations. App-specific feature availability
may differ, but deviations should be documented explicitly.

## Context-menu baseline across app surfaces

Every major interactive surface should expose a context menu with predictable,
context-appropriate options instead of requiring toolbar-only or menu-bar-only
paths.

Recommended baseline options by surface:

| Surface                        | Recommended context-menu groups                                                                                  |
| ------------------------------ | ---------------------------------------------------------------------------------------------------------------- |
| File/list/tree views           | Open/open with, open in new tab or pane, cut/copy/paste, rename/delete, sort or view options, properties/details |
| Toolbars                       | Customize toolbar, icon or text mode (where supported), icon size, reset defaults                                |
| Tabs/tab bars                  | New tab, duplicate or reopen where available, close/close others, move to pane/window, tab display options       |
| Side panels and embedded panes | Show/hide panel, placement options (where supported), panel-specific settings, refresh                           |
| Status/location surfaces       | Relevant toggles, visibility and style options, quick access to owning settings page                             |
| Empty/background areas         | New item actions, paste, refresh, view/layout toggles, access to related settings                                |

Cross-app context-menu rules:

- Keep option labels and ordering stable where semantics match.
- Show only actions valid for the current context and selection.
- Keep destructive actions separated and clearly labeled.
- Provide keyboard-accessible equivalents for context-menu actions.
- Do not expose private cross-app state changes through context menus.

## Shared layout and customization decisions (Plasma Opus-derived)

To keep both apps consistent and equally customizable where feature scope
overlaps, adopt these shared decisions from Plasma Opus design and refinement
plans (`docs/philosophy/designs.md`, `docs/refinements/01-menus.md`,
`02-layouts.md`, `03-interaction.md`, `04-settings.md`):

1. **Five-region layout model:** treat header, left column, middle workspace,
   right column and footer as the common structural model, while allowing
   sliding and floating panes outside fixed regions.
2. **Unified customization mode:** provide one explicit customization mode for
   rearranging layout and toolbar content; keep it separate from normal use
   modes and reversible.
3. **Region-aware toolbar placement:** support toolbars across major regions,
   including per-column top/bottom placements where applicable, not only one
   global toolbar row.
4. **Parity for items + widgets:** toolbar customization should include both
   action items and compatible widgets, preserving context ownership.
5. **Context-scoped action availability:** menus, toolbars and context menus
   must reflect active pane, selection, location and provider capability.
6. **Preserve user customization:** avoid silently discarding saved layouts,
   toolbar order, custom entries or shortcuts; apply new defaults only for new
   setups or explicit reset.
7. **Per-surface reset semantics:** allow targeted reset/revert for a specific
   toolbar or layout scope without wiping unrelated customizations.
8. **Keyboard and accessibility parity:** customization, context-menu actions
   and pane targeting must remain keyboard-reachable and screen-reader friendly,
   without relying on color alone or pointer-only interactions.
9. **Clear pane targeting:** for dual/multi-pane workflows, make source and
   destination explicit in labels and action state, including context menus.
10. **Narrow-window and RTL resilience:** keep layout/customization usable under
    small windows, high DPI, long translations and right-to-left layout.

When one app cannot offer equivalent customization depth yet, document the gap,
its fallback behavior and migration path rather than diverging silently.

## Interface-structure alignment (from `docs/philosophy/designs.md`)

To keep visual parity aligned with current/target Plasma Opus interface design,
shared appearance behavior should remain consistent across:

- Header, left column, middle workspace column, right column and footer
- File panes, sidebar panes and embedded panes
- Sliding and floating panes where they reuse shared controls or surfaces

Design-system tokens should remain layout-agnostic: they style shared surfaces
and interaction treatments without forcing a fixed panel arrangement.

For workspace-aware appearance:

- Workspace overrides can apply selected appearance options while preserving
  global defaults for unselected options.
- Activity-linked behavior should keep appearance changes explicit and
  reversible per workspace policy.

## Integration boundaries (from `docs/integrations/plasma-impresario.md`)

The shared appearance contract must follow the same cross-app boundaries used by
Plasma Opus and Plasma Impresario integrations:

- Neither app writes the other's private configuration directly.
- Profile exchange is through explicit import/export or documented shared
  locations only.
- Applying shared appearance remains opt-in, previewable and reversible.
- Unknown/shared-future tokens must not break local settings.

Related cross-app boundary rules:

- Keep using standard desktop/system interfaces where possible instead of
  private app-only protocols.
- Use Plasma Activities as shared context where needed, not private workspace
  APIs.

## Settings IA alignment (from `docs/refinements/04-settings.md`)

To keep settings navigation consistent across Plasma Opus and Plasma Impresario,
shared UI guidance should include a two-level settings structure for medium and
large preferences sets:

1. **Category column:** top-level settings domains (for example, General,
   Appearance, File, Workspaces, Integrations).
2. **Subcategory column:** pages inside the selected category.
3. **Content area:** controls for the selected subcategory, with local tabs only
   when a page is broad enough to need them.

Sidebar category entries should support a label presentation option with
**titles to the right of the icon** (icon + text row), while preserving an
icon-only presentation mode where space is constrained.

Recommended shared defaults and behavior:

- Prefer **icon + right-side title** for discoverability and accessibility.
- Keep category and subcategory naming stable across apps when semantics match.
- Keep settings search and favorites entry points anchored in predictable
  navigation locations.
- Maintain keyboard, screen-reader, RTL and small-window usability when
  switching between icon-only and icon+title modes.

This section defines shared information-architecture behavior and does not
change theme-profile JSON token format by itself.

## Theme profile contract

### Format

- `format`: `plasma-impresario-theme` or `plasma-opus-theme`
- `version`: integer, current **1**
- `name`: user-facing profile name
- `appearance`: token map

### Interop mapping rules

When exchanging with Plasma Opus:

| Impresario token  | Opus token          |
| ----------------- | ------------------- |
| `MessageListFont` | `FileListFont`      |
| `StripeRows`      | `StripeDetailsRows` |

Impresario mail-only tokens are omitted in Opus-target exports:

- `MessageListStyle`
- `StripeFolderTree`
- `MessageHeaderFont`
- `PlainTextFont`

### Profile scope exclusions (important for Opus parity)

In current Plasma Opus profile implementation, these are intentionally excluded
from exported/imported profile payloads:

- `FolderColorRules`
- `SuspendEffectsInHighContrast`
- `WidgetStyle`, an app-local choice that isn't portable

Keep this distinction explicit in cross-app exchange behavior.

### App-specific tokens

- Plasma Opus: `FolderIconsFollowAccent` (folder icons take the accent colour;
  default on). Plasma Impresario has no such option and skips it with a
  warning on import.
- Plasma Impresario: the mail-only tokens listed above, left out of its
  Opus-target exports. Plasma Opus skips them with a warning if they appear.

### Verification

Run on 2026-12-23 for [#792](https://github.com/mikepadiernos/opus-fm/issues/792)
against Plasma Impresario `7c69d639`:

1. **Impresario to Opus:** `ThemeProfilesTest::importsAPlasmaImpresarioExport`
   imports what Plasma Impresario's export for Plasma Opus writes: every
   profile option it has, with its defaults and a few changed values, the font
   and stripe tokens already mapped to `FileListFont` and `StripeDetailsRows`,
   and its mail-only tokens left out. The profile imports with no warnings;
   options it doesn't have keep Plasma Opus's defaults. Mail-only tokens added
   back are skipped with one warning each, and a file in Plasma Impresario's own
   format is refused.
2. **Unknown, missing and invalid tokens:**
   `ThemeProfilesTest::missingEntriesUseDefaultsAndUnknownOnesWarn` and
   `rejectsInvalidProfiles` cover unknown tokens (skipped with a warning),
   missing ones (defaults) and invalid values (the profile is refused).
3. **Opus to Impresario:** comparing the two apps' choice values, only
   `TabShape` differs: Plasma Opus has `Accent`, its default, and Plasma
   Impresario refuses the whole profile on a value it doesn't know. A default
   Plasma Opus export therefore can't be imported into Plasma Impresario.
   Choose another tab shape before exporting a profile to share. A mail client
   that adopts this contract should accept `Accent`, or fall back to its default
   for unknown choice values with a warning instead of refusing the profile.

To repeat the check, export a profile from each app with its defaults and
import it into the other.

### Validation and safety constraints

From current implementation and Opus parity requirements:

- Maximum profile file size: **512 KiB**.
- Maximum saved profiles in Opus: **100**.
- Unknown tokens: skipped with warnings.
- Invalid token values: import rejected for safety.
- Missing tokens: filled with defaults.
- Profile names: trimmed, non-empty, <= 100 chars, no control characters.
- Stylesheet payload: validated before acceptance.
- Color, range and choice values: strictly validated per token type.
- Unavailable scheme/font references should be reported but preserved for retry.

Stylesheet safety constraints (Opus-aligned baseline):

- maximum stylesheet size: **64 KiB**,
- maximum rules: **2000**,
- block `@`-rules (e.g. `@import`),
- block `qproperty-`,
- allow `url()` only for Qt resources (`:/` or `qrc:/`),
- reject unbalanced comments, quotes, braces and parentheses.

## Fallback behavior

1. Invalid or missing profile → keep existing app appearance.
2. Unknown token in profile → ignore that token only.
3. Missing token in profile → use token default.
4. High-contrast mode + suspension enabled → auto-disable effects and custom
   style elements that hurt readability.
5. Missing scheme/accent/font source → fall back to active Plasma palette/fonts
   while preserving saved references for retry.

## Governance (shared between apps)

1. Treat this document as a **versioned contract**.
2. Additive token changes should preserve backward compatibility.
3. Breaking token changes require:
   - profile `version` bump,
   - migration plan in both repos,
   - explicit fallback behavior.
4. Keep token names stable; prefer new tokens over semantic drift.
5. Validate with import/export round-trip tests in both apps.
6. Keep shared-core and app-specific tokens clearly separated.

## Adoption checklist

For both Plasma Impresario and Plasma Opus:

- [ ] Use the same token vocabulary and value ranges for shared-core tokens.
- [ ] Keep interop mapping tests passing.
- [ ] Keep defaults Plasma-aligned.
- [ ] Enforce validation/sanitization on import.
- [ ] Preserve graceful fallback for unknown future tokens.
- [ ] Document app-specific tokens as non-shared.
- [ ] Verify stylesheet safety constraints in both apps.
- [ ] Verify alias mappings (`MessageListFont`/`FileListFont`,
      `StripeRows`/`StripeDetailsRows`).
- [ ] Keep profile exchange explicit (import/export or documented shared
      location), without writing the other app's private config.
- [ ] Verify workspace/activity interactions preserve explicit, reversible
      appearance application.
- [ ] Keep settings IA aligned: category column + subcategory column + scoped
      content tabs.
- [ ] Support settings category label modes including icon + title on the right
      of the icon.
- [ ] Keep toolbar customization parity for items and widgets, with reversible
      behavior.
- [ ] Provide context menus on major interactive surfaces with stable,
      context-appropriate option groups.
- [ ] Keep shared five-region layout + sliding/floating pane model behavior
      aligned where scope overlaps.
- [ ] Preserve user customizations by default and limit resets to explicit,
      scoped actions.
- [ ] Keep menu/toolbar/context-menu action availability synchronized with
      active pane, selection and location.
- [ ] Verify keyboard + screen-reader access for customization and context
      actions in both apps.

## Recommended next step

The Plasma Impresario copy, at
`docs/integrations/plasma-opus-design-system.md` in its archived repository,
can't be updated; it still describes this copy as unmerged. Treat this file as
the current contract, and record revisions here by date. When a mail client
adopts the contract, start from the gap in [Verification](#verification) and add
cross-repo tests for profile round-trip, alias mapping and fallback behavior.
