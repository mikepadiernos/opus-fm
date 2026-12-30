#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check that the edge-case map in docs/EDGE.md stays traceable.

Each scenario in docs/EDGE.md links an [edge] issue, a coverage summary row,
the tests that cover it and the caveats and pending tasks that record what
tests can't reach. This checks that:

- every scenario has a summary row with the same issue, and every row a
  scenario, in a section that exists;
- every link from docs/EDGE.md to a section of EDGE.md, CAVEATS.md or TODO.md
  names a heading that exists, and every linked test or source file exists;
- every [issue-N] and [todo-…] reference used is defined;
- every link from CAVEATS.md and TODO.md to a section of EDGE.md resolves.

--report prints the map: scenario, issue, status, tests and manual check.

  tools/testing/edgetraceability.py
  tools/testing/edgetraceability.py --report
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs"


def slug(heading):
    """GitHub's anchor for a Markdown heading."""
    text = re.sub(r"`|\*\*|\[([^\]]*)\]\([^)]*\)", r"\1", heading).strip().lower()
    text = re.sub(r"[^\w\- ]", "", text)
    return text.replace(" ", "-")


def anchors(path):
    """The anchors a Markdown file defines: its headings and explicit ids."""
    found = set()
    counts = {}
    in_code = False
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("```"):
            in_code = not in_code
        if in_code:
            continue
        match = re.match(r"^#{1,6}\s+(.*?)\s*#*$", line)
        if match:
            base = slug(match.group(1))
            count = counts.get(base, 0)
            counts[base] = count + 1
            found.add(base if count == 0 else f"{base}-{count}")
        found.update(re.findall(r'<a\s+(?:id|name)="([^"]+)"', line))
    return found


def links(text):
    """Inline link targets and reference labels used in text."""
    inline = re.findall(r"\]\(([^)\s]+)\)", text)
    references = re.findall(r"\]\[([^\]]+)\]", text)
    return inline, references


def definitions(text):
    return dict(re.findall(r"^\[([^\]]+)\]:\s*(\S+)", text, re.MULTILINE))


def summary_rows(text):
    """(issue, scenario, section anchor, status, manual) for each coverage summary row."""
    section = text.split("## Coverage summary", 1)[1].split("\n## ", 1)[0]
    rows = []
    for line in section.splitlines():
        match = re.match(r"^\|\s*\[#(\d+)\]\[issue-\1\]\s*\|\s*\[([^\]]+)\]\(#([^)]+)\)\s*\|\s*(.*?)\s*\|\s*(.*?)\s*\|$", line)
        if match:
            status = re.sub(r"!\[([^\]]+)\]\[[^\]]+\]", r"\1", match.group(4))
            rows.append((int(match.group(1)), match.group(2), match.group(3), status, match.group(5)))
    return rows


def feature_rows(text):
    """(issue, scenario, section anchor, tests) for each row of the feature scenario table."""
    section = text.split("## Coverage summary", 1)[1].split("\n## ", 1)[0]
    rows = []
    for line in section.splitlines():
        match = re.match(r"^\|\s*\[#(\d+)\]\[issue-\1\]\s*\|\s*\[([^\]]+)\]\(#([^)]+)\)\s*\|\s*([^|]*?)\s*\|$", line)
        if match:
            tests = re.findall(r"\]\(\.\./tests/([^)#]+)\)", match.group(4))
            rows.append((int(match.group(1)), match.group(2), match.group(3), tests))
    return rows


def feature_table(bullets, summarized):
    """The feature scenario table, generated from the scenarios."""
    lines = ["| Issue | Scenario | Tests |", "| ----- | -------- | ----- |"]
    for issue, name, section, tests in bullets:
        if issue in summarized:
            continue
        listed = ", ".join(f"[`{Path(t).stem}`](../tests/{t})" for t in dict.fromkeys(tests)) or "See the scenario"
        lines.append(f"| [#{issue}][issue-{issue}] | [{name}](#{section}) | {listed} |")
    return "\n".join(lines)


def scenarios(text):
    """(issue, scenario, section anchor, tests) for each scenario bullet in the workflow sections."""
    found = []
    section = None
    current = None
    for line in text.splitlines():
        heading = re.match(r"^## (.*)", line)
        if heading:
            section = slug(heading.group(1))
            continue
        bullet = re.match(r"^- \*\*(.+?)\*\* · \[#(\d+)\]\[issue-\2\]", line)
        if bullet:
            current = [int(bullet.group(2)), bullet.group(1), section, []]
            found.append(current)
            continue
        if current and line.startswith("  "):
            current[3] += re.findall(r"\]\(\.\./tests/([^)#]+)\)", line)
        elif not line.strip():
            continue
        else:
            current = None
    return [tuple(s) for s in found]


