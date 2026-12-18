# Status legend

The [project board](https://github.com/users/mikepadiernos/projects/3) is the
source of truth for issue status. These badge names and colors follow the shared
project documentation legend.

| Badge                       | Meaning                                       |
| --------------------------- | --------------------------------------------- |
| ![Backlog][backlog]         | Work is recorded and has not started.         |
| ![Defined][defined]         | Defined, but not yet in development.          |
| ![Development][development] | Work is in progress.                          |
| ![Review][review]           | Work is in the board's review stage.          |
| ![Completed][completed]     | Complete; not necessarily merged into `main`. |
| ![Merged][merged]           | Merged into `main`; not necessarily released. |

> [!IMPORTANT] A board status does not establish verification or release
> availability. Record blocked or unverified work separately.

Copy the relevant badge and its reference definition into each Markdown file
that uses it; definitions do not carry across files. These definitions can also
be used as image URLs directly:

```markdown
[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[review]: https://img.shields.io/badge/Review-2f81f7
[completed]: https://img.shields.io/badge/Completed-2da44e
[merged]: https://img.shields.io/badge/Merged-8250df
```

The badge text identifies the status even when images are unavailable. Other
badges can identify categories or evidence but do not imply a board status.

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[review]: https://img.shields.io/badge/Review-2f81f7
[completed]: https://img.shields.io/badge/Completed-2da44e
[merged]: https://img.shields.io/badge/Merged-8250df
