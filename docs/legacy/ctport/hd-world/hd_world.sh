#!/usr/bin/env bash
# HD-World: valida e empacota mods/hd_world, confere a capacidade "cenario_hd" e o menu principal, numa cópia temporária.
#   GODOT=/caminho/Godot_v4.4.1-stable_linux.x86_64 tests/hd_world.sh [PASTA_CAPTURAS]   (capturas só com DISPLAY)
set -euo pipefail
godot="${GODOT:?defina GODOT=/caminho/do/Godot_v4.4.1}"
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
t="$(mktemp -d "${TMPDIR:-/tmp}/trs-hdworld-XXXXXX")"; trap 'rm -rf "$t"' EXIT
mkdir -p "$t/abalone" "$t/mods" "$t/xdg"
cp -r "$repo/abalone/project" "$t/abalone/project"; rm -rf "$t/abalone/project/.godot"
python3 "$repo/tools/trsmod.py" empacotar "$repo/mods/hd_world" -o "$t/mods/HD-World.trsmod" --nome HD-World --versao 0.1.1
cd "$t/abalone/project"
export XDG_DATA_HOME="$t/xdg"
timeout 120 "$godot" --headless --path . --import >/dev/null 2>&1 || true
TRS_DADOS="$t/d1" TRS_HD_WORLD="$repo/mods" timeout 60 "$godot" --headless --path . -s res://test_cenario_hd.gd 2>&1 | grep -E "FAIL|ERROR|testes"
modo=--headless; [ -n "${1:-}" ] && [ -n "${DISPLAY:-}" ] && { modo=""; mkdir -p "$1"; export TRS_TEST_CAPTURE_DIR="$(cd "$1" && pwd -P)"; }
TRS_DADOS="$t/d2" timeout 120 "$godot" $modo --path . -s res://test_hd_world_menu.gd > "$t/log" 2>&1 && rc=0 || rc=$?
grep -E "FAIL|SCRIPT ERROR|testes" "$t/log" || tail -20 "$t/log"
exit $rc