def check(docs=DOCS):
    edge_path = docs / "EDGE.md"
    edge = edge_path.read_text(encoding="utf-8")
    problems = []
    targets = {
        "EDGE.md": anchors(edge_path),
        "CAVEATS.md": anchors(docs / "CAVEATS.md"),
        "TODO.md": anchors(docs / "TODO.md"),
    }

    rows = summary_rows(edge)
    features = feature_rows(edge)
    bullets = scenarios(edge)
    if not rows or not bullets:
        problems.append("No coverage summary rows or scenarios were found; has the format changed?")
    row_issues = {r[0]: r for r in rows}
    feature_issues = {r[0]: r for r in features}
    bullet_issues = {b[0]: b for b in bullets}
    for issue, name, section, _, _ in rows:
        if issue not in bullet_issues:
            problems.append(f"Summary row #{issue} ({name}) has no scenario.")
        else:
            if bullet_issues[issue][1] != name:
                problems.append(f"#{issue}: the summary says '{name}', the scenario '{bullet_issues[issue][1]}'.")
            if bullet_issues[issue][2] != section:
                problems.append(f"#{issue}: the summary links #{section}, the scenario is in #{bullet_issues[issue][2]}.")
        if section not in targets["EDGE.md"]:
            problems.append(f"#{issue}: the summary links a missing section #{section}.")
    for issue, name, section, tests in features:
        if issue not in bullet_issues:
            problems.append(f"Feature scenario row #{issue} ({name}) has no scenario.")
            continue
        _, bullet_name, bullet_section, bullet_tests = bullet_issues[issue]
        if (name, section) != (bullet_name, bullet_section):
            problems.append(f"#{issue}: the feature table says '{name}' in #{section}, the scenario '{bullet_name}' in #{bullet_section}.")
        if list(dict.fromkeys(tests)) != list(dict.fromkeys(bullet_tests)):
            problems.append(f"#{issue}: the feature table's tests differ from the scenario's; regenerate it with --feature-table.")
    for issue, name, _, _ in bullets:
        if issue not in row_issues and issue not in feature_issues:
            problems.append(f"Scenario #{issue} ({name}) is in neither the coverage summary nor the feature scenario table.")
        if issue in row_issues and issue in feature_issues:
            problems.append(f"Scenario #{issue} ({name}) is in both tables.")

    defined = definitions(edge)
    inline, references = links(edge)
    for label in sorted(set(references)):
        if label not in defined:
            problems.append(f"Reference [{label}] is not defined.")
    for target in inline + list(defined.values()):
        if target.startswith(("http://", "https://", "mailto:")):
            continue
        path, _, anchor = target.partition("#")
        if not path:
            if anchor not in targets["EDGE.md"]:
                problems.append(f"Link #{anchor} names no section of EDGE.md.")
            continue
        resolved = (docs / path).resolve()
        if not resolved.exists():
            problems.append(f"Link {target} names a missing file.")
            continue
        if anchor and resolved.name in targets and resolved.parent == docs.resolve() and anchor not in targets[resolved.name]:
            problems.append(f"Link {target} names no section of {resolved.name}.")

    for other in ("CAVEATS.md", "TODO.md"):
        text = (docs / other).read_text(encoding="utf-8")
        for anchor in re.findall(r"\(EDGE\.md#([^)]+)\)", text) + re.findall(r"^\[[^\]]+\]:\s*EDGE\.md#(\S+)", text, re.MULTILINE):
            if anchor not in targets["EDGE.md"]:
                problems.append(f"{other} links EDGE.md#{anchor}, which doesn't exist.")
    return problems, rows, bullets


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--report", action="store_true", help="print the scenario map as a Markdown table")
    parser.add_argument("--feature-table", action="store_true", help="print the feature scenario table for docs/EDGE.md")
    args = parser.parse_args()
    problems, rows, bullets = check()
    if args.feature_table:
        print(feature_table(bullets, {r[0] for r in rows}))
        return 0
    if args.report:
        tests = {b[0]: b[3] for b in bullets}
        print("| Issue | Scenario | Status | Tests | Manual check |")
        print("| ----- | -------- | ------ | ----- | ------------ |")
        for issue, name, _, status, manual in rows:
            listed = ", ".join(f"`{t}`" for t in dict.fromkeys(tests.get(issue, []))) or "See the scenario"
            print(f"| #{issue} | {name} | {status} | {listed} | {manual} |")
    for problem in problems:
        print(f"edgetraceability: {problem}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
