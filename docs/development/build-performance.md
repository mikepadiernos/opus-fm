# Build performance

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Development guide](https://img.shields.io/badge/guide-development-3daee9?style=flat-square)](README.md)
[![M32.06 Performance](https://img.shields.io/badge/M32.06-Performance%20and%20startup-8957e5?style=flat-square)](../refinements/05-performance.md)
[![Issue #677](https://img.shields.io/badge/issue-%23677-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/677)

How long Plasma Opus takes to build from scratch and after a change, where
that time goes, and the opt-in settings that make development builds faster.
The [M32.06 performance plan](../refinements/05-performance.md) asked for
these measurements without changing build correctness or the existing CMake
workflow.

> [!TIP]
> For a faster Debug tree, add these options to the usual configure command.
> They need CMake 3.29+ and the [mold](https://github.com/rui314/mold) linker,
> which the dev container provides:
>
> ```bash
> cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
>     -DCMAKE_LINKER_TYPE=MOLD -DOPUSFM_SPLIT_DEBUG_INFO=ON -DOPUSFM_THIN_ARCHIVES=ON
> ```
>
> In the dev container they made a clean build 47% faster and a build after
> changing one source file about 72% faster.

## Contents

- [Options](#options)
- [Benchmark script](#benchmark-script)
- [Baseline](#baseline)
- [Bottlenecks](#bottlenecks)
- [Options evaluated](#options-evaluated)
- [Recommendations](#recommendations)
- [Limits](#limits)

## Options

All are off by default, so release builds, packages and the documented
commands behave as before.

| Option                         | Effect                                                                                                                              |
| ------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------- |
| `-DCMAKE_LINKER_TYPE=MOLD`     | CMake's own setting (CMake 3.29+); links with mold instead of the system linker. The dev container provides mold                    |
| `-DOPUSFM_SPLIT_DEBUG_INFO=ON` | Compiles with `-gsplit-dwarf` on GCC and Clang, so most debug information stays in `.dwo` files beside the objects and isn't linked |
| `-DOPUSFM_THIN_ARCHIVES=ON`    | Makes the internal static libraries thin archives, which list their objects instead of copying them                                 |

Split debug information and thin archives refer to files in the build tree,
so they suit development trees only. The internal static libraries are never
installed, and the installed executables are unchanged except for where
their debug information lives.

## Benchmark script

`tools/benchmark/build.py` configures and builds a tree of its own and
records each scenario as one line of JSON:

| Scenario | What it measures                                                                |
| -------- | ------------------------------------------------------------------------------- |
| `clean`  | Deletes the tree, then times configuring and a full build                       |
| `noop`   | A build with nothing to do                                                      |
| `touch`  | A build after updating the timestamp of each `--touch` file, one file at a time |

Each record holds the wall time, the number of build steps, and the time
Ninja spent compiling, archiving, linking and on other steps, such as moc
and translations, summed over all jobs. Clean builds also record their
slowest steps. ccache is disabled unless `--ccache` is given, and the script
refuses to delete the source tree or a folder that isn't a CMake build tree.

```bash
tools/dev-container/run.sh python3 tools/benchmark/build.py \
    --build-dir build-container/bench-debug --label debug --jobs 4 \
    --cmake-arg CMAKE_BUILD_TYPE=Debug \
    --touch src/app/settingsdialog.cpp --touch src/core/taglibrary.cpp \
    --touch src/app/settingsdialog.h \
    --output build-container/build-times.jsonl
python3 tools/benchmark/build.py --summarize build-container/build-times.jsonl --markdown
```

Add `--cmake-arg NAME=VALUE` for each option to compare, `--runs N` to repeat
the no-op and touch scenarios, and `--scenarios` to choose among them. Keep
benchmark trees under `build-container/`, which Git ignores; a Debug tree
with tests takes about 21–26 GiB.

## Baseline

Measured on 2 December 2026 in the headless dev container (Fedora 44,
GCC 16.2, GNU ld 2.46, CMake 4.3, Ninja 1.13) in a Colima VM with 4 aarch64
CPUs on macOS. Each was a Debug build with tests, all 1474 steps, at `-j4`
without ccache.

| Scenario                           |  Median | Runs | Steps |
| ---------------------------------- | ------: | ---: | ----: |
| Configure                          |   5.6 s |    1 |     - |
| Clean build                        | 769.7 s |    1 |  1474 |
| No-op build                        |   0.3 s |    1 |     2 |
| Touch `src/app/settingsdialog.cpp` | 190.2 s |    2 |   108 |
| Touch `src/core/taglibrary.cpp`    | 188.8 s |    2 |   279 |
| Touch `src/app/settingsdialog.h`   | 229.7 s |    2 |   164 |

A Release build of only the application took 7 s to configure and 233 s to
build, and 4–6 s after touching one source file in `src/app/`, 3 s of it
updating `libopusfm_app.a`. The two no-op steps are KI18n's translation
targets, which always run.

## Bottlenecks

**Linking dominates every incremental build.** Each test executable links the
internal static libraries, so changing one library source file relinks the
application and every test that uses that library. After touching
`src/app/settingsdialog.cpp`, linking took 734 job-seconds and compiling 6;
after `src/core/taglibrary.cpp`, linking took 698 and compiling 2. A Debug
test executable is about 220 MB, most of it debug information, which GNU ld
copies on every link.

A clean build spent its job-seconds like this:

| Kind                              | Job-seconds | Steps |
| --------------------------------- | ----------: | ----: |
| Compiling                         |        1840 |   898 |
| Linking                           |         896 |   277 |
| moc, uic, translations and others |         279 |   294 |
| Archiving                         |          31 |     5 |

The slowest single steps were archiving `libopusfm_app.a` (22.9 s; 423 MB in
Debug), generating the application's moc files (17.8 s), compiling
`mainwindow.cpp` (12.5 s) and linking each test (about 12 s).

The shared ccache volume was full at its 5 GiB default, with 2166 cleanups
and a 34% hit rate, so entries were being evicted that later builds could
have reused.

## Options evaluated

Each configuration is a Debug build with tests at `-j4`, measured with the
same three files touched:

| Configuration       |   Clean | Touch `.cpp` in app | Touch `.cpp` in core | Touch header | Runs |
| ------------------- | ------: | ------------------: | -------------------: | -----------: | ---: |
| GNU ld (baseline)   | 769.7 s |             190.2 s |              188.8 s |      229.7 s |    2 |
| GNU ld, thin, split | 692.7 s |             156.2 s |              203.6 s |      284.0 s |    1 |
| mold, thin          | 468.3 s |              77.2 s |               83.2 s |      114.0 s |    2 |
| mold, thin, split   | 411.5 s |              52.1 s |               54.1 s |       87.1 s |    2 |

- **mold** cut link time by about 60%: after touching
  `src/app/settingsdialog.cpp`, from 734 to about 270 job-seconds. Repeated
  runs agreed within 6%.
- **Split debug information** cut link time by a further 40% with mold,
  to about 170 job-seconds; with all three options the tree took 21 GiB
  rather than 26. With GNU ld it
  made no reliable difference: an identical rerun took 563 s clean and 157,
  182 and 207 s for the touches, which is within this host's noise. GCC 16
  still writes `.debug_gnu_pubnames` and `.debug_gnu_pubtypes` into each
  object, about 125 MB of each linked test, and `-gno-pubnames` doesn't
  remove them, so test executables shrink only from about 226 to 181 MB.
- **Thin archives** cut updating `libopusfm_app.a` from about 10 s to under
  2 s, and the archive from 423 MB to 9 MB.
- **A larger ccache:** `tools/dev-container/run.sh` now sets
  `CCACHE_MAXSIZE` to 20G unless it's already set. ccache doesn't speed up
  the first build, and the benchmarks above ran without it.

With all three options, the full suite passed in the faster tree. Clang,
lld, precompiled headers and unity builds weren't measured.

## Recommendations

- **Development trees:** configure with mold, split debug information and
  thin archives, as in the tip above. Use a fresh tree, or delete
  `CMakeCache.txt`, when switching the linker.
- **While iterating:** build only the targets you're testing, such as
  `cmake --build build --target opus-file-manager settingsdialogtest`, and
  build everything before running the full suite. Every library change still
  relinks all tests that use it; see
  [Test relinking](../CAVEATS.md#test-relinking).
- **Release builds and packages:** keep the defaults. Release builds have
  no debug information to split, the options weren't measured there, and
  split debug information complicates debug packages.
- **Disk space:** a Debug tree with tests takes about 21–26 GiB, so keep
  few of them, and delete benchmark trees after measuring.

## Limits

- The measurements come from one loaded host with 4 virtual CPUs, mostly
  with one or two runs per scenario. An identical configuration measured
  twice differed by 130 s clean, so compare configurations only with gains
  much larger than that, and repeat them on the host you care about.
- The dev container has no debugger, so debugging with split debug
  information wasn't verified. GDB reads `.dwo` files from the build tree;
  moving or copying the tree breaks that, and it breaks thin archives too.
- `CMAKE_LINKER_TYPE` needs CMake 3.29, above the project's 3.25 minimum;
  older CMake ignores it. mold must be installed on the host or come from
  the dev container.
- Plasma hosts, Clang and other machines weren't measured.
