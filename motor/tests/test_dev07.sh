#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" -I"$3" "$src/tests/ct_te_dev07_test.c" "$src/src/settings.c" "$src/src/vis25d.c" "$4" -lm -o "$tmp/native"
"$tmp/native"
if [ "${CT_TE_NEW_ONLY:-0}" != 1 ]; then sh "$src/tests/test_dev06.sh" "$@"; fi
