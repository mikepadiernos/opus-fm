# Continuous integration

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #679](https://img.shields.io/badge/issue-%23679-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/opus-fm/issues/679)

This record describes the `lint` and `build` jobs that run on every pull request
and protected-branch push, and evaluates which further checks could join them.
It separates ordinary checks from sanitizer and Plasma-session checks. See
[Current status](#current-status) for what runs today.

## Candidate jobs

Configure and build, the QtTest suites and C++ formatting now run in the CI
workflow, the build in a Release tree; the sanitizer and stability jobs and the
advisory cppcheck job are described under Current status; the other candidates
remain manual.

| Job                 | Command                                                                                                    | Environment                                                |
| ------------------- | ---------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------- |
| Configure and build | `cmake -S . -B build-ci -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON` and `cmake --build build-ci` | Headless Linux with Qt and KDE Frameworks                  |
| QtTest suites       | `QT_QPA_PLATFORM=offscreen ctest --test-dir build-ci --output-on-failure -j4`                              | Headless Linux                                             |
| C++ formatting      | See the non-rewriting check below                                                                          | Linux with the documented container's clang-format version |
| Static analysis     | `tools/analysis/run.sh all build-container`                                                                | Dev container with clang-tidy, Clazy and Cppcheck          |
| Coverage            | `tools/testing/coverage.sh build-ci/coverage`                                                              | GCC or Clang with gcov/gcovr                               |
| ASan/UBSan          | `tools/testing/sanitizers.sh address build-asan -j4`                                                       | Separate Linux build and runner                            |
| ThreadSanitizer     | `tools/testing/sanitizers.sh thread build-tsan -j4`                                                        | Separate Linux build; concurrency only                     |

The formatting candidate checks tracked source and test files without rewriting
them:

```bash
git ls-files -z -- 'src/*.cpp' 'src/*.h' 'tests/*.cpp' 'tests/*.h' |
  xargs -0 -r clang-format --dry-run --Werror
```

On 2026-12-14 this passed on the host with clang-format 23.1.7. The same
non-rewriting check passed on 2026-12-15 in the isolated Fedora development
image with clang-format 22.1.8.

## Recommended separation

- Keep ordinary build and test jobs on every pull request.
- Keep formatting as a non-rewriting check.
- Keep sanitizer jobs separate and schedule or trigger them narrowly, because
  ThreadSanitizer cannot be combined with AddressSanitizer and the builds are
  slower.
- Keep static analysis advisory on first, because findings are leads and do not
  prove correctness or security.
- Set a disposable home and XDG directories for the job and its private D-Bus
  session, not only for individual test processes.
- Do not add a Plasma-session job until a reliable virtual or physical Plasma
  runner is available.
- Do not enable coverage or sanitizer options in release builds.

## Current status

`.github/workflows/ci.yml`
([#1030](https://github.com/mikepadiernos/opus-fm/issues/1030),
[#1095](https://github.com/mikepadiernos/opus-fm/issues/1095)) runs on pull
requests and pushes to `develop`, `review` and `main`, on a weekly schedule, and
on demand. `lint` and `build` run in parallel and are the required checks.
`static-analysis` is advisory. `sanitizers` and `stability` run only on the
schedule and on demand, and they have not yet run on GitHub.

| Job               | When it runs                   | What it runs                                                                                                                                                                                                                                                                                                                                                                                                       |
| ----------------- | ------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `lint`            | Every run; required            | `pre-commit run --all-files --show-diff-on-failure` with the hooks pinned in `.pre-commit-config.yaml`: whitespace, end-of-file, merge-conflict, YAML and JSON checks; clang-format 22.1.8, the dev image's version, on C++ sources; shfmt; ruff and ruff format; and codespell. It then runs `desktop-file-validate` on every `.desktop` file and `appstreamcli validate --no-net` on every `.metainfo.xml` file. |
| `build`           | Every run; required            | Builds the development image from `tools/dev-container/Containerfile`, so it uses the documented Fedora 44 toolchain rather than host packages. In that image it builds a Release tree with tests (thin archives, ccache kept between runs) and runs `ctest -j4` offscreen in a private D-Bus session and runtime directory                                                                                        |
| `static-analysis` | Every run; advisory            | `cppcheck --enable=warning,style,performance --inline-suppr --std=c++20` over `src`, with findings written to the job summary. Findings do not fail the job unless the repository variable `REQUIRE_CPPCHECK_CLEAN` is `true`.                                                                                                                                                                                     |
| `sanitizers`      | Scheduled and manual runs only | `tools/testing/sanitizers.sh` with `address,undefined` and `thread`, each as a matrix job in the development image inside a private D-Bus session. The project script keeps its own sanitizer flags, so `OPUSFM_ASAN_UBSAN` and `OPUSFM_THREAD_SANITIZER` apply.                                                                                                                                                   |
| `stability`       | Scheduled and manual runs only | Release build, then `ctest --repeat until-fail:5 --schedule-random -j1` to find load-sensitive and order-dependent failures.                                                                                                                                                                                                                                                                                       |

The hooks that rewrite files fail the job when they change anything, so `lint`
is a non-rewriting check in CI. Release rather than Debug keeps the test
binaries within the runner's disk space. Coverage, Markdown linting and
Plasma-session checks are not part of it. Markdown linting stays out until the
existing findings, mostly line length and inline HTML, are cleaned up.

When the dev image's clang-format changes, update the `mirrors-clang-format`
revision in `.pre-commit-config.yaml` to the same version, so `lint` and
`cmake --build build --target clang-format` keep formatting C++ identically.

`lint` and `build` are the required checks: branch protection on `develop`,
`review` and `main`
([#1091](https://github.com/mikepadiernos/opus-fm/issues/1091)) blocks a pull
request from merging until `lint` and `build` pass. See
[Branches and commits](../development/README.md#branches-and-commits) for the
other protection rules.

On 2026-12-19, the first runs on the workflow's branch and on unchanged `main`
took 30 and 33 minutes: 4 to 7 minutes building the images, 20 to 22 minutes
compiling without a warm compiler cache and under 4 minutes testing. Formatting
and the build passed, and 291 of 292 CTest entries passed in about 216 seconds.
`opusfm-mainwindowtest` failed with the same two cases in both runs,
`keyboardHintsLabelAndActivateTargets` and
`narrowWindowsOverflowToolbarActions`. The cause was a dock layout saved by an
earlier test, not the image; resetting the saved window state between tests
fixed it ([#1053](https://github.com/mikepadiernos/opus-fm/issues/1053),
[report](../BUGS.md#mainwindowtest-cases-fail-in-the-ci-image)). Later the same
day, the `main` run after the lint job merged passed `lint` and `build`, with
all 295 CTest entries passing in 241 seconds and the `build` job taking 12
minutes with a warm compiler cache.

On 2026-12-15, the integrated Fedora run passed all 289 CTest entries in 484.64
seconds, using offscreen Qt, a short private runtime directory and a private
D-Bus session. This includes the six originally reported failures and the
keyboard-context regression. The updated image backports the upstream KArchive
byte-parser correction; the unchanged archive suite also passed 100 consecutive
runs. See the [development guide](../development/README.md) and
[desktop-library caveat](../CAVEATS.md#karchive-7z-header-bytes).

The guest retains `~/opus-m32-integrated-build.log`,
`~/opus-m32-integrated-ctest.log` and `~/opus-m32-archive-fixed-repeat.log`.
These results do not replace the separate Plasma-session and sanitizer
observations.

Sanitizer and analysis reports must remain explicit about unavailable runners.

The analysis runner now propagates failed invocations and identifies their
reports ([#899](https://github.com/mikepadiernos/opus-fm/issues/899)). Its new
regression passed separately in the verified Fedora container: three CTest
entries including setup and cleanup, in 0.27 seconds. The integrated 289-entry
run preceded this runner-only change; the current registration contains 290
entries. All 994 tracked source, test and tool files were hash-compared with the
guest snapshot.

The coverage runner still reports test failures without returning their status.
Do not use it as a passing gate until failures are propagated or checked
separately. Analyzer engine errors and unsupported files also remain explicit in
the [analysis record](analysis.md).

## Residual risks

- GitHub-hosted package versions may drift from the documented container.
- KWin, Plasma, KGlobalAccel, portals and real remote services cannot be
  exercised on a headless runner.
- QtTest and headless timing can vary under concurrent load.
- Static-analysis and sanitizer jobs need retained logs or artifacts.

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
