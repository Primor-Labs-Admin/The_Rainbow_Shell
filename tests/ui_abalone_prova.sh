#!/bin/bash
# DEV09 (frente G): prova da interface Abalone no jogo (TUI1), da cor-chave nos filtros, de "um menu só" no combate e da
# pausa/confirmação no estilo Abalone — sem dados do jogo (sessões falsas com desenho próprio).
#   GODOT=/caminho/Godot_v4.4.1-stable_linux.x86_64 tests/ui_abalone_prova.sh [PASTA_CAPTURAS] [quadro_real.png]
# - gera as sessões com tools/te_ui_teste.py (diálogo, menu cheio, combate e um "ui" inválido);
# - roda abalone/project/test_ui_abalone.gd numa CÓPIA temporária do projeto (a worktree não ganha .godot);
# - sem DISPLAY: só a lógica (--headless). Com DISPLAY (ex.: Xvfb) também confere pixels e grava capturas em
#   PASTA_CAPTURAS (fora do repositório). TRS_TEST_TAMANHO=1920x1080 escolhe o tamanho da janela;
# - quadro_real.png (opcional; NUNCA no Git): um quadro do jogo salvo pelo tools/te_host.py, para os filtros lado a lado.
set -u
cd "$(dirname "$0")/.."
GODOT=${GODOT:?defina GODOT=/caminho/do/Godot_v4.4.1}
T=$(mktemp -d); D=$(mktemp -u /tmp/trsui-XXXXXX); trap 'rm -rf "$T" "$D"' EXIT
python3 -I tools/te_ui_teste.py --saida "$T/sess" > /dev/null || { echo "FALHOU: gerar as sessões de teste"; exit 1; }
if [ $# -ge 2 ]; then
	python3 -I tools/te_ui_teste.py --saida "$T/sess" --real "mundo=$2" > /dev/null || { echo "FALHOU: converter $2"; exit 1; }
fi
cp -a abalone/project "$T/proj"; rm -rf "$T/proj/.godot"; mkdir -p "$T/xdg"
MODO=--headless; [ -n "${DISPLAY:-}" ] && MODO=
( cd "$T/proj" && XDG_DATA_HOME="$T/xdg" timeout 300 "$GODOT" --headless --path . --import > /dev/null 2>&1 )
( cd "$T/proj" && XDG_DATA_HOME="$T/xdg" TRS_DADOS="$D" TRS_UI_SESSOES="$T/sess" TRS_TEST_CAPTURE_DIR="${1:-}" \
	timeout 400 "$GODOT" $MODO --path . -s res://test_ui_abalone.gd > "$T/log" 2>&1 )
rc=$?
grep -E "^FAIL|checks" "$T/log"
[ $rc -eq 0 ] && grep -q " 0 failures" "$T/log" && { echo "PASSOU (rc=0)"; exit 0; }
echo "FALHOU (rc=$rc)"; tail -20 "$T/log"; exit 1
