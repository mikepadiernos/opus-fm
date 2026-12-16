# Testing records

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![M32.07 Testing](https://img.shields.io/badge/M32.07-Functional%20and%20security%20testing-8957e5?style=flat-square)](../refinements/06-testing.md)
[![Roadmap: M32 refinements](https://img.shields.io/badge/roadmap-M32%20refinements-8957e5?style=flat-square)](../ROADMAP.md#m32-refinements)

Records of the completed M32.07 functional and security testing: what was
tested, how to repeat it, what it found and what couldn't be tested. The
[testing plan](../refinements/06-testing.md) sets the scope; the
[acceptance records](../acceptance/README.md) from M32.01 hold the earlier
workflow, integration and analysis reviews these build on.

![M32.07 merged](https://img.shields.io/badge/M32.07-Merged-8957e5?style=flat-square)

> [!IMPORTANT] Testing reduces risk; it doesn't prove that Plasma Opus is secure
> or free of defects. Findings are leads until they're reproduced.

## Records

| Record                                              | Issue                  | What it covers                                                                                                  |
| --------------------------------------------------- | ---------------------- | --------------------------------------------------------------------------------------------------------------- |
| [Feature and test coverage](coverage.md)            | [#470]                 | The inventory of features and entry points, line coverage by area, and gaps                                     |
| [Trust boundaries](security.md)                     | [#473]                 | Hostile names, archives, commands, terminals and imported data; findings fixed and remaining risks              |
| [Privacy and secret handling](privacy.md)           | [#474]                 | Synthetic credential handling, backups, workspace locations and remaining privacy limits                        |
| [Static analysis and dependencies](analysis.md)     | [#475]                 | clang-tidy, Clazy and Cppcheck results, dependency review and residual limits                                   |
| [Sanitizer runs](sanitizers.md)                     | [#678]                 | Opt-in ASan/UBSan and ThreadSanitizer builds and remaining environment limits                                   |
| [CI evaluation](ci.md)                              | [#679]                 | Candidate jobs, separation and unavailable headless/Plasma runners                                              |
| [Functional and desktop walkthroughs](workflows.md) | [#471], [#472], [#491] | First-run and experienced workflows, native keyboard/Orca observations, representative matrix and explicit gaps |

## Running the tests

The [development guide](../development/README.md#build-and-test) explains
building and running the suite. Every test uses temporary folders and
`QStandardPaths` test mode, and under `ctest` each test binary gets its own home
folder, so no test reads or changes your files, trash or settings.

[#470]: https://github.com/mikepadiernos/plasma-opus/issues/470
[#471]: https://github.com/mikepadiernos/plasma-opus/issues/471
[#472]: https://github.com/mikepadiernos/plasma-opus/issues/472
[#491]: https://github.com/mikepadiernos/plasma-opus/issues/491
[#473]: https://github.com/mikepadiernos/plasma-opus/issues/473
[#474]: https://github.com/mikepadiernos/plasma-opus/issues/474
[#475]: https://github.com/mikepadiernos/plasma-opus/issues/475
[#678]: https://github.com/mikepadiernos/plasma-opus/issues/678
[#679]: https://github.com/mikepadiernos/plasma-opus/issues/679
