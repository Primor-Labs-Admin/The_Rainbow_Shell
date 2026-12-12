#!/usr/bin/env bash
# The Rainbow Shell: refaz as dependências do pacote Linux que NÃO estão no Git.
#   bash scripts/te_dependencias.sh PASTA
# Gera em PASTA:
#   sdl/lib/libSDL2-2.0.so.0.3000.10  SDL2 2.30.10 (zlib), áudio/vídeo por dlopen: depende só de libc/libm
#   runtime/godot                     editor oficial 4.4.1 (só para importar os recursos do Abalone)
#   runtime/linux_release.x86_64      modelo de exportação oficial 4.4.1 (vai no pacote)
#   runtime/LICENSE.Godot.txt, COPYRIGHT.Godot.txt
# Hashes esperados: docs/COMPILAR.md (seção "Dependências do pacote"). Nada do jogo é baixado.
set -euo pipefail
[[ $# -eq 1 ]] || { sed -n 2,10p "$0"; exit 2; }
out="$(mkdir -p "$1" && cd "$1" && pwd -P)"; repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$out"
# SDL2 portátil
curl -fsSL -o SDL2-2.30.10.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-2.30.10/SDL2-2.30.10.tar.gz
echo "f59adf36a0fcf4c94198e7d3d776c1b3824211ab7aeebeb31fe19836661196aa  SDL2-2.30.10.tar.gz" | sha256sum -c -
tar -xzf SDL2-2.30.10.tar.gz
cmake -S SDL2-2.30.10 -B sdl-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$out/sdl" \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF \
  -DSDL_X11_SHARED=ON -DSDL_WAYLAND_SHARED=ON -DSDL_KMSDRM_SHARED=ON \
  -DSDL_PULSEAUDIO_SHARED=ON -DSDL_PIPEWIRE_SHARED=ON -DSDL_ALSA_SHARED=ON
cmake --build sdl-build && cmake --install sdl-build
# Godot 4.4.1 oficial
mkdir -p runtime
curl -fsSL -o godot.zip https://github.com/godotengine/godot/releases/download/4.4.1-stable/Godot_v4.4.1-stable_linux.x86_64.zip
python3 -I -c "import zipfile,sys;z=zipfile.ZipFile('godot.zip');n=[x for x in z.namelist() if x.endswith('x86_64')][0];open('runtime/godot','wb').write(z.read(n))"
chmod 755 runtime/godot
# O modelo "release" vem de dentro do .tpz (1,2 GB): só o membro necessário, por leitura parcial (HTTP Range).
python3 -I "$repo/tools/te_zip_remoto.py" https://github.com/godotengine/godot/releases/download/4.4.1-stable/Godot_v4.4.1-stable_export_templates.tpz \
  templates/linux_release.x86_64 runtime/linux_release.x86_64
chmod 755 runtime/linux_release.x86_64
curl -fsSL -o runtime/LICENSE.Godot.txt https://raw.githubusercontent.com/godotengine/godot/4.4.1-stable/LICENSE.txt
curl -fsSL -o runtime/COPYRIGHT.Godot.txt https://raw.githubusercontent.com/godotengine/godot/4.4.1-stable/COPYRIGHT.txt
sha256sum runtime/godot runtime/linux_release.x86_64 sdl/lib/libSDL2-2.0.so.0.3000.10
# Os back-ends de som só entram se os cabeçalhos estavam instalados na hora de compilar (libsdl2-dev os traz).
for so in libpulse.so.0 libasound.so.2; do
  grep -aq "$so" sdl/lib/libSDL2-2.0.so.0.3000.10 || { echo "SDL2 compilado SEM o som ($so): instale libsdl2-dev e rode de novo"; exit 4; }
done
