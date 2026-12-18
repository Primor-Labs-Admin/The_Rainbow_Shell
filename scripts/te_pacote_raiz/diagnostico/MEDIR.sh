#!/usr/bin/env bash
# The Rainbow Shell: mede o motor nesta máquina (matriz de apresentação R08).
#
#   bash diagnostico/MEDIR.sh [ESPAÇO_DO_SAVE] [MINUTOS]
#
#   ESPAÇO_DO_SAVE  1 a 9: o espaço do jogo salvo que o motor abre, como aparece em Carregar (padrão 1). Escolha um
#                   que esteja num mapa onde dá para andar para os lados (campo ou cidade), não numa cena.
#   MINUTOS         duração de cada uma das duas sessões longas (padrão 10; 0 = sem sessões longas).
#   TRS_MEDIR_RAPIDO=1 (variável): só 16:9, os 4 visuais (~2 minutos), para conferir se a medição funciona.
#
# Roda o motor deste pacote como o Abalone o roda, nas larguras 4:3, 16:10, 16:9 e 21:9 e nos visuais 2D, 2.5D leve,
# 2.5D luz e voxel, andando alguns segundos em cada (22 rodadas de ~30 s), e depois duas sessões longas (o perfil
# recomendado e o voxel). Usa os dados já preparados pelo jogo e uma CÓPIA do seu save: o seu save não muda.
# Feche o jogo antes. Leva uns 11 minutos mais 2 x MINUTOS. Grava só números em ~/rainbow-medicao-DATA/
# (relatorio.md e dados.json). Nenhuma imagem do jogo, nenhum save, nenhum dado do jogo vai para lá.
set -euo pipefail
aqui="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
pacote="$(cd -- "$aqui/.." && pwd -P)"
slot="${1:-1}"; minutos="${2:-10}"
[[ "$slot" =~ ^[1-9]$ ]] || { echo "ESPAÇO_DO_SAVE precisa ser de 1 a 9"; exit 2; }
[[ "$minutos" =~ ^[0-9]+$ ]] || { echo "MINUTOS precisa ser um número inteiro"; exit 2; }
motor="$pacote/motor/TheRainbowShell-motor"
[[ -x "$motor" ]] || { echo "Motor não encontrado em $motor (rode este arquivo de dentro da pasta TheRainbowShell)"; exit 2; }
dados="${TRS_DADOS:-${XDG_DATA_HOME:-$HOME/.local/share}/the-rainbow-shell/dados}"
[[ -f "$dados/ct_assets.dat" && -f "$dados/ct_tables.dat" ]] || { echo "Dados do jogo não preparados em $dados: abra o jogo uma vez com JOGAR e prepare a partir da sua ROM."; exit 2; }
pasta_saves="$dados/saves"
[[ -d "$pasta_saves" ]] || pasta_saves="$dados/saves-time-egg"
# 9 espaços = 3 páginas de 3: ct_sram.srm (1-3), ct_sram.srm.page2 (4-6), ct_sram.srm.page3 (7-9).
pagina=$(( (slot - 1) / 3 )); no_arquivo=$(( (slot - 1) % 3 + 1 ))
save="$pasta_saves/ct_sram.srm"
(( pagina == 0 )) || save="$save.page$(( pagina + 1 ))"
command -v python3 >/dev/null 2>&1 || { echo "Python 3 não encontrado (CachyOS/Arch: sudo pacman -S python)"; exit 2; }
python3 -I -c 'import sys
b = open(sys.argv[1], "rb").read() if __import__("os").path.isfile(sys.argv[1]) else b""
s = int(sys.argv[2]) - 1
sys.exit(0 if len(b) == 8192 and b[0x1ff8 + s * 2:0x1ffa + s * 2] == b"\x1b\xe4" else 1)' "$save" "$no_arquivo" \
  || { echo "O espaço $slot está vazio. Veja em Carregar qual espaço tem um jogo salvo e rode: bash diagnostico/MEDIR.sh NÚMERO"; exit 2; }
estado="${XDG_STATE_HOME:-$HOME/.local/state}/the-rainbow-shell"
if [[ -e "$estado/jogar.lock" ]] && ! flock -n "$estado/jogar.lock" true 2>/dev/null; then
  echo "O jogo está aberto. Feche-o antes de medir (ele disputaria a máquina com a medição)."; exit 2
fi
[[ -n "${DISPLAY:-}" ]] || { echo "Sem tela (DISPLAY vazio): rode de um terminal da sua sessão gráfica."; exit 2; }
saida="$HOME/rainbow-medicao-$(date +%Y%m%d-%H%M%S)"
longo=()
[[ "$minutos" == 0 ]] || longo=(--longo "$minutos")
[[ -z "${TRS_MEDIR_RAPIDO:-}" ]] || longo+=(--rapido)
echo "Medindo: espaço $slot, sessões longas de $minutos min. Resultado em $saida"
echo "Não use o computador enquanto mede (outros programas mudam os números)."
python3 -I "$aqui/te_matriz.py" --motor "$motor" --dados "$dados" --sram "$save" --slot "$no_arquivo" --saida "$saida" \
  --display "$DISPLAY" "${longo[@]}"
{
  printf '\nPacote: %s\n' "$(head -n1 "$pacote/VERSAO.txt" 2>/dev/null)"
  printf 'Sessão: %s %s\n' "${XDG_SESSION_TYPE:-?}" "${XDG_CURRENT_DESKTOP:-?}"
} >> "$saida/relatorio.md"
echo
echo "Pronto. Envie os arquivos relatorio.md e dados.json da pasta $saida"
