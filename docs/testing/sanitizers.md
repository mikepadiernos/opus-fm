# Sanitizer runs

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Testing records](README.md)](README.md)
[![M32.07 Testing](../refinements/06-testing.md)](../refinements/06-testing.md)
[![Issue #678](https://img.shields.io/badge/issue-%23678-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/678)

Plasma Opus provides opt-in AddressSanitizer and UndefinedBehaviorSanitizer
builds, plus a separate ThreadSanitizer build. Ordinary debug and release
builds remain unsanitized.

## CMake options

| Option | Instrumentation |
| --- | --- |
| `OPUSFM_ASAN_UBSAN=ON` | AddressSanitizer and UndefinedBehaviorSanitizer |
| `OPUSFM_THREAD_SANITIZER=ON` | ThreadSanitizer |

The options require GCC or Clang and cannot be enabled together.

## Focused runner

Use the development container for reproducible packages:

```bash
tools/dev-container/run.sh tools/testing/sanitizers.sh address build-asan
tools/dev-container/run.sh tools/testing/sanitizers.sh address build-asan -R archiv
tools/dev-container/run.sh tools/testing/sanitizers.sh thread build-tsan
```

The runner configures a separate build directory, builds it and invokes
`ctest` headlessly. Extra arguments are passed to `ctest`.

## Scope

Start sanitizer runs with archive, terminal, settings restore, tag library,
KIO operation, remote and concurrent test groups. Add candidates only when
the test is isolated and no external process or real credential is involved.

AddressSanitizer and UndefinedBehaviorSanitizer can be run where GCC or
Clang and the container runtime support both runtimes. ThreadSanitizer is
evaluated separately because it is incompatible with the address/undefined
combination and can require reduced concurrency.

MemorySanitizer and Hardware-Assisted AddressSanitizer remain unsupported
for this Qt/KDE build until their compiler and runtime requirements are
available.

## Residual limitations

- No sanitizer result is passed as a machine-independent ordinary test.
- On 2026-12-14, a trivial host executable ran with ASan/UBSan and another
  with ThreadSanitizer. These probes do not verify a Plasma Opus sanitizer
  build or any project test; the documented dev-container image was absent.
- Sanitizer findings need a reproducible test and a rerun after the fix.
- Leak detection and ThreadSanitizer support remain toolchain-dependent.

---

[Testing records](README.md) · [M32.07 testing plan](../refinements/06-testing.md)
