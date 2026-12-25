# Balanceamento de combate (25/12/2026)

Opção em Configurações > Combate > Balanceamento de combate: **Original** (padrão), **Equilibrado**, **Desafiador**.
Gravada em `.balanceamento`; o motor recebe `TRS_BALANCO` (vazio, 1 ou 2). Fora do modo de jogo Original.
Código: `motor/src/ct_battle_balance.h` (regras), `battleBalanco` em `battle.c` (dano), `CtMenuTechMp` e `battleTechCostK`
(custo de MP, o mesmo número no menu e na luta). Nada é gravado no save e nenhum sorteio a mais é feito.

| Regra | Equilibrado | Desafiador |
|---|---|---|
| Tiro de Marle e Lucca | +0% até o nível 10, subindo até +60% (nível 50) | igual |
| Técnicas fracas (tabela `ctBalanceTecs`) | +10% a +50% de dano, ou menos MP | igual |
| Grupo acima do nível do inimigo: dano do grupo | −1% por nível (folga de 3), até −20% | −2% por nível (folga de 1), até −35% |
| Idem: dano recebido | +3% por nível, até +50% | +4% por nível, até +100%, e +20% fixo (inimigo nível 5+) |
| Chefes nível 10+ | recebem −10%, batem +8% | recebem −20%, batem +10% |
| Grupo abaixo do nível | recebe −2% por nível, até −15% | sem alívio |

Ficam como no original: erro, dano 0 e 1, cura, metade da vida, "um de vida", morte súbita, a vida dos inimigos (os
chefes mudam de fase no mesmo ponto), a luta da demonstração e golpes entre o próprio lado.

Provas: `motor/tests/ct_battle_balance_test.c`, `test_menu_organizado.gd`, `test_ui_abalone.gd`.
