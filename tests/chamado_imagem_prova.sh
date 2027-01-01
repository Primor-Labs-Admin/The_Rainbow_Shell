#!/bin/bash
# Enviar chamado com imagem, sem rede externa: GODOT=/caminho/do/Godot_v4.4.1 tests/chamado_imagem_prova.sh
set -u
cd "$(dirname "$0")/.."
GODOT=${GODOT:?defina GODOT=/caminho/do/Godot_v4.4.1}
T=$(mktemp -d); S=; trap '[ -n "$S" ] && kill "$S" 2>/dev/null; rm -rf "$T"' EXIT
cp -a abalone/project "$T/proj"; rm -rf "$T/proj/.godot"; mkdir -p "$T/xdg"
( cd "$T/proj" && XDG_DATA_HOME="$T/xdg" timeout 300 "$GODOT" --headless --path . --import > /dev/null 2>&1 )
python3 tests/chamado_falso.py "$T/porta" & S=$!
for _ in $(seq 50); do [ -s "$T/porta" ] && break; sleep 0.1; done
B="http://127.0.0.1:$(cat "$T/porta")"
TRS_CHAMADO_TESTE="$B/texto" TRS_CHAMADO_IMAGEM_TESTE="$B/imagem" TRS_DADOS="$T/dados" XDG_DATA_HOME="$T/xdg" timeout 90 \
	"$GODOT" --headless --path "$T/proj" -s res://test_chamado.gd 2>&1 | tee "$T/log"
rc=${PIPESTATUS[0]}
[ "$rc" -eq 0 ] && grep -q ', 0 failures' "$T/log" && ! grep -q 'SCRIPT ERROR' "$T/log"
