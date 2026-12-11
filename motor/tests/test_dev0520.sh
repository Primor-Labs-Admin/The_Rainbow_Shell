#!/bin/sh
set -eu
src=$(cd "$1" && pwd); build=$(cd "$2" && pwd); sdl=$(cd "$3" && pwd); lib=$4
cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$build"
objcopy --redefine-sym main=ct_dev0520_host_main CMakeFiles/TheRainbowShell.dir/src/field.c.o "$tmp/field.o"
objs=$(sed 's/ /\n/g' CMakeFiles/TheRainbowShell.dir/link.txt | grep '^CMakeFiles/TheRainbowShell.dir/.*\.o$' | grep -vE '/src/(field|audio)\.c\.o$')
"$cc" -O2 -DCT_DATAFREE -DCT_XLAT_NO_GWARP -DCT_TRS_ABALONE_ONLY -DCT_AUDIO_SPC_DEFAULT=1 -I"$src/src" -I"$sdl" -I"$src/snes" "$src/tests/ct_te_fresh_field_test.c" "$tmp/field.o" $objs "$lib" -lm -o "$tmp/fresh"
# Each invocation is a new executable process, with no inherited in-memory state.
"$tmp/fresh" produce "$tmp/checkpoint" > "$tmp/reference"
"$tmp/fresh" resume "$tmp/checkpoint" > "$tmp/resumed"
grep '^FRAME ' "$tmp/reference" > "$tmp/ref.frames"
grep '^FRAME ' "$tmp/resumed" > "$tmp/res.frames"
[ "$(wc -l < "$tmp/ref.frames")" -eq 32 ]
diff -u "$tmp/ref.frames" "$tmp/res.frames"
cat "$tmp/ref.frames"
grep '^NONZERO ' "$tmp/reference" "$tmp/resumed"
grep '^DEV05.20' "$tmp/reference" "$tmp/resumed"
echo 'DEV05.20: 32 frame state and PCM digest pairs equal in fresh processes'
sh "$src/tests/test_dev0519.sh" "$@"
