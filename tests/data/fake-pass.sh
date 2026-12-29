#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# A stand-in for pass in the Passwords tests: entries are stored unencrypted
# in PASSWORD_STORE_DIR, and every call is appended to calls.log there.
# shellcheck disable=SC2016

store=${PASSWORD_STORE_DIR:?}
printf '%s\n' "$*" >>"$store/../calls.log"
command=$1
shift
force=0
path=
while [ $# -gt 0 ]; do
    case $1 in
        --)
            shift
            break
            ;;
        --force | -f) force=1 ;;
        --recursive | -r) ;;
        --multiline | -m) ;;
        --path=*) path=${1#--path=} ;;
        *) break ;;
    esac
    shift
done

case $command in
    show)
        if [ ! -f "$store/$1.gpg" ]; then
            echo "Error: $1 is not in the password store." >&2
            exit 1
        fi
        cat "$store/$1.gpg"
        ;;
    insert)
        if [ -f "$store/$1.gpg" ] && [ $force = 0 ]; then
            echo "An entry already exists for $1." >&2
            exit 1
        fi
        mkdir -p "$(dirname "$store/$1.gpg")"
        cat >"$store/$1.gpg"
        ;;
    mv | cp)
        tool=mv
        [ "$command" = cp ] && tool="cp -r"
        if [ -d "$store/$1" ]; then
            mkdir -p "$(dirname "$store/$2")"
            $tool "$store/$1" "$store/$2"
        else
            mkdir -p "$(dirname "$store/$2.gpg")"
            $tool "$store/$1.gpg" "$store/$2.gpg"
        fi
        ;;
    rm)
        if [ -d "$store/$1" ]; then
            rm -r "$store/$1"
        else
            rm "$store/$1.gpg"
        fi
        ;;
    init)
        mkdir -p "$store/$path"
        printf '%s\n' "$@" >"$store/$path/.gpg-id"
        ;;
    git)
        [ "$1" = fail ] && {
            echo "fatal: no remote" >&2
            exit 128
        }
        exit 0
        ;;
    *)
        echo "Error: unknown command $command" >&2
        exit 1
        ;;
esac
