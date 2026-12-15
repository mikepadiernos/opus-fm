#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Summarise line coverage of src/ by feature area.

Reads the summary.json that tools/testing/coverage.sh writes, groups the
source files into the feature areas below, and prints, for each area, its
line coverage, the number of test files that include one of its headers and
its least-covered files. See docs/testing/coverage.md.

  tools/testing/coverage-areas.py build-container/coverage/coverage/summary.json --markdown
"""

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# The first matching rule names a file's area; patterns match the file name
# without its directory or extension.
AREAS = [
    (
        "Startup, help and actions",
        r"^(main|startup.*|helptopics|helpviewer|actionhelp|settingshelp|actionavailability|appidentity)$",
    ),
    (
        "Settings and Preferences",
        r"^(settings.*|integrationsettingspages|keyboardsettingspages|taggingsettings|embeddedmetadatasettings|viewsettings|searchdefaults|appearancedefaults|mcpsettings|settingsscope.*)$",
    ),
    ("Yazi mode", r"^yazi.*$"),
    (
        "Search and indexing",
        r"^(search.*|livesearch|indexedsearch|indexbackend|indexstatus.*|savedsearches|savedpathfilters|sharedsearch|pathfilter.*|textmatch)$",
    ),
    (
        "Tagging and metadata",
        r"^(tag.*|library.*|metadata.*|foldermetadata|embeddedmetadata|fieldeditdialog|labelcolor)$",
    ),
    (
        "Archives and packages",
        r"^(archives|archivewriter|compressedfile|compressedworker|compressdialog|ark|diskimages|diskimagebackend|apppackages|applicationpackagedialog|packagetools|extractionspace.*)$",
    ),
    (
        "Preview, gallery and media",
        r"^(preview.*|folderpreview|gallerywindow|mediaview|mpv.*|mediabackend|image.*|batchconversiondialog|fontpreview|mailpreview|thumbnailcache.*|contentchartdialog|contentheight|cushiontreemap|treemap|documentformats|documentviewers|officeapps)$",
    ),
    (
        "Editor and notes",
        r"^(editorpanel|draftstore|editorproviders|edittools|wikilinks|notevault|markdownexport|safetextdocument)$",
    ),
    (
        "File operations and tools",
        r"^(fileoperations|operation.*|transferqueue.*|batchrename.*|batchoutcome|removalselection|symlink.*|newfolderdrop|confirmprompt|filesplit.*|checksum.*|duplicatefinder.*|foldercomparison.*|foldersync.*|rsyncsync|filediffdialog|fileencryption.*|foldergate.*|foldersizes|customcommand.*|commandpalette.*|listingexport|executables|undo.*)$",
    ),
    ("Terminals", r"^(terminal.*|atuin)$"),
    (
        "Workspaces and Activities",
        r"^(workspace.*|activit.*|plasmavault.*|vaultsettings)$",
    ),
    (
        "Themes and appearance",
        r"^(appearance.*|colorschemes|effectiveappearance|stylesheets|customstylesheet|themeprofiles|folder?colou?r.*|filecolorrules|tabcolors|motion.*|windoweffects|filenamedisplay|appfonts|density.*|branding|imagebackground|treelines|carddelegate)$",
    ),
    ("Translations and locales", r"^(interfacelanguage|localized.*)$"),
    (
        "Toolbars, menus and keyboard",
        r"^(toolbar.*|customtoolbaritem|contextmenu.*|keyboard.*|keybindings|keymap.*|shortcut.*|searchtoolbaraction|doubleshift|navigationshortcuts|vimnavigation|windowshortcuts|windowsequencehints|uiconventions|symbolic.*|tooltipnote|dropdownwindow|servicemenus)$",
    ),
    (
        "Accounts, remote and cloud",
        r"^(nextcloud.*|onlineaccounts.*|cloud.*|remote.*|mail.*|sendbyemaildialog|filepublish|rclone|mounttable|mountbackend|mountmanagerdialog)$",
    ),
    (
        "Plasma and desktop services",
        r"^(kwin.*|desktoptray|traypolicy|defaultfilemanager|filemanagerservice|filemanagerrequest|kdeconnect.*|lanshare.*|portalsetup|filechooser.*|chooserdialog|opusrunner|runnermatches|adminmode|mcp.*)$",
    ),
    (
        "Panes, views and navigation",
        r"^(mainwindow.*|pane|folderview|detailsview|foldertree|combinedpanel|tabmodel|navigationhistory|session|filterbar|namefilter|listfilter.*|linkednavigation|favoritesmodel|flatview|hiddenfolders|listingstate|filelistminimap|minimapbands|rebalancingsplitter|dockextentkeeper|panelextent|layoutregions|windowfit|informationpanel|searchpanel|adaptivescrollarea|filetypeplaces|ignorelist|keyboardhintoverlay|statusreader|filtersummary|edgeswipe)$",
    ),
]
OTHER = "Other"


def area_of(path):
    stem = Path(path).stem
    for name, pattern in AREAS:
        if re.match(pattern, stem):
            return name
    return OTHER


def tests_by_area(headers):
    """For each area, the test files that include one of its headers."""
    include = re.compile(r'^\s*#include\s+"([^"]+)"', re.MULTILINE)
    result = {}
    for test in sorted((ROOT / "tests").glob("*.cpp")):
        text = test.read_text(encoding="utf-8", errors="replace")
        areas = {headers[name] for name in include.findall(text) if name in headers}
        for area in areas:
            result.setdefault(area, set()).add(test.name)
    return result


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument(
        "summary", type=Path, help="summary.json from tools/testing/coverage.sh"
    )
    parser.add_argument("--markdown", action="store_true", help="print Markdown tables")
    parser.add_argument(
        "--below",
        type=float,
        default=75.0,
        help="list files below this line coverage (default: %(default)s)",
    )
    parser.add_argument(
        "--unmatched",
        action="store_true",
        help="list files in no area, to extend the rules",
    )
    args = parser.parse_args()
    data = json.loads(args.summary.read_text(encoding="utf-8"))
    files = [entry for entry in data["files"] if entry["filename"].startswith("src/")]
    headers = {
        Path(header).name: area_of(header) for header in (ROOT / "src").rglob("*.h")
    }
    tests = tests_by_area(headers)
    order = [name for name, _ in AREAS] + [OTHER]
    rows = []
    for name in order:
        members = [entry for entry in files if area_of(entry["filename"]) == name]
        if not members:
            continue
        total = sum(entry["line_total"] for entry in members)
        covered = sum(entry["line_covered"] for entry in members)
        low = sorted(
            (
                entry
                for entry in members
                if entry["line_total"] >= 20 and entry["line_percent"] < args.below
            ),
            key=lambda entry: entry["line_percent"],
        )
        rows.append((name, len(members), total, covered, len(tests.get(name, ())), low))
    if args.unmatched:
        for entry in files:
            if area_of(entry["filename"]) == OTHER:
                print(entry["filename"])
        return 0
    if args.markdown:
        print(
            "| Area | Files | Lines | Covered | Test files | Files below {:.0f}% |".format(
                args.below
            )
        )
        print("| ---- | ----: | ----: | ------: | ---------: | ---- |")
    for name, count, total, covered, test_count, low in rows:
        percent = 100.0 * covered / total if total else 0.0
        names = (
            ", ".join(
                f"`{Path(entry['filename']).parent.name}/{Path(entry['filename']).name}` {entry['line_percent']:.0f}%"
                for entry in low
            )
            or "-"
        )
        if args.markdown:
            print(
                f"| {name} | {count} | {total} | {percent:.0f}% | {test_count} | {names} |"
            )
        else:
            print(
                f"{name:32} {count:4} files {total:6} lines {percent:5.1f}% {test_count:4} tests  {names}"
            )
    total = sum(row[2] for row in rows)
    covered = sum(row[3] for row in rows)
    if args.markdown:
        print(
            f"| **All of src/** | {len(files)} | {total} | {100.0 * covered / total:.0f}% | {len(list((ROOT / 'tests').glob('*.cpp')))} | |"
        )
    else:
        print(
            f"{'All of src/':32} {len(files):4} files {total:6} lines {100.0 * covered / total:5.1f}%"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
