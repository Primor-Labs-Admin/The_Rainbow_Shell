#!/usr/bin/env bash
# R05 (rasterizador do diorama): diferencial contra o R04 e controles negativos.
#
# 1. Extrai do Git o cabecalho do R04 (commit 44a6c75), com os nomes trocados para conviver com o atual.
# 2. Compila tests/rainbow/test_voxel_raster_equivalence.c e exige que TODOS os quadros saiam iguais byte a byte
#    (RGB ampliado, profundidade, mascara do que flutua, saida reduzida). Com SAN=1 repete com ASan e UBSan.
# 3. Controles negativos: troca UMA constante da referencia por vez (oito trocas, cada uma num trecho diferente do
#    rasterizador) e exige que o mesmo teste FALHE. Um teste que nao enxerga essas trocas nao prova nada.
#
# Uso: bash tests/rainbow/voxel_raster_controls.sh [PASTA_DE_TRABALHO]     (SAN=1 liga os sanitizadores)
# Sai 0 so se o diferencial passar e as oito trocas forem detectadas. Nada do jogo e lido: as salas sao sinteticas.
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/../.." && pwd)"
W="${1:-$(mktemp -d)}"
R04=44a6c75d785e9ca96a17778c1588ed579054d4f4
CC="${CC:-cc}"
mkdir -p "$W/ref"
git -C "$RAIZ" cat-file -e "$R04^{commit}" 2>/dev/null || git -C "$RAIZ" fetch --depth=1 origin "$R04"
git -C "$RAIZ" show "$R04:motor/src/ct_voxel_diorama.h" |
  sed 's/CtDio/R4Dio/g; s/CT_DIO_/R4_DIO_/g; s/CT_VOXEL_DIORAMA_H/R4_VOXEL_DIORAMA_H/g' > "$W/ref/ct_voxel_diorama_r04.h"
monta() { "$CC" -std=c11 $3 -Wall -Wextra -Werror -I "$RAIZ/motor/src" -I "$1" "$RAIZ/tests/rainbow/test_voxel_raster_equivalence.c" -lm -o "$2"; }

monta "$W/ref" "$W/equivalencia" -O2
"$W/equivalencia"
if [ "${SAN:-0}" = 1 ]; then
  monta "$W/ref" "$W/equivalencia-san" "-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all"
  ASAN_OPTIONS=detect_leaks=1 "$W/equivalencia-san"
fi

TROCAS=(
  's/k \*= 0.62f + 0.38f \* d/k *= 0.63f + 0.37f * d/'                                                   # sombra de contato
  's/sc = v->scale > 1 ? v->scale : 1, bands = 5;/sc = v->scale > 1 ? v->scale : 1, bands = 6;/'           # faixas do ceu
  's/const float nearZ = 2.0f;/const float nearZ = 2.5f;/'                                                 # plano proximo
  's|o\[c\] = (uint8_t)(acc\[c\] / (unsigned)(S \* S));|o[c] = (uint8_t)((acc[c] + 1) / (unsigned)(S * S));|'  # reducao final
  's/dA = 1.4f \* D/dA = 1.41f * D/'                                                                       # nevoa
  's|return 1.004f / cz;|return 1.005f / cz;|'                                                             # profundidade dos personagens
  's/if (d >= 3.5f) return R4_DIO_SUN_DARK;/if (d >= 3.4f) return R4_DIO_SUN_DARK;/'                       # sombra do sol
  's/{ ti = alt; k \*= 0.80f; }/{ ti = alt; k *= 0.81f; }/'                                                # lateral dos blocos
)
detectadas=0
for i in "${!TROCAS[@]}"; do
  d="$W/troca$i"; mkdir -p "$d"
  sed "${TROCAS[$i]}" "$W/ref/ct_voxel_diorama_r04.h" > "$d/ct_voxel_diorama_r04.h"
  if cmp -s "$W/ref/ct_voxel_diorama_r04.h" "$d/ct_voxel_diorama_r04.h"; then echo "controle $((i + 1)): a troca nao alterou a referencia"; exit 1; fi
  monta "$d" "$d/equivalencia" -O2
  if "$d/equivalencia" > "$d/saida.txt" 2>&1; then echo "controle $((i + 1)): NAO detectado"; exit 1; fi
  grep -q DIFERENTE "$d/saida.txt" || { echo "controle $((i + 1)): falhou por outro motivo"; cat "$d/saida.txt"; exit 1; }
  detectadas=$((detectadas + 1))
  echo "controle negativo $((i + 1))/8 detectado: $(grep -m1 DIFERENTE "$d/saida.txt" | cut -c1-60)"
done
echo "voxel_raster_controls: diferencial igual ao R04 e $detectadas/8 trocas de controle detectadas"
