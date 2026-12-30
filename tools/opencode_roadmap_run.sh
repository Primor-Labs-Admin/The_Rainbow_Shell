#!/usr/bin/env bash
# Run locally in the isolated experimental clone. Never starts a paid provider.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
branch=test/roadmap-opencode
[[ "$(git branch --show-current)" == "$branch" ]] || { echo "Branch incorreta; use $branch."; exit 2; }
# Check effective fetch AND every push URL (pushurl/insteadOf can redirect).
# Never pass a retired remote, alternate host, multi-target push or secret-bearing URL.
official_url() {
    case "$1" in
        https://github.com/Primor-Labs-Admin/The_Rainbow_Shell|https://github.com/Primor-Labs-Admin/The_Rainbow_Shell.git|git@github.com:Primor-Labs-Admin/The_Rainbow_Shell|git@github.com:Primor-Labs-Admin/The_Rainbow_Shell.git|ssh://git@github.com/Primor-Labs-Admin/The_Rainbow_Shell|ssh://git@github.com/Primor-Labs-Admin/The_Rainbow_Shell.git) return 0 ;;
        *) return 1 ;;
    esac
}
verify_remote() {
    local fetch push
    fetch="$(git remote get-url --all origin)" || return 1
    push="$(git remote get-url --push --all origin)" || return 1
    official_url "$fetch" && official_url "$push"
}
verify_remote || { echo "Remote de leitura/envio não é o repositório oficial único. Publicação bloqueada."; exit 2; }
[[ -z "$(git status --porcelain)" ]] || { echo "Há alterações locais. Preserve/revise antes de iniciar."; exit 2; }
command -v opencode >/dev/null || { echo "OpenCode não encontrado."; exit 2; }
command -v ollama >/dev/null || { echo "Ollama não encontrado."; exit 2; }
ollama list | grep -F 'qwen3-coder:30b' >/dev/null || { echo "Modelo local não encontrado; nenhum download automático."; exit 2; }
git pull --ff-only origin "$branch"
base="$(git rev-parse HEAD)"
logs="${XDG_STATE_HOME:-$HOME/.local/state}/rainbow-shell-opencode"
mkdir -p "$logs"
chmod 700 "$logs"
log="$logs/$(date +%Y%m%d-%H%M%S).jsonl"
echo "OpenCode local | $branch | $base | log: $log"
set +e
opencode run --model ollama/qwen3-coder:30b --format json "Leia AGENTS.md, docs/ROADMAP_OPENCODE_R01.md, docs/OPENCODE_MISSAO_R01.md e docs/opencode/STATUS.json. As referências históricas copiadas sem alterações estão em docs/opencode/referencia/. Execute a missão pendente de verdade, preservando testes e restrições. Use CRONO_CATALOGO com o catálogo histórico de referência apenas para teste (não confunda com módulo distribuído). Faça commits locais pequenos, com código/testes/relatório, e atualize STATUS.json. Não faça push, não altere main, não envie nenhum dado privado. Se já concluiu R01 com evidências, prossiga ao próximo lote do roadmap; não repita planejamento." 2>&1 | tee "$log"
rc=${PIPESTATUS[0]}
set -e
if (( rc != 0 )); then echo "OpenCode terminou com código $rc; trabalho local preservado."; exit "$rc"; fi
[[ "$(git branch --show-current)" == "$branch" ]] || { echo "Branch mudou; publicação bloqueada."; exit 3; }
[[ -z "$(git status --porcelain)" ]] || { echo "Alterações sem commit preservadas; revise antes de publicar."; exit 3; }
git merge-base --is-ancestor "$base" HEAD || { echo "Histórico não descendente; publicação bloqueada."; exit 3; }
if [[ "$(git rev-parse HEAD)" == "$base" ]]; then echo "Nenhum commit novo produzido."; exit 0; fi
# Defensive review of every changed path in every new commit; no binaries/dumps/saves/logs.
python3 - "$base" <<'PY'
import subprocess,sys,pathlib,re
base=sys.argv[1]
commits=subprocess.check_output(["git","rev-list",base+"..HEAD"],text=True).splitlines()
for commit in commits:
    raw=subprocess.check_output(["git","diff-tree","--no-commit-id","--name-only","-r","-z",commit])
    for entry in raw.split(b"\0"):
        if not entry: continue
        path=entry.decode("utf-8",errors="strict")
        low=path.lower()
        if re.search(r"(^|/)(dados|saves|\.git|build|\.godot|traces|\.env)(/|$)",low) or re.search(r"\.(sfc|smc|rom|srm|sav|state|dat|bin|zip|7z|gz|trsmod|png|jpg|wav|mp3|ogg|log|exe|dll|so)$",low):
            raise SystemExit("Publicação bloqueada: "+path)
        p=pathlib.PurePosixPath(path)
        if p.suffix not in {".c",".h",".gd",".json",".md",".txt",".py",".sh",".yml",".yaml",".cmake",".tscn",".tres",".ini",".csv",".toml",".gitignore",".gdshader"} and p.name not in {"CMakeLists.txt","Makefile","LICENSE"}:
            raise SystemExit("Extensão não autorizada: "+path)
        # A path filter is not a substitute for checking content provenance.
        if subprocess.run(["git","cat-file","-e",commit+":"+path],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode==0:
            size=int(subprocess.check_output(["git","cat-file","-s",commit+":"+path],text=True))
            if size>3_000_000: raise SystemExit("Arquivo acima do limite: "+path)
print("Filtro de caminhos e tamanhos aprovado. Revise conteúdo/licenças antes de promover.")
PY
git log --oneline "$base..HEAD"
# Publish only the authorized test branch, never force or merge.
verify_remote || { echo "Remote alterado durante o lote; publicação bloqueada."; exit 3; }
git push origin HEAD:refs/heads/test/roadmap-opencode
echo "Lote experimental publicado; main e releases preservadas."
