#!/usr/bin/env bash
# Tests install.sh without building: package lists for each distribution
# family, option handling, and the configure failure report, using fake build
# tools.
set -euo pipefail

tmpdir="$(mktemp -d)"
trap 'rm -rf -- "$tmpdir"' EXIT
sed "s|/etc/os-release|$tmpdir/os-release|g" "$1" > "$tmpdir/install.sh"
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
    line="$(printf '%s\n' "$output" | grep -Fm1 "$required")" || return 1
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

help="$(run --help)"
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
[[ "$output" == *'installed Plasma Opus under /opt/opus'* ]]

# A custom build tree is not deleted when it isn't a CMake build tree.
mkdir -p "$tmpdir/notbuild"
touch "$tmpdir/notbuild/keep"
if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/notbuild" run --clean 2>&1)"; then exit 1; fi
[[ "$output" == *'refusing to delete'* && -f "$tmpdir/notbuild/keep" ]]

# Uninstalling needs the build tree's record of installed files.
if output="$(PATH="$tmpdir/bin:$PATH" OPUSFM_BUILD_DIR="$tmpdir/notbuild" run --uninstall 2>&1)"; then exit 1; fi
[[ "$output" == *'nothing to uninstall'* ]]
