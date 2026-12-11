#!/usr/bin/env bash
# Abalone: confere os componentes do pacote e abre o Godot portátil com o lançador nativo.
# Uso: bash abrir.sh MOTOR_DIR KIT_DIR   (TRS_GODOT: Godot 4.4.1; TRS_CHECK_ONLY=1: só confere)
set -euo pipefail
here="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
[[ $# -ge 2 ]] || { echo "Uso: bash abrir.sh MOTOR_DIR KIT_DIR"; exit 2; }
abs() { (cd -- "$1" && pwd -P); }
motor="$(abs "$1")"
kit="$(abs "$2")/setup/kit"
verify() { (cd -- "$1" && sha256sum --quiet --strict --check SHA256SUMS) || { echo "Arquivo alterado ou corrompido em $1 (SHA256SUMS). Extraia o pacote de novo."; exit 3; }; }
verify "$here"
verify "$motor"
verify "$kit"
[[ -f "$motor/TheRainbowShell-motor" && -f "$kit/tools/primeira_execucao.py" && -f "$kit/motor-fonte.tar" && -f "$kit/motor-fonte.json" ]] || { echo "Componentes incompletos."; exit 2; }
# Alguns descompactadores não preservam o bit de execução.
chmod u+x -- "$motor/TheRainbowShell-motor"
export TRS_MOTOR="$motor/TheRainbowShell-motor"
export TRS_EXTRATOR="$kit/tools/primeira_execucao.py"
export TRS_PYTHON="${TRS_PYTHON:-python3}"
unset TRS_PREPARADOR TRS_WIDE_EXTRACTOR
if [[ ${TRS_CHECK_ONLY:-0} == 1 ]]; then echo "Componentes verificados; jogo não aberto."; exit 0; fi
# Cópia das pastas antigas do Abalone para a atual antes de abrir o lançador (migrar_saves.py). Nunca apaga nem move
# a origem; se a cópia falhar, avisa no registro e abre mesmo assim: os arquivos antigos continuam onde estavam.
if command -v "$TRS_PYTHON" >/dev/null; then
  "$TRS_PYTHON" -I "$here/project/migrar_saves.py" || echo "Aviso: cópia das pastas antigas do Abalone incompleta; nada foi apagado." >&2
else
  echo "Aviso: Python 3 ausente; pastas antigas do Abalone não copiadas (continuam intactas)." >&2
fi
godot="${TRS_GODOT:-godot}"
command -v "$godot" >/dev/null || { echo "Godot não encontrado."; exit 2; }
version="$("$godot" --version)"
[[ "$version" == 4.4.1.* ]] || { echo "Godot 4.4.1 necessário (encontrado: $version)."; exit 2; }
echo "Abalone: motor $(sha256sum "$TRS_MOTOR" | cut -c1-12), kit $(sed -n 's/.*"commit": "\(.\{12\}\).*/\1/p' "$kit/motor-fonte.json"), Godot $version"
shift 2; exec "$godot" --path "$here/project" "$@"
