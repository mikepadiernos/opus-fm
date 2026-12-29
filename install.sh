#!/usr/bin/env bash
# Builds and installs Plasma Opus File Manager with its file chooser,
# KRunner and MCP helpers. The preferred command is opus-fm; opus-file-manager
# remains compatible. Each run rebuilds only what changed, and --uninstall
# removes exactly what the install wrote.
#
#   ./install.sh                 build and install for the current user (~/.local)
#   ./install.sh --default       ... and make it the default file manager
#   ./install.sh --file-chooser  ... and serve the system Open and Save dialogs
#   ./install.sh --system        build and install under /usr/local (uses sudo)
#   ./install.sh --check         check dependencies and optional features only
#   ./install.sh --deps          print the packages to install on this distribution
#   ./install.sh --uninstall     remove the install and restore Dolphin
#
# Run ./install.sh --help for all options.
set -euo pipefail

SRC_DIR="$(cd "$(dirname "$0")" && pwd)"
DEFAULT_BUILD_DIR="$SRC_DIR/build-plasma"
BUILD_DIR="${OPUSFM_BUILD_DIR:-$DEFAULT_BUILD_DIR}"
LOG_DIR="$BUILD_DIR/install-logs"
APP_ID="org.kde.opusfilemanager"
APP_NAME="Plasma Opus File Manager"
DESKTOP_ID="$APP_ID.desktop"
KWIN_SCRIPT_ID="opusfilemanager"
MIME_TYPES=(inode/directory)
ISSUES_URL="https://github.com/mikepadiernos/opus-fm/issues"
CMAKE_MIN_VERSION=3.25
# Rough peak memory of one compile job, used to cap the default job count.
JOB_MEMORY_KIB=$((1536 * 1024))

mode=install
scope=""
prefix=""
make_default=0
file_chooser=0
build_type=Release
jobs=""
clean=0
cmake_args=()

# ---------------------------------------------------------------------------
# Output
# ---------------------------------------------------------------------------

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
    BOLD=$'\033[1m' DIM=$'\033[2m' RED=$'\033[31m' GREEN=$'\033[32m'
    YELLOW=$'\033[33m' BLUE=$'\033[34m' RESET=$'\033[0m'
else
    BOLD="" DIM="" RED="" GREEN="" YELLOW="" BLUE="" RESET=""
fi

say() { printf '%s==>%s %s%s%s\n' "$BLUE$BOLD" "$RESET" "$BOLD" "$*" "$RESET"; }
note() { printf '    %s\n' "$*"; }
warn() { printf '%swarning:%s %s\n' "$YELLOW$BOLD" "$RESET" "$*" >&2; }
die() {
    printf '%serror:%s %s\n' "$RED$BOLD" "$RESET" "$*" >&2
    exit 1
}
heading() { printf '\n%s%s%s\n' "$BOLD" "$*" "$RESET"; }

usage() {
    awk 'NR > 1 && /^#/ { sub(/^# ?/, ""); print; next } NR > 1 { exit }' "$0"
    cat <<EOF

Where to install:
  --user             under ~/.local (default; no root needed)
  --system           under /usr/local, using sudo
  --prefix DIR       under DIR, using sudo only when DIR is not writable

Desktop integration:
  --default          make $APP_NAME the default handler
                     for folders and "Show in folder" (FileManager1) requests
  --file-chooser     answer the Open and Save dialogs of portal applications,
                     such as Flatpak and Snap apps; KDE's chooser stays the
                     fallback (per user; undone by --uninstall)

Build:
  --debug            build with CMAKE_BUILD_TYPE=Debug (default: Release)
  --jobs N, -j N     parallel compile jobs (default: one per CPU core, capped
                     so each job has about 1.5 GiB of available memory)
  --clean            delete the build tree first and build from scratch, for
                     example after changing the compiler
  -DNAME=VALUE       pass a setting to CMake, such as -DCMAKE_CXX_COMPILER=clang++

Other:
  --check            configure only: report missing dependencies and which
                     optional features the build will include
  --deps             print the build and optional packages and exit
  --uninstall        remove what this build tree installed, restore the
                     previous file chooser and folder handler, and remove the
                     KWin script and autostart entries the application added;
                     settings are kept
  -h, --help         show this help

Environment:
  OPUSFM_BUILD_DIR   build tree to use instead of ./build-plasma
  NO_COLOR           turn off coloured output
EOF
}

# ---------------------------------------------------------------------------
# Arguments
# ---------------------------------------------------------------------------

while [ $# -gt 0 ]; do
    case "$1" in
        --user) scope=user ;;
        --system) scope=system ;;
        --prefix)
            shift
            prefix="${1:-}"
            [ -n "$prefix" ] || die "--prefix needs a directory"
            scope=custom
            ;;
        --prefix=*)
            prefix="${1#*=}"
            [ -n "$prefix" ] || die "--prefix needs a directory"
            scope=custom
            ;;
        --default) make_default=1 ;;
        --file-chooser) file_chooser=1 ;;
        --debug) build_type=Debug ;;
        --jobs | -j)
            shift
            jobs="${1:-}"
            ;;
        --jobs=*) jobs="${1#*=}" ;;
        --clean) clean=1 ;;
        -D?*) cmake_args+=("$1") ;;
        --check) mode=check ;;
        --deps) mode=deps ;;
        --uninstall) mode=uninstall ;;
        -h | --help)
            usage
            exit 0
            ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done

