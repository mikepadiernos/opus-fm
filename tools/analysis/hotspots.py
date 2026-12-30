#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Report the size and longest functions of the code-health hotspots.

Prints, for each hotspot file, its line count, its number of function
definitions and its longest functions, as a Markdown table. It reads the
layout that clang-format produces: a definition starts at column 0 and its
body ends at a closing brace at column 0. See
docs/refinements/07-code-health-refactor-plan.md.

  tools/analysis/hotspots.py
  tools/analysis/hotspots.py --top 5 src/app/pane.cpp
"""

import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

HOTSPOTS = [
    "src/app/mainwindow.cpp",
    "src/app/settingsdialog.cpp",
    "src/app/integrationsettingspages.cpp",
    "src/app/folderview.cpp",
    "src/app/pane.cpp",
    "src/app/settingswidgets.cpp",
    "src/app/toolbarcustomizer.cpp",
]

# A return type or qualifiers, then a plain or qualified name and "(".
DEFINITION = re.compile(r"^(?:[A-Za-z_][\w<>,*&]*\s+[*&]?)*((?:\w+::)+~?\w+|\w+)\s*\(")
NOT_FUNCTIONS = {"if", "for", "while", "switch", "return", "Q_DECLARE_METATYPE"}


def functions(text):
    """Return (lines, name) for each function definition in text."""
    found = []
    start = None
    for number, line in enumerate(text.splitlines()):
        match = DEFINITION.match(line)
        if start is None and match and match.group(1) not in NOT_FUNCTIONS and not line.rstrip().endswith(";"):
            start = (number, match.group(1))
        elif start is not None and line == "}":
            found.append((number - start[0] + 1, start[1]))
            start = None
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("files", nargs="*", default=HOTSPOTS, help="files relative to the repository")
    parser.add_argument("--top", type=int, default=3, help="number of longest functions to list")
    args = parser.parse_args()

    print("| File | Lines | Functions | Longest functions (lines) |")
    print("| ---- | ----: | --------: | ------------------------- |")
    for name in args.files:
        text = (ROOT / name).read_text(encoding="utf-8")
        found = functions(text)
        longest = sorted(found, reverse=True)[: args.top]
        summary = ", ".join(f"`{function}` ({size})" for size, function in longest)
        print(f"| `{name}` | {len(text.splitlines())} | {len(found)} | {summary} |")


if __name__ == "__main__":
    main()
