#!/bin/sh
# Run the static analyzers over the Plasma Opus sources.
#
# Usage: tools/analysis/run.sh [clang-tidy|clazy|cppcheck|all] [build-dir]
#
# Run it in the development container, which provides all three tools:
#   tools/dev-container/run.sh tools/analysis/run.sh all build-container
#
# Configure with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON to write the database.
# Reports go to <build-dir>/analysis/. Only files under src/ are analyzed;
# tests and generated code are skipped. A finding is a lead to review, not a
# proven defect, and a clean run does not prove the code is secure or correct.
# Failed analyzer invocations stop the runner; diagnostics remain in reports.
# docs/acceptance/analysis.md explains the configuration and its limits.

set -eu

tool=${1:-all}
build=${2:-build}
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"

if [ ! -f "$build/compile_commands.json" ]; then
    echo "error: $build/compile_commands.json not found; configure with -DCMAKE_EXPORT_COMPILE_COMMANDS=ON first." >&2
    exit 1
fi

out="$build/analysis"
mkdir -p "$out"
jobs=$(nproc 2>/dev/null || echo 4)
sources=$(find src -name '*.cpp' | sort)

# Generated headers (ui_*, moc, kcfg) must exist before analysis.
cmake --build "$build" >/dev/null

run_clang_tidy() {
    echo "clang-tidy: $(clang-tidy --version | grep -o 'version [0-9.]*')"
    # The build uses GCC; quiet warnings about flags clang does not know.
    # shellcheck disable=SC2086
    run-clang-tidy -quiet -p "$build" -j "$jobs" \
        -extra-arg=-Wno-unknown-warning-option \
        -extra-arg=-Wno-ignored-optimization-argument \
        "$root/src/" >"$out/clang-tidy.txt" 2>"$out/clang-tidy.log" || {
        echo "error: clang-tidy failed; inspect $out/clang-tidy.txt and $out/clang-tidy.log." >&2
        return 1
    }
    summarize "$out/clang-tidy.txt"
}

run_clazy() {
    echo "clazy: $(clazy-standalone --version | grep -o 'clazy version [0-9.]*')"
    : >"$out/clazy.txt"
    # shellcheck disable=SC2086
    printf '%s\n' $sources | xargs -P "$jobs" -n 8 clazy-standalone -p "$build" \
        -checks=level1 \
        -header-filter="$root/src/.*" \
        -ignore-dirs="$root/$build" \
        -extra-arg=-Wno-unknown-warning-option \
        -extra-arg=-Wno-ignored-optimization-argument \
        >>"$out/clazy.txt" 2>&1 || {
        echo "error: clazy failed; inspect $out/clazy.txt." >&2
        return 1
    }
    summarize "$out/clazy.txt"
}

run_cppcheck() {
    echo "cppcheck: $(cppcheck --version)"
    cppcheck --project="$build/compile_commands.json" \
        --file-filter="$root/src/*" \
        -i "$root/$build" \
        --library=qt \
        --enable=warning,performance,portability \
        --inline-suppr \
        --suppress=missingInclude \
        --suppress=missingIncludeSystem \
        --suppress=unknownMacro \
        --cppcheck-build-dir="$out/cppcheck-cache" \
        -j "$jobs" -q \
        --template='{file}:{line}:{column}: {severity}: {message} [{id}]' \
        2>"$out/cppcheck.txt" >/dev/null || {
        echo "error: cppcheck failed; inspect $out/cppcheck.txt." >&2
        return 1
    }
    summarize "$out/cppcheck.txt"
}

# Print the number of findings per check, most frequent first.
summarize() {
    count=$(grep -cE ':[0-9]+:[0-9]+: (warning|error|style|performance|portability):' "$1" || true)
    echo "  $count findings; report: $1"
    grep -oE '\[[a-zA-Z0-9_.,-]+\]$' "$1" | sort | uniq -c | sort -rn | head -40 || true
}

mkdir -p "$out/cppcheck-cache"
case "$tool" in
    clang-tidy) run_clang_tidy ;;
    clazy) run_clazy ;;
    cppcheck) run_cppcheck ;;
    all)
        run_clang_tidy
        run_clazy
        run_cppcheck
        ;;
    *)
        echo "usage: $0 [clang-tidy|clazy|cppcheck|all] [build-dir]" >&2
        exit 2
        ;;
esac
