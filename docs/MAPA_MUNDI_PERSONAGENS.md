# Sprites HD - Mapa: personagens em HD no mapa-múndi

Os sete personagens do grupo redesenhados com 4 vezes mais detalhe ao andar no mapa-múndi (`motor/src/sprite_mundo.{h,c}`).
A Epoch também: pousada, abrindo e fechando as asas, voando nas quatro direções com a fumaça dos motores, e a sombra dela.
Muda só a imagem: posição, colisão e regras continuam as do jogo.

- **Opção:** *Configurações > Efeitos visuais > Sprites HD - Mapa* (até 30/12/2026, "Personagens em HD no mapa"; quem já tinha
  ligado continua com ela ligada). Desligada por padrão; vale na próxima partida. Não depende de nenhum mod: a arte vem no pacote.
- **Não entra** no modo Original, na recuperação nem na abertura em modo visual seguro.
- **Arte:** `abalone/project/mapa_mundi/` (`mundo.txt` e nove folhas PNG RGBA: os sete, `epoch.png` e `epoch_sombra.png`; desenhos novos do projeto). Vai dentro dos pacotes.
  O Abalone entrega a pasta ao motor por `CT_SPRITES_MUNDO`; o formato está no topo de `sprite_mundo.h`.
- **Recusa inteira:** qualquer linha errada, ou personagem sem as quatro direções parado e andando, deixa os bonecos do jogo.
- **Epoch:** cada linha `quadro` liga um passo da animação do jogo a um desenho; o tempo é o do jogo. Passo sem linha fica com o desenho original.
- **Caminhada e espera (30/12/2026):** os sete foram redesenhados, com o balanço do original (o corpo sobe 1 pixel do jogo a cada passo)
  e a pose de espera, que entra quando ninguém aperta nada por uns 4 segundos (linha `ocioso` do `mundo.txt`, no tempo do jogo).
- **Aprovação:** os sete desenhos novos aprovados pelo produtor em 30/12/2026; a Epoch, em 26/12/2026.
- **Tema Rebirth:** com a opção ligada, as nuvens e a água próprias do tema dão lugar às do jogo.

## O que voa e o que gira
`mundo.txt` aceita `quadro ANIM CEL [N T]`: N células seguidas, T quadros cada. Assim entram as gaivotas, as posições da Epoch e o redemoinho do mar
(16 células; a arte inteira fica na metade de baixo do objeto original e a de cima recebe uma célula vazia, para não partir na borda da tela).
Geração: `tools/cenarios/mapa_vivos.py` (`nuvens`, `gaivota`, `epoch`, `redemoinho`).

## Desempenho
Com a opção ligada o mapa sai em 4x. O motor recompunha a tela toda; agora amplia o quadro pronto e recompõe só as caixas em
volta dos personagens (`owRasterNative`, quando não está entre dois quadros).

| Tela | sem a opção | antes | agora |
|---|---:|---:|---:|
| 4:3 (256x224) | 1,2 ms | 18,1 ms | menos de 5 ms |
| 16:9 (398x224) | 3,0 ms | 32,1 ms | 6,5 ms |
| 16:9 com a Epoch voando | 2,3 ms | 6,8 ms | 6,1 ms |

Medido no motor embutido, 2 núcleos de um PC só, sem contar o Abalone. O limite para 60 quadros por segundo é 16,7 ms.

## Testes
- Imagem: rota com três personagens nas quatro direções, dois mundos, dois grupos: 108 de 108 quadros 16:9 idênticos aos de antes da
  mudança de desempenho (a primeira etapa dela também foi conferida em 4:3, 216 de 216).
- `motor/tests/ct_sprite_mundo_test.py EXE`: 18 casos com folha sintética, com os quadros da Epoch e a pose de espera. `test_ui_abalone.gd` e `test_menu_organizado.gd`: a opção, a gravação e o ambiente.
- Epoch no motor, a partir de um mapa preparado: embarque, decolagem, voo nas quatro direções, pouso e desembarque em 4:3; embarque e voo em 16:9.
  Com a opção desligada, e com a pasta sem as linhas da Epoch, 115 de 115 quadros iguais aos do motor anterior em cada caso.
- Não testado: jogo completo com a opção ligada, Windows.
