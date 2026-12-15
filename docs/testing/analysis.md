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
[M32.01 static analysis](../acceptance/analysis.md). It ran on
2026-11-30 with the GCC build and Clang-based analysis tools in the dev
container.

| Analyzer | Unique findings after triage | Reproducing result |
| --- | ---: | --- |
| clang-tidy | 173 | 77 false positives and 96 accepted or deferred |
| Clazy | 288 | 3 false positives and 285 accepted or deferred |
| Cppcheck | 103 | Mostly false positives and no reproduced defect |

Clazy fixed 10 findings during M32. The remaining findings did not point to
a defect reproduced by a test. The [security review](security.md) handled
trust-boundary findings separately.

On 2026-12-14, a host compiler warned about dangling references in the color
contrast calculation and its test helper. AddressSanitizer reproduced both
as stack-use-after-scope; the color scheme suite passed after the fix. See
the [sanitizer run record](sanitizers.md#residual-limitations).

## PVS-Studio evaluation

The [Linux C++ analyzer](https://pvs-studio.com/en/pvs-studio-quickstart-cpplinux-macos/)
can use CMake's `compile_commands.json`, but was not on the host's PATH and
was not run. Its [open-source license](https://pvs-studio.com/en/order/open-source-license/)
is renewable annually and has eligibility and attribution conditions,
including a README notice and acknowledgments in commits and pull requests
that fix its findings. It excludes commercial and organization-developed
projects, mirrors and forks. Confirm eligibility and accept those terms
before requesting a license or adding an opt-in CI job.

## Dependency review

The container is based on Fedora 44 packages. A dependency inventory is
available through the system package database, CMake package lookups and
the build container definition. No maintained software bill of materials
was added to ordinary builds.

The initial inventory did not run a dependency-advisory check. Its limitations
include:

- PVS-Studio was not run.
- Third-party package advisories are not queried by the build or test suite.
- Qt, KDE Frameworks and system libraries remain outside this project's
  manual source review.
- Generated, test and Rust code are not fully covered by the static-analysis
  run.

On 2026-12-15, `dnf updateinfo list --security --available` in the isolated
Fedora 44 development image listed five advisories affecting seven installed
packages. The important advisory `FEDORA-2026-69eed7f7f3` offers
`libzstd` and `zstd` 1.6.0 in place of 1.5.7 and cites CVE-2026-124851.
The moderate advisories cover `curl`, `libcurl`, `rpm-sequoia`,
`libmodulemd` and `tpm2-tss`. These updates were not applied to the image
used for the existing build. Rebuild a separate image with the security
updates, repeat the advisory query, and rerun affected checks before using
it as a replacement. Fedora advisories do not cover every dependency.

## Security review

The [trust-boundary review](security.md) covers crafted file names, archives,
links, external commands, terminals, imported settings and remote responses.
It found and fixed code-level findings and records residual risks separately
from this static-analysis pass.

No untrusted executable or archive was run while the review was performed.

## Reproducing

The containerized static-analysis run is:

```bash
tools/dev-container/run.sh tools/analysis/run.sh all build-container
```

Reports are written to `build-container/analysis/` and remain evidence of
tool configuration and findings, not passing security assertions.

## Residual work

- Re-run static analysis after analyzer or Qt/KDE dependency upgrades.
- Review deferred cleanups in `docs/acceptance/analysis.md`.
- Confirm PVS-Studio eligibility and licensing before installing or running it.
- Address the available Fedora security updates and add repeatable
  dependency-advisory reporting separately from ordinary tests.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
