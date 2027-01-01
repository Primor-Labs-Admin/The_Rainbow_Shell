#!/usr/bin/env bash
# The Rainbow Shell: compila (MinGW-w64, no Linux) e monta o pacote WINDOWS (JOGAR.exe de dois cliques).
#
#   bash scripts/te_pacote_windows.sh SAIDA DEPS MODS_DIR [ROM_PARA_AUDITORIA]
#
#   SAIDA     pasta nova onde nascem TheRainbowShell/ e TheRainbowShell-Windows-x86_64.zip
#   DEPS      pasta feita por scripts/te_dependencias_windows.sh (SDL2 MinGW, Godot 4.4.1, Python embutido)
#   MODS_DIR  pasta com os .trsmod que vão junto (todos os .trsmod dela; pode estar vazia)
#   ROM       opcional: a ROM do produtor, SÓ para auditar que nada dela entrou no pacote (só leitura)
#
# Compila deste clone (commit atual): o motor (CMake Release, CT_DATAFREE=ON, CT_SO_JOGO=ON), o oráculo da primeira
# abertura (ct.exe, das "shapes": declarações e tamanhos, nada do jogo) e o JOGAR.exe. No Windows não há compilador
# na máquina de quem joga: por isso o oráculo e o Python vão prontos no kit.
# Não entra no pacote: ROM, ct_assets.dat/ct_tables.dat, saves, dados extraídos. Verificado no fim.
# Ferramentas: sudo apt install mingw-w64 cmake ninja-build python3 zip
set -Eeuo pipefail
# Keep a useful error in the terminal even when called outside CI.
trap 'rc=$?; printf "Windows packaging failed: line %s (exit %s)\\n" "$LINENO" "$rc" >&2; exit "$rc"' ERR
run_logged() {
  local log="$1"; shift
  printf '==> %s\\n' "$log"
  if "$@" > "$log" 2>&1; then
    tail -n 8 "$log"
  else
    local rc=$?
    printf 'FAILED (exit %s): %s\\n' "$rc" "$log" >&2
    cat "$log" >&2
    return "$rc"
  fi
}
[[ $# -ge 3 ]] || { sed -n 2,15p "$0"; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
out="$1"; deps="$(cd -- "$2" && pwd -P)"; mods_dir="$3"; rom="${4:-}"
# Trava (23/12/2026): a pasta mods do pacote tem que instalar os quatro obrigatórios e ligar as vozes na primeira abertura.
bash "$repo/tests/play_primeira_abertura.sh" "$mods_dir" "$2/runtime/godot" | tee /dev/stderr | grep -q 'failures=0' || { echo "primeira abertura com os mods do pacote FALHOU"; exit 4; }
[[ ! -e "$out" ]] || { echo "SAIDA já existe: $out"; exit 2; }
for f in sdl/bin/SDL2.dll runtime/godot runtime/windows_release_x86_64.exe runtime/LICENSE.Godot.txt python-3.13.17-embed-amd64.zip; do
  [[ -f "$deps/$f" ]] || { echo "falta $deps/$f (rode scripts/te_dependencias_windows.sh)"; exit 2; }
done
command -v x86_64-w64-mingw32-gcc >/dev/null || { echo "falta o MinGW-w64 (sudo apt install mingw-w64)"; exit 2; }
mkdir -p "$out"
out="$(cd -- "$out" && pwd -P)"
R="$out/TheRainbowShell"
B="$out/compilacao"
rev="$(git -C "$repo" rev-parse HEAD)"
dirty="$(git -C "$repo" status --porcelain --untracked-files=no | wc -l)"
versao="${TRS_VERSAO:-1.1.9}"
[[ "$versao" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "TRS_VERSAO deve ser N.N.N (veio $versao)"; exit 2; }
rcver() { printf '#define TRS_VERSAO_NUM %s,0\n#define TRS_VERSAO_TXT "%s"\n' "${versao//./,}" "$versao"; }
tc="$repo/motor/platform/windows/mingw-w64-x86_64.cmake"
mkdir -p "$R"/{runtime,abalone,motor,kit/setup/python,kit/setup/oraculo,mods,LICENCAS} "$B"
crlf() { sed 's/\r$//; s/$/\r/' "$1" > "$2"; }   # textos para o Bloco de Notas: fim de linha do Windows

# ---- motor (o jogo) ----
run_logged "$B/motor-cmake.log" cmake -S "$repo/motor" -B "$B/motor" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$tc" -DCT_SDL2_MINGW="$deps/sdl" \
  -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=ON -DCT_SO_JOGO=ON -DCT_VERSAO="$versao"
run_logged "$B/motor-ninja.log" ninja -C "$B/motor" TheRainbowShell
x86_64-w64-mingw32-strip -o "$R/motor/TheRainbowShell-motor.exe" "$B/motor/TheRainbowShell.exe"
install -m644 "$deps/sdl/bin/SDL2.dll" "$R/motor/SDL2.dll"
cp "$repo/motor/CREDITS.md" "$R/motor/CREDITS.md"
printf 'Fonte: %s\nMinGW-w64 (%s), CMake Release, CT_DATAFREE=ON, CT_SO_JOGO=ON, alvo TheRainbowShell\nSDL2 2.30.10 oficial para MinGW (zlib) ao lado\n' \
  "$rev" "$(x86_64-w64-mingw32-gcc -dumpversion)" > "$R/motor/BUILD.txt"
(cd "$R/motor" && sha256sum TheRainbowShell-motor.exe SDL2.dll CREDITS.md BUILD.txt > SHA256SUMS)
# só DLLs do próprio Windows (msvcrt ou UCRT, que vem no Windows 10 ou mais novo) e o SDL2 ao lado
dlls="$(x86_64-w64-mingw32-objdump -p "$R/motor/TheRainbowShell-motor.exe" | sed -n 's/.*DLL Name: //p' | tr 'A-Z' 'a-z' | sort -u | tr '\n' ' ')"
echo "motor importa: $dlls"
for d in $dlls; do case "$d" in sdl2.dll|kernel32.dll|msvcrt.dll|user32.dll|shell32.dll|comdlg32.dll|dbghelp.dll|advapi32.dll|gdi32.dll|ole32.dll|winmm.dll|imm32.dll|version.dll|oleaut32.dll|setupapi.dll|api-ms-win-crt-*.dll|ucrtbase.dll) ;; *) echo "motor depende de $d (não vai no pacote)"; exit 3;; esac; done

# ---- kit da primeira abertura: fonte do motor desta revisão + oráculo pronto + Python embutido ----
python3 -I "$repo/tools/trs_kit_motor.py" --repo "$repo" --out "$R/kit/setup/kit"
mkdir -p "$B/oraculo-fonte"
git -C "$repo" archive HEAD:motor | tar -x -C "$B/oraculo-fonte"
(cd "$B/oraculo-fonte" && run_logged "$B/oraculo-shapes.log" python3 -I tools/gen/shapes.py install)
run_logged "$B/oraculo-cmake.log" cmake -S "$B/oraculo-fonte" -B "$B/oraculo" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$B/oraculo-fonte/platform/windows/mingw-w64-x86_64.cmake" \
  -DCT_SDL2_MINGW="$deps/sdl" -DCMAKE_BUILD_TYPE=Release -DCT_DATAFREE=OFF -DCT_SO_JOGO=OFF
run_logged "$B/oraculo-ninja.log" ninja -C "$B/oraculo" ct
x86_64-w64-mingw32-strip -o "$R/kit/setup/oraculo/ct.exe" "$B/oraculo/ct.exe"
printf 'Oráculo da primeira abertura (ct.exe), compilado das shapes do motor (declarações e tamanhos, sem dados do jogo)\nFonte: %s (a mesma do motor-fonte.tar do kit)\nMinGW-w64, CMake Release, CT_DATAFREE=OFF, CT_SO_JOGO=OFF, alvo ct\n' "$rev" > "$R/kit/setup/oraculo/BUILD.txt"
(cd "$R/kit/setup/oraculo" && sha256sum ct.exe BUILD.txt > SHA256SUMS)
(cd "$R/kit/setup/python" && unzip -q "$deps/python-3.13.17-embed-amd64.zip")
# O ._pth deixa de fora a pasta do script; os geradores do motor importam vizinhos (python -I continua isolando).
rm -f "$R/kit/setup/python/python313._pth"
(cd "$R/kit/setup/python" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum | sed 's#  \./#  #' > SHA256SUMS)

# ---- Godot (modelo release oficial) ----
install -m755 "$deps/runtime/windows_release_x86_64.exe" "$R/runtime/godot.exe"
"$deps/runtime/godot" --version | grep -q '^4\.4\.1\.stable\.official' || { echo "Editor Godot não é 4.4.1 oficial"; exit 3; }
cp "$deps/runtime/COPYRIGHT.Godot.txt" "$deps/runtime/LICENSE.Godot.txt" "$R/runtime/"
(cd "$R/runtime" && sha256sum godot.exe COPYRIGHT.Godot.txt LICENSE.Godot.txt > SHA256SUMS)

# ---- Abalone (a interface) com os recursos já importados ----
cp -a "$repo/abalone/project" "$R/abalone/project"
rm -rf "$R/abalone/project/.godot"
# Cinemáticas desligadas (`cinematicas := false` em importar_rom.gd): os vídeos não vão no pacote. No repositório eles ficam.
if grep -q '^var cinematicas := false' "$repo/abalone/project/importar_rom.gd"; then find "$R/abalone/project/video" -name '*.ogv' ! -name introducao.ogv -delete; fi
find "$R/abalone/project" \( -name 'test_*.gd' -o -name '__pycache__' \) -prune -exec rm -rf {} +
HOME="$(mktemp -d)" "$deps/runtime/godot" --headless --path "$R/abalone/project" --import >/dev/null 2>&1 || true
[[ -d "$R/abalone/project/.godot/imported" ]] || { echo "importação dos recursos do Abalone falhou"; exit 3; }
rm -rf "$R/abalone/project/.godot/editor"
printf '%s\n' "$rev" > "$R/abalone/COMMIT"
(cd "$R/abalone" && { find project -type f -print0 | sort -z | xargs -0 sha256sum; sha256sum COMMIT; } > SHA256SUMS)

# ---- JOGAR.exe ----
mkdir -p "$B/jogar" && cp "$repo/tools/te_jogar_win/jogar.rc" "$repo/tools/te_jogar_win/jogar.manifest" "$B/jogar/"
python3 -I "$repo/tools/te_jogar_win/icone.py" "$B/jogar/jogar.ico"
rcver > "$B/jogar/trs_versao_rc.h"
(cd "$B/jogar" && x86_64-w64-mingw32-windres jogar.rc -O coff -o "$B/jogar.res")
x86_64-w64-mingw32-gcc -O2 -s -Wall -Wextra -Werror -municode -mwindows -o "$R/JOGAR.exe" \
  "$repo/tools/te_jogar_win.c" "$B/jogar.res" -lbcrypt
crlf "$repo/scripts/te_pacote_raiz_windows/LEIA-ME.txt" "$R/LEIA-ME.txt"

# ---- mods, separados (instalação automática só na primeira abertura, pasta mods vazia) ----
shopt -s nullglob
for m in "$mods_dir"/*.trsmod; do install -m644 "$m" "$R/mods/$(basename "$m")"; done
shopt -u nullglob
crlf "$repo/scripts/te_pacote_raiz/mods-LEIA-ME.txt" "$R/mods/LEIA-ME.txt"
mkdir -p "$R/mods/.installed"
# 1.1.9: módulos grandes já instalados (Dobra Viva, Sprites em HD): TRS_PRONTOS = pasta com um módulo por pasta
if [[ -n "${TRS_PRONTOS:-}" ]]; then
  for m in dobra_viva sprites_hd; do
    [[ -f "$TRS_PRONTOS/$m/mod.json" ]] || { echo "falta $TRS_PRONTOS/$m"; exit 3; }
    cp -r "$TRS_PRONTOS/$m" "$R/mods/.installed/$m"
  done
  find "$R/mods/.installed" -type d -exec chmod 755 {} + ; find "$R/mods/.installed" -type f -exec chmod 644 {} +
fi

# ---- licenças em um só lugar ----
cp "$R/runtime/LICENSE.Godot.txt" "$R/runtime/COPYRIGHT.Godot.txt" "$R/LICENCAS/"
cp "$repo/motor/LICENSE" "$R/LICENCAS/LICENSE.motor.txt"
cp "$repo/motor/snes/LICENSE.LakeSnes.txt" "$R/LICENCAS/"
cp "$repo/motor/webp/LICENSE.libwebp.txt" "$R/LICENCAS/"
cp "$repo/scripts/te_pacote_raiz/LICENSE.SDL2.txt" "$R/LICENCAS/"
cp "$R/kit/setup/python/LICENSE.txt" "$R/LICENCAS/LICENSE.Python.txt"
# Fonte da interface: cópia original e licença SIL OFL 1.1 no índice central.
cmp "$repo/abalone/project/madreperola/fonts/CrimsonPro.ttf" "$R/abalone/project/madreperola/fonts/CrimsonPro.ttf"
cp "$R/abalone/project/madreperola/fonts/OFL.txt" "$R/LICENCAS/LICENSE.CrimsonPro.OFL.txt"
for f in abalone_ui/OFL-Marcellus abalone_ui/OFL-Rosario timeegg/OFL-AlegreyaSC timeegg/OFL-AlegreyaSans; do
  cp "$R/abalone/project/$f.txt" "$R/LICENCAS/LICENSE.${f##*/OFL-}.OFL.txt"
