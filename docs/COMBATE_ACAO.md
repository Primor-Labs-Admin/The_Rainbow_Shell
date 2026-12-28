# Combate de ação (experimental, 28/12/2026)

Opção em Configurações > Combate > Combate de ação, desligada por padrão e ausente do modo Original. Gravada em
`.combate_acao`; o motor recebe `TRS_LUTA_ACAO=1`. Sem ela, a luta é a do cartucho. Nada vai para o save.

## Regras do passo 1 (só o Crono)

- Na luta, fora dos menus, o botão Y do jogo faz o Crono atacar na hora o inimigo mais próximo, com a barra cheia ou não.
  Segurar também vale.
- Apertar de novo durante o golpe emenda no próximo, sem voltar ao lugar. São até 3 golpes; se o alvo cai, o combo segue
  no inimigo mais próximo.
- Depois do combo, 1,5 s de pausa; depois de um combo interrompido, 0,5 s. A pausa não corre durante a ação dos outros.
- Cada golpe tira 40% de um ataque comum (o combo, 120%). Acerto, crítico, contra-ataque e sons são os do jogo.
- O golpe não gasta a barra, que fica para técnicas e itens. O "Att." do menu continua: um ataque inteiro que gasta a barra.
- O relógio da luta para durante um golpe. Por isso cada golpe adianta todas as barras (`CtAcaoTempo`), as dos inimigos
  também.
- Continua agindo um de cada vez. Os outros personagens jogam como antes.

As regras e os números estão em `motor/src/ct_acao.h`; a ligação com a luta, nas funções `battleAcao*` de `battle.c`.

## Provas

- `motor/tests/ct_acao_test.c` (regras), `test_menu_organizado.gd` e `test_interface_language.gd` (opção e textos).
- Com a opção desligada, a mesma luta no motor anterior e no novo: registro e 81 quadros idênticos.
- Lutas roteirizadas com dados locais, no nível 2 e no 50: combo, troca de alvo, técnica no meio do combo, fuga e vitória.

## Limites conhecidos

- Medido em lutas de 11.000 quadros no nível 50, o Crono tirou cerca de 1,6 vez mais vida por ataque inimigo do que no
  combate original. A amostra é pequena e tem críticos; o equilíbrio ainda precisa de ajuste.
- Técnica confirmada entre dois golpes sai primeiro; o golpe que faltava vem depois dela.
- Não testado: chefes, sono ou parada no meio do combo, controle físico, Windows e Linux.

## Próximos passos

Outros personagens, chefes e técnicas em dupla; andar livre; esquivar e defender; todos agindo ao mesmo tempo.
