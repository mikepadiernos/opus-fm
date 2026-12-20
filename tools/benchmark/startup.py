#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Benchmark Plasma Opus startup, opening Preferences and switching pages.

Runs the app repeatedly with OPUSFM_STARTUP_PROFILE set, each run in its own
private D-Bus session and with its home, configuration, cache, data and state
folders in a temporary profile, so it never reads or changes your own. Each
run's marks are appended to a JSON Lines file, which --summarize turns into
timing distributions, and --summarize with --compare into the change between
two labels. --check fails when a run doesn't complete every expected step, so
ctest can run it without timing limits. See docs/development/performance.md.

Modes:
  first  a new profile for every run: the first start after installing,
         including building KDE's service cache
  warm   one profile, started once before the measured runs
  cold   like warm, but the kernel's page cache is dropped before each run;
         needs --drop-caches and permission to write
         /proc/sys/vm/drop_caches (sudo is used when not root)
"""

import argparse
import itertools
import json
import os
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BINARY = ROOT / "build" / "bin" / "opus-file-manager"
SUMMARY_MEMORY_MARKS = ("window-interactive", "panes-ready", "settings-ready", "done")
# Marks every completed run has; --check reports runs without them.
REQUIRED_MARKS = ("main", "application", "window-constructed", "window-shown", "window-interactive", "panes-ready", "done")
TIMEOUT_MARKS = ("panes-timeout", "settings-timeout")


def make_profile(base, files, config):
    """Creates a home with @files files and the XDG folders under @base."""
    home = base / "home"
    folders = {
        "HOME": home,
        "XDG_CONFIG_HOME": base / "config",
        "XDG_CACHE_HOME": base / "cache",
        "XDG_DATA_HOME": base / "data",
        "XDG_STATE_HOME": base / "state",
        "XDG_RUNTIME_DIR": base / "runtime",
    }
    for path in folders.values():
        path.mkdir(parents=True, exist_ok=True)
    folders["XDG_RUNTIME_DIR"].chmod(0o700)
    for name in ("Documents", "Downloads", "Music", "Pictures", "Videos"):
        (home / name).mkdir(exist_ok=True)
    for index in range(files):
        # In the home folder, which a plain start opens in both panes.
        (home / f"file-{index:04}.txt").write_text(f"{index}\n")
    if config:
        # Only the files given are copied; the original is never written.
        shutil.copytree(config, folders["XDG_CONFIG_HOME"], dirs_exist_ok=True)
    return {name: str(path) for name, path in folders.items()}


def drop_caches():
    subprocess.run(["sync"], check=True)
    command = ["tee", "/proc/sys/vm/drop_caches"]
    if os.geteuid() != 0:
        command = ["sudo", "-n"] + command
    result = subprocess.run(command, input=b"3\n", stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=False)
    if result.returncode != 0:
        sys.exit("Could not drop the page cache: " + result.stderr.decode(errors="replace").strip())


def run_once(args, folders, mode, index):
    """Runs the app once and returns its profile line, or None after a failure."""
    with tempfile.TemporaryDirectory(prefix="opus-profile-run-") as scratch:
        output = Path(scratch) / "run.jsonl"
        env = dict(os.environ)
        env.update(folders)
        env.update(
            {
                "OPUSFM_STARTUP_PROFILE": str(output),
                "OPUSFM_STARTUP_PROFILE_LABEL": args.label,
                "OPUSFM_STARTUP_PROFILE_QUIT": "1",
                "OPUSFM_STARTUP_PROFILE_SETTINGS": "1" if args.settings or args.pages else "0",
                "OPUSFM_STARTUP_PROFILE_PAGES": "1" if args.pages else "0",
            }
        )
        # The profile's own session, so a running Plasma Opus isn't activated instead.
        for name in ("DBUS_SESSION_BUS_ADDRESS", "SESSION_MANAGER"):
            env.pop(name, None)
        command = [str(args.binary)]
        if not args.no_dbus_session:
            command = ["dbus-run-session", "--"] + command
        started = time.monotonic()
        try:
            result = subprocess.run(command, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=args.timeout, check=False)
        except subprocess.TimeoutExpired:
            print(f"{mode} run {index}: timed out after {args.timeout} s", file=sys.stderr)
            return None
        wall = (time.monotonic() - started) * 1000.0
        if not output.exists():
            print(f"{mode} run {index}: no profile written (exit {result.returncode})", file=sys.stderr)
            print(result.stderr.decode(errors="replace")[-2000:], file=sys.stderr)
            return None
        line = json.loads(output.read_text().strip().splitlines()[-1])
        line["run"].update({"mode": mode, "index": index, "wallMs": round(wall, 3), "exit": result.returncode, "homeFiles": args.files})
        return line


def benchmark(args):
    modes = [mode.strip() for mode in args.modes.split(",") if mode.strip()]
    for mode in modes:
        if mode not in ("first", "warm", "cold"):
            sys.exit(f"Unknown mode: {mode}")
    if "cold" in modes and not args.drop_caches:
        sys.exit("The cold mode drops the page cache; pass --drop-caches to allow it.")
    if not args.binary.exists():
        sys.exit(f"No binary at {args.binary}; build it or pass --binary.")
    if not args.no_dbus_session and shutil.which("dbus-run-session") is None:
        sys.exit("dbus-run-session is needed, or pass --no-dbus-session.")
    base = Path(tempfile.mkdtemp(prefix="opus-profile-"))
    lines = []
    failures = 0
    try:
        for mode in modes:
            shared = None
            if mode in ("warm", "cold"):
                shared = make_profile(base / mode, args.files, args.config)
                # Started once, so the measured runs find their caches and session.
                run_once(args, shared, mode + "-prime", 0)
            for index in range(1, args.runs + 1):
                folders = shared or make_profile(base / f"{mode}-{index}", args.files, args.config)
                if mode == "cold":
                    drop_caches()
                line = run_once(args, folders, mode, index)
                if line:
                    lines.append(line)
                    if str(args.output) != "-":
                        with open(args.output, "a") as out:
                            out.write(json.dumps(line, separators=(",", ":")) + "\n")
                elif args.check:
                    failures += 1
                print(f"{mode} run {index}/{args.runs}: {'ok' if line else 'failed'}", file=sys.stderr)
    finally:
        if args.keep:
            print(f"Profiles kept in {base}", file=sys.stderr)
        else:
            shutil.rmtree(base, ignore_errors=True)
    if str(args.output) != "-":
        print(f"Wrote {len(lines)} runs to {args.output}", file=sys.stderr)
    if args.check:
        for line in lines:
            found = problems(line)
            for problem in found:
                print(f"{line['run']['mode']} run {line['run']['index']}: {problem}", file=sys.stderr)
            failures += 1 if found else 0
        print(f"Checked {len(lines)} runs: {failures} with problems", file=sys.stderr)
        return 1 if failures or not lines else 0
    return 0 if lines else 1


def problems(line):
    """Functional problems in a profile line, without any time limits.

    Reports missing, repeated or misordered marks, timeouts, Preferences pages
    shown that don't match the pages built, and a failed exit.
    """
    run = line.get("run", {})
    marks = line.get("marks", [])
    names = [mark["name"] for mark in marks]
    found = []
    required = list(REQUIRED_MARKS) + (["settings-ready"] if run.get("settings") else [])
    found += [f"no {name} mark" for name in required if name not in names]
    found += [f"timed out: {name}" for name in TIMEOUT_MARKS if name in names]
    repeated = sorted({name for name in names if names.count(name) > 1})
    if repeated:
        found.append("repeated marks: " + ", ".join(repeated))
    for before, after in itertools.pairwise(marks):
        if after["ms"] < before["ms"]:
            found.append(f"{after['name']} is earlier than {before['name']}")
            break
    if run.get("pages"):
        built = [name[len("settings/") :] for name in names if name.startswith("settings/page:")]
        shown = [name for name in names if name.startswith("page:")]
        if not shown:
            found.append("no Preferences page was shown")
        elif shown != built:
            found.append("the Preferences pages shown don't match the pages built")
    if run.get("exit", 0) != 0:
        found.append(f"exit code {run['exit']}")
    return found


def percentile(values, fraction):
    """The nearest-rank percentile, so it is always one of the samples."""
    ordered = sorted(values)
    rank = max(1, -(-int(fraction * 100) * len(ordered) // 100))
    return ordered[min(rank, len(ordered)) - 1]


def describe(values):
    return {
        "n": len(values),
        "min": min(values),
        "median": statistics.median(values),
        "p90": percentile(values, 0.9),
        "max": max(values),
    }


def read_lines(path):
    with open(path) as source:
        return [json.loads(text) for text in source if text.strip()]


def mark_times(lines, name):
    """The time of mark @name in each line that has it."""
    return [mark["ms"] for line in lines for mark in line["marks"] if mark["name"] == name]


def comparison(lines, base, candidate):
    """Compares the runs labelled @base and @candidate, mode by mode.

    Returns {mode: [(mark, base median, candidate median, change, beyond)]},
    where beyond says whether the change is larger than the wider of the two
    interquartile ranges, so a smaller change may be noise.
    """
    result = {}
    modes = []
    for line in lines:
        if line["run"].get("mode", "") not in modes:
            modes.append(line["run"].get("mode", ""))
    for mode in modes:
        runs = {label: [line for line in lines if line["run"].get("label", "") == label and line["run"].get("mode", "") == mode] for label in (base, candidate)}
        if not runs[base] or not runs[candidate]:
            continue
        names = []
        for line in runs[base]:
            for mark in line["marks"]:
                if mark["name"] not in names:
                    names.append(mark["name"])
        rows = []
        for name in names:
            before = mark_times(runs[base], name)
            after = mark_times(runs[candidate], name)
            if not before or not after:
                continue
            spread = max(percentile(values, 0.75) - percentile(values, 0.25) for values in (before, after))
            change = statistics.median(after) - statistics.median(before)
            rows.append((name, statistics.median(before), statistics.median(after), change, abs(change) > spread))
        result[mode] = rows
    return result


def compare(path, base, candidate, markdown):
    lines = read_lines(path)
    builds = {line["run"].get("build", "") for line in lines if line["run"].get("label", "") in (base, candidate)}
    if len(builds) > 1:
        print(f"Warning: the runs are from different build types: {', '.join(sorted(builds))}", file=sys.stderr)
    result = comparison(lines, base, candidate)
    if not result:
        sys.exit(f"No mode has runs labelled both {base} and {candidate}.")
    for mode, rows in result.items():
        print(("### " if markdown else "") + f"{candidate} against {base}, {mode or 'manual'}\n")
        if markdown:
            print("| Mark | Before ms | After ms | Change ms | Change | Beyond spread |")
            print("| ---- | --------: | -------: | --------: | -----: | ------------- |")
        else:
            print(f"{'mark':40} {'before':>9} {'after':>9} {'change':>9} {'%':>7}  beyond spread")
        for name, before, after, change, beyond in rows:
            percent = f"{100.0 * change / before:+.1f}%" if before else "-"
            if markdown:
                print(f"| `{name}` | {before:.1f} | {after:.1f} | {change:+.1f} | {percent} | {'yes' if beyond else 'no'} |")
            else:
                print(f"{name:40} {before:9.1f} {after:9.1f} {change:+9.1f} {percent:>7}  {'yes' if beyond else 'no'}")
        print()
    return 0


def summarize(path, markdown):
    groups = {}
    with open(path) as source:
        for text in source:
            if text.strip():
                line = json.loads(text)
                run = line["run"]
                key = (run.get("label", ""), run.get("mode", ""), run.get("build", ""))
                groups.setdefault(key, []).append(line)
    for (label, mode, build), lines in groups.items():
        title = f"{label or 'unlabelled'}, {mode or 'manual'}, {build} build: {len(lines)} runs"
        names = []
        for line in lines:
            for mark in line["marks"]:
                if mark["name"] not in names:
                    names.append(mark["name"])
        rows = []
        for name in names:
            at = []
            steps = []
            for line in lines:
                marks = line["marks"]
                for position, mark in enumerate(marks):
                    if mark["name"] == name:
                        at.append(mark["ms"])
                        steps.append(mark["ms"] - (marks[position - 1]["ms"] if position else 0))
                        break
            if at:
                rows.append((name, describe(at), statistics.median(steps)))
        walls = [line["run"]["wallMs"] for line in lines if "wallMs" in line["run"]]
        print(("### " if markdown else "") + title + "\n")
        if markdown:
            print("| Mark | Median ms | p90 ms | Min ms | Max ms | Median step ms | Runs |")
            print("| ---- | --------: | -----: | -----: | -----: | -------------: | ---: |")
            for name, stats, step in rows:
                print(f"| `{name}` | {stats['median']:.1f} | {stats['p90']:.1f} | {stats['min']:.1f} | {stats['max']:.1f} | {step:.1f} | {stats['n']} |")
        else:
            print(f"{'mark':40} {'median':>9} {'p90':>9} {'min':>9} {'max':>9} {'step':>9} {'n':>4}")
            for name, stats, step in rows:
                print(f"{name:40} {stats['median']:9.1f} {stats['p90']:9.1f} {stats['min']:9.1f} {stats['max']:9.1f} {step:9.1f} {stats['n']:4}")
        print()
        memory = []
        for name in SUMMARY_MEMORY_MARKS:
            resident = [m["rssKiB"] for line in lines for m in line["marks"] if m["name"] == name and m["rssKiB"] >= 0]
            peak = [m["peakKiB"] for line in lines for m in line["marks"] if m["name"] == name and m["peakKiB"] >= 0]
            if resident:
                memory.append((name, statistics.median(resident) / 1024.0, statistics.median(peak) / 1024.0 if peak else float("nan")))
        if memory:
            if markdown:
                print("| Mark | Median resident MiB | Median peak MiB |")
                print("| ---- | ------------------: | --------------: |")
                for name, resident, peak in memory:
                    print(f"| `{name}` | {resident:.1f} | {peak:.1f} |")
            else:
                for name, resident, peak in memory:
                    print(f"{name:40} resident {resident:8.1f} MiB  peak {peak:8.1f} MiB")
            print()
        if walls:
            stats = describe(walls)
            print(f"Whole run, including quitting: median {stats['median']:.1f} ms, p90 {stats['p90']:.1f} ms\n")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", type=Path, default=DEFAULT_BINARY, help="the opus-file-manager to run (default: %(default)s)")
    parser.add_argument("--runs", type=int, default=10, help="measured runs per mode (default: %(default)s)")
    parser.add_argument("--modes", default="first,warm", help="comma-separated: first, warm, cold (default: %(default)s)")
    parser.add_argument("--settings", action="store_true", help="open Preferences once the panes are ready")
    parser.add_argument("--pages", action="store_true", help="also show every page of Preferences; implies --settings")
    parser.add_argument("--files", type=int, default=200, help="files in the profile's home folder, which the window opens (default: %(default)s)")
    parser.add_argument("--config", type=Path, help="a folder copied into each profile's configuration folder")
    parser.add_argument("--label", default="", help="recorded with each run, such as the machine or change measured")
    parser.add_argument("--output", type=Path, default=Path("startup-profile.jsonl"), help="appended to, or - to keep no results (default: %(default)s)")
    parser.add_argument("--timeout", type=float, default=120, help="seconds before a run is stopped (default: %(default)s)")
    parser.add_argument("--drop-caches", action="store_true", help="allow the cold mode to drop the page cache")
    parser.add_argument("--no-dbus-session", action="store_true", help="use the current D-Bus session; Plasma Opus must not be running")
    parser.add_argument("--keep", action="store_true", help="keep the temporary profiles")
    parser.add_argument("--summarize", type=Path, metavar="FILE", help="summarise FILE instead of running")
    parser.add_argument(
        "--compare", nargs=2, metavar=("BASE", "CANDIDATE"), help="with --summarize, compare the runs labelled CANDIDATE with those labelled BASE"
    )
    parser.add_argument(
        "--check", action="store_true", help="fail when a run fails or its marks are missing, repeated, out of order or timed out; no time limits"
    )
    parser.add_argument("--markdown", action="store_true", help="summarise as Markdown tables")
    args = parser.parse_args()
    if args.compare and not args.summarize:
        parser.error("--compare needs --summarize FILE")
    if args.summarize:
        if args.compare:
            return compare(args.summarize, args.compare[0], args.compare[1], args.markdown)
        return summarize(args.summarize, args.markdown)
    if args.runs < 1:
        sys.exit("--runs must be at least 1")
    return benchmark(args)


if __name__ == "__main__":
    sys.exit(main())
