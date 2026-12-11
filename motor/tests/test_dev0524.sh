#!/bin/sh
set -eu
src=$(cd "$1" && pwd); build=$(cd "$2" && pwd); sdl=$(cd "$3" && pwd); lib=$4
cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$build"
objcopy --redefine-sym main=ct_dev0524_host_main CMakeFiles/TheRainbowShell.dir/src/field.c.o "$tmp/field.o"
objs=$(sed 's/ /\n/g' CMakeFiles/TheRainbowShell.dir/link.txt | grep '^CMakeFiles/TheRainbowShell.dir/.*\.o$' | grep -vE '/src/(field|audio)\.c\.o$')
"$cc" -O2 -DCT_DATAFREE -DCT_XLAT_NO_GWARP -DCT_TRS_ABALONE_ONLY -DCT_AUDIO_SPC_DEFAULT=1 -I"$src/src" -I"$sdl" -I"$src/snes" "$src/tests/ct_te_lab_lifecycle_test.c" "$tmp/field.o" $objs "$lib" -lm -o "$tmp/lab"
mkdir -m 700 "$tmp/data"
"$tmp/lab" "$tmp/data"
if [ "${CT_TE_LAB_ONLY:-0}" != 1 ]; then sh "$src/tests/test_dev0520.sh" "$@"; fi
