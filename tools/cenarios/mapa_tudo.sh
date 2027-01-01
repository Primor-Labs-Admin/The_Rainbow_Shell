#!/usr/bin/env bash
# Desenha o mapa do mundo inteiro em 24 pedaços de 256 x 256, dois por vez: mapa_tudo.sh ONDE.npz PASTA [amostras]
# Um pedaço já pronto em PASTA é pulado: apague-o para desenhar de novo.
set -u
A=$(cd -- "$(dirname -- "$0")" && pwd -P); ONDE=$1; P=$2; N=${3:-32}; mkdir -p "$P"
export A ONDE P N DISPLAY= WAYLAND_DISPLAY=
for y in 0 256 512 768; do for x in 0 256 512 768 1024 1280; do echo "$x $y"; done; done |
  xargs -P 2 -L 1 bash -c '[ -f "$P/$0_$1_alturas.npz" ] && exit 0
    blender -b --factory-startup -P "$A/mapa.py" -- "$ONDE" "$P" "$0" "$1" 256 256 "$N" > "$P/$0_$1.log" 2>&1
    [ -f "$P/$0_$1_alturas.npz" ] && echo "pronto $0 $1" || { echo "FALHOU $0 $1"; grep -m3 -E "Error|line" "$P/$0_$1.log"; }'
