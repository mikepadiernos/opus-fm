# Core benchmarks

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Development guide](https://img.shields.io/badge/guide-development-3daee9?style=flat-square)](README.md)
[![M32.06 Performance](https://img.shields.io/badge/M32.06-Performance%20and%20startup-8957e5?style=flat-square)](../refinements/05-performance.md)
[![Issue #480](https://img.shields.io/badge/issue-%23480-6e7781?style=flat-square&logo=github)](https://github.com/mikepadiernos/plasma-opus/issues/480)

`tests/corebenchmark.cpp` times core code that runs once per item, such as
per search result or per listed name, on fixed generated inputs. It found
that ranking search results was the only such path slow enough to notice,
and it measures the Rust prototype against the C++ query parser for the
[Rust evaluation](rust-prototype.md#m32-hotspot-evaluation).

> [!NOTE]
> The benchmarks have no time limits. Under `ctest` they check their results
> and take about 2 s, and they pass on any machine; compare timings only
> between runs under the same conditions.

## Contents

- [Running the benchmarks](#running-the-benchmarks)
- [What is measured](#what-is-measured)
- [Results](#results)
- [Ranking search results faster](#ranking-search-results-faster)
- [Limits](#limits)

## Running the benchmarks

Build a Release tree with tests, and with `-DOPUSFM_RUST_PROTOTYPE=ON` to add
the Rust parser, then run the binary directly:

```bash
tools/dev-container/run.sh sh -c 'cmake -S . -B build-container/bench-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DOPUSFM_RUST_PROTOTYPE=ON && cmake --build build-container/bench-release --target corebenchmark'
tools/dev-container/run.sh build-container/bench-release/bin/corebenchmark -minimumvalue 300
```

QtTest repeats each benchmark until it has run for at least `-minimumvalue`
milliseconds, then reports the time per iteration. Pass a benchmark's name,
such as `rankResults`, to run only that one. To compare two versions of the
code, build both binaries and alternate their runs, so that load on the host
affects both alike.

## What is measured

| Benchmark        | Input                                                                                                                             | Where it runs                                          |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------ |
| `rankResults`    | 5000 result paths, the most a live or indexed search returns, ranked for a term found in many names, one in none, and three terms | The GUI thread, once a search with ranking on finishes |
| `parseQuery`     | Parsing an advanced query and writing its normalized form, with and without a `type:` term                                        | Starting a search and checking the query               |
| `parseQueryRust` | The same queries through the Rust prototype's `OpusSearchQuery::check()`; only with `OPUSFM_RUST_PROTOTYPE`                       | Tests only                                             |
| `filterNames`    | 5000 file names against a text filter and three globs                                                                             | Filtering a folder listing                             |
| `foldText`       | Folding 5000 names and matching a term, as the settings and toolbar searches do                                                   | Searching Preferences and the toolbar reference        |

The names mix words, separators, camel case, numbers, accented letters and
several extensions, and are generated the same way on every run.

## Results

Release build in the headless dev container (Fedora 44, GCC 16.2, Qt 6.11,
4 aarch64 CPUs in a Colima VM on macOS), on 2 December 2026, with
`-minimumvalue 300`; medians of two runs after ranking was optimized:

| Benchmark                   | Time per iteration |
| --------------------------- | -----------------: |
| `rankResults`, substring    |             3.7 ms |
| `rankResults`, no substring |             4.4 ms |
| `rankResults`, three terms  |             5.0 ms |
| `parseQuery`, C++           |           35–37 µs |
| `parseQueryRust`, Rust      |         1.3–1.4 µs |
| `filterNames`, text         |            0.35 ms |
| `filterNames`, globs        |            0.92 ms |
| `foldText`                  |             1.1 ms |

Every path except ranking takes about 1 ms or less for 5000 items. Parsing
runs once per search, so the Rust parser's 35 µs saving isn't noticeable.

## Ranking search results faster

Ranking took 22–72 ms for 5000 results, on the GUI thread, which blocked
the window for that long whenever a search with ranking on finished. For
every name and term,
`SearchRanking::score()` folded the term and the name again, built a
`QFileInfo` to find the base names, and compiled a regular expression to
split the name into words for spelling matches.

`SearchRanking::rank()` now folds each term once, prepares each name once for
all terms, finds the base names from the name itself, and splits the words
with one shared expression only when a spelling match is tried. Scores and
order are unchanged: the old and new `score()` agreed on 221,184 generated
name and term pairs, and the ranking tests check base names against
`QFileInfo`.

Alternating old and new binaries three times:

| Terms        |  Before |  After | Speed-up |
| ------------ | ------: | -----: | -------: |
| Substring    | 22.3 ms | 3.6 ms |     6.2× |
| No substring | 26.6 ms | 4.2 ms |     6.3× |
| Three terms  | 71.2 ms | 5.2 ms |    13.7× |

## Limits

- Timings come from one loaded host; they show relative differences, not
  what any machine will see.
- The inputs are generated names, not real folders; file system access isn't
  part of any benchmark.
- Searching, listing and Preferences do more than these functions, so their
  times show what this code costs, not how long those actions take; see
  [startup and settings profiling](performance.md) for those.