if [ -n "$jobs" ]; then
    case "$jobs" in
        *[!0-9]* | 0) die "--jobs needs a positive number" ;;
    esac
fi

# ---------------------------------------------------------------------------
# Build tree helpers
# ---------------------------------------------------------------------------

# The value of a CMake cache entry, or nothing when there is no cache.
cache_value() {
    [ -f "$BUILD_DIR/CMakeCache.txt" ] || return 0
    sed -n "s/^$1:[A-Z]*=//p" "$BUILD_DIR/CMakeCache.txt" | head -n 1
}

# Whether a cache entry holds a found package directory or a true flag.
cache_found() {
    local value
    value="$(cache_value "$1")"
    [ -n "$value" ] && [ "${value%NOTFOUND}" = "$value" ] && [ "$value" != 0 ]
}

# The version of a CMake package found while configuring.
package_version() {
    local dir
    dir="$(cache_value "$1_DIR")"
    [ -n "$dir" ] || return 0
    cat "$dir/$1"ConfigVersion*.cmake 2>/dev/null |
        sed -n 's/^ *set(PACKAGE_VERSION "\([^"]*\)").*/\1/p' | head -n 1
}

project_setting() {
    [ -f "$SRC_DIR/CMakeLists.txt" ] || return 0
    sed -n "s/^set($1 \([^)]*\))/\1/p" "$SRC_DIR/CMakeLists.txt" | head -n 1
}

project_version() {
    [ -f "$SRC_DIR/CMakeLists.txt" ] || return 0
    sed -n 's/^project([^ ]* VERSION \([0-9.]*\).*/\1/p' "$SRC_DIR/CMakeLists.txt" | head -n 1
}

QT_MIN_VERSION="$(project_setting QT_MIN_VERSION)"
KF_MIN_VERSION="$(project_setting KF_MIN_VERSION)"

# ---------------------------------------------------------------------------
# Install prefix and privileges
# ---------------------------------------------------------------------------

