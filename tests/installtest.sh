#!/usr/bin/env bash
# Tests install.sh without building: package lists for each distribution
# family, option handling, and the configure failure report, using fake build
# tools.
set -euo pipefail

tmpdir="$(mktemp -d)"
trap 'rm -rf -- "$tmpdir"' EXIT
sed -e "s|/etc/os-release|$tmpdir/os-release|g" \
    -e "s|/usr/bin/pkg-config|$tmpdir/native/bin/pkg-config|g" "$1" > "$tmpdir/install.sh"
# The installer reads the Qt and KDE Frameworks minimums from CMakeLists.txt.
cp "$(dirname "$1")/CMakeLists.txt" "$tmpdir/CMakeLists.txt"

run() {
    HOME="$tmpdir/home" NO_COLOR=1 bash "$tmpdir/install.sh" "$@"
}

qt_min="$(sed -n 's/^set(QT_MIN_VERSION \(.*\))/\1/p' "$tmpdir/CMakeLists.txt")"
kf_min="$(sed -n 's/^set(KF_MIN_VERSION \(.*\))/\1/p' "$tmpdir/CMakeLists.txt")"
[[ -n "$qt_min" && -n "$kf_min" ]]

check() {
    local id="$1" like="$2" required="$3" optional="$4" output line
    printf 'ID=%s\nID_LIKE="%s"\n' "$id" "$like" > "$tmpdir/os-release"
    output="$(run --deps)"
    line="$(grep -Fm1 "$required" <<<"$output")" || return 1
    [[ "$output" == *"$optional"* ]] || return 1
    [[ "$output" == *"Package versions must meet the minimums above"* ]] || return 1
        [[ "$output" == *"Qt $qt_min+"* && "$output" == *"KDE Frameworks $kf_min+"* ]] || return 1
    printf '%s\n' "$line"
}

arch="$(check cachyos arch 'sudo pacman -S --needed' 'perl-image-exiftool')"
[[ " $arch " == *' solid '* && " $arch " == *' syntax-highlighting '* ]]
[[ " $arch " != *' ksolid '* && " $arch " != *' ksyntaxhighlighting '* ]]
[[ " $arch " == *' gettext '* && " $arch " == *' qt6-declarative '* ]]
[[ " $arch " == *' kglobalaccel '* && " $arch " == *' kstatusnotifieritem '* && " $arch " == *' plasma-activities '* ]]
[[ " $arch " == *' kcolorscheme '* && " $arch " == *' kjobwidgets '* && " $arch " == *' kpackage '* ]]

fedora="$(check fedora '' 'sudo dnf install' 'kf6-baloo-devel')"
[[ " $fedora " == *' kf6-solid-devel '* && " $fedora " == *' kf6-syntax-highlighting-devel '* ]]
[[ " $fedora " == *' kf6-kglobalaccel-devel '* && " $fedora " == *' plasma-activities-devel '* ]]
[[ " $fedora " != *' kf6-ksolid-devel '* && " $fedora " != *' kf6-ksyntaxhighlighting-devel '* ]]
[[ " $fedora " == *' qt6-qtdeclarative-devel '* && " $fedora " == *' qt6-qtbase-private-devel '* ]]
[[ " $fedora " == *' kf6-kcolorscheme-devel '* && " $fedora " == *' kf6-kpackage-devel '* ]]

debian="$(check debian '' 'sudo apt install' 'libkf6baloo-dev')"
[[ " $debian " == *' libkf6solid-dev '* && " $debian " == *' libkf6syntaxhighlighting-dev '* ]]
[[ " $debian " == *' libkf6statusnotifieritem-dev '* && " $debian " == *' libplasmaactivities-dev '* ]]
[[ " $debian " == *' qt6-declarative-dev '* && " $debian " == *' libkf6jobwidgets-dev '* ]]

suse="$(check opensuse-tumbleweed suse 'sudo zypper install' 'sudo zypper install konsole')"
[[ " $suse " == *' kf6-solid-devel '* && " $suse " == *' kf6-syntax-highlighting-devel '* ]]
[[ " $suse " == *' plasma6-activities-devel '* && " $suse " == *' kf6-extra-cmake-modules '* ]]

