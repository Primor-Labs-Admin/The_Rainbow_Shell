#!/bin/sh
set -eu
src=$(cd "$1" && pwd); build=$(cd "$2" && pwd); cc=${CC:-clang}; tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT HUP INT TERM
"$cc" -std=gnu11 -O2 -I"$src/src" -I"$3" "$src/tests/ct_te_effective_settings_test.c" "$build/CMakeFiles/TheRainbowShell.dir/src/settings.c.o" "$4" -o "$tmp/config"
"$tmp/config"
"$cc" -std=gnu11 -O2 -I"$src/src" -I"$3" "$src/tests/ct_te_runtime_identity_test.c" "$4" -o "$tmp/runtime"
"$tmp/runtime" > "$tmp/runtime.log"
cat "$tmp/runtime.log"
[ "$(sed -n 's/^EXE_SHA256 //p' "$tmp/runtime.log")" = "$(sha256sum "$tmp/runtime" | cut -d' ' -f1)" ]
echo "DEV05.14 running executable SHA-256: 1 independent check passed"
sh "$src/tests/test_dev0513.sh" "$@"
