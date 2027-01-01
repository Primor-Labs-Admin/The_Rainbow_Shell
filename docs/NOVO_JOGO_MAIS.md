# Novo jogo +

## O problema
No cartucho, o "New Game +" só aparece na tela de carregar quando o save tem a marca de jogo zerado (`$30:7FE2`). Aqui o lançador carrega a partida direto, sem passar por essa tela, e a
importação de saves não leva a marca: não havia como começar um Novo jogo +.

## Como ficou
Jogar > Carregar jogo nativo > **Novo jogo +** > escolher a partida. Não depende da marca: qualquer partida válida serve, e ela não é alterada.

- O lançador manda `TRS_BOOT_PICK` (a partida), `TRS_BOOT_SLOT_SHA` (conferência) e `TRS_NOVO_JOGO_MAIS=1`.
- O motor faz o novo jogo de sempre e em seguida `CtNewGamePlus` (`move.c`), a rotina `FF/FAED` do cartucho: bolsa, fichas, técnicas e nomes vêm da partida escolhida; todos recebem o
  equipamento inicial e o que vestiam volta para a bolsa; os itens da história saem; `$7F01CF = 10` avisa os roteiros. O ouro não passa, como no cartucho.

## Conserto junto
A rotina de equipar (`C2:8D8F`) lia três tabelas curtas que o pacote de dados não tem. Sem elas o item ia parar no lugar errado da ficha e a arma não mudava. As tabelas agora ficam no motor.

Até a 1.1.9 isso estragava partidas: na Gruta Mágica o Frog ficava sem a Masamune e com o ataque parado, e no Blackbird os personagens do grupo perdiam o número da ficha. Ao carregar uma
partida assim (e no Novo jogo +), `CtMenuSheetRepair` (`menu.c`) devolve o número de cada um e, se o grupo não tem nenhuma Masamune, equipa a do Frog. A espada de Crono que o defeito pôs na
bolsa fica. Prova: `tests/rainbow/test_equipar_por_evento.py`.

## Testado
Com uma cópia de um save: níveis, vida e técnicas iguais aos da partida, equipamento inicial nos sete, equipamento antigo na bolsa, itens da história fora, abertura do jogo normal.
Não testado: jogo completo em Novo jogo +, os finais alternativos, Windows.