case "$scope" in
    user) prefix="$HOME/.local" ;;
    system) prefix=/usr/local ;;
    custom) case "$prefix" in /*) ;; *) prefix="$PWD/$prefix" ;; esac ;;
    "")
        # Uninstalling removes the install from wherever this tree put it.
        prefix="$HOME/.local"
        if [ "$mode" = uninstall ] && [ -n "$(cache_value CMAKE_INSTALL_PREFIX)" ]; then
            prefix="$(cache_value CMAKE_INSTALL_PREFIX)"
        fi
        ;;
esac

prefix_writable() {
    local dir="$prefix"
    while [ ! -e "$dir" ]; do dir="$(dirname "$dir")"; done
    [ -w "$dir" ]
}

# Runs a command as root only when the prefix is not writable.
as_owner() {
    if prefix_writable; then
        "$@"
    else
        command -v sudo >/dev/null || die "$prefix is not writable and sudo is not available"
        sudo "$@"
    fi
}

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

KF_MODULES=(archive bookmarks colorscheme config configwidgets coreaddons crash
    dbusaddons filemetadata globalaccel guiaddons i18n iconthemes itemviews
    jobwidgets kio newstuff notifications package parts solid statusnotifieritem
    syntaxhighlighting texteditor widgetsaddons windowsystem xmlgui)
REQUIRED_TOKENS=(toolchain cmake ninja ecm gettext pkgconfig archive qt-base
    qt-private qt-qml qt-multimedia activities)

distro_family() {
    local ids=unknown
    if [ -r /etc/os-release ]; then
        # shellcheck disable=SC1091
        ids="$(. /etc/os-release && echo "${ID:-} ${ID_LIKE:-}")"
    fi
    case " $ids " in
        *" arch "* | *" manjaro "* | *" endeavouros "* | *" cachyos "*) echo arch ;;
        *" fedora "* | *" rhel "* | *" centos "* | *" nobara "*) echo fedora ;;
        *" debian "* | *" ubuntu "* | *" neon "* | *" linuxmint "* | *" pop "*) echo debian ;;
        *" opensuse"* | *" suse "* | *" sles "*) echo suse ;;
        *) echo unknown ;;
    esac
}

install_command() {
    case "$1" in
        arch) echo "sudo pacman -S --needed" ;;
        fedora) echo "sudo dnf install" ;;
        debian) echo "sudo apt install" ;;
        suse) echo "sudo zypper install" ;;
    esac
}

# The distribution package for a dependency token, or nothing when unknown.
package_for() {
    local family="$1" token="$2" module="${2#kf-}"
    case "$family:$token" in
        arch:toolchain) echo base-devel ;;
        arch:ninja) echo ninja ;;
        arch:ecm) echo extra-cmake-modules ;;
        arch:pkgconfig) echo pkgconf ;;
        arch:archive) echo libarchive ;;
        arch:qt-base | arch:qt-private | arch:qt-opengl) echo qt6-base ;;
        arch:qt-qml) echo qt6-declarative ;;
        arch:qt-multimedia) echo qt6-multimedia ;;
        arch:activities) echo plasma-activities ;;
        arch:kf-kio | arch:kf-solid | arch:kf-baloo | arch:kf-prison) echo "$module" ;;
        arch:kf-syntaxhighlighting) echo syntax-highlighting ;;
        arch:kf-*) echo "k$module" ;;
        arch:accounts) echo libaccounts-qt ;;
        arch:mpv) echo mpv ;;

        fedora:toolchain) echo gcc-c++ ;;
        fedora:ninja) echo ninja-build ;;
        fedora:ecm) echo extra-cmake-modules ;;
        fedora:pkgconfig) echo pkgconf-pkg-config ;;
        fedora:archive) echo libarchive-devel ;;
        fedora:qt-base | fedora:qt-opengl) echo qt6-qtbase-devel ;;
        fedora:qt-private) echo qt6-qtbase-private-devel ;;
        fedora:qt-qml) echo qt6-qtdeclarative-devel ;;
        fedora:qt-multimedia) echo qt6-qtmultimedia-devel ;;
        fedora:activities) echo plasma-activities-devel ;;
        fedora:kf-kio | fedora:kf-solid | fedora:kf-baloo | fedora:kf-prison) echo "kf6-$module-devel" ;;
        fedora:kf-syntaxhighlighting) echo kf6-syntax-highlighting-devel ;;
        fedora:kf-*) echo "kf6-k$module-devel" ;;
        fedora:accounts) echo libaccounts-qt6-devel ;;
        fedora:mpv) echo mpv-devel ;;

        debian:toolchain) echo build-essential ;;
        debian:ninja) echo ninja-build ;;
        debian:ecm) echo extra-cmake-modules ;;
        debian:pkgconfig) echo pkg-config ;;
        debian:archive) echo libarchive-dev ;;
        debian:qt-base) echo qt6-base-dev ;;
        debian:qt-private) echo qt6-base-private-dev ;;
        debian:qt-opengl) echo libqt6opengl6-dev ;;
        debian:qt-qml) echo qt6-declarative-dev ;;
        debian:qt-multimedia) echo qt6-multimedia-dev ;;
        debian:activities) echo libplasmaactivities-dev ;;
        debian:kf-*) echo "libkf6$module-dev" ;;
        debian:accounts) echo libaccounts-qt6-dev ;;
        debian:mpv) echo libmpv-dev ;;

        suse:toolchain) echo gcc-c++ ;;
        suse:ninja) echo ninja ;;
        suse:ecm) echo kf6-extra-cmake-modules ;;
        suse:gettext) echo gettext-tools ;;
        suse:pkgconfig) echo pkgconf ;;
        suse:archive) echo libarchive-devel ;;
        suse:qt-base) echo qt6-base-devel ;;
        suse:qt-private) echo qt6-base-private-devel ;;
        suse:qt-opengl) echo qt6-openglwidgets-devel ;;
        suse:qt-qml) echo qt6-declarative-devel ;;
        suse:qt-multimedia) echo qt6-multimedia-devel ;;
        suse:activities) echo plasma6-activities-devel ;;
        suse:kf-kio | suse:kf-solid | suse:kf-baloo | suse:kf-prison) echo "kf6-$module-devel" ;;
        suse:kf-syntaxhighlighting) echo kf6-syntax-highlighting-devel ;;
        suse:kf-*) echo "kf6-k$module-devel" ;;
        suse:mpv) echo mpv-devel ;;

        arch:* | fedora:* | debian:* | suse:*)
            case "$token" in cmake | gettext) echo "$token" ;; esac
            ;;
    esac
}

# The dependency token for a CMake package name reported as missing.
token_for_cmake_package() {
    case "$1" in
        ECM) echo ecm ;;
        LibArchive) echo archive ;;
        PlasmaActivities) echo activities ;;
        Gettext) echo gettext ;;
        PkgConfig) echo pkgconfig ;;
        AccountsQt6) echo accounts ;;
        Qt6Qml | Qt6Quick*) echo qt-qml ;;
        Qt6Multimedia*) echo qt-multimedia ;;
        Qt6OpenGL*) echo qt-opengl ;;
        Qt6*Private) echo qt-private ;;
        Qt6*) echo qt-base ;;
        KF6) ;;
        KF6*) printf 'kf-%s\n' "$(printf '%s' "${1#KF6}" | tr '[:upper:]' '[:lower:]')" ;;
    esac
}

# Prints the packages for a list of tokens, one install command per line.
packages_for() {
    local family="$1" token package packages=()
    shift
    for token in "$@"; do
        package="$(package_for "$family" "$token")"
        [ -z "$package" ] && continue
        case " ${packages[*]-} " in *" $package "*) ;; *) packages+=("$package") ;; esac
    done
    echo "${packages[*]-}"
}

# Optional tools the application looks for when a feature is used.
RUNTIME_TOOLS=(
    "konsole|embedded terminal|konsole|konsole-part|konsole|konsole"
    "exiftool|media metadata editing|perl-image-exiftool|perl-Image-ExifTool|libimage-exiftool-perl|exiftool"
    "rclone|cloud sync and rclone drives|rclone|rclone|rclone|rclone"
    "sshfs|SSHFS drives|sshfs|fuse-sshfs|sshfs|sshfs"
    "mount.davfs|WebDAV drives through davfs2|davfs2|davfs2|davfs2|davfs2"
    "rsync|folder sync with rsync|rsync|rsync|rsync|rsync"
    "gpg|encryption and signatures|gnupg|gnupg2|gnupg|gpg2"
    "7z|7-Zip archives|7zip|7zip|7zip|7zip"
)

runtime_package() {
    local family="$1" entry="$2" arch fedora debian suse
    IFS='|' read -r _ _ arch fedora debian suse <<<"$entry"
    case "$family" in
        arch) echo "$arch" ;;
        fedora) echo "$fedora" ;;
        debian) echo "$debian" ;;
        suse) echo "$suse" ;;
    esac
}

# Whether an optional tool is available; the embedded terminal only needs
# Konsole's KPart, which some distributions package without the application.
tool_present() {
    local part
    command -v "$1" >/dev/null && return 0
    [ "$1" = konsole ] || return 1
    for part in /usr/lib*/qt6/plugins/kf6/parts/konsolepart.so \
        /usr/lib/*/qt6/plugins/kf6/parts/konsolepart.so \
        "$prefix"/lib*/qt6/plugins/kf6/parts/konsolepart.so; do
        [ -e "$part" ] && return 0
    done
    return 1
}

