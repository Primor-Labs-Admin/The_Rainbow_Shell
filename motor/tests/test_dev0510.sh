#!/bin/sh
set -eu
src=$(cd "$1" && pwd); build=$(cd "$2" && pwd); sdl=$(cd "$3" && pwd); lib=$4
cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cd "$build"
objcopy --redefine-sym main=ct_dev0510_host_main CMakeFiles/TheRainbowShell.dir/src/field.c.o "$tmp/field.o"
# Use the actual Release target link list (not a hand-maintained list).
objs=$(sed 's/ /\n/g' CMakeFiles/TheRainbowShell.dir/link.txt | grep '^CMakeFiles/TheRainbowShell.dir/.*\.o$' | grep -v '/src/field.c.o$')
for t in ct_te_isolation_test ct_te_audio_component_test ct_te_stage_test ct_te_dynamic_test ct_te_snapshot_test ct_te_state_components_test; do
  link="$objs"; if [ "$t" = ct_te_audio_component_test ]; then link=$(printf '%s\n' "$objs" | grep -v '/src/audio.c.o$'); fi
  "$cc" -O2 -DCT_DATAFREE -DCT_XLAT_NO_GWARP -DCT_AUDIO_SPC_DEFAULT=1 -I"$src/src" -I"$sdl" -I"$src/snes" "$src/tests/$t.c" "$tmp/field.o" $link "$lib" -lm -o "$tmp/$t"
  "$tmp/$t"
done
