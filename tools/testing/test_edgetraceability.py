#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for the edge-case traceability check.

They use small synthetic docs, so they run without the real ones. ctest runs
them as opusfm-edge-traceability-tool.
"""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import edgetraceability

EDGE = """# Edge cases

## Coverage summary

| Issue | Scenario | Automated | Manual check |
| ----- | -------- | --------- | ------------ |
| [#1][issue-1] | [First](#browsing) | ![Partial][partial] | [Later][todo-later] |

Feature scenarios:

| Issue | Scenario | Tests |
| ----- | -------- | ----- |
| [#2][issue-2] | [Second](#browsing) | [`secondtest`](../tests/secondtest.cpp) |

## Browsing

- **First** · [#1][issue-1]
  - **Coverage:** [First tests](../tests/firsttest.cpp); see
    [the caveat](CAVEATS.md#a-limit).
- **Second** · [#2][issue-2]
  - **Coverage:** [Second tests](../tests/secondtest.cpp).

[issue-1]: https://example.com/1
[issue-2]: https://example.com/2
[partial]: https://example.com/partial
[todo-later]: TODO.md#later-checks
"""
CAVEATS = "# Caveats\n\n## A limit\n\nSee [the scenario](EDGE.md#browsing).\n"
TODO = "# Pending tasks\n\n## Later checks\n"


class EdgeTraceabilityTest(unittest.TestCase):
    def docs(self, edge=EDGE, caveats=CAVEATS, todo=TODO):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        docs = root / "docs"
        tests = root / "tests"
        docs.mkdir()
        tests.mkdir()
        (docs / "EDGE.md").write_text(edge, encoding="utf-8")
        (docs / "CAVEATS.md").write_text(caveats, encoding="utf-8")
        (docs / "TODO.md").write_text(todo, encoding="utf-8")
        for name in ("firsttest.cpp", "secondtest.cpp"):
            (tests / name).write_text("", encoding="utf-8")
        return docs

    def problems(self, **docs):
        return edgetraceability.check(self.docs(**docs))[0]

    def test_consistent_docs_pass(self):
        self.assertEqual(self.problems(), [])

    def test_scenario_without_a_row(self):
        edge = EDGE.replace("| [#2][issue-2] | [Second](#browsing) | [`secondtest`](../tests/secondtest.cpp) |\n", "")
        self.assertTrue(any("#2 (Second) is in neither" in p for p in self.problems(edge=edge)))

    def test_row_without_a_scenario(self):
        edge = EDGE.replace("- **First** · [#1][issue-1]", "- **Renamed** · [#3][issue-1]")
        problems = self.problems(edge=edge)
        self.assertTrue(any("Summary row #1 (First) has no scenario" in p for p in problems))

    def test_feature_tests_must_match_the_scenario(self):
        edge = EDGE.replace("[Second tests](../tests/secondtest.cpp)", "[First tests](../tests/firsttest.cpp)")
        self.assertTrue(any("regenerate it" in p for p in self.problems(edge=edge)))

    def test_missing_caveat_section(self):
        self.assertTrue(any("CAVEATS.md#a-limit names no section" in p for p in self.problems(caveats="# Caveats\n")))

    def test_missing_todo_section(self):
        self.assertTrue(any("TODO.md#later-checks names no section" in p for p in self.problems(todo="# Pending tasks\n")))

    def test_missing_test_file(self):
        edge = EDGE.replace("../tests/firsttest.cpp", "../tests/gonetest.cpp")
        self.assertTrue(any("gonetest.cpp names a missing file" in p for p in self.problems(edge=edge)))

    def test_undefined_reference(self):
        edge = EDGE.replace("[partial]: https://example.com/partial\n", "")
        self.assertTrue(any("[partial] is not defined" in p for p in self.problems(edge=edge)))

    def test_caveat_links_a_missing_scenario_section(self):
        caveats = CAVEATS.replace("EDGE.md#browsing", "EDGE.md#gone")
        self.assertTrue(any("links EDGE.md#gone" in p for p in self.problems(caveats=caveats)))

    def test_feature_table_is_generated_from_the_scenarios(self):
        docs = self.docs()
        _, rows, bullets = edgetraceability.check(docs)
        table = edgetraceability.feature_table(bullets, {r[0] for r in rows})
        self.assertIn("| [#2][issue-2] | [Second](#browsing) | [`secondtest`](../tests/secondtest.cpp) |", table)
        self.assertNotIn("#1", table)

    def test_headings_become_github_anchors(self):
        self.assertEqual(edgetraceability.slug("Rename, duplicates and synchronization"), "rename-duplicates-and-synchronization")
        self.assertEqual(edgetraceability.slug("Next item after removal on Plasma (#843)"), "next-item-after-removal-on-plasma-843")
        self.assertEqual(edgetraceability.slug("`KCommandBar` and **help**"), "kcommandbar-and-help")


if __name__ == "__main__":
    unittest.main()
