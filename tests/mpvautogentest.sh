#!/usr/bin/env bash
# Verifies Qt metadata is regenerated when cached mpv availability changes.
set -euo pipefail

source_dir="$1"
qt_dir="$2"
pkg_config="$3"
tmpdir="$(mktemp -d)"
trap 'rm -rf -- "$tmpdir"' EXIT

cat >"$tmpdir/check.cmake" <<'EOF'
file(READ "${info}" metadata)
string(JSON compilation GET "${metadata}" MOC_COMPILATION_FILE)
file(READ "${compilation}" generated)
string(FIND "${generated}" "moc_${class}.cpp" found)
if(enabled STREQUAL "ON" AND found EQUAL -1)
    message(FATAL_ERROR "Missing ${class} Qt metadata after enabling mpv.")
elseif(enabled STREQUAL "OFF" AND NOT found EQUAL -1)
    message(FATAL_ERROR "Unexpected ${class} Qt metadata after disabling mpv.")
endif()
EOF

configure() {
    cmake -S "$source_dir" -B "$tmpdir/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=OFF \
        -DCMAKE_AUTOGEN_ORIGIN_DEPENDS=OFF -DCMAKE_AUTOGEN_PARALLEL=1 \
        -DQt6_DIR="$qt_dir" -DPKG_CONFIG_EXECUTABLE="$pkg_config" \
        -DCMAKE_DISABLE_FIND_PACKAGE_Qt6OpenGLWidgets="$1" \
        >"$tmpdir/configure.log" 2>&1 || {
        cat "$tmpdir/configure.log"
        return 1
    }
    cmake --build "$tmpdir/build" --target opusfm_core_autogen opusfm_app_autogen -j1 \
        >"$tmpdir/build.log" 2>&1 || {
        cat "$tmpdir/build.log"
        return 1
    }
}

check_metadata() {
    local domain="$1" target="$2" class="$3" enabled="$4"
    cmake "-Dinfo=$tmpdir/build/src/$domain/CMakeFiles/${target}_autogen.dir/AutogenInfo.json" \
        "-Dclass=$class" "-Denabled=$enabled" -P "$tmpdir/check.cmake"
}

for enabled in OFF ON OFF ON; do
    disable=ON
    [[ "$enabled" == OFF ]] || disable=OFF
    configure "$disable"
    check_metadata core opusfm_core mpvplayer "$enabled"
    check_metadata app opusfm_app mpvvideowidget "$enabled"
done
