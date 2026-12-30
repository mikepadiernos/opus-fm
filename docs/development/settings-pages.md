# Settings pages

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Development guide](https://img.shields.io/badge/guide-development-3daee9?style=flat-square)](README.md)
[![M32.05 Settings](https://img.shields.io/badge/M32.05-Settings-8957e5?style=flat-square)](../refinements/04-settings.md)
[![Issue #400](https://img.shields.io/badge/issue-%23400-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/400)

These are the conventions every page of Preferences follows, existing or new.
Most are enforced across the whole dialog by a test, so a new page that breaks
one fails the suite rather than waiting for review. The
[M32.05 settings plan](../refinements/04-settings.md) explains why each exists
and how it behaves.

> [!TIP] Build a page from the helpers below and run the dialog-wide tests in
> the last column before review. They open every page, so they also catch
> controls added by later features.

## Contents

- [At a glance](#at-a-glance)
- [Placing a page](#placing-a-page)
- [Controls and labels](#controls-and-labels)
- [Unavailable controls](#unavailable-controls)
- [Validation](#validation)
- [Status and slow reads](#status-and-slow-reads)
- [Help, scope and impact](#help-scope-and-impact)
- [Buttons that act at once](#buttons-that-act-at-once)
- [Search, favourites and filters](#search-favourites-and-filters)
- [Checklist for a new page](#checklist-for-a-new-page)

## At a glance

| Convention          | Helper                                                                      | Enforced by                                                                        |
| ------------------- | --------------------------------------------------------------------------- | ---------------------------------------------------------------------------------- |
| Stable tab keys     | `addTabbedPage()` with `Tab{widget, title, key}`                            | `SettingsFavoritesTest::everyTabHasAStableKey`                                     |
| Labels and text     | `SettingsWidgets::checkBox()`, `comboBox()`, `bound()`                      | `SettingsConsistencyTest`                                                          |
| Accessible names    | `SettingsAccessibility::nameControls()`, called by the dialog               | `SettingsAccessibilityTest::everyControlHasANameAndTakesFocus`                     |
| Unavailable reasons | `SettingsWidgets::explainUnavailable()`                                     | `SettingsValidationUiTest::everyUnavailableFieldSaysWhy`                           |
| Validation          | `addFieldCheck()` in `addSettingsChecks()`, with `SettingsValidation` rules | `SettingsValidationTest`, `SettingsValidationUiTest`                               |
| Slow status         | `StatusReader`                                                              | The page's own test; see [Status and slow reads](#status-and-slow-reads)           |
| Contextual help     | A `SettingsHelp::help()` entry                                              | `SettingsHelpTest`, `SettingsConsistencyTest::controlsGiveContextualHelpFirst`     |
| Scope notes         | A `SettingsScope::sources()` entry                                          | `SettingsScopeUiTest::everyScopedSettingSaysWhatTakesItsPlace`                     |
| Impact notes        | A `SettingsImpact::impacts()` entry                                         | `SettingsImpactTest`, `SettingsConsistencyTest::controlsExplainWhenTheyTakeEffect` |
| Immediate effects   | `SettingsEffect::mark()`                                                    | `SettingsEffectTest::actionButtonsAreClassified`                                   |
| Defaults            | `kcfg_` widgets, read and written by `SettingsWidgetValues`                 | `SettingsDefaultsTest`                                                             |
| Search              | Nothing extra: controls, group titles and notes are indexed                 | `SettingsSearchUiTest`                                                             |
| Small windows       | Word-wrapped notes and forms that wrap                                      | `SettingsLayoutTest::pagesFitTheMinimumSize`                                       |
| Persistence         | `kcfg_` widgets                                                             | `SettingsPersistenceUiTest`, `SettingsDismissalTest`                               |

## Placing a page

- **Where:** Add a page to the group that owns the feature, as a tab of an
  existing `addTabbedPage()` call where one fits. Its title is in title case
  without trailing punctuation.
- **Key:** Give each tab a lowercase, hyphenated key that follows its English
  title, such as `previews`. Keep the key when the title or translation changes:
  favourites and saved last pages refer to it.
- **Files:** Build the page in the `<domain>settingspages.cpp` file of its
  domain rather than growing `settingsdialog.cpp`: `appearancesettingspages.cpp`,
  `workspacesettingspages.cpp`, `yazisettingspages.cpp`,
  `taggingsettingspages.cpp`, `keyboardsettingspages.cpp`, or, for the
  integration groups, `filemanagersettingspages.cpp` and
  `integrationsettingspages.cpp` (KDE Plasma), `applicationsettingspages.cpp`,
  `remotesettingspages.cpp` and `securitysettingspages.cpp`, all in `src/app/`.
  Integration pages share their status groups, buttons and messages through
  `integrationsettingshelpers.h`.

## Controls and labels

- **Binding:** Name a field `kcfg_<Entry>` after its `opusfilemanager.kcfg`
  entry, through `checkBox()`, `comboBox()` or `bound()` for other editors.
  Apply, Cancel, defaults, persistence and dismissal then work without extra
  code.
- **Form labels** end with a colon, and check boxes and radio buttons don't end
  with a full stop.
- **Text** has no leading, trailing or double spaces, writes "file name", and
  uses `…` rather than three dots.
- **Names:** Every control needs an accessible name and Tab focus. A form label
  names its field; `nameControls()` names parts of composite fields and fields
  in nested layouts, and a text field with only a placeholder.
- **Notes:** Explain behaviour in a word-wrapped `QLabel` below the controls it
  describes. Notes are indexed by search, so write them in the terms a user
  would search for.

## Unavailable controls

A control that another option turns off says what turns it back on. Call
`explainUnavailable()` once, after setting the control's own tooltip:

```cpp
explainUnavailable(delay, i18nc("@info:tooltip", "Available when Show shortcut hints while a key sequence waits is on"));
```

- **Wording:** "Available when _label_ is on", "…is _value_" or "…isn't
  _value_", naming the option as it's labelled, without a trailing full stop.
  Shorten a long label to its first clause.
- **Chains:** For a list that needs two options, name the nearer one. The option
  it depends on gives its own reason when it's unavailable.
- **Whole groups:** When a group is disabled, explain the group rather than each
  control in it.
- **Not a setting:** When a control is unavailable for another reason, such as a
  missing tool, say so in the group's status instead.

The reason replaces the tooltip and accessible description while the control is
disabled, and its own text returns when it's enabled again.
`everyUnavailableFieldSaysWhy` toggles every option and fails for a field that
becomes disabled on its own without a reason, and for one that is disabled
without a reason when the dialog opens.

## Validation

- **Checks:** Register a check for a field that can hold a value Plasma Opus
  can't use, in `addSettingsChecks()`, with `addFieldCheck()`. Put the rule in
  `src/core/settingsvalidation.h` when another field could share it, such as
  `folder()` or `fileName()`, and test it in `SettingsValidationTest`.
- **Errors and warnings:** An error blocks Apply and OK; a warning, through
  `SettingsValidation::warning()`, only explains. A disabled field isn't
  checked.
- **Safe fallbacks:** When a value has a safe fallback, such as an empty or
  non-local mount folder, describe the fallback in the group's status rather
  than blocking Apply.

## Status and slow reads

- **Status groups:** Report the state of what a page configures, such as whether
  a tool is installed, in a status label within its group.
- **Slow reads:** Read anything that can be slow, such as a D-Bus property, a
  network folder or a folder scan, through `StatusReader` in
  `src/core/statusreader.h`. It reads off the GUI thread and applies only the
  latest result. Give it a delay when typing starts reads.
- **When:** Read when the group is shown, not when the dialog opens, so pages
  that aren't visited cost nothing.

## Help, scope and impact

- **Help:** Add a `SettingsHelp::help()` entry, beside the name of the code that
  reads the setting, only when the label doesn't say enough. It ends with a full
  stop and has at most two sentences and 160 characters.
- **Scope:** Add a `SettingsScope::sources()` entry for a setting that a
  workspace, folder format, pane or connection can override.
  `SettingsScopeNotes` then adds the note to the control's tooltip.
- **Impact:** Add a `SettingsImpact::impacts()` entry for a setting that applies
  later, such as after a restart or in new windows, or that other applications
  share. Leave out settings that apply at once.

## Buttons that act at once

A button whose text starts with Open, Configure, Manage, Clear, Forget, Install,
Set, Restore Previous or Reset All is marked with `SettingsEffect::mark()` and a
`SettingsEffect::Kind`:

| Kind         | Use                                                                    |
| ------------ | ---------------------------------------------------------------------- |
| `Immediate`  | Changes something at once, such as clearing a cache                    |
| `Manager`    | Opens a dialog whose changes take effect at once                       |
| `External`   | Opens a window that another component owns, such as System Settings    |
| `SavedOnly`  | Uses the saved settings, not changes that aren't applied yet           |
| `AfterClose` | Closes Preferences, asking about pending changes, then opens an editor |

The kind adds a note to the button's tooltip. A button that only edits pending
changes, which wait for Apply, isn't marked.

## Search, favourites and filters

- **Search** indexes page and tab titles, every control with Tab focus, group
  titles and notes, so a page built from the helpers is searchable without extra
  work. A control that is only a sample, without Tab focus, isn't.
- **Favourites** use the tab keys above.
- **Long lists**, such as the shortcut and Yazi key lists or the embedded
  metadata properties, get a `ListFilterField`, which `SettingsListFilterTest`
  covers.

## Checklist for a new page

1. Add the tab with a stable key to the right group.
2. Bind every setting as `kcfg_<Entry>`, with a form label or check box text.
3. Explain each dependent control with `explainUnavailable()`.
4. Register checks for values that can't be used.
5. Read slow status through `StatusReader` when the group is shown.
6. Add help, scope and impact entries where they apply.
7. Mark buttons that act at once with `SettingsEffect::mark()`.
8. Add a row for one of the page's settings to
   `SettingsRepresentativePagesTest`: a check box to `checkRows()`, a checked
   field to `fieldRows()`, or a combo or spin box to `arrowRows()`.
   `everyTopLevelPageHasARow` fails until a new top-level page has one; list a
   page without stored settings in `pagesWithoutRows()` with the reason.
9. Run the settings tests: `ctest -R settings --output-on-failure`.

---

[Development guide](README.md) ·
[M32.05 Settings](../refinements/04-settings.md)
