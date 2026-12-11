#!/usr/bin/env bash
# The Rainbow Shell (Capivara Elétrica): abre o Abalone com o motor, o kit e os mods deste pacote.
# JOGAR chama este arquivo. Registro: ~/.local/state/the-rainbow-shell/inicializacao.log
set -u
cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1
root="$(pwd -P)"
state="${XDG_STATE_HOME:-$HOME/.local/state}/the-rainbow-shell"
mkdir -p -- "$state"
log="$state/inicializacao.log"
aviso() {
  local msg="$1"
  printf '%s\n' "$msg" >>"$log"
  if [[ -n ${TRS_SEM_DIALOGO:-} ]]; then printf '%s\n' "$msg" >&2; return; fi
  if command -v kdialog >/dev/null 2>&1; then kdialog --title "The Rainbow Shell" --error "$msg" >/dev/null 2>&1 || true
  elif command -v zenity >/dev/null 2>&1; then zenity --error --title="The Rainbow Shell" --text="$msg" >/dev/null 2>&1 || true
  elif command -v notify-send >/dev/null 2>&1; then notify-send "The Rainbow Shell" "$msg" || true
  else printf '%s\n' "$msg" >&2
  fi
}
{
  printf '== %s JOGAR em %s\n' "$(date -Iseconds)" "$root"
  printf 'Pacote: %s\n' "$(head -n1 VERSAO.txt 2>/dev/null)"
  uname -srm
  printf 'Sessão: %s %s\n' "${XDG_SESSION_TYPE:-?}" "${XDG_CURRENT_DESKTOP:-?}"
} >"$log" 2>&1
# Uma janela por vez: duas cópias abertas disputariam os mesmos saves.
exec 9>"$state/jogar.lock"
if ! flock -n 9; then
  aviso "The Rainbow Shell já está aberto. Use a janela que já está na tela."
  exit 0
fi
if ! command -v python3 >/dev/null 2>&1; then
  aviso "Aviso: Python 3 não encontrado. Ele é necessário para preparar os dados a partir da ROM e para importar saves. No CachyOS/Arch: sudo pacman -S python"
fi
export TRS_GODOT="$root/runtime/godot-portatil"
unset TRS_CHECK_ONLY
if ! bash abalone/abrir.sh motor kit "$@" >>"$log" 2>&1; then
  aviso "Não foi possível abrir The Rainbow Shell. Detalhes no registro: $log"
  exit 1
fi
