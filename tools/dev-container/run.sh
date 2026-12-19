#!/bin/sh
# Run a command in the headless Linux development container.
#
# Usage: tools/dev-container/run.sh [--rebuild] [command [args...]]
#
# Without a command, this opens an interactive shell. The repository is mounted
# at /src, and ccache data persists in a named Docker volume, limited to
# CCACHE_MAXSIZE (default: 20G); several Debug trees overflow ccache's 5 GiB
# default.
#
# The image is built from tools/dev-container/Containerfile, and rebuilt
# automatically when that file changes; --rebuild forces a rebuild, for example
# to pick up Fedora updates. A non-empty EXTRA_CA_FILE names a root certificate
# to trust while building, for networks that intercept TLS.

set -eu

image=plasma-opus-dev
ccache_volume=plasma-opus-ccache
sum_label=io.github.mikepadiernos.plasma-opus.containerfile-sum
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)

rebuild=0
if [ "${1-}" = "--rebuild" ]; then
    rebuild=1
    shift
fi

platform=$(docker version --format '{{.Server.Os}}/{{.Server.Arch}}')

containerfile_sum=$(cksum <"$here/Containerfile" | cut -d ' ' -f 1)
built_sum=$(docker image inspect --format "{{index .Config.Labels \"$sum_label\"}}" "$image" 2>/dev/null || true)

if [ "$rebuild" = 1 ] || [ "$built_sum" != "$containerfile_sum" ]; then
    # A forced rebuild starts from the current fedora:44 image and doesn't reuse
    # cached layers, so it installs the latest packages.
    fresh=
    if [ "$rebuild" = 1 ]; then
        fresh="--pull --no-cache"
    fi
    secret=
    extra_ca_sum=none
    if [ -n "${EXTRA_CA_FILE-}" ]; then
        secret="--secret=id=extra_ca,src=$EXTRA_CA_FILE"
        extra_ca_sum=$(cksum <"$EXTRA_CA_FILE" | cut -d ' ' -f 1)
    fi
    # shellcheck disable=SC2086
    docker build --platform "$platform" $fresh ${secret:+"$secret"} \
        --build-arg "CONTAINERFILE_SUM=$containerfile_sum" \
        --build-arg "EXTRA_CA_SUM=$extra_ca_sum" \
        -t "$image" -f "$here/Containerfile" "$here"
fi

if [ "$#" -eq 0 ]; then
    set -- bash
fi

tty_flags=-i
if [ -t 0 ] && [ -t 1 ]; then
    tty_flags=-it
fi

# CMake's KDEGitCommitHooks installs Git hooks that use container-only paths.
# Keep them out of the host checkout.
hooks_mount=
if [ -d "$root/.git/hooks" ]; then
    hooks_mount=--tmpfs=/src/.git/hooks
fi

exec docker run --rm "$tty_flags" \
    --platform "$platform" \
    --shm-size=1g \
    -v "$root:/src" \
    -v "$ccache_volume:/ccache" \
    -e "CCACHE_MAXSIZE=${CCACHE_MAXSIZE:-20G}" \
    ${hooks_mount:+"$hooks_mount"} \
    "$image" "$@"
