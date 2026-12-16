# Documentation structure and style

[![Docs index](https://img.shields.io/badge/docs-index-3daee9?style=flat-square)](../README.md)
[![Development guide](https://img.shields.io/badge/development-guide-3daee9?style=flat-square)](README.md)

Use this guide when adding or revising maintained project documentation. Page
structure follows the document's purpose; status, evidence and limitations must
remain easy to distinguish.

## Page structures

Start with a clear title, a compact row of relevant navigation or status badges,
and a short summary. Add a table of contents when a page has enough sections to
benefit from one.

| Document type             | Recommended section order                                                                     |
| ------------------------- | --------------------------------------------------------------------------------------------- |
| User or feature guide     | Overview, requirements, setup or tasks, behavior, safety and limitations, related information |
| Roadmap or plan           | Scope, status, goal, problem, proposal or implementation, acceptance, open questions          |
| Acceptance or test record | Purpose, date and environment, procedure, results, findings, gaps and reproduction            |
| Bug or caveat record      | Status, impact, evidence, current behavior, workaround or recommendation, follow-up           |
| Integration guide         | Status, goals, boundaries, behavior, configuration, dependencies and caveats                  |
| Upstream reference        | Source and review scope, behavior inventory, explicit distinction from Plasma Opus behavior   |

Keep plans, implementation records and current behavior distinct. Date measured
results and retain the environment and commands needed to interpret or repeat
them. A planned item is not implemented evidence; an unchecked edge case is not
a confirmed bug.

## Badge palette

Use the existing flat-square Shields.io palette for quick navigation and
scanning:

| Use                                    | Color  | Hex       |
| -------------------------------------- | ------ | --------- |
| Guides and navigation                  | Blue   | `#3daee9` |
| Roadmaps, milestones and merged status | Purple | `#8957e5` |
| Completed or verified work             | Green  | `#2ea44f` |
| Caveats or partial results             | Amber  | `#bf8700` |
| Issues and neutral metadata            | Gray   | `#6e7781` |

Badge text must name the status or category; color is supplementary, never the
only status signal. Link badges to their destination and avoid repeating a large
badge set within the same page. Do not use decorative emoji.

## Writing and navigation

- Use descriptive headings in a consistent hierarchy and keep prose concise.
- Keep prose wrapped at 80 columns. Use tables for compact comparisons, not long
  paragraphs; split wide tables when they are difficult to scan.
- Use GitHub admonitions for short, important notes, warnings and limitations.
- Prefer relative links within the repository and link to the authoritative
  roadmap, issue or evidence record instead of copying its status.
- Preserve required third-party copyright and license notices.
- Format Markdown with `prettier --prose-wrap always --write <file>` and lint it
  with `npx markdownlint-cli2 <file>`.
