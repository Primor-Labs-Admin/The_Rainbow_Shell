#!/bin/sh
set -eu
src=$(cd "$1" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -ffunction-sections -fdata-sections -I"$src/src" -I"$3" "$src/tests/ct_te_external_identity_test.c" "$src/src/voz.c" "$src/src/sprite_png.c" "$src/src/assets.c" "$src/src/menu_wide.c" "$src/src/menu_wide_builtin.c" -Wl,--gc-sections -lm -o "$tmp/external"
python3 -I "$src/tests/ct_te_external_identity_test.py" "$tmp/external"
sh "$src/tests/test_dev0516.sh" "$@"
