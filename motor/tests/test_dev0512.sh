#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_te_identity_test.c" -o "$tmp/identity"
"$tmp/identity"
sh "$src/tests/test_dev0510.sh" "$@"