print_deps() {
    local family command token tokens=() kf_tokens=() feature entry packages
    family="$(distro_family)"
    command="$(install_command "$family")"
    for token in "${KF_MODULES[@]}"; do kf_tokens+=("kf-$token"); done

    heading "Required to build"
    note "A C++20 compiler, CMake $CMAKE_MIN_VERSION+, Ninja, Qt $QT_MIN_VERSION+ built with Jalali"
    note "calendar support, KDE Frameworks $KF_MIN_VERSION+, Plasma Activities and libarchive."
    if [ "$family" = unknown ]; then
        note "Unrecognised distribution: install the development packages of"
        note "Extra CMake Modules, gettext, pkg-config, libarchive, Plasma Activities,"
        note "Qt 6 (Core, Gui, Widgets, DBus, Concurrent, Multimedia, MultimediaWidgets,"
        note "Network, Qml, Xml, Test and the private Gui headers) and these KDE"
        note "Frameworks: ${KF_MODULES[*]}."
    else
        printf '    %s%s %s%s\n' "$GREEN" "$command" \
            "$(packages_for "$family" "${REQUIRED_TOKENS[@]}" "${kf_tokens[@]}")" "$RESET"
    fi

    heading "Optional features, detected when configuring"
    for feature in "kf-baloo|indexed search with Baloo" \
        "kf-prison|QR codes for links shared on the local network" \
        "accounts|files of KDE Online Accounts" \
        "mpv qt-opengl|embedded mpv playback in previews and the gallery"; do
        read -r -a tokens <<<"${feature%%|*}"
        packages="$(packages_for "$family" "${tokens[@]}")"
        printf '    %-52s %s%s%s\n' "${feature#*|}:" "$GREEN" \
            "${packages:+$command $packages}" "$RESET"
        [ -n "$packages" ] || note "  (install its development files)"
    done

    heading "Optional tools, looked up when a feature is used"
    for entry in "${RUNTIME_TOOLS[@]}"; do
        IFS='|' read -r _ feature _ <<<"$entry"
        packages="$(runtime_package "$family" "$entry")"
        printf '    %-52s %s%s%s\n' "$feature:" "$GREEN" "${packages:+$command $packages}" "$RESET"
    done
    note "kio-extras adds thumbnails and SFTP, SMB and other remote folders;"
    note "kio-gdrive and kaccounts-providers add online account folders."
    note "Document previews and media playback may need more KParts or Qt"
    note "Multimedia backends. Package versions must meet the minimums above."
}

check_tools() {
    local missing=() version
    command -v cmake >/dev/null || missing+=(cmake)
    command -v ninja >/dev/null || command -v ninja-build >/dev/null || missing+=(ninja)
    if [ -z "${CXX:-}" ] && ! command -v c++ >/dev/null && ! command -v g++ >/dev/null &&
        ! command -v clang++ >/dev/null; then
        missing+=("C++ compiler")
    fi
    if [ ${#missing[@]} -gt 0 ]; then
        printf '%serror:%s missing build tools: %s\n' "$RED$BOLD" "$RESET" "${missing[*]}" >&2
        print_deps >&2
        exit 1
    fi
    version="$(cmake --version | sed -n 's/^cmake version \([0-9.]*\).*/\1/p')"
    if [ "$(printf '%s\n%s\n' "$CMAKE_MIN_VERSION" "$version" | sort -V | head -n 1)" != "$CMAKE_MIN_VERSION" ]; then
        die "CMake $version is too old; $APP_NAME needs CMake $CMAKE_MIN_VERSION or later"
    fi
}

# ---------------------------------------------------------------------------
# Configure, build and install
# ---------------------------------------------------------------------------

# Runs a command, appending its output to a log; on a terminal, Ninja's
# progress lines overwrite each other while other output scrolls normally.
run_logged() {
    local log="$1"
    shift
    "$@" 2>&1 | tee -a "$log" | show_progress
}

show_progress() {
    if [ ! -t 1 ]; then
        cat
        return
    fi
    local line width
    width="$(tput cols 2>/dev/null || echo 80)"
    while IFS= read -r line; do
        case "$line" in
            \[[0-9]*/[0-9]*\]\ *) printf '\r\033[K%s%s%s' "$DIM" "${line:0:$((width - 1))}" "$RESET" ;;
            *) printf '\r\033[K%s\n' "$line" ;;
        esac
    done
    printf '\r\033[K'
}

