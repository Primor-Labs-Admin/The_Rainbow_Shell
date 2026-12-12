#!/usr/bin/env bash
# The Rainbow Shell: refaz as dependências do pacote WINDOWS que NÃO estão no Git (montado no Linux, com MinGW-w64).
#   bash scripts/te_dependencias_windows.sh PASTA
# Gera em PASTA (só de fontes oficiais, cada arquivo conferido pelo SHA-256 abaixo; nada do jogo é baixado):
#   sdl/                              SDL2 2.30.10 para MinGW (x86_64-w64-mingw32: include, lib, bin/SDL2.dll)
#   runtime/godot                     editor oficial 4.4.1 para Linux (só para importar os recursos do Abalone)
#   runtime/windows_release_x86_64.exe  modelo de exportação oficial 4.4.1 para Windows (vai no pacote)
#   runtime/LICENSE.Godot.txt, COPYRIGHT.Godot.txt
#   python-3.13.17-embed-amd64.zip    Python oficial "embeddable" para Windows (vai no pacote, para a 1ª abertura)
# Ferramentas: sudo apt install mingw-w64 cmake ninja-build python3 curl unzip zip
set -euo pipefail
[[ $# -eq 1 ]] || { sed -n 2,11p "$0"; exit 2; }
out="$(mkdir -p "$1" && cd "$1" && pwd -P)"; repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$out"
baixa() {  # URL ARQUIVO SHA256 (reaproveita o arquivo já baixado se conferir)
  if [[ ! -f "$2" ]]; then curl -fsSL -o "$2.parcial" "$1"; mv "$2.parcial" "$2"; fi
  echo "$3  $2" | sha256sum -c - || { rm -f "$2"; exit 3; }
}
# SDL2 para MinGW (o mesmo 2.30.10 do pacote Linux)
baixa https://github.com/libsdl-org/SDL/releases/download/release-2.30.10/SDL2-devel-2.30.10-mingw.tar.gz \
  SDL2-devel-2.30.10-mingw.tar.gz a7763f9439ea25685b053e9257dac1eac012e5cd0824f1a801b27b1d92ebe321
rm -rf sdl SDL2-2.30.10 && tar -xzf SDL2-devel-2.30.10-mingw.tar.gz && mv SDL2-2.30.10/x86_64-w64-mingw32 sdl
cp SDL2-2.30.10/LICENSE.txt sdl/LICENSE.SDL2.txt && rm -rf SDL2-2.30.10
# Godot 4.4.1 oficial: editor Linux (importar) e modelo release Windows (tirado do .tpz por leitura parcial, HTTP Range)
mkdir -p runtime
baixa https://github.com/godotengine/godot/releases/download/4.4.1-stable/Godot_v4.4.1-stable_linux.x86_64.zip godot.zip \
  d6e382fb531019f85630c1f485a561a0d20c4a2344b6c3847735cfee7da812aa
python3 -I -c "import zipfile;z=zipfile.ZipFile('godot.zip');n=[x for x in z.namelist() if x.endswith('x86_64')][0];open('runtime/godot','wb').write(z.read(n))"
chmod 755 runtime/godot
[[ -f runtime/windows_release_x86_64.exe ]] || python3 -I "$repo/tools/te_zip_remoto.py" \
  https://github.com/godotengine/godot/releases/download/4.4.1-stable/Godot_v4.4.1-stable_export_templates.tpz \
  templates/windows_release_x86_64.exe runtime/windows_release_x86_64.exe
echo "b493c1d53fb915f7805f360cfe42d1c3126e720dfc234a4b0f2feb99200f9a4b  runtime/windows_release_x86_64.exe" | sha256sum -c -
curl -fsSL -o runtime/LICENSE.Godot.txt https://raw.githubusercontent.com/godotengine/godot/4.4.1-stable/LICENSE.txt
curl -fsSL -o runtime/COPYRIGHT.Godot.txt https://raw.githubusercontent.com/godotengine/godot/4.4.1-stable/COPYRIGHT.txt
# Python embutido (python.org)
baixa https://www.python.org/ftp/python/3.13.17/python-3.13.17-embed-amd64.zip python-3.13.17-embed-amd64.zip \
  9e35319bffedab8b36ad44d8f377cb4f1733bcec257a0b6d04d94f01486ddb38
sha256sum runtime/godot runtime/windows_release_x86_64.exe sdl/bin/SDL2.dll python-3.13.17-embed-amd64.zip
