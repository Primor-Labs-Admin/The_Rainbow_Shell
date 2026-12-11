#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" "$src/tests/ct_te_field_input_test.c" -o "$tmp/input"
"$tmp/input"
"$cc" -std=gnu11 -O2 -I"$src/src" -I"$3" "$src/tests/ct_te_playback_identity_test.c" "$src/src/sound/external_playback.c" "$src/src/sound/external_pcm.c" "$src/src/settings.c" "$4" -lm -o "$tmp/pcm"
python3 -I "$src/tests/ct_te_playback_identity_test.py" "$tmp/pcm"
sh "$src/tests/test_dev0515.sh" "$@"