prepare_build_tree() {
    local old_prefix home generator saved=""
    old_prefix="$(cache_value CMAKE_INSTALL_PREFIX)"
    if [ "$mode" = install ] && [ -f "$BUILD_DIR/install_manifest.txt" ] &&
        [ -n "$old_prefix" ] && [ "$old_prefix" != "$prefix" ]; then
        die "this build tree installed $APP_NAME under $old_prefix. Run './install.sh --uninstall' to remove that install first, or set OPUSFM_BUILD_DIR to a separate build tree to keep both."
    fi

    home="$(cache_value CMAKE_HOME_DIRECTORY)"
    generator="$(cache_value CMAKE_GENERATOR)"
    if [ "$clean" = 0 ] && [ -f "$BUILD_DIR/CMakeCache.txt" ] &&
        { [ "$home" != "$SRC_DIR" ] || [ "$generator" != Ninja ]; }; then
        [ "$BUILD_DIR" = "$DEFAULT_BUILD_DIR" ] ||
            die "$BUILD_DIR was configured for $home with $generator; pass --clean or choose another OPUSFM_BUILD_DIR"
        warn "the build tree was configured for $home with $generator; starting a fresh one"
        clean=1
    fi

    if [ "$clean" = 1 ] && [ -e "$BUILD_DIR" ]; then
        [ -f "$BUILD_DIR/CMakeCache.txt" ] || [ -z "$(ls -A "$BUILD_DIR")" ] ||
            die "refusing to delete $BUILD_DIR: it is not a CMake build tree"
        say "Removing the build tree $BUILD_DIR"
        # Keep the record of installed files so --uninstall still works.
        if [ -f "$BUILD_DIR/install_manifest.txt" ]; then
            saved="$(mktemp)"
            cp "$BUILD_DIR/install_manifest.txt" "$saved"
        fi
        rm -rf -- "$BUILD_DIR"
        mkdir -p "$BUILD_DIR"
        [ -z "$saved" ] || mv "$saved" "$BUILD_DIR/install_manifest.txt"
    fi
    mkdir -p "$LOG_DIR"
}

missing_cmake_packages() {
    {
        sed -n 's/.*provided by "\([^"]*\)".*/\1/p' "$1"
        sed -n 's/.*Failed to find required Qt component "\([^"]*\)".*/Qt6\1/p' "$1"
        sed -n 's/.*Could NOT find \([A-Za-z0-9_]*\).*/\1/p' "$1"
        sed -n '/REQUIRED packages have not been found/,/^-- [A-Z]/s/^ \* \([A-Za-z0-9_]*\).*/\1/p' "$1"
    } | awk 'NF && $0 != "KF6" && !seen[$0]++'
}

outdated_cmake_packages() {
    sed -n 's/.*for package "\([^"]*\)" that is compatible with requested version "\([^"]*\)".*/\1 (needs \2 or later)/p' "$1" |
        awk '!seen[$0]++'
}

configure_failed() {
    local log="$1" family missing outdated name token tokens=() packages
    family="$(distro_family)"
    missing="$(missing_cmake_packages "$log")"
    outdated="$(outdated_cmake_packages "$log")"
    printf '\n%sConfiguring failed.%s\n' "$RED$BOLD" "$RESET"
    if [ -n "$missing" ]; then
        heading "Missing packages"
        while IFS= read -r name; do
            note "$name"
            token="$(token_for_cmake_package "$name")"
            [ -z "$token" ] || tokens+=("$token")
        done <<<"$missing"
    fi
    if [ -n "$outdated" ]; then
        heading "Packages older than required"
        while IFS= read -r name; do note "$name"; done <<<"$outdated"
    fi
    if [ -z "$missing$outdated" ]; then
        heading "CMake reported"
        sed -n '/^CMake Error/,/^$/p' "$log" | head -n 25 | sed 's/^/    /'
    fi
    packages="$(packages_for "$family" "${tokens[@]-}")"
    if [ -n "$packages" ]; then
        heading "Install them with"
        printf '    %s%s %s%s\n' "$GREEN" "$(install_command "$family")" "$packages" "$RESET"
    fi
    echo
    note "Run ./install.sh --deps for every build and optional package."
    note "Full log: $log"
    exit 1
}

