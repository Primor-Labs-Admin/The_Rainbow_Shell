#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_te_field_video_test.c" -o "$tmp/video"
"$tmp/video"
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_te_mod_trace_test.c" "$src/src/ct_mods.c" -o "$tmp/trace"
python3 -I "$src/tests/ct_te_mod_trace_test.py" "$tmp/trace"
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_provenance_test.c" "$src/src/ct_mods.c" -o "$tmp/provenance"
python3 -I "$src/tests/ct_provenance_test.py" "$tmp/provenance"
sh "$src/tests/test_dev0514.sh" "$@"
