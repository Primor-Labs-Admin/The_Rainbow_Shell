#!/usr/bin/env bash
# Abre o Rainbow Shell Asset Studio. Na 1ª vez, se faltar PySide6/Pillow, cria um ambiente local (precisa de
# internet só nessa vez). Depois funciona offline.
set -u
AQUI="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
CATALOGO="${1:-$HOME/Rainbow_Shell_Asset_Archive}"
VENV="${XDG_DATA_HOME:-$HOME/.local/share}/rainbow-asset-studio/venv"
LOG="${XDG_CACHE_HOME:-$HOME/.cache}/rainbow-asset-studio.log"
mkdir -p "$(dirname "$LOG")"
aviso() { echo "$1"; command -v kdialog >/dev/null && kdialog --title "Rainbow Asset Studio" --passivepopup "$1" 8 & }
PY=python3
if ! "$PY" -c 'import PySide6, PIL' 2>/dev/null; then
  PY="$VENV/bin/python"
  if ! "$PY" -c 'import PySide6, PIL' 2>/dev/null; then
    aviso "Preparando pela primeira vez (baixando PySide6 e Pillow)…"
    if ! { python3 -m venv "$VENV" && "$PY" -m pip install -r "$AQUI/requirements.txt"; } >"$LOG" 2>&1; then
      aviso "Falhou a instalação. Veja $LOG (ou: sudo pacman -S pyside6 python-pillow)"
      exit 1
    fi
  fi
fi
cd "$AQUI" || exit 1
"$PY" -m rainbow_assets gui "$CATALOGO" >>"$LOG" 2>&1 || { aviso "O programa fechou com erro. Veja $LOG"; exit 1; }
