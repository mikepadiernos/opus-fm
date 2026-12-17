#!/bin/sh

# Run focused tests with ASan/UBSan or ThreadSanitizer.
#
# Usage:
#   tools/testing/sanitizers.sh [address|thread] [build-dir] [ctest arguments...]

set -eu

mode=${1:-address}
build=${2:-build-sanitizers}
[ "$#" -gt 0 ] && shift
[ "$#" -gt 0 ] && shift

root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"

case "$mode" in
    address)
        cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
            -DOPUSFM_ASAN_UBSAN=ON -DOPUSFM_THREAD_SANITIZER=OFF
        ;;
    thread)
        cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
            -DOPUSFM_ASAN_UBSAN=OFF -DOPUSFM_THREAD_SANITIZER=ON
        ;;
    *)
        echo "unsupported sanitizer mode: $mode" >&2
        exit 2
        ;;
esac

cmake --build "$build"
QT_QPA_PLATFORM=offscreen ctest --test-dir "$build" --output-on-failure "$@"
