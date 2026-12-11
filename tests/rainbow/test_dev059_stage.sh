#!/bin/sh
# Run after a complete Linux TheRainbowShell Release build of the patched motor kit.
# Usage: sh test_dev059_stage.sh /absolute/motor/source /absolute/build /absolute/SDL2/include /absolute/libSDL2.so
set -eu
src=$1; build=$2; sdl=$3; lib=$4
objdir="$build/CMakeFiles/TheRainbowShell.dir"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT HUP INT TERM
objcopy --redefine-sym main=ct_field_main "$objdir/src/field.c.o" "$work/field.o"
# Paths used by the CMake kit must not contain whitespace for this object list.
objs=$(find "$objdir" -name '*.o' ! -path '*/src/field.c.o' -print)
for name in ct_te_stage_test ct_te_dynamic_test ct_te_snapshot_test ct_te_state_components_test; do
  "${CC:-clang}" -O2 -I "$src/src" -I "$src/snes" -I "$sdl" "$src/tests/$name.c" "$work/field.o" $objs "$lib" -lm -o "$work/$name"
  "$work/$name"
done
