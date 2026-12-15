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

## Dependency review

The container is based on Fedora 44 packages. A dependency inventory is
available through the system package database, CMake package lookups and
the build container definition. No maintained software bill of materials
was added to ordinary builds.

The initial inventory did not run a dependency-advisory check. Its limitations
include:

- A license-compatible PVS-Studio package was not available, and no licence
  key was present.
- Third-party package advisories are not queried by the build or test suite.
- Qt, KDE Frameworks and system libraries remain outside this project's
  manual source review.
- Generated, test and Rust code are not fully covered by the static-analysis
  run.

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
- Obtain PVS-Studio licensing only if a maintained open-source license and
  host support are available.
- Add dependency-advisory reporting separately from ordinary tests.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
