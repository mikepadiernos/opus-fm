# Static analysis and dependency review

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #475](https://img.shields.io/badge/issue-%23475-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/475)

This record collects the static-analysis and dependency-check evidence for
M32.07. Static analysis produces leads, not proof of correctness or security,
and is only one input to the trust-boundary and privacy reviews.

## Static analysis

The open clang-tidy, Clazy and Cppcheck run is recorded in
[M32.01 static analysis](../acceptance/analysis.md). It ran on 2026-11-30 with
the GCC build and Clang-based analysis tools in the dev container.

| Analyzer   | Unique findings after triage | Reproducing result                              |
| ---------- | ---------------------------: | ----------------------------------------------- |
| clang-tidy |                          173 | 77 false positives and 96 accepted or deferred  |
| Clazy      |                          288 | 3 false positives and 285 accepted or deferred  |
| Cppcheck   |                          103 | Mostly false positives and no reproduced defect |

Clazy fixed 10 findings during M32. The remaining findings did not point to a
defect reproduced by a test. The [security review](security.md) handled
trust-boundary findings separately.

On 2026-12-14, a host compiler warned about dangling references in the color
contrast calculation and its test helper. AddressSanitizer reproduced both as
stack-use-after-scope; the color scheme suite passed after the fix. See the
[sanitizer run record](sanitizers.md#residual-limitations).

### Closeout run on 2026-12-15

The verified Fedora 44 image used GCC 16.2.1, Qt 6.11.3 and Frameworks 6.33.0.
Its completed integrated build and 289-entry test run preceded analysis with
clang-tidy 22.1.8, Clazy 1.17 and Cppcheck 2.22.0.

| Analyzer                     | Raw diagnostics | Unique diagnostics | Result                                                 |
| ---------------------------- | --------------: | -----------------: | ------------------------------------------------------ |
| clang-tidy                   |             311 |                203 | Completed without source compiler errors               |
| Clazy, initial plus recovery |             560 |                525 | One unsupported translation unit                       |
| Cppcheck                     |             125 |                125 | Completed; two generated-moc preprocessing limitations |

Unique diagnostics are distinct file, line, column and check ID, not reproduced
defects. Correctness-focused triage found no additional high-confidence
application defect. Guarded optional access, Qt iterator/ownership patterns,
immediately used reference returns and range-for temporary lifetimes explain the
inspected high-risk warnings. The `fstat(-1)` path handles failure. Aggregate
members are initialized at their use sites. Cppcheck's keyboard-page
temporary-lifetime reports are modeling false positives; its two generated-moc
`#error` reports do not describe a failed C++ build.

Clazy asserted in `clang::StringLiteral::getString()` while processing
`src/core/foldercolors.cpp`, after reporting 202 of 338 source files started.
Disabling the suspected `qstring-arg` check did not resolve the assertion, so no
particular check is established as its cause. The remaining 136 sources
completed separately with unchanged `level1` checks; the interrupted translation
unit remains an explicit unsupported case. Recovery has 136 explicit PASS
records and no compiler or tool errors. The initial sequential progress accounts
for the preceding 201 sources, but has no per-file PASS markers. No
high-confidence application defect was established in the combined report. A
child-event cast in folder-size tracking remains a bounded review lead: local
failure tests exercise tracking, but remote-worker construction timing was not
established.

The analysis driver had hidden the failed invocation with an unconditional
success fallback.
[#899](https://github.com/mikepadiernos/plasma-opus/issues/899) adds
failing-then-passing isolated runner tests and explicit failure/report messages.
Ordinary findings remain nonfatal; engine failures no longer mean a completed
run. Reports still require inspection.

## PVS-Studio evaluation

The
[Linux C++ analyzer](https://pvs-studio.com/en/pvs-studio-quickstart-cpplinux-macos/)
can use CMake's `compile_commands.json`, but was not on the host's PATH and was
not run. Its
[open-source license](https://pvs-studio.com/en/order/open-source-license/) is
renewable annually and has eligibility and attribution conditions, including a
README notice and acknowledgments in commits and pull requests that fix its
findings. It excludes commercial and organization-developed projects, mirrors
and forks. Confirm eligibility and accept those terms before requesting a
license or adding an opt-in CI job.

## Dependency review

The container is based on Fedora 44 packages. A dependency inventory is
available through the system package database, CMake package lookups and the
build container definition. No maintained software bill of materials was added
to ordinary builds.

The initial inventory did not run a dependency-advisory check. Its limitations
include:

- PVS-Studio was not run.
- Third-party package advisories are not queried by the build or test suite.
- Qt, KDE Frameworks and system libraries remain outside this project's manual
  source review.
- Generated, test and Rust code are not fully covered by the static-analysis
  run.

An initial 2026-12-15 query listed five Fedora advisories affecting seven
installed packages: `libzstd`, `zstd`, `curl`, `libcurl`, `rpm-sequoia`,
`libmodulemd` and `tpm2-tss`. The verified replacement image applies the
security updates. Repeating `dnf updateinfo list --security --available` in that
actual image reported no available security advisories. This is the image used
for the passing integrated build, tests and analyzer run; it does not update a
desktop's system packages or cover every dependency.

The image also backports the pinned upstream KArchive byte-parser correction for
the exact affected Fedora package. Its deterministic upstream regression and 100
consecutive application archive-suite runs passed. See
[#892](https://github.com/mikepadiernos/plasma-opus/issues/892) and the
[unpatched-library caveat](../CAVEATS.md#karchive-7z-header-bytes).

## Security review

The [trust-boundary review](security.md) covers crafted file names, archives,
links, external commands, terminals, imported settings and remote responses. It
found and fixed code-level findings and records residual risks separately from
this static-analysis pass.

No untrusted executable or archive was run while the review was performed.

## Reproducing

The containerized static-analysis run is:

```bash
tools/dev-container/run.sh tools/analysis/run.sh all build-container
```

Reports are written to `build-container/analysis/` and remain evidence of tool
configuration and findings, not passing security assertions. The driver stops on
invocation failure. With the documented Clazy engine limitation, run Cppcheck
separately rather than treating an interrupted `all` run as complete.

## Residual work

- Re-run static analysis after analyzer or Qt/KDE dependency upgrades.
- Review deferred cleanups in `docs/acceptance/analysis.md`.
- Confirm PVS-Studio eligibility and licensing before installing or running it.
- Recheck package advisories when refreshing the image; no advisory query proves
  every dependency safe.
- Reproduce the Clazy string-literal assertion with a compatible upstream
  toolchain and rerun the unsupported translation unit.

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
