#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tests for the benchmark scripts' parsing, checks and comparisons.

They use synthetic profiles and Ninja logs, so they run without building or
starting Plasma Opus. ctest runs them as opusfm-benchmark-tools.
"""

import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import build  # noqa: E402
import startup  # noqa: E402


def profile(
    label="before",
    mode="warm",
    times=None,
    settings=False,
    pages=False,
    exit_code=0,
    extra=(),
):
    names = list(startup.REQUIRED_MARKS)
    names.remove("done")
    if settings:
        names += [
            "settings-requested",
            "settings/page:configure",
            "settings/page:folder",
            "settings-ready",
        ]
    if pages:
        names += ["page:configure", "page:folder"]
    names += list(extra) + ["done"]
    times = times or {}
    marks = [
        {"name": name, "ms": times.get(name, 10.0 * index), "rssKiB": 1, "peakKiB": 1}
        for index, name in enumerate(names)
    ]
    return {
        "run": {
            "label": label,
            "mode": mode,
            "build": "release",
            "settings": settings,
            "pages": pages,
            "exit": exit_code,
        },
        "marks": marks,
    }


class StartupCheckTest(unittest.TestCase):
    def test_complete_runs_have_no_problems(self):
        self.assertEqual(startup.problems(profile()), [])
        self.assertEqual(startup.problems(profile(settings=True, pages=True)), [])

    def test_missing_and_timed_out_marks(self):
        line = profile(extra=["panes-timeout"])
        line["marks"] = [
            mark for mark in line["marks"] if mark["name"] != "window-interactive"
        ]
        found = startup.problems(line)
        self.assertIn("no window-interactive mark", found)
        self.assertIn("timed out: panes-timeout", found)

    def test_settings_runs_need_settings_ready(self):
        line = profile(settings=True)
        line["marks"] = [
            mark for mark in line["marks"] if mark["name"] != "settings-ready"
        ]
        self.assertIn("no settings-ready mark", startup.problems(line))

    def test_order_repeats_pages_and_exit(self):
        line = profile(times={"window-shown": 1.0}, extra=["main"], exit_code=1)
        found = startup.problems(line)
        self.assertIn("window-shown is earlier than window-constructed", found)
        self.assertIn("repeated marks: main", found)
        self.assertIn("exit code 1", found)
        line = profile(settings=True, pages=True)
        line["marks"] = [
            mark for mark in line["marks"] if mark["name"] != "page:folder"
        ]
        self.assertIn(
            "the Preferences pages shown don't match the pages built",
            startup.problems(line),
        )
        line["marks"] = [
            mark for mark in line["marks"] if not mark["name"].startswith("page:")
        ]
        self.assertIn("no Preferences page was shown", startup.problems(line))


class StartupCompareTest(unittest.TestCase):
    def test_changes_beyond_the_spread(self):
        before = [
            profile("before", times={"window-interactive": value, "done": 500.0})
            for value in (100.0, 102.0, 104.0, 106.0)
        ]
        after = [
            profile("after", times={"window-interactive": value, "done": 499.0 + index})
            for index, value in enumerate((60.0, 61.0, 62.0, 63.0))
        ]
        result = startup.comparison(before + after, "before", "after")
        rows = {row[0]: row for row in result["warm"]}
        name, base, candidate, change, beyond = rows["window-interactive"]
        self.assertEqual((base, candidate, change, beyond), (103.0, 61.5, -41.5, True))
        self.assertFalse(rows["done"][4])

    def test_modes_need_both_labels(self):
        lines = [profile("before", mode="warm"), profile("after", mode="first")]
        self.assertEqual(startup.comparison(lines, "before", "after"), {})

    def test_compare_prints_a_table(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "runs.jsonl"
            path.write_text(
                "".join(
                    json.dumps(line) + "\n"
                    for line in (profile("before"), profile("after"))
                )
            )
            output = io.StringIO()
            with redirect_stdout(output):
                self.assertEqual(startup.compare(path, "before", "after", True), 0)
            self.assertIn("| `window-interactive` |", output.getvalue())

    def test_percentile_is_a_sample(self):
        self.assertEqual(startup.percentile([5, 1, 3], 0.5), 3)
        self.assertEqual(startup.percentile([1, 2, 3, 4], 0.9), 4)


class BuildLogTest(unittest.TestCase):
    def test_kinds(self):
        self.assertEqual(
            build.kind("src/app/CMakeFiles/opusfm_app.dir/pane.cpp.o"), "compile"
        )
        self.assertEqual(build.kind("lib/libopusfm_core.a"), "archive")
        self.assertEqual(build.kind("bin/opus-file-manager"), "link")
        self.assertEqual(build.kind("tests/fakempv/libmpv.so.2"), "link")
        self.assertEqual(build.kind("src/app/opusfm_app_autogen/timestamp"), "other")

    def test_ninja_steps_count_each_step_once_after_an_offset(self):
        with tempfile.TemporaryDirectory() as folder:
            log = Path(folder) / ".ninja_log"
            old = "# ninja log v7\n0\t5000\t0\tlib/libold.a\taaaa\n"
            new = (
                "0\t2000\t0\ta.cpp.o\tbbbb\n"
                "100\t1100\t0\tgen/x.h\tcccc\n"
                "100\t1100\t0\tgen/x.cpp\tcccc\n"
                "3000\t3500\t0\ta.cpp.o\tdddd\n"
            )
            log.write_text(old + new)
            steps = build.ninja_steps(Path(folder), len(old.encode()))
            self.assertEqual(steps, {"a.cpp.o": 0.5, "gen/x.h": 1.0})
            self.assertEqual(
                build.breakdown(Path(folder), 1, len(old.encode()))["stepSeconds"],
                {"compile": 0.5, "other": 1.0},
            )


if __name__ == "__main__":
    unittest.main()
