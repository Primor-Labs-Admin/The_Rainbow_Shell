#!/usr/bin/env bash
# Primeira abertura com os pacotes de verdade: bash tests/play_primeira_abertura.sh PASTA_DOS_TRSMOD [GODOT]
# Falha se a pasta mods do pacote impedir a instalação dos quatro obrigatórios ou se as vozes não ficarem ligadas.
set -euo pipefail
mods="$(cd "$1" && pwd -P)"; godot="${2:-/tmp/godot441/Godot_v4.4.1-stable_linux.x86_64}"
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
t="/tmp/trs-play-$$"; rm -rf "$t"; trap 'rm -rf "$t" "$t-dados"' EXIT; mkdir -p "$t/abalone" "$t/mods"
cp -r "$repo/abalone/project" "$t/abalone/project"; cp "$mods"/*.trsmod "$t/mods/"; echo "leia-me" > "$t/mods/LEIA-ME.txt"
cd "$t/abalone/project"
TRS_DADOS="$t-dados" timeout 600 "$godot" --headless --path . -s res://test_play_primeira_abertura.gd 2>&1 | tail -30
