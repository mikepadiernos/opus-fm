#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Measure clean, no-op and incremental builds of Plasma Opus.

Configures and builds a build tree of its own, which it deletes first for the
clean scenario, then times a build with nothing to do and builds after
touching each file given. Each scenario is appended to a JSON Lines file with
the number of build steps run and, for the clean build, the slowest steps and
the time spent compiling, archiving and linking, read from Ninja's log.
--summarize turns the file into a table. See
docs/development/build-performance.md.

ccache is disabled unless --ccache is given, so a clean build compiles
everything; incremental builds touch files rather than change them, so their
times don't depend on what was edited.
"""

import argparse
import json
import os
import platform
import re
import shutil
import statistics
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STEP = re.compile(r"^\[(\d+)/(\d+)\]")
SCENARIOS = ("clean", "noop", "touch")


def run(command, env, log):
    """Runs @command, appending its output to @log; returns seconds and steps."""
    started = time.monotonic()
    with open(log, "a", encoding="utf-8") as out:
        out.write("$ " + " ".join(command) + "\n")
        out.flush()
        result = subprocess.run(
            command,
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            check=False,
        )
        out.write(result.stdout)
    seconds = time.monotonic() - started
    if result.returncode != 0:
        sys.exit(
            f"error: {' '.join(command)} failed with exit code {result.returncode}; see {log}"
        )
    steps = 0
    for line in result.stdout.splitlines():
        match = STEP.match(line)
        if match:
            steps = int(match.group(2))
    return seconds, steps


def kind(output):
    """Classifies a Ninja output as a compile, archive, link or other step."""
    if output.endswith((".o", ".obj")):
        return "compile"
    if output.endswith(".a"):
        return "archive"
    name = Path(output).name
    if (
        output.startswith("bin/")
        or "/bin/" in output
        or (output.endswith(".so") or ".so." in name)
    ):
        return "link"
    return "other"


def log_size(build_dir):
    log = build_dir / ".ninja_log"
    return log.stat().st_size if log.exists() else 0


def ninja_steps(build_dir, offset=0):
    """Reads the latest duration of each step from Ninja's log, in seconds.

    Only lines after byte @offset are read, so a build's own steps can be
    told apart. A step with several outputs has a line for each; they share
    their times and command hash, so it's counted once, under its first
    output.
    """
    log = build_dir / ".ninja_log"
    latest = {}
    if not log.exists():
        return {}
    with open(log, "rb") as data:
        data.seek(offset)
        text = data.read().decode("utf-8")
    for line in text.splitlines():
        if line.startswith("#"):
            continue
        fields = line.split("\t")
        if len(fields) >= 5:
            latest[fields[3]] = (int(fields[0]), int(fields[1]), fields[4])
    steps = {}
    seen = set()
    for output, (start, end, command) in latest.items():
        if (start, end, command) not in seen:
            seen.add((start, end, command))
            steps[output] = (end - start) / 1000
    return steps


def breakdown(build_dir, top, offset=0):
    steps = ninja_steps(build_dir, offset)
    totals = {}
    for output, seconds in steps.items():
        totals[kind(output)] = totals.get(kind(output), 0) + seconds
    slowest = sorted(steps.items(), key=lambda item: item[1], reverse=True)[:top]
    return {
        "stepSeconds": {
            name: round(value, 1) for name, value in sorted(totals.items())
        },
        "slowest": [
            {"output": output, "seconds": round(seconds, 1)}
            for output, seconds in slowest
        ],
    }


def environment(args):
    env = dict(os.environ)
    if not args.ccache:
        env["CCACHE_DISABLE"] = "1"
    return env


def describe(args):
    cache = {}
    cache_file = args.build_dir / "CMakeCache.txt"
    if cache_file.exists():
        for line in cache_file.read_text(encoding="utf-8").splitlines():
            for key in (
                "CMAKE_BUILD_TYPE",
                "CMAKE_CXX_COMPILER",
                "BUILD_TESTING",
                "OPUSFM_SPLIT_DEBUG_INFO",
                "OPUSFM_THIN_ARCHIVES",
            ):
                if line.startswith(key + ":"):
                    cache[key] = line.split("=", 1)[1]
    return {
        "label": args.label,
        "time": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "machine": platform.machine(),
        "cpus": os.cpu_count(),
        "jobs": args.jobs,
        "ccache": args.ccache,
        "target": args.target or "all",
        "cmakeArgs": args.cmake_arg,
        "cache": cache,
    }


def record(output, run_info, scenario, **values):
    with open(output, "a", encoding="utf-8") as out:
        out.write(
            json.dumps(
                {"run": run_info, "scenario": scenario, **values}, separators=(",", ":")
            )
            + "\n"
        )


def build_command(args):
    command = ["cmake", "--build", str(args.build_dir), "--parallel", str(args.jobs)]
    if args.target:
        command += ["--target", args.target]
    return command


def benchmark(args):
    env = environment(args)
    log = args.output.with_suffix(".log")
    scenarios = args.scenarios.split(",")
    for scenario in scenarios:
        if scenario not in SCENARIOS:
            sys.exit(
                f"error: unknown scenario {scenario}; choose from {', '.join(SCENARIOS)}"
            )
    touched = [
        Path(path) if Path(path).is_absolute() else ROOT / path for path in args.touch
    ]
    for path in touched:
        if not path.exists():
            sys.exit(f"error: {path} doesn't exist")
    if "touch" in scenarios and not touched:
        sys.exit("error: the touch scenario needs at least one --touch file")

    configure = ["cmake", "-S", str(ROOT), "-B", str(args.build_dir), "-G", "Ninja"] + [
        f"-D{value}" for value in args.cmake_arg
    ]
    if "clean" in scenarios:
        if args.build_dir.exists():
            shutil.rmtree(args.build_dir)
        configured, _ = run(configure, env, log)
        offset = log_size(args.build_dir)
        built, steps = run(build_command(args), env, log)
        record(
            args.output,
            describe(args),
            "clean",
            configureSeconds=round(configured, 1),
            buildSeconds=round(built, 1),
            steps=steps,
            **breakdown(args.build_dir, args.top, offset),
        )
    else:
        run(configure, env, log)
        run(build_command(args), env, log)
    run_info = describe(args)
    for index in range(args.runs):
        if "noop" in scenarios:
            seconds, steps = run(build_command(args), env, log)
            record(
                args.output,
                run_info,
                "noop",
                index=index,
                buildSeconds=round(seconds, 2),
                steps=steps,
            )
        if "touch" in scenarios:
            for path in touched:
                path.touch()
                offset = log_size(args.build_dir)
                seconds, steps = run(build_command(args), env, log)
                record(
                    args.output,
                    run_info,
                    "touch",
                    index=index,
                    file=str(path.relative_to(ROOT)),
                    buildSeconds=round(seconds, 1),
                    steps=steps,
                    **breakdown(args.build_dir, 3, offset),
                )


def summarize(path, markdown):
    groups = {}
    clean = []
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        entry = json.loads(line)
        label = entry["run"]["label"]
        if entry["scenario"] == "clean":
            clean.append(entry)
            groups.setdefault((label, "clean build", ""), []).append(
                entry["buildSeconds"]
            )
            groups.setdefault((label, "configure", ""), []).append(
                entry["configureSeconds"]
            )
        elif entry["scenario"] == "noop":
            groups.setdefault((label, "no-op build", ""), []).append(
                entry["buildSeconds"]
            )
        else:
            groups.setdefault((label, "touch", entry["file"]), []).append(
                entry["buildSeconds"]
            )
    rows = [
        (label, scenario, file, statistics.median(values), len(values))
        for (label, scenario, file), values in groups.items()
    ]
    if markdown:
        print("| Label | Scenario | File | Median s | Runs |")
        print("| ----- | -------- | ---- | -------: | ---: |")
        for label, scenario, file, median, count in rows:
            print(
                f"| {label} | {scenario} | {f'`{file}`' if file else '-'} | {median:.1f} | {count} |"
            )
    else:
        for label, scenario, file, median, count in rows:
            print(f"{label:20} {scenario:12} {file:50} {median:8.1f} s  n={count}")
    print()
    print("Step time by kind, in seconds summed over all jobs:")
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        entry = json.loads(line) if line.strip() else None
        if entry and "stepSeconds" in entry:
            print(
                f"  {entry['run']['label']} {entry['scenario']} {entry.get('file', '')}: {entry['stepSeconds']}"
            )
    for entry in clean:
        print()
        print(f"{entry['run']['label']}: slowest clean build steps, in seconds")
        for step in entry["slowest"]:
            print(f"  {step['seconds']:6.1f}  {step['output']}")


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument(
        "--build-dir",
        type=Path,
        help="build tree to configure, build and, for the clean scenario, delete",
    )
    parser.add_argument(
        "--label", default="build", help="name recorded with each scenario"
    )
    parser.add_argument(
        "--output",
        type=Path,
        help="JSON Lines file to append to; its .log holds the build output",
    )
    parser.add_argument(
        "--scenarios",
        default="clean,noop,touch",
        help="comma-separated: clean, noop, touch",
    )
    parser.add_argument(
        "--touch",
        action="append",
        default=[],
        help="file to touch before an incremental build; repeatable",
    )
    parser.add_argument(
        "--runs",
        type=int,
        default=1,
        help="repetitions of the no-op and touch scenarios",
    )
    parser.add_argument(
        "--jobs", type=int, default=os.cpu_count() or 1, help="parallel build jobs"
    )
    parser.add_argument("--target", help="build only this target")
    parser.add_argument(
        "--cmake-arg",
        action="append",
        default=[],
        metavar="NAME=VALUE",
        help="cache entry passed to CMake as -DNAME=VALUE; repeatable",
    )
    parser.add_argument("--ccache", action="store_true", help="leave ccache enabled")
    parser.add_argument(
        "--top", type=int, default=15, help="slowest clean build steps to record"
    )
    parser.add_argument(
        "--summarize",
        metavar="FILE",
        help="summarise a results file instead of building",
    )
    parser.add_argument(
        "--markdown", action="store_true", help="summarise as a Markdown table"
    )
    args = parser.parse_args()
    if args.summarize:
        summarize(args.summarize, args.markdown)
        return
    if not args.build_dir or not args.output:
        parser.error("--build-dir and --output are needed unless --summarize is given")
    if not (
        args.build_dir / "CMakeCache.txt"
    ).exists() and "clean" not in args.scenarios.split(","):
        print(
            f"note: {args.build_dir} isn't configured yet, so it's configured and built first",
            file=sys.stderr,
        )
    args.build_dir = args.build_dir.resolve()
    args.output = args.output.resolve()
    if args.build_dir == ROOT or ROOT.is_relative_to(args.build_dir):
        parser.error("--build-dir must not be the source tree or contain it")
    if (
        args.build_dir.exists()
        and any(args.build_dir.iterdir())
        and not (args.build_dir / "CMakeCache.txt").exists()
    ):
        parser.error(f"{args.build_dir} isn't empty and isn't a CMake build tree")
    benchmark(args)


if __name__ == "__main__":
    main()
