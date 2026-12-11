#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_te_host_cache_test.c" -o "$tmp/host"
"$tmp/host"
sh "$src/tests/test_dev0517.sh" "$@"