printf 'ID=unknown\n' > "$tmpdir/os-release"
output="$(run --deps)"
[[ "$output" == *'libarchive'* && "$output" == *'Network, Qml, Xml'* && "$output" == *'colorscheme'* ]]

verify_identity() (
    prefix="$tmpdir/install-prefix"
    DESKTOP_ID=org.kde.opusfilemanager.desktop
    APP_NAME='Plasma Opus File Manager'
    die() { printf 'error: %s\n' "$*" >&2; exit 1; }
    source <(sed -n '/^verify_installed_identity() {/,/^}/p' "$tmpdir/install.sh")
    verify_installed_identity
)

mkdir -p "$tmpdir/install-prefix/bin" "$tmpdir/install-prefix/share/applications"
printf '#!/bin/sh\nexit 0\n' > "$tmpdir/install-prefix/bin/opus-file-manager"
chmod +x "$tmpdir/install-prefix/bin/opus-file-manager"
ln -s opus-file-manager "$tmpdir/install-prefix/bin/opus-fm"
desktop="$tmpdir/install-prefix/share/applications/org.kde.opusfilemanager.desktop"
printf '[Desktop Entry]\nName=Plasma Opus\n' > "$desktop"
if output="$(verify_identity 2>&1)"; then
    echo 'Installer accepted the obsolete launcher name' >&2
    exit 1
fi
[[ "$output" == *'launcher name'* ]]
printf '[Desktop Entry]\nName=Plasma Opus File Manager\n' > "$desktop"
verify_identity
rm "$tmpdir/install-prefix/bin/opus-fm"
if output="$(verify_identity 2>&1)"; then exit 1; fi
[[ "$output" == *'opus-fm'* ]]
ln -s opus-file-manager "$tmpdir/install-prefix/bin/opus-fm"
rm "$tmpdir/install-prefix/bin/opus-file-manager"
if output="$(verify_identity 2>&1)"; then exit 1; fi
[[ "$output" == *'opus-file-manager'* ]]

refresh_caches() (
    prefix="$tmpdir/install-prefix"
    warn() { printf 'warning: %s\n' "$*" >&2; }
    source <(sed -n '/^refresh_desktop_db() {/,/^}/p' "$tmpdir/install.sh")
    PATH="$tmpdir/cache-tools:$PATH" refresh_desktop_db
)
mkdir -p "$tmpdir/cache-tools"
printf '#!/bin/sh\nexit 1\n' > "$tmpdir/cache-tools/update-desktop-database"
cp "$tmpdir/cache-tools/update-desktop-database" "$tmpdir/cache-tools/kbuildsycoca6"
chmod +x "$tmpdir/cache-tools/update-desktop-database" "$tmpdir/cache-tools/kbuildsycoca6"
output="$(refresh_caches 2>&1)"
if [[ "$output" != *'desktop application database'* || "$output" != *'kbuildsycoca6 --noincremental'* ]]; then
    echo 'Installer hid a failed launcher cache refresh' >&2
    exit 1
fi

help="$(run --help)"
[[ "$help" == *'Plasma Opus File Manager'* ]]
[[ "$help" == *'opus-fm'* && "$help" == *'opus-file-manager'* ]]
[[ "$help" == *'--file-chooser'* && "$help" == *'./install.sh --file-chooser'* ]]
[[ "$help" == *'--check'* && "$help" == *'--clean'* && "$help" == *'OPUSFM_BUILD_DIR'* ]]

if output="$(run --jobs 0 2>&1)"; then exit 1; fi
[[ "$output" == *'--jobs needs a positive number'* ]]
if output="$(run --bogus 2>&1)"; then exit 1; fi
[[ "$output" == *'unknown option: --bogus'* ]]