done
cp "$repo/docs/MADREPEROLA_USO.md" "$R/MADREPEROLA.txt"
for f in "$R"/LICENCAS/*; do crlf "$f" "$f.tmp" && mv "$f.tmp" "$f"; done

# ---- versão ----
{
  printf 'The Rainbow Shell %s para Windows — pacote montado em %s\n' "$versao" "$(date -u +%Y-%m-%d)"
  printf 'Commit: %s (alterações locais não commitadas: %s)\n' "$rev" "$dirty"
  printf 'Godot: 4.4.1.stable.official (windows_release_x86_64.exe) sha256: %s\n' "$(sha256sum "$R/runtime/godot.exe" | cut -d' ' -f1)"
  printf 'Motor sha256: %s\n' "$(sha256sum "$R/motor/TheRainbowShell-motor.exe" | cut -d' ' -f1)"
  printf 'Oráculo sha256: %s\n' "$(sha256sum "$R/kit/setup/oraculo/ct.exe" | cut -d' ' -f1)"
  printf 'Python embutido: 3.13.17 (python.org)\n'
  for m in "$R"/mods/*.trsmod; do [[ -e "$m" ]] && printf '%s sha256: %s\n' "$(basename "$m")" "$(sha256sum "$m" | cut -d' ' -f1)"; done
} > "$R/VERSAO.txt.lf"
crlf "$R/VERSAO.txt.lf" "$R/VERSAO.txt" && rm "$R/VERSAO.txt.lf"

# ---- auditoria: nada do jogo dentro do pacote ----
bad="$(find "$R" -type f \( -iname '*.sfc' -o -iname '*.smc' -o -iname '*.srm' -o -iname '*.state' -o -name 'ct_assets.dat' -o -name 'ct_tables.dat' -o -name '*.ctmd' -o -name '*.rsave' \) | wc -l)"
[[ "$bad" == 0 ]] || { echo "AUDITORIA: arquivo proibido no pacote"; exit 4; }
if [[ -n "$rom" ]]; then
  # Fora os binários de terceiros (Godot, Python oficial) e os .trsmod (conferidos à parte), varre tudo o que é nosso.
  scan="$(mktemp -d)"
  cp -a "$R" "$scan/pacote"
  rm -rf "$scan/pacote/runtime/godot.exe" "$scan/pacote/kit/setup/python" "$scan/pacote/motor/SDL2.dll" "$scan/pacote/mods/"*.trsmod
  python3 -I "$repo/tools/te_auditar_pacote.py" "$scan/pacote" "$rom" > "$out/auditoria-rom.txt" || { cat "$out/auditoria-rom.txt"; echo "AUDITORIA: trecho da ROM no pacote"; exit 4; }
  tail -n1 "$out/auditoria-rom.txt"
  for m in "$R"/mods/*.trsmod; do
    [[ -e "$m" ]] || continue
    mkdir -p "$scan/mod" && (cd "$scan/mod" && unzip -q -o "$m")
    python3 -I "$repo/tools/te_auditar_pacote.py" "$scan/mod" "$rom" > "$out/auditoria-$(basename "$m" .trsmod).txt" || { cat "$out/auditoria-$(basename "$m" .trsmod).txt"; echo "AUDITORIA: trecho da ROM em $m"; exit 4; }
    printf '%s: %s\n' "$(basename "$m")" "$(tail -n1 "$out/auditoria-$(basename "$m" .trsmod).txt")"
    rm -rf "$scan/mod"
  done
  rm -rf "$scan"
fi

# ---- SHA256 de tudo e ZIP ----
(cd "$R" && find . -type f ! -name SHA256SUMS.txt -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS.txt)
(cd "$out" && TZ=UTC zip -q -X -r -9 TheRainbowShell-Windows-x86_64.zip TheRainbowShell)
(cd "$out" && sha256sum TheRainbowShell-Windows-x86_64.zip > TheRainbowShell-Windows-x86_64.zip.sha256)
cat "$out/TheRainbowShell-Windows-x86_64.zip.sha256"
du -h "$out/TheRainbowShell-Windows-x86_64.zip" | cut -f1
