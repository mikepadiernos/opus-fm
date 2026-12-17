#!/bin/sh
# Measure line coverage of src/ by the test suite.
#
# Usage: tools/testing/coverage.sh [build-dir] [ctest arguments...]
#
# Run it in the development container, which provides gcov and gcovr:
#   tools/dev-container/run.sh tools/testing/coverage.sh build-container/coverage
#
# Configures a Debug build with OPUSFM_COVERAGE in build-dir (default:
# build-coverage), builds it, clears earlier counts, runs ctest headlessly and
# writes the report to build-dir/coverage/: summary.txt per file and
# summary.json for tools/testing/coverage-areas.py. Extra arguments go to
# ctest, such as -R to run some tests only.
#
# Coverage shows code the tests never ran. Code that ran isn't necessarily
# checked, so high coverage doesn't prove correctness.
# docs/testing/coverage.md explains the method and its limits.

set -eu

build=${1:-build-coverage}
[ "$#" -gt 0 ] && shift
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"

for tool in gcov gcovr; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "error: $tool not found; run this in the dev container." >&2
        exit 1
    fi
done

linker=
if command -v mold >/dev/null 2>&1; then
    linker=-DCMAKE_LINKER_TYPE=MOLD
fi
# shellcheck disable=SC2086
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
    -DOPUSFM_COVERAGE=ON -DOPUSFM_THIN_ARCHIVES=ON $linker >/dev/null
out="$build/coverage"
mkdir -p "$out"
if ! cmake --build "$build" >"$out/build.log" 2>&1; then
    grep -E -A5 "error:|FAILED" "$out/build.log" >&2 || true
    echo "error: the build failed; see $out/build.log" >&2
    exit 1
fi

find "$build" -name '*.gcda' -delete
status=0
QT_QPA_PLATFORM=offscreen ctest --test-dir "$build" --timeout 1500 --output-on-failure -j "${COVERAGE_JOBS:-2}" "$@" \
    >"$out/ctest.log" 2>&1 || status=$?
grep -E "tests passed|tests failed" "$out/ctest.log" || true

gcovr --root "$root" --filter "$root/src/" --exclude '.*_autogen/.*' \
    --gcov-ignore-parse-errors=negative_hits.warn_once_per_file \
    --txt "$out/summary.txt" --json-summary-pretty --json-summary "$out/summary.json" \
    "$build" >"$out/gcovr.log" 2>&1
grep TOTAL "$out/summary.txt"
echo "Report: $out/summary.txt and $out/summary.json"
if [ "$status" -ne 0 ]; then
    echo "note: some tests failed (ctest exit $status); see $out/ctest.log. Coverage still includes the tests that ran." >&2
fi
