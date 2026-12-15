# M32.01 Static analysis

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Acceptance index](https://img.shields.io/badge/acceptance-index-3daee9?style=flat-square)](README.md)
[![Development guide](https://img.shields.io/badge/development-guide-1f6feb?style=flat-square)](../development/README.md)
[![Issue #811](https://img.shields.io/badge/issue-%23811-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/811)
![M32.01 Static analysis](https://img.shields.io/badge/M32.01-Static%20analysis-8957e5?style=flat-square)

**Goal:** run open static analyzers over Plasma Opus, classify their
findings with the C++ Core Guidelines and the project's KDE/Qt conventions,
fix what is worth fixing and report every analyzer limitation
([#811][issue-811]).

> [!CAUTION]
> Static analysis finds leads, not proof. A clean report does not show that
> the code is correct or secure, and these tools miss whole classes of
> defects, such as logic errors, races across event-loop callbacks and misuse
> of KIO or D-Bus contracts. The security review and sanitizer runs stay with
> [#475][issue-475] in M32.07.

## Contents

- [Running the analyzers](#running-the-analyzers)
- [Configuration](#configuration)
- [Results](#results)
- [Triage](#triage)
- [Limitations](#limitations)

## Running the analyzers

The dev container provides all three analyzers. Configure the build with
compilation database export enabled, because the script reads
`compile_commands.json`. The configure command also enables export for an
existing build:

```bash
tools/dev-container/run.sh cmake -S . -B build-container -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
tools/dev-container/run.sh tools/analysis/run.sh all build-container
tools/dev-container/run.sh tools/analysis/run.sh clazy build-container   # one analyzer
```

`tools/analysis/run.sh [clang-tidy|clazy|cppcheck|all] [build-dir]` builds the
target first so generated headers exist, analyzes the files under `src/` only,
writes one report per analyzer to `<build-dir>/analysis/` and prints the number
of findings per check. Analyzer findings are for review and do not gate the
build. Missing prerequisites, such as the compilation database, still cause an
error.

| Analyzer   | Version in the dev container | Report                    |
| ---------- | ---------------------------- | ------------------------- |
| clang-tidy | 22.1.8                       | `analysis/clang-tidy.txt` |
| Clazy      | 1.17                         | `analysis/clazy.txt`      |
| Cppcheck   | 2.22.0                       | `analysis/cppcheck.txt`   |

The analyzers come from Fedora 44 packages installed by
`tools/dev-container/Containerfile`. The run recorded here is from
2026-11-30 on `feature/M32-refinements`.

## Configuration

| Analyzer   | Configuration                                                                                                                                                                    |
| ---------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| clang-tidy | `.clang-tidy`: `bugprone-*`, `clang-analyzer-*`, `cppcoreguidelines-*` and `performance-*`, plus `modernize-use-nullptr` and `modernize-use-override`; headers under `src/` only |
| Clazy      | `level1` checks, headers under `src/` only, the build directory ignored                                                                                                          |
| Cppcheck   | `--library=qt`, `--enable=warning,performance,portability`, files under `src/` only                                                                                              |

`.clang-tidy` disables the checks that conflict with Qt and KDE conventions
and explains each group in a comment:

| Disabled                                                                                           | Why                                                                                                    |
| -------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `cppcoreguidelines-owning-memory`                                                                  | Qt parent ownership: `new QWidget(parent)` is the idiom and the parent deletes it                      |
| `cppcoreguidelines-pro-type-*`, `-pro-bounds-*`                                                    | `qobject_cast`, `static_cast` downcasts in model code, varargs in `i18n()`, and pointer use in Qt APIs |
| `-narrowing-conversions` (both families)                                                           | Qt uses signed `int` and `qsizetype` sizes throughout                                                  |
| `-avoid-magic-numbers`, `-init-variables`, `-macro-usage`, `-special-member-functions` and similar | Style that clang-format and review already cover, or that `Q_OBJECT` and `Q_DISABLE_COPY` handle       |
| `bugprone-easily-swappable-parameters`, `-branch-clone`                                            | High volume, low signal in UI code                                                                     |
| `clang-analyzer-cplusplus.NewDeleteLeaks`, `clang-analyzer-optin.*`                                | Reports every parented `new` as a leak; opt-in checks are noisy for Qt                                 |

## Results

Counts are unique findings; headers included from several files are counted
once. "Before" is the first run; "after" is the run following the fixes in
this milestone.

| Analyzer   | Before | After | Fixed | Remaining: false positive | Remaining: accepted or deferred |
| ---------- | -----: | ----: | ----: | ------------------------: | ------------------------------: |
| clang-tidy |    173 |   173 |     0 |                        77 |                              96 |
| Clazy      |    296 |   288 |    10 |                         3 |                             285 |
| Cppcheck   |    103 |   103 |     0 |                       103 |                               0 |

> [!NOTE]
> Clazy runs in parallel, and a few warnings move between runs as line
> numbers shift; the after-run also reports one more `range-loop-detach` and
> one more `non-pod-global-static` than the first. No finding in the
> remaining set points to a defect that a test reproduces.

### Fixed

| Finding                                                        | Where                                                                                     | Change                                           |
| -------------------------------------------------------------- | ----------------------------------------------------------------------------------------- | ------------------------------------------------ |
| Deprecated `KKeySequenceRecorder::setModifierlessAllowed`      | `src/app/keyboardmapdialog.cpp`                                                           | `setPatterns(Key \| ModifierAndKey)`             |
| `detaching-temporary`: `first()` or `last()` on a temporary    | `src/app/mainwindow.cpp` (2), `src/app/pane.cpp`                                          | `constFirst()` and `constLast()`                 |
| `use-static-qregularexpression`: regex compiled on every call  | `src/app/settingswidgets.cpp`, `src/core/apppackages.cpp` (2), `src/core/keyboardmap.cpp` | Function-local `static const QRegularExpression` |
| Deprecated comparison of different enum types in a conditional | `src/app/foldersyncdialog.cpp`                                                            | Convert each branch to `int`                     |
| `missing-field-initializers`                                   | `src/app/foldersyncdialog.cpp`                                                            | Initialize every field of the profile            |

## Triage

Classification:

- **False positive:** the analyzer is wrong for this code; the reason is
  given.
- **Accepted:** the code follows a Qt or KDE convention that conflicts with
  the check, and changing it would not improve correctness.
- **Deferred:** a valid, low-risk cleanup, left to the M32.07 static analysis
  and security review ([#475][issue-475]) rather than mixed into acceptance
  work.

### clang-tidy

| Check                                                   | Count | Guideline | Classification | Reason                                                                                                                                               |
| ------------------------------------------------------- | ----: | --------- | -------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| `bugprone-implicit-widening-of-multiplication-result`   |    48 | ES.103    | False positive | Every site multiplies constants, such as `64 * 1024` or `40 * 1000 * 1000`, or a count bounded by an earlier return; none can overflow `int`         |
| `performance-no-automatic-move`                         |    34 | F.48      | Accepted       | `const` locals of implicitly shared Qt types; returning one copies a pointer and increments a reference count                                        |
| `performance-implicit-conversion-in-loop`               |    32 | ES.71     | Accepted       | `const QJsonValue &` over a `QJsonArray`, whose iterator yields `QJsonValueConstRef`; the documented Qt 6 idiom                                      |
| `bugprone-unchecked-optional-access`                    |    20 | ES.65     | False positive | Each access follows a validity check the analyzer cannot see across calls, such as `workspaceLayoutAvailable()` or an earlier `url.isEmpty()` return |
| `performance-unnecessary-value-param`                   |    14 | F.16      | Accepted       | Mostly `KSharedConfig::Ptr`, which KDE APIs take by value; the rest are implicitly shared                                                            |
| `performance-unnecessary-copy-initialization`           |    11 | Per.4     | Deferred       | Copies of small structs, `QVariantMap` and `KFileItem`; harmless but avoidable                                                                       |
| `bugprone-return-const-ref-from-parameter`              |     8 | F.43      | False positive | `QDBusArgument` `operator>>` overloads, whose signature Qt D-Bus requires                                                                            |
| `bugprone-derived-method-shadowing-base-method`         |     2 | C.128     | Deferred       | `FilterBar::close` and `ScreenCombo::screen` shadow `QWidget` methods; rename when touching them                                                     |
| `cppcoreguidelines-misleading-capture-default-by-value` |     2 | F.54      | Deferred       | `[=]` lambdas that also use `this` in `integrationsettingspages.cpp`; list the captures                                                              |
| `clang-analyzer-unix.StdCLibraryFunctions`              |     1 | —         | False positive | `fstat(-1)` in `foldersync.cpp` fails and the function returns `false`, which is the intended result                                                 |
| `bugprone-switch-missing-default-case`                  |     1 | ES.79     | Deferred       | `favoritesmodel.cpp` switches on an `int` role; the fall-through return is correct, but a `default` makes it explicit                                |

### Clazy

| Check                                                        | Count | Classification | Reason                                                                                                                                        |
| ------------------------------------------------------------ | ----: | -------------- | --------------------------------------------------------------------------------------------------------------------------------------------- |
| `range-loop-detach`                                          |   205 | Deferred       | Range-for over non-const Qt containers. Most are locals with one owner, so nothing detaches; wrap shared ones in `std::as_const` when touched |
| `non-pod-global-static`                                      |    65 | Accepted       | `QString` and `QStringList` constants in anonymous namespaces; their start-up cost is negligible against the [workloads](workloads.md)        |
| `overloaded-signal`                                          |     3 | Deferred       | `finished` in `FileEncryptionDialog` and `NextcloudPhotosDialog` overloads `QDialog::finished(int)`; rename to avoid connecting the wrong one |
| `container-anti-pattern`                                     |     3 | Deferred       | Temporary containers in `cloudsync.cpp` and `metadataeditor.cpp`                                                                              |
| `-Woverloaded-virtual`                                       |     2 | Deferred       | `FolderView::redirected` and `RemoteProfilesDialog::open` hide base virtuals                                                                  |
| `strict-iterators`                                           |     2 | Deferred       | Mixed `iterator` and `const_iterator` comparisons                                                                                             |
| `fully-qualified-moc-types`                                  |     2 | Deferred       | Matters for D-Bus and QML type lookup; no current failure                                                                                     |
| `use-static-qregularexpression`                              |     1 | False positive | `libraryarchive.cpp` builds the pattern from arguments, once per call                                                                         |
| `range-loop-reference`                                       |     1 | False positive | `cloudactivity.cpp` copies each profile on purpose because the loop changes the copy                                                          |
| `child-event-qobject-cast`                                   |     1 | False positive | `MainWindow::childEvent` casts only on `ChildPolished`, when the child is fully constructed                                                   |
| `qstring-arg`, `no-module-include`, `connect-not-normalized` |     3 | Deferred       | Style: multi-argument `arg()`, include `QtConcurrent` headers individually, normalize one `Q_ARG` type name in `terminalpanel.cpp`            |

### Cppcheck

| Check                                                | Count | Classification | Reason                                                                                                                 |
| ---------------------------------------------------- | ----: | -------------- | ---------------------------------------------------------------------------------------------------------------------- |
| `returnByReference`                                  |    70 | False positive | Getters return implicitly shared Qt values; Cppcheck's Qt model does not know they are cheap to copy                   |
| `uninitMemberVarNoCtor`                              |    24 | False positive | Aggregates are always brace-initialized or use default member initializers                                             |
| `danglingTempReference`, `danglingTemporaryLifetime` |     4 | False positive | `keyboardsettingspages.cpp:541-548` binds a member of a temporary in a range-for, which lifetime extension keeps alive |
| `invalidFunctionArg`                                 |     1 | False positive | In `runnermatches.cpp`, a match at index 0 has already returned through `startsWith`, so `at - 1` is never -1          |
| `nullPointerRedundantCheck`                          |     1 | False positive | `batchconversiondialog.cpp` checks the `QPointer` only after the modal `exec()`, when the job may be gone              |
| `ignoredReturnValue`                                 |     1 | False positive | `nextcloudorganize.cpp` calls `toULongLong(&numeric)` only for its `numeric` result                                    |
| `useInitializationList`                              |     1 | False positive | `foldertree.cpp` sets the title from a helper after the base class is constructed; no measurable cost                  |
| `preprocessorErrorDirective`                         |     1 | False positive | Generated `filechooserportal.moc`, outside the analyzed sources                                                        |

## Limitations

- **Compiler mismatch:** the project builds with GCC, and clang-tidy and
  Clazy parse the same compile commands with Clang. GCC-only flags are
  silenced with `-Wno-unknown-warning-option`; code that compiles only with
  GCC extensions would be missed or misparsed. This run had no parse errors.
- **Scope:** only the C++ files under `src/` are analyzed. Tests, generated
  code (`moc`, `ui_*.h`, KConfig) and Rust code are excluded, as are system
  headers, so misuse that only shows inside Qt or KDE Frameworks is not seen.
- **Clazy level:** only `level1` runs. `level2` and the manual checks report
  more Qt idioms but with more noise; they were not evaluated.
- **Cppcheck's Qt model:** `--library=qt` covers common macros but not
  implicit sharing or KDE types, which explains most of its false positives.
  `--enable=style` was left off to keep the signal useful.
- **No whole-program analysis:** each analyzer reasons one translation unit
  at a time, so contracts across signals, slots, D-Bus calls and KIO jobs are
  invisible to it.
- **Configuration choices:** disabled checks hide their findings by design.
  The reasons are in `.clang-tidy`; review them if conventions change.
- **PVS-Studio:** not evaluated. It is proprietary and needs a licence key;
  free licences for open-source projects are granted on request, and none
  was available for this environment, so its host support on the arm64 dev
  container was not checked either. Re-evaluate under [#475][issue-475] if a
  licence becomes available.
- **Not proof of security:** see the caution at the top of this document.

---

[Acceptance index](README.md) ·
[M32.01 Review and acceptance](../refinements/00-review-and-acceptance.md)

[issue-475]: https://github.com/mikepadiernos/plasma-opus/issues/475
[issue-811]: https://github.com/mikepadiernos/plasma-opus/issues/811
