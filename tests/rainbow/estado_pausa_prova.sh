#!/bin/bash
# 1.0.5: prova do Salvar / Salvar e sair da pausa e do Continuar de onde parei no Abalone, sem dados do jogo.
#   GODOT=/caminho/Godot_v4.4.1-stable_linux.x86_64 tests/rainbow/estado_pausa_prova.sh
# Roda numa CÓPIA temporária do projeto (a worktree não ganha .godot):
#   test_estado_pausa.gd  sessão falsa: pedido, respostas 1/L/C/F, sem resposta, Salvar e sair, menu do Home,
#                         recuperação, Continuar de onde parei, Continuar jogo (o mais novo vence), arquivos recusados
#   test_dev06/0513/071/0531.gd  os testes antigos da pausa e da tela de jogar, com a regra nova
# A parte do motor (gravar, recusar na luta, carregar) é provada no jogo de verdade: tests/rainbow/estado_pausa_real.py.
set -u
cd "$(dirname "$0")/../.."
GODOT=${GODOT:?defina GODOT=/caminho/do/Godot_v4.4.1}
T=$(mktemp -d); trap 'rm -rf "$T" /tmp/trsestado-$$ /tmp/trs06-$$ /tmp/trs0513-$$ /tmp/trs071-$$ /tmp/trs31-$$' EXIT
cp -a abalone/project "$T/proj"; rm -rf "$T/proj/.godot"; mkdir -p "$T/xdg"
( cd "$T/proj" && XDG_DATA_HOME="$T/xdg" timeout 300 "$GODOT" --headless --path . --import > /dev/null 2>&1 )
falhas=0
roda() {   # roda TESTE PASTA_DADOS
	local log="$T/$1.log"
	( cd "$T/proj" && XDG_DATA_HOME="$T/xdg" TRS_DADOS="$2" timeout 120 "$GODOT" --headless --path . -s "res://$1" > "$log" 2>&1 )
	local rc=$?
	local linha; linha=$(grep -E "[0-9]+ checks" "$log" | tail -1)
	if [ $rc -eq 0 ] && [ -n "$linha" ] && ! grep -qE "^FAIL|SCRIPT ERROR" "$log" && ! grep -qE " [1-9][0-9]* (failed|failures)" <<< "$linha"; then echo "PASSOU $1: $linha"
	else echo "FALHOU $1 (rc=$rc): ${linha:-sem resumo}"; grep -E "^FAIL|SCRIPT ERROR|ERROR:" "$log" | head -15; falhas=$((falhas+1)); fi
}
roda test_estado_pausa.gd /tmp/trsestado-$$
roda test_dev06.gd /tmp/trs06-$$
roda test_dev0513.gd /tmp/trs0513-$$
roda test_dev071.gd /tmp/trs071-$$
roda test_dev0531.gd /tmp/trs31-$$
[ $falhas -eq 0 ] && { echo "PASSOU (5 de 5)"; exit 0; }
echo "FALHOU ($falhas de 5)"; exit 1
