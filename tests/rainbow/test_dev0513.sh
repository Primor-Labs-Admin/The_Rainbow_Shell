#!/bin/sh
set -eu
src=$(cd "$1" && pwd); build=$(cd "$2" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$build"
# Actual native objects; the original host entry point is renamed only in a temporary test object.
objcopy --redefine-sym main=ct_dev0513_host_main CMakeFiles/TheRainbowShell.dir/src/field.c.o "$tmp/field.o"
objs=$(sed 's/ /\n/g' CMakeFiles/TheRainbowShell.dir/link.txt | grep '^CMakeFiles/TheRainbowShell.dir/.*\.o$' | grep -v '/src/field.c.o$')
"$cc" -O2 -DCT_DATAFREE -I"$src/src" -I"$3" -I"$src/snes" "$src/tests/ct_te_dev0513_test.c" "$tmp/field.o" $objs "$4" -lm -o "$tmp/check"
"$tmp/check"
sh "$src/tests/test_dev0512.sh" "$@"
