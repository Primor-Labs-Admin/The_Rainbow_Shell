# The Rainbow Shell 1.2.0

Autorizada pelo produtor em 01/01/2027. Junta a main (`e9ea884`), `corrige-masamune` e `corrige-fps`.

## Como o pacote é montado
A CI (`trs-packages.yml`) compila e monta os dois pacotes deste commit, sem a arte. A arte (`dobra_viva`, `sprites_hd`) não vai ao Git:
é compactada (`tools/compacta_pacote.py`), as 26 salas viram imagem (`tools/sala_em_imagem.py`) e entra em `mods/.installed` dos pacotes
da CI, junto com o `Vozes.trsmod` compacto (`c7008ffd`). Depois o `SHA256SUMS.txt` é refeito.

## Correções do launcher nesta versão
- Desligar a Dobra Viva ou os Sprites em HD fica gravado. A leitura ignorava a opção "original" e o modo voltava ligado.
- Extrair por cima da 1.1.9: saem os PNG dela que já têm WebP ao lado (`arte_119.txt`: nome e tamanho). Sem isso a arte velha valeria.
- Prova das duas: `tests/play_primeira_abertura.sh` (22 conferências).

## Não provado
- Nenhum teste num Windows de verdade. O contorno do 0xC0000142 foi testado só no Wine.
- A lentidão foi medida numa Intel Arc B570, não na placa de quem relatou.
- 41 poses do Magus seguem na arte original; os golpes dos personagens novos não foram vistos em batalha.
- As opções do launcher ficam dentro da pasta do jogo: instalar em outra pasta começa com as padrão.