# Select native Qt and pkg-config for a fresh build when PATH hides system mpv.
prefer_native_mpv_toolchain() {
    local arg libdir module
    [ ! -f "$BUILD_DIR/CMakeCache.txt" ] || return 0
    [ -z "${CMAKE_PREFIX_PATH:-}${CMAKE_TOOLCHAIN_FILE:-}${Qt6_DIR:-}${Qt6_ROOT:-}${KF6CoreAddons_DIR:-}${ECM_DIR:-}${PKG_CONFIG:-}${PKG_CONFIG_PATH:-}${PKG_CONFIG_LIBDIR:-}${PKG_CONFIG_SYSROOT_DIR:-}" ] || return 0
    for arg in "${cmake_args[@]}"; do
        case "$arg" in
            -DQt6*_DIR=* | -DQt6*_DIR:* | -DQt6*_ROOT=* | -DQt6*_ROOT:* | -DKF6*_DIR=* | -DKF6*_DIR:* | \
                -DECM_DIR=* | -DECM_DIR:* | -DPKG_CONFIG_EXECUTABLE=* | -DPKG_CONFIG_EXECUTABLE:* | \
                -DCMAKE_PREFIX_PATH=* | -DCMAKE_PREFIX_PATH:* | -DCMAKE_TOOLCHAIN_FILE=* | -DCMAKE_TOOLCHAIN_FILE:* | \
                -DCMAKE_FIND_ROOT_PATH=* | -DCMAKE_FIND_ROOT_PATH:* | -DCMAKE_SYSROOT=* | -DCMAKE_SYSROOT:*)
                return 0
                ;;
        esac
    done
    command -v pkg-config >/dev/null || return 0
    pkg-config --exists mpv 2>/dev/null && return 0
    [ -x /usr/bin/pkg-config ] || return 0
    /usr/bin/pkg-config --exists mpv 2>/dev/null || return 0
    for module in Qt6Core Qt6Concurrent Qt6Gui Qt6Widgets Qt6DBus Qt6Test Qt6Multimedia \
        Qt6MultimediaWidgets Qt6Network Qt6Qml Qt6Xml Qt6OpenGL Qt6OpenGLWidgets; do
        /usr/bin/pkg-config "--atleast-version=$QT_MIN_VERSION" "$module" 2>/dev/null || return 0
    done
    libdir="$(/usr/bin/pkg-config --variable=libdir Qt6Core)" || return 0
    [ -f "$libdir/cmake/Qt6/Qt6Config.cmake" ] || return 0
    [ -f "$libdir/cmake/KF6CoreAddons/KF6CoreAddonsConfig.cmake" ] || return 0
    note "Using system Qt and pkg-config to discover the installed mpv library."
    cmake_args+=("-DQt6_DIR=$libdir/cmake/Qt6" "-DPKG_CONFIG_EXECUTABLE=/usr/bin/pkg-config")
}

configure() {
    local log="$LOG_DIR/configure.log"
    say "Configuring a $build_type build for $prefix"
    : >"$log"
    prefer_native_mpv_toolchain
    if ! cmake -S "$SRC_DIR" -B "$BUILD_DIR" -G Ninja \
        -DCMAKE_BUILD_TYPE="$build_type" \
        -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DBUILD_TESTING=OFF \
        ${cmake_args[@]+"${cmake_args[@]}"} >>"$log" 2>&1; then
        configure_failed "$log"
    fi
}

feature_line() {
    if [ "$1" = 1 ]; then
        printf '    %s✓%s %s\n' "$GREEN" "$RESET" "$2"
    else
        printf '    %s✗%s %s %s(%s)%s\n' "$YELLOW" "$RESET" "$2" "$DIM" "$3" "$RESET"
    fi
}

