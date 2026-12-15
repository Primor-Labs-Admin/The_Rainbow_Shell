#!/usr/bin/env bash
# Synthetic-only local validation. No real saves or ROMs are read.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${GODOT:?Set GODOT to the absolute path of Godot 4.4.1}"
GODOT="$(realpath "$GODOT")"
export GODOT
test -x "$GODOT"
T="$(mktemp -d /tmp/trs-r11-XXXXXXXX)"
echo "Isolated evidence: $T"
mkdir -p "$T/proj" "$T/data" "$T/xdg" "$T/fixtures" "$T/captures" "$T/config" "$T/cache" "$T/home"
cp -a abalone/project/. "$T/proj/"
rm -rf "$T/proj/.godot"
export HOME="$T/home" TRS_DADOS="$T/data" XDG_DATA_HOME="$T/xdg" XDG_CONFIG_HOME="$T/config" XDG_CACHE_HOME="$T/cache" MADRE_FIXTURES="$T/fixtures" MADRE_CAPTURES="$T/captures"
cc -std=gnu11 -O2 -I motor/src motor/tests/ct_te_save_date_test.c -o "$T/date-test"
"$T/date-test"
python3 tools/madreperola_menu_fixtures.py "$MADRE_FIXTURES"
timeout 300 "$GODOT" --headless --path "$T/proj" --import > "$T/import.log" 2>&1
timeout 240 xvfb-run -a -s "-screen 0 1920x1080x24" "$GODOT" --audio-driver Dummy --path "$T/proj" --script res://madreperola/test_scale.gd 2>&1 | tee "$T/scale.log"
test "$(find "$MADRE_CAPTURES" -name '*.png' | wc -l)" -eq 48
bash tests/rainbow/estado_pausa_prova.sh 2>&1 | tee "$T/pause.log"
echo "PASS synthetic suite; evidence remains at $T"
