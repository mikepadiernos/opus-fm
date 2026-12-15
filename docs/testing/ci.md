# CI evaluation

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #679](https://img.shields.io/badge/issue-%23679-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/679)

This record evaluates the tests, formatting and static analysis that could
run in CI and separates ordinary checks from sanitizer and Plasma-session
checks.

## Candidate jobs

| Job | Command | Environment |
| --- | --- | --- |
| Configure and build | `cmake -S . -B build-ci -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON` and `cmake --build build-ci` | Headless Linux with Qt and KDE Frameworks |
| QtTest suites | `QT_QPA_PLATFORM=offscreen ctest --test-dir build-ci --output-on-failure -j4` | Headless Linux |
| C++ formatting | See the non-rewriting check below | Linux with the documented container's clang-format version |
| Static analysis | `tools/analysis/run.sh all build-container` | Dev container with clang-tidy, Clazy and Cppcheck |
| Coverage | `tools/testing/coverage.sh build-ci/coverage` | GCC or Clang with gcov/gcovr |
| ASan/UBSan | `tools/testing/sanitizers.sh address build-asan -j4` | Separate Linux build and runner |
| ThreadSanitizer | `tools/testing/sanitizers.sh thread build-tsan -j4` | Separate Linux build; concurrency only |

The formatting candidate checks tracked source and test files without
rewriting them:

```bash
git ls-files -z -- 'src/*.cpp' 'src/*.h' 'tests/*.cpp' 'tests/*.h' |
  xargs -0 -r clang-format --dry-run --Werror
```

On 2026-12-14 this passed on the host with clang-format 23.1.7. The
same non-rewriting check passed on 2026-12-15 in the isolated Fedora
development image with clang-format 22.1.8.

## Recommended separation

- Keep ordinary build and test jobs on every pull request.
- Keep formatting as a non-rewriting check.
- Keep sanitizer jobs separate and schedule or trigger them narrowly, because
  ThreadSanitizer cannot be combined with AddressSanitizer and the builds
  are slower.
- Keep static analysis advisory on first, because findings are leads and do
  not prove correctness or security.
- Set a disposable home and XDG directories for the job and its private
  D-Bus session, not only for individual test processes.
- Do not add a Plasma-session job until a reliable virtual or physical Plasma
  runner is available.
- Do not enable coverage or sanitizer options in release builds.

## Current status

The repository has no `.github/workflows/` directory or CI workflow. Adding
one that only uses host packages would not reproduce the documented Fedora
44 Qt/KDE toolchain. The container runner is the known reproducible
environment. An isolated Fedora guest now has both the sibling checkout and
the development image; the application and focused tests have run there.

On 2026-12-15, a full isolated guest run passed 282 of 289 tests. Six
failures reproduced in a fresh session; the encrypted 7z extraction test
passed on rerun. The failures and guest log locations are recorded in the
[M32.07 handoff](../TODO.md#m3207-verification-and-project-board).

The evaluation therefore recommends CI implementation but does not claim that
a CI workflow has run or been merged. Sanitizer and analysis reports must
remain explicit about unavailable runners.

The analysis runner currently ignores analyzer exit codes, and the coverage
runner reports test failures without returning their status. Neither should
be used as a passing gate until failures are propagated or checked
separately.

## Residual risks

- GitHub-hosted package versions may drift from the documented container.
- KWin, Plasma, KGlobalAccel, portals and real remote services cannot be
  exercised on a headless runner.
- QtTest and headless timing can vary under concurrent load.
- Static-analysis and sanitizer jobs need retained logs or artifacts.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