report_features() {
    local on entry tool feature found=() missing=()
    heading "Toolchain"
    toolchain_report
    heading "Optional features in this build"
    on=0
    cache_found KF6Baloo_DIR && on=1
    feature_line $on "Indexed search" "needs Baloo development files"
    on=0
    cache_found KF6Prison_DIR && on=1
    feature_line $on "QR codes for local network links" "needs KF6 Prison development files"
    on=0
    cache_found AccountsQt6_DIR && on=1
    feature_line $on "KDE Online Accounts folders" "needs AccountsQt6 development files"
    on=0
    cache_found MPV_FOUND && cache_found Qt6OpenGLWidgets_DIR && on=1
    feature_line $on "Embedded mpv playback" "needs libmpv and Qt OpenGL Widgets development files"
    if [ "$on" = 0 ] && ! cache_found MPV_FOUND && [ -x /usr/bin/pkg-config ] &&
        /usr/bin/pkg-config --exists mpv 2>/dev/null; then
        warn "system pkg-config can find mpv, but the selected build configuration cannot; see docs/development/README.md#native-qt-discovery"
    fi
    on=0
    cache_found GETTEXT_MSGFMT_EXECUTABLE && on=1
    feature_line $on "Translations" "needs gettext's msgfmt"
    for entry in "${RUNTIME_TOOLS[@]}"; do
        IFS='|' read -r tool feature _ <<<"$entry"
        if tool_present "$tool"; then found+=("$tool"); else missing+=("$tool"); fi
    done
    heading "Optional tools"
    [ ${#found[@]} -eq 0 ] || note "${GREEN}found:${RESET}     ${found[*]}"
    [ ${#missing[@]} -eq 0 ] || note "${YELLOW}not found:${RESET} ${missing[*]} ${DIM}(see ./install.sh --deps)${RESET}"
}

toolchain_report() {
    local compiler distro=""
    compiler="$(cache_value CMAKE_CXX_COMPILER)"
    if [ -r /etc/os-release ]; then
        # shellcheck disable=SC1091
        distro="$(. /etc/os-release && echo "${PRETTY_NAME:-}")"
    fi
    note "distribution : ${distro:-unknown}"
    note "compiler     : $("${compiler:-c++}" --version 2>/dev/null | head -n 1)"
    note "CMake        : $(cmake --version | head -n 1 | sed 's/^cmake version //')"
    note "Qt           : $(package_version Qt6Core)"
    note "Frameworks   : $(package_version KF6CoreAddons)"
}

default_jobs() {
    local cores available by_memory
    cores="$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
    available="$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo 2>/dev/null || true)"
    if [ -n "$available" ]; then
        by_memory=$((available / JOB_MEMORY_KIB))
        [ "$by_memory" -ge 1 ] || by_memory=1
        [ "$by_memory" -ge "$cores" ] || cores="$by_memory"
    fi
    echo "$cores"
}

ran_out_of_memory() {
    grep -qE 'Killed signal terminated program|internal compiler error: Killed|virtual memory exhausted|out of memory allocating|[Cc]annot allocate memory' "$1"
}

build() {
    local log="$LOG_DIR/build.log"
    : >"$log"
    say "Building with $1 parallel job$([ "$1" = 1 ] || echo s)"
    run_logged "$log" cmake --build "$BUILD_DIR" --parallel "$1"
}

build_failed() {
    local log="$LOG_DIR/build.log" errors
    printf '\n%sThe build failed.%s\n' "$RED$BOLD" "$RESET"
    errors="$(grep -E '(^|: )(fatal )?error:' "$log" | awk '!seen[$0]++' | head -n 8)"
    if [ -n "$errors" ]; then
        heading "First errors"
        printf '%s\n' "$errors" | sed 's/^/    /'
    fi
    if ran_out_of_memory "$log"; then
        heading "Out of memory"
        note "The compiler ran out of memory even with one job. Close other"
        note "applications or add swap, then run the installer again."
    fi
    heading "Toolchain"
    toolchain_report
    echo
    note "Full log: $log"
    note "Run the installer again to resume. If the error persists on the latest"
    note "main, report it at $ISSUES_URL"
    note "with the toolchain above and the log."
    exit 1
}

install_files() {
    local log="$LOG_DIR/install.log" count
    say "Installing to $prefix"
    : >"$log"
    if ! as_owner cmake --install "$BUILD_DIR" >>"$log" 2>&1; then
        printf '\n%sInstalling failed.%s\n' "$RED$BOLD" "$RESET"
        tail -n 15 "$log" | sed 's/^/    /'
        note "Full log: $log"
        exit 1
    fi
    count="$(grep -c . "$BUILD_DIR/install_manifest.txt" 2>/dev/null || true)"
    note "${count:-0} files installed or up to date"
    remove_obsolete_icons
}

# Earlier versions installed fixed-size icons with the previous artwork; icon
# loaders prefer them over the scalable icon at those sizes.
remove_obsolete_icons() {
    local size icon
    for size in 16x16 22x22 32x32; do
        icon="$prefix/share/icons/hicolor/$size/apps/$APP_ID.svg"
        if [ -f "$icon" ]; then
            as_owner rm -f -- "$icon"
            note "removed the obsolete icon $icon"
        fi
    done
}

# Checks the launcher's public name and both executable names under $prefix;
# exits with a diagnostic when an installed artifact is missing or stale.
verify_installed_identity() {
    local executable desktop="$prefix/share/applications/$DESKTOP_ID"
    for executable in opus-file-manager opus-fm; do
        [ -x "$prefix/bin/$executable" ] ||
            die "installed command $prefix/bin/$executable is missing or not executable"
    done
    [ -r "$desktop" ] || die "installed launcher $desktop is missing or unreadable"
    grep -Fxq -- "Name=$APP_NAME" "$desktop" ||
        die "installed launcher name is not $APP_NAME ($desktop)"
}

# ---------------------------------------------------------------------------
# Desktop integration
# ---------------------------------------------------------------------------

DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
# A per-user D-Bus activation file, found before system ones, so requests such
# as "Show in folder" start the application when no file manager is running.
FM1_SERVICE="$DATA_HOME/dbus-1/services/$APP_ID.FileManager1.service"

refresh_desktop_db() {
    local applications="$prefix/share/applications"
    if command -v update-desktop-database >/dev/null &&
        ! update-desktop-database -q "$applications" 2>/dev/null; then
        warn "could not refresh the desktop application database for $applications"
    fi
    # Uninstalling can leave a cache that describes no applications.
    if [ -f "$applications/mimeinfo.cache" ] &&
        [ -z "$(find "$applications" -name '*.desktop' -print -quit 2>/dev/null)" ]; then
        as_owner rm -f -- "$applications/mimeinfo.cache"
    fi
    if command -v kbuildsycoca6 >/dev/null &&
        ! kbuildsycoca6 --noincremental >/dev/null 2>&1; then
        warn "could not refresh KDE's application cache; run 'kbuildsycoca6 --noincremental' if the launcher still shows an old name"
    fi
}

set_default_handler() {
    mkdir -p "$(dirname "$FM1_SERVICE")"
    printf '[D-BUS Service]\nName=org.freedesktop.FileManager1\nExec=%s/bin/opus-file-manager --file-manager-service\n' \
        "$prefix" >"$FM1_SERVICE"
    note "file manager service: $FM1_SERVICE"
    if ! command -v xdg-mime >/dev/null; then
        warn "xdg-mime not found; choose $APP_NAME in System Settings > Default Applications"
        return
    fi
    for mime in "${MIME_TYPES[@]}"; do xdg-mime default "$DESKTOP_ID" "$mime"; done
}

restore_default_handler() {
    if [ -f "$FM1_SERVICE" ] && grep -q 'opus-file-manager --file-manager-service' "$FM1_SERVICE"; then
        rm -f -- "$FM1_SERVICE"
        note "removed the file manager service $FM1_SERVICE"
    fi
    command -v xdg-mime >/dev/null || return 0
    for mime in "${MIME_TYPES[@]}"; do
        [ "$(xdg-mime query default "$mime" 2>/dev/null)" = "$DESKTOP_ID" ] || continue
        if [ -n "$(find /usr/share/applications /usr/local/share/applications \
            "$DATA_HOME/applications" -name org.kde.dolphin.desktop 2>/dev/null)" ]; then
            xdg-mime default org.kde.dolphin.desktop "$mime"
            note "folders open in Dolphin again"
        else
            note "choose a new folder handler in System Settings > Default Applications"
        fi
    done
}

# Removes per-user files the application wrote at runtime that would point at the
# removed install. Settings and session state are kept.
remove_user_integrations() {
    local file
    for file in "$CONFIG_HOME/autostart/$APP_ID-cloud-sync.desktop" \
        "$CONFIG_HOME/autostart/$APP_ID-remote-drives.desktop"; do
        if [ -f "$file" ]; then
            rm -f -- "$file"
            note "removed the autostart entry $file"
        fi
    done
    if [ -d "$DATA_HOME/kwin/scripts/$KWIN_SCRIPT_ID" ]; then
        if command -v dbus-send >/dev/null; then
            dbus-send --session --dest=org.kde.KWin /Scripting \
                org.kde.kwin.Scripting.unloadScript "string:$KWIN_SCRIPT_ID" >/dev/null 2>&1 || true
        fi
        if ! command -v kpackagetool6 >/dev/null ||
            ! kpackagetool6 --type KWin/Script --remove "$KWIN_SCRIPT_ID" >/dev/null 2>&1; then
            rm -rf -- "${DATA_HOME:?}/kwin/scripts/$KWIN_SCRIPT_ID"
        fi
        if command -v kwriteconfig6 >/dev/null; then
            kwriteconfig6 --file kwinrc --group Plugins --key "${KWIN_SCRIPT_ID}Enabled" --delete || true
        fi
        note "removed the $APP_NAME KWin script"
    fi
}

# Restarts D-Bus activated helpers so their next request uses this install.
stop_helpers() {
    command -v pkill >/dev/null || return 0
    pkill -x opus-file-manager-krunner 2>/dev/null || true
}

running_note() {
    if command -v pgrep >/dev/null && pgrep -x opus-file-manager >/dev/null 2>&1; then
        note "${YELLOW}$APP_NAME is running; restart it to use this version.${RESET}"
    fi
}

# ---------------------------------------------------------------------------
# Modes
# ---------------------------------------------------------------------------

uninstall() {
    local manifest="$BUILD_DIR/install_manifest.txt" count
    [ -f "$manifest" ] ||
        die "nothing to uninstall: $manifest is missing. Use the build tree that installed $APP_NAME (OPUSFM_BUILD_DIR)."

    say "Restoring the previous file chooser"
    if [ -x "$prefix/bin/opus-file-manager" ]; then
        "$prefix/bin/opus-file-manager" --uninstall-portal ||
            warn "could not restore the previous file chooser"
    fi

    say "Removing the files installed under $prefix"
    count="$(grep -c . "$manifest" || true)"
    tr '\n' '\0' <"$manifest" | as_owner xargs -0 -r rm -f --
    as_owner rm -f -- "$manifest"
    note "${count:-0} files removed"
    stop_helpers

    say "Removing desktop integration"
    restore_default_handler
    remove_user_integrations
    refresh_desktop_db
    running_note

    printf '\n%s%s is uninstalled.%s Your settings are kept, and the build\n' "$GREEN$BOLD" "$APP_NAME" "$RESET"
    echo "tree in $BUILD_DIR stays until you delete it."
}

install_plasma_opus() {
    local version
    check_tools
    prepare_build_tree
    configure
    report_features
    [ "$mode" = install ] || exit 0

    echo
    [ -n "$jobs" ] || jobs="$(default_jobs)"
    if ! build "$jobs"; then
        if ran_out_of_memory "$LOG_DIR/build.log" && [ "$jobs" -gt 1 ]; then
            warn "the compiler ran out of memory; retrying with one job"
            build 1 || build_failed
        else
            build_failed
        fi
    fi

    install_files
    verify_installed_identity
    refresh_desktop_db
    stop_helpers

    if [ "$make_default" = 1 ]; then
        say "Making $APP_NAME the default file manager"
        set_default_handler
    fi
    if [ "$file_chooser" = 1 ]; then
        say "Serving the system file chooser"
        "$prefix/bin/opus-fm" --install-portal ||
            warn "file chooser setup failed; applications keep their current chooser"
    fi

    version="$(project_version)"
    printf '\n%s%s %s is installed under %s%s\n' "$GREEN$BOLD" "$APP_NAME" "$version" "$prefix" "$RESET"
    note "opus-fm                    the file manager"
    note "opus-file-manager          compatibility command for the same application"
    note "opus-file-manager-portal   the system file chooser backend"
    note "opus-file-manager-krunner  workspaces and Favorites in KRunner"
    note "opus-file-manager-mcp      the MCP server for AI assistants"
    if command -v xdg-mime >/dev/null; then
        note "folder handler: $(xdg-mime query default inode/directory 2>/dev/null || echo none)"
    fi
    running_note
    case ":$PATH:" in
        *":$prefix/bin:"*) ;;
        *) note "$prefix/bin is not on PATH; the launcher entry works regardless." ;;
    esac
    [ "$make_default" = 1 ] || note "Run './install.sh --default' to open folders in $APP_NAME by default."
    [ "$file_chooser" = 1 ] || note "Run './install.sh --file-chooser' to use it for Open and Save dialogs."
}

case "$mode" in
    deps) print_deps ;;
    uninstall) uninstall ;;
    install | check) install_plasma_opus ;;
esac
