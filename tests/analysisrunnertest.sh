#!/usr/bin/env bash
# Exercise analyzer diagnostics and failures with disposable mock tools.
set -euo pipefail
ulimit -c 0

tmpdir="$(mktemp -d)"
trap 'rm -rf -- "$tmpdir"' EXIT
mkdir -p "$tmpdir/project/tools/analysis" "$tmpdir/project/src" "$tmpdir/build" "$tmpdir/bin"
cp "$1" "$tmpdir/project/tools/analysis/run.sh"
printf '[]\n' > "$tmpdir/build/compile_commands.json"
touch "$tmpdir/project/src/example.cpp"
printf '#!/bin/sh\nexit 0\n' > "$tmpdir/bin/cmake"
printf '#!/bin/sh\nprintf "1\\n"\n' > "$tmpdir/bin/nproc"
cat > "$tmpdir/bin/analyzer" <<'EOF'
#!/bin/sh
if [ "${1-}" = --version ]; then
    echo "clazy version 1.0"
    exit 0
fi
if [ "${FAIL_TOOL-}" = "${0##*/}" ]; then
    echo "synthetic analyzer failure" >&2
    exit 42
fi
if [ "${CRASH_TOOL-}" = "${0##*/}" ]; then
    kill -ABRT "$$"
fi
if [ "${0##*/}" = cppcheck ]; then
    echo "src/example.cpp:1:1: warning: synthetic diagnostic [test-warning]" >&2
else
    echo "src/example.cpp:1:1: warning: synthetic diagnostic [test-warning]"
fi
EOF
for command in clang-tidy run-clang-tidy clazy-standalone cppcheck; do
    cp "$tmpdir/bin/analyzer" "$tmpdir/bin/$command"
done
chmod +x "$tmpdir/bin/"*
export PATH="$tmpdir/bin:$PATH"
runner="$tmpdir/project/tools/analysis/run.sh"

FAIL_TOOL= CRASH_TOOL= sh "$runner" all "$tmpdir/build" > "$tmpdir/warnings.log" 2>&1
for report in clang-tidy clazy cppcheck; do
    grep -q 'synthetic diagnostic' "$tmpdir/build/analysis/$report.txt"
done

for analyzer in clang-tidy clazy cppcheck; do
    case "$analyzer" in
        clang-tidy) executable=run-clang-tidy ;;
        clazy) executable=clazy-standalone ;;
        cppcheck) executable=cppcheck ;;
    esac
    if output="$(FAIL_TOOL="$executable" sh "$runner" "$analyzer" "$tmpdir/build" 2>&1)"; then
        printf 'FAIL: %s returned success after an analyzer failure\n' "$analyzer" >&2
        exit 1
    fi
    if [[ "$output" != *"error: $analyzer failed"* ]]; then
        printf 'FAIL: %s did not explain its failed invocation\n%s\n' "$analyzer" "$output" >&2
        exit 1
    fi
done

if output="$(CRASH_TOOL=clazy-standalone sh "$runner" all "$tmpdir/build" 2>&1)"; then
    echo 'FAIL: all returned success after Clazy aborted' >&2
    exit 1
fi
[[ "$output" == *"error: clazy failed"* ]]
echo 'PASS: diagnostics remain nonfatal; analyzer failures and crashes fail explicitly'