# Fake build tools: CMake fails to configure like a system missing KPackage
# and Qt Qml.
mkdir -p "$tmpdir/bin" "$tmpdir/home"
cat > "$tmpdir/bin/cmake" <<'EOF'
#!/bin/sh
if [ "$1" = --version ]; then echo "cmake version 3.30.0"; exit 0; fi
cat <<'LOG'
CMake Error at /usr/lib64/cmake/Qt6/Qt6Config.cmake:219 (message):
  Failed to find required Qt component "Qml".
CMake Error at /usr/share/ECM/find-modules/FindKF6.cmake:93 (find_package):
  Could not find a package configuration file provided by "KF6Package" with
  any of the following names:
LOG
exit 1
EOF
printf '#!/bin/sh\nexit 0\n' > "$tmpdir/bin/ninja"
cp "$tmpdir/bin/ninja" "$tmpdir/bin/c++"
chmod +x "$tmpdir/bin/cmake" "$tmpdir/bin/ninja" "$tmpdir/bin/c++"
printf 'ID=fedora\n' > "$tmpdir/os-release"

if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/build" run --check 2>&1)"; then exit 1; fi
[[ "$output" == *'Configuring failed.'* && "$output" == *'KF6Package'* && "$output" == *'Qt6Qml'* ]]
[[ "$output" == *'sudo dnf install '*'qt6-qtdeclarative-devel'* && "$output" == *'sudo dnf install '*'kf6-kpackage-devel'* ]]
[[ -f "$tmpdir/build/install-logs/configure.log" ]]

# A build tree that installed elsewhere is not reused for another prefix.
printf 'CMAKE_INSTALL_PREFIX:PATH=/opt/opus\nCMAKE_HOME_DIRECTORY:INTERNAL=%s\nCMAKE_GENERATOR:INTERNAL=Ninja\n' \
    "$tmpdir" > "$tmpdir/build/CMakeCache.txt"
touch "$tmpdir/build/install_manifest.txt"
if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/build" run 2>&1)"; then exit 1; fi
[[ "$output" == *'installed Plasma Opus File Manager under /opt/opus'* ]]

# A custom build tree is not deleted when it isn't a CMake build tree.
mkdir -p "$tmpdir/notbuild"
touch "$tmpdir/notbuild/keep"
if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/notbuild" run --clean 2>&1)"; then exit 1; fi
[[ "$output" == *'refusing to delete'* && -f "$tmpdir/notbuild/keep" ]]

# Uninstalling needs the build tree's record of installed files.
if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/notbuild" run --uninstall 2>&1)"; then exit 1; fi
[[ "$output" == *'nothing to uninstall'* ]]

# A PATH-selected pkg-config may miss system mpv and select an incompatible Qt.
unset CMAKE_PREFIX_PATH CMAKE_TOOLCHAIN_FILE Qt6_DIR Qt6_ROOT KF6CoreAddons_DIR ECM_DIR
unset PKG_CONFIG PKG_CONFIG_PATH PKG_CONFIG_LIBDIR PKG_CONFIG_SYSROOT_DIR
unset FAKE_PATH_HAS_MPV FAKE_NO_SYSTEM_MPV FAKE_OLD_SYSTEM_QT
mkdir -p "$tmpdir/native/bin" "$tmpdir/native/lib/cmake/Qt6" "$tmpdir/native/lib/cmake/KF6CoreAddons"
touch "$tmpdir/native/lib/cmake/Qt6/Qt6Config.cmake"
touch "$tmpdir/native/lib/cmake/KF6CoreAddons/KF6CoreAddonsConfig.cmake"
cat > "$tmpdir/bin/pkg-config" <<'EOF'
#!/bin/sh
[ "${FAKE_PATH_HAS_MPV:-0}" = 1 ]
EOF
cat > "$tmpdir/native/bin/pkg-config" <<'EOF'
#!/bin/sh
case "$1" in
    --exists) [ "${FAKE_NO_SYSTEM_MPV:-0}" != 1 ] ;;
    --atleast-version=*) [ "${FAKE_OLD_SYSTEM_QT:-0}" != 1 ] ;;
    --variable=libdir) printf '%s\n' "$FAKE_NATIVE_LIBDIR" ;;
    *) exit 1 ;;
