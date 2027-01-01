#!/usr/bin/env bash
# The Rainbow Shell: monta o pacote Linux (JOGAR de dois cliques).
#
#   bash scripts/te_pacote_final.sh SAIDA MOTOR_BIN SDL_LIB GODOT_DIR MODS_DIR [ROM_PARA_AUDITORIA]
#
#   SAIDA      pasta nova onde nasce TheRainbowShell/ e o .tar.gz
#   MOTOR_BIN  TheRainbowShell compilado (CMake Release, CT_DATAFREE=ON, CT_SO_JOGO=ON)
#   SDL_LIB    libSDL2-2.0.so.0 portátil (backends por dlopen; só depende de libc/libm)
#   GODOT_DIR  pasta com godot (editor 4.4.1 oficial, só para importar os recursos aqui),
#              linux_release.x86_64 (modelo de exportação 4.4.1 oficial: o executável que vai no pacote),
#              COPYRIGHT.Godot.txt e LICENSE.Godot.txt
#   MODS_DIR   pasta com os .trsmod que vão junto (todos os .trsmod dela; pode estar vazia)
#   ROM        opcional: a ROM do produtor, SÓ para auditar que nada dela entrou no pacote (só leitura)
#
# Não entra no pacote: ROM, ct_assets.dat/ct_tables.dat, saves, dados extraídos. Verificado no fim.
set -euo pipefail
[[ $# -ge 5 ]] || { sed -n 2,14p "$0"; exit 2; }
repo="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
out="$1"; motor_bin="$2"; sdl="$3"; godot_dir="$4"; mods_dir="$5"; rom="${6:-}"
[[ ! -e "$out" ]] || { echo "SAIDA já existe: $out"; exit 2; }
# Sem estes back-ends (carregados na hora) o jogo abre MUDO na máquina de quem joga: o SDL tem que ter sido compilado com
# os cabeçalhos do PulseAudio e do ALSA presentes (libsdl2-dev os traz; veja docs/COMPILAR.md).
for so in libpulse.so.0 libasound.so.2; do
  grep -aq "$so" "$sdl" || { echo "SDL2 sem o back-end de som $so: instale os pacotes de desenvolvimento (libsdl2-dev) e refaça scripts/te_dependencias.sh"; exit 3; }
done
# Trava (23/12/2026): a pasta mods do pacote tem que instalar os quatro obrigatórios e ligar as vozes na primeira abertura.
bash "$repo/tests/play_primeira_abertura.sh" "$mods_dir" "$godot_dir/godot" | tee /dev/stderr | grep -q 'failures=0' || { echo "primeira abertura com os mods do pacote FALHOU"; exit 4; }
mkdir -p "$out"
out="$(cd -- "$out" && pwd -P)"
R="$out/TheRainbowShell"
rev="$(git -C "$repo" rev-parse HEAD)"
short="${rev:0:12}"
dirty="$(git -C "$repo" status --porcelain --untracked-files=no | wc -l)"
mkdir -p "$R"/{runtime,abalone,motor/lib,motor/licencas,mods,LICENCAS}

# JOGAR (binário de duplo clique) e iniciar.sh
cc -O2 -s -Wall -o "$R/JOGAR" "$repo/tools/te_jogar.c"
install -m755 "$repo/scripts/te_pacote_raiz/iniciar.sh" "$R/iniciar.sh"
install -m644 "$repo/scripts/te_pacote_raiz/LEIA-ME.txt" "$R/LEIA-ME.txt"
# Diagnóstico (R08): mede o motor na máquina do jogador, só números (diagnostico/MEDIR.sh; docs/HANDOVER_MATRIZ_R08.md)
mkdir -p "$R/diagnostico"
install -m755 "$repo/scripts/te_pacote_raiz/diagnostico/MEDIR.sh" "$R/diagnostico/MEDIR.sh"
install -m644 "$repo/tools/te_host.py" "$repo/tools/te_matriz.py" "$R/diagnostico/"

# Godot portátil: o modelo "release" oficial (sem editor, sem "(DEBUG)" no título, metade do tamanho).
# Ele não importa recursos; por isso o Abalone vai com .godot/imported pronto (feito abaixo pelo editor).
install -m755 "$godot_dir/linux_release.x86_64" "$R/runtime/godot"
"$R/runtime/godot" --version | grep -q '^4\.4\.1\.stable\.official' || { echo "Godot não é 4.4.1 oficial"; exit 3; }
"$godot_dir/godot" --version | grep -q '^4\.4\.1\.stable\.official' || { echo "Editor Godot não é 4.4.1 oficial"; exit 3; }
cp "$godot_dir/COPYRIGHT.Godot.txt" "$godot_dir/LICENSE.Godot.txt" "$R/runtime/"
cat > "$R/runtime/godot-portatil" <<'EOF'
#!/usr/bin/env bash
set -eu
here="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
exec "$here/godot" "$@"
EOF
chmod 755 "$R/runtime/godot-portatil"

# Abalone (lançador) + recibo
cp -a "$repo/abalone/project" "$R/abalone/project"
rm -rf "$R/abalone/project/.godot"
# Cinemáticas desligadas (`cinematicas := false` em importar_rom.gd): os vídeos delas não vão no pacote, só a abertura do jogo novo (introducao.ogv). No repositório eles ficam.
if grep -q '^var cinematicas := false' "$repo/abalone/project/importar_rom.gd"; then find "$R/abalone/project/video" -name '*.ogv' ! -name introducao.ogv -delete; fi
find "$R/abalone/project" -name 'test_*.gd' -delete
HOME="$(mktemp -d)" "$godot_dir/godot" --headless --path "$R/abalone/project" --import >/dev/null 2>&1 || true
[[ -d "$R/abalone/project/.godot/imported" ]] || { echo "importação dos recursos do Abalone falhou"; exit 3; }
rm -rf "$R/abalone/project/.godot/editor"
install -m755 "$repo/abalone/abrir.sh" "$R/abalone/abrir.sh"
printf '%s\n' "$rev" > "$R/abalone/COMMIT"
(cd "$R/abalone" && { find project -type f -print0 | sort -z | xargs -0 sha256sum; sha256sum abrir.sh COMMIT; } > SHA256SUMS)

# Motor: binário + SDL2 portátil ao lado (RUNPATH $ORIGIN/lib)
install -m755 "$motor_bin" "$R/motor/TheRainbowShell-motor"
patchelf --set-rpath '$ORIGIN/lib' "$R/motor/TheRainbowShell-motor"
install -m644 "$sdl" "$R/motor/lib/libSDL2-2.0.so.0"
cp "$repo/motor/CREDITS.md" "$R/motor/CREDITS.md"
cp "$repo/motor/LICENSE" "$R/motor/licencas/LICENSE.motor.txt"
cp "$repo/motor/snes/LICENSE.LakeSnes.txt" "$R/motor/licencas/"
cp "$repo/motor/webp/LICENSE.libwebp.txt" "$R/motor/licencas/"
cp "$repo/scripts/te_pacote_raiz/LICENSE.SDL2.txt" "$R/motor/licencas/"
printf 'Fonte: %s\nCMake Release, CT_DATAFREE=ON, CT_SO_JOGO=ON, alvo TheRainbowShell\nSDL2 2.30.10 portátil (zlib) em lib/\n' "$rev" > "$R/motor/BUILD.txt"
(cd "$R/motor" && sha256sum TheRainbowShell-motor lib/libSDL2-2.0.so.0 CREDITS.md BUILD.txt > SHA256SUMS)
if ldd "$R/motor/TheRainbowShell-motor" | grep -q 'not found'; then echo "motor com dependência ausente"; exit 3; fi
ldd "$R/motor/TheRainbowShell-motor" | grep -q "$R/motor/lib/libSDL2-2.0.so.0" || { echo "motor não usa o SDL2 do pacote"; exit 3; }

# Kit da primeira execução (fonte do motor desta revisão; compila o oráculo na máquina do jogador)
python3 -I "$repo/tools/trs_kit_motor.py" --repo "$repo" --out "$R/kit/setup/kit"

# Mods, separados (instalação automática só na primeira abertura, pasta mods vazia)
shopt -s nullglob
mods=("$mods_dir"/*.trsmod)
shopt -u nullglob
for m in "${mods[@]}"; do
  install -m644 "$m" "$R/mods/$(basename "$m")"
done
install -m644 "$repo/scripts/te_pacote_raiz/mods-LEIA-ME.txt" "$R/mods/LEIA-ME.txt"
mkdir -p "$R/mods/.installed"
# 1.1.9: módulos grandes já instalados (Dobra Viva, Sprites em HD): TRS_PRONTOS = pasta com um módulo por pasta
if [[ -n "${TRS_PRONTOS:-}" ]]; then
  for m in dobra_viva sprites_hd; do
    [[ -f "$TRS_PRONTOS/$m/mod.json" ]] || { echo "falta $TRS_PRONTOS/$m"; exit 3; }
    cp -r "$TRS_PRONTOS/$m" "$R/mods/.installed/$m"
  done
  find "$R/mods/.installed" -type d -exec chmod 755 {} + ; find "$R/mods/.installed" -type f -exec chmod 644 {} +
fi

# Licenças em um só lugar
cp "$R/runtime/LICENSE.Godot.txt" "$R/runtime/COPYRIGHT.Godot.txt" "$R/LICENCAS/"
cp "$R/motor/licencas/"* "$R/LICENCAS/"
# Fonte da interface: cópia original e licença SIL OFL 1.1 no índice central.
cmp "$repo/abalone/project/madreperola/fonts/CrimsonPro.ttf" "$R/abalone/project/madreperola/fonts/CrimsonPro.ttf"
cp "$R/abalone/project/madreperola/fonts/OFL.txt" "$R/LICENCAS/LICENSE.CrimsonPro.OFL.txt"
for f in abalone_ui/OFL-Marcellus abalone_ui/OFL-Rosario timeegg/OFL-AlegreyaSC timeegg/OFL-AlegreyaSans; do
  cp "$R/abalone/project/$f.txt" "$R/LICENCAS/LICENSE.${f##*/OFL-}.OFL.txt"
done
cp "$repo/docs/MADREPEROLA_USO.md" "$R/MADREPEROLA.txt"

# Versão
{
  printf 'The Rainbow Shell %s — pacote montado em %s\n' "${TRS_VERSAO:-1.1.9}" "$(date -u +%Y-%m-%d)"
  printf 'Commit: %s (alterações locais não commitadas: %s)\n' "$rev" "$dirty"
  printf 'Godot: %s\n' "$("$R/runtime/godot" --version)"
  printf 'Motor sha256: %s\n' "$(sha256sum "$R/motor/TheRainbowShell-motor" | cut -d' ' -f1)"
  for m in "$R"/mods/*.trsmod; do [[ -e "$m" ]] && printf '%s sha256: %s\n' "$(basename "$m")" "$(sha256sum "$m" | cut -d' ' -f1)"; done
} > "$R/VERSAO.txt"

# Auditoria: nada do jogo dentro do pacote
bad="$(find "$R" -type f \( -iname '*.sfc' -o -iname '*.smc' -o -iname '*.srm' -o -iname '*.state' -o -name '*.rsave' -o -name 'ct_assets.dat' -o -name 'ct_tables.dat' -o -name '*.ctmd' \) | wc -l)"
[[ "$bad" == 0 ]] || { echo "AUDITORIA: arquivo proibido no pacote"; exit 4; }
if [[ -n "$rom" ]]; then
  # Fora os binários de terceiros e os .trsmod (conferidos à parte com tools/trsmod.py), varre tudo o que é nosso.
  scan="$(mktemp -d)"
  cp -a "$R" "$scan/pacote"
  rm -f "$scan/pacote/runtime/godot" "$scan/pacote/mods/"*.trsmod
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

# SHA256 de tudo e tar.gz (bits de execução preservados)
(cd "$R" && find . -type f ! -name SHA256SUMS.txt -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS.txt)
tar --owner=0 --group=0 --numeric-owner -C "$out" -czf "$out/TheRainbowShell-Linux-x86_64.tar.gz" TheRainbowShell
(cd "$out" && sha256sum TheRainbowShell-Linux-x86_64.tar.gz > TheRainbowShell-Linux-x86_64.tar.gz.sha256)
cat "$out/TheRainbowShell-Linux-x86_64.tar.gz.sha256"
du -h "$out/TheRainbowShell-Linux-x86_64.tar.gz" | cut -f1
