# Sanitizer runs

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #678](https://img.shields.io/badge/issue-%23678-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/678)

Plasma Opus provides opt-in AddressSanitizer and UndefinedBehaviorSanitizer
builds, plus a separate ThreadSanitizer build. Ordinary debug and release builds
remain unsanitized.

## CMake options

| Option                       | Instrumentation                                 |
| ---------------------------- | ----------------------------------------------- |
| `OPUSFM_ASAN_UBSAN=ON`       | AddressSanitizer and UndefinedBehaviorSanitizer |
| `OPUSFM_THREAD_SANITIZER=ON` | ThreadSanitizer                                 |

The options require GCC or Clang and cannot be enabled together.

## Focused runner

Use the development container for reproducible packages:

```bash
tools/dev-container/run.sh tools/testing/sanitizers.sh address build-asan
tools/dev-container/run.sh tools/testing/sanitizers.sh address build-asan -R archiv
tools/dev-container/run.sh tools/testing/sanitizers.sh thread build-tsan
```

The runner configures a separate build directory, builds it and invokes `ctest`
headlessly. Extra arguments are passed to `ctest`.

## Scope

Start sanitizer runs with archive, terminal, settings restore, tag library, KIO
operation, remote and concurrent test groups. Add candidates only when the test
is isolated and no external process or real credential is involved.

AddressSanitizer and UndefinedBehaviorSanitizer can be run where GCC or Clang
and the container runtime support both runtimes. ThreadSanitizer is evaluated
separately because it is incompatible with the address/undefined combination and
can require reduced concurrency.

MemorySanitizer and Hardware-Assisted AddressSanitizer remain unsupported for
this Qt/KDE build until their compiler and runtime requirements are available.

## Focused verification on 2026-12-15

The existing isolated host ASan/UBSan build passed the application icon,
archive, session, tag library, terminal provider, workspace catalog and color
scheme suites with `ASAN_OPTIONS=detect_leaks=1`. All nine CTest entries,
including setup and cleanup fixtures, passed in 8.07 seconds without sanitizer
reports.

The run supplied a temporary home, configuration, data, cache, state and short
runtime directory before starting its private D-Bus session. It used system Qt
libraries and plugins explicitly. This verifies the seven instrumented
application suites, not instrumented dependencies or the complete application
under sanitizers. The full Fedora suite is a separate ordinary build; see the
[CI record](ci.md#current-status).

## Residual limitations

- No sanitizer result is passed as a machine-independent ordinary test.
- On 2026-12-14, an isolated host ASan/UBSan build passed the application icon,
  archive, tag library, terminal provider and color scheme suites. The build
  used mixed Homebrew and system library search paths, and tests ran with system
  Qt libraries and plugins, isolated homes and private D-Bus. The documented
  dev-container image was absent.
- AddressSanitizer found stack-use-after-scope in the color contrast calculation
  and its test helper. The affected color scheme suite passed after retaining
  the luminance values instead of references to temporaries.
- A separate host ThreadSanitizer build ran `statusreadertest` on 2026-12-14.
  All QtTest cases passed, but CTest failed because ThreadSanitizer reported
  four data races and three thread leaks. The summaries point into the
  uninstrumented system Qt Core and Qt Test libraries; application stack frames
  also appear in thread creation and task execution. A second build using system
  Qt headers and libraries produced the same seven summaries. The application
  icon suite also passed its QtTest cases but failed under ThreadSanitizer with
  12 reports, including the same Qt Test race and QThread leak summaries. The
  uninstrumented libraries prevent attributing or dismissing the reports.
- On 2026-12-15, standalone probes compiled the existing status-reader and
  application icon test sources with GCC ThreadSanitizer in an isolated Fedora
  44 guest. Both passed without ThreadSanitizer reports using instrumented Qt
  6.11.3 Core and Test libraries. The status-reader probe compiled its
  implementation directly rather than linking the full project core library. Qt
  GUI and KDE libraries remained uninstrumented, and the probes did not run the
  project's original CMake targets; these results do not resolve the earlier
  reports. The Qt Core build used Fedora's signed private-ABI patch, matching
  private symbol versioning and disabled reduced relocations; Qt plugins came
  from the Fedora installation.
- In the same guest, the original project ThreadSanitizer status-reader target
  passed with instrumented Qt Core and Test. All ten icon-test cases passed, but
  CTest failed on a repeated lock-order-inversion report in `libdbus-1.so.3`
  from Fedora `dbus-libs-1.16.6-1.fc44`. A single-threaded C probe using a
  shared D-Bus connection and `dbus_shutdown()` reproduced the same report under
  a private D-Bus session without Qt or Plasma Opus. The guest's `~/qt-tsan/`
  contains the probe source, test scripts and logs, including both
  lock-acquisition stacks. The matching Fedora source takes the bus lock while
  constructing a connection, and the disconnect path takes the bus lock while
  holding the connection lock. This isolates the report but does not establish
  whether those paths can overlap on the same connection. The cached
  `dbus_bus_get()` path takes an atomic reference under the bus lock rather than
  acquiring the connection lock. Qt DBus, Qt GUI, KDE and libdbus remained
  uninstrumented. Investigate shared-connection reuse and upstream disposition
  without suppressing the finding, and run the remaining project suites before
  treating the checks as passed.
- Sanitizer findings need a reproducible test and a rerun after the fix.
- Leak detection and ThreadSanitizer support remain toolchain-dependent.

---

[Testing records](README.md) ·
[M32.07 testing plan](../refinements/06-testing.md)
