# Personagens em HD no mapa-múndi

Os sete personagens do grupo redesenhados com 4 vezes mais detalhe ao andar no mapa-múndi (`motor/src/sprite_mundo.{h,c}`).
Muda só a imagem: posição, colisão e regras continuam as do jogo.

- **Opção:** *Configurações > Efeitos visuais > Personagens em HD no mapa*. Desligada por padrão; vale na próxima partida.
- **Não entra** no modo Original, na recuperação nem na abertura em modo visual seguro.
- **Arte:** `abalone/project/mapa_mundi/` (`mundo.txt` e sete folhas PNG RGBA, desenhos novos do projeto). Vai dentro dos pacotes.
  O Abalone entrega a pasta ao motor por `CT_SPRITES_MUNDO`; o formato está no topo de `sprite_mundo.h`.
- **Recusa inteira:** qualquer linha errada, ou personagem sem as quatro direções parado e andando, deixa os bonecos do jogo.
- **Aprovação:** os sete desenhos aprovados pelo produtor em 26/12/2026.
- **Tema Rebirth:** com a opção ligada, as nuvens e a água próprias do tema dão lugar às do jogo.

## Desempenho
Com a opção ligada o mapa sai em 4x. O motor recompunha a tela toda; agora amplia o quadro pronto e recompõe só as caixas em
volta dos personagens (`owRasterNative`, quando não está entre dois quadros).

| Tela | sem a opção | antes | agora |
|---|---:|---:|---:|
| 4:3 (256x224) | 1,2 ms | 18,1 ms | menos de 5 ms |
| 16:9 (398x224) | 3,0 ms | 32,1 ms | 6,5 ms |

Medido no motor embutido, 2 núcleos de um PC só, sem contar o Abalone. O limite para 60 quadros por segundo é 16,7 ms.

## Testes
- Imagem: rota com três personagens nas quatro direções, dois mundos, dois grupos: 108 de 108 quadros 16:9 idênticos aos de antes da
  mudança de desempenho (a primeira etapa dela também foi conferida em 4:3, 216 de 216).
- `motor/tests/ct_sprite_mundo_test.py EXE`: 11 casos com folha sintética. `test_ui_abalone.gd` e `test_menu_organizado.gd`: a opção, a gravação e o ambiente.
- Não testado: jogo completo com a opção ligada, Windows.