esac
EOF
cat > "$tmpdir/bin/cmake" <<'EOF'
#!/usr/bin/env bash
if [ "$1" = --version ]; then echo "cmake version 3.30.0"; exit 0; fi
printf '%s\n' "$@" > "$FAKE_CMAKE_ARGS"
build=""
native=0
while [ "$#" -gt 0 ]; do
    case "$1" in
        -B) shift; build="$1" ;;
        -DPKG_CONFIG_EXECUTABLE="$FAKE_NATIVE_PKGCONFIG") native=1 ;;
    esac
    shift
done
printf 'CMAKE_CXX_COMPILER:FILEPATH=%s\nMPV_FOUND:INTERNAL=%s\nQt6OpenGLWidgets_DIR:PATH=%s\n' \
    "$FAKE_COMPILER" "$native" "$FAKE_NATIVE_LIBDIR/cmake/Qt6OpenGLWidgets" > "$build/CMakeCache.txt"
EOF
chmod +x "$tmpdir/bin/cmake" "$tmpdir/bin/pkg-config" "$tmpdir/native/bin/pkg-config"
export FAKE_NATIVE_LIBDIR="$tmpdir/native/lib"
export FAKE_NATIVE_PKGCONFIG="$tmpdir/native/bin/pkg-config"
export FAKE_COMPILER="$tmpdir/bin/c++"
export FAKE_CMAKE_ARGS="$tmpdir/cmake-args"

output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/fresh" run --check)"
grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"
grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"
[[ "$output" == *'✓ Embedded mpv playback'* ]]

output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/explicit" run --check \
    "-DPKG_CONFIG_EXECUTABLE:FILEPATH=$tmpdir/bin/pkg-config" 2>&1)"
grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE:FILEPATH=$tmpdir/bin/pkg-config" "$FAKE_CMAKE_ARGS"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
if grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"; then exit 1; fi
[[ "$output" == *'system pkg-config can find mpv'* ]]

output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/explicit-qt" run --check \
    '-DQt6_ROOT=/custom/qt' 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
if grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"; then exit 1; fi

output="$(PATH="$tmpdir/bin:$PATH" CMAKE_PREFIX_PATH=/custom \
    OPUSFM_BUILD_DIR="$tmpdir/environment" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
if grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"; then exit 1; fi

mkdir -p "$tmpdir/cached"
printf 'CMAKE_HOME_DIRECTORY:INTERNAL=%s\nCMAKE_GENERATOR:INTERNAL=Ninja\n' "$tmpdir" > "$tmpdir/cached/CMakeCache.txt"
output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/cached" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
if grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"; then exit 1; fi
[[ "$output" == *'system pkg-config can find mpv'* ]]

output="$(PATH="$tmpdir/bin:$PATH" FAKE_OLD_SYSTEM_QT=1 \
    OPUSFM_BUILD_DIR="$tmpdir/old-qt" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
[[ "$output" == *'system pkg-config can find mpv'* ]]

output="$(PATH="$tmpdir/bin:$PATH" FAKE_NO_SYSTEM_MPV=1 \
    OPUSFM_BUILD_DIR="$tmpdir/no-mpv" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
[[ "$output" != *'system pkg-config can find mpv'* ]]

output="$(PATH="$tmpdir/bin:$PATH" FAKE_PATH_HAS_MPV=1 \
    OPUSFM_BUILD_DIR="$tmpdir/path-mpv" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
if grep -Fxq -- "-DQt6_DIR=$FAKE_NATIVE_LIBDIR/cmake/Qt6" "$FAKE_CMAKE_ARGS"; then exit 1; fi

rm "$tmpdir/native/lib/cmake/Qt6/Qt6Config.cmake"
output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/no-native-qt" run --check 2>&1)"
if grep -Fxq -- "-DPKG_CONFIG_EXECUTABLE=$FAKE_NATIVE_PKGCONFIG" "$FAKE_CMAKE_ARGS"; then exit 1; fi
[[ "$output" == *'system pkg-config can find mpv'* ]]
