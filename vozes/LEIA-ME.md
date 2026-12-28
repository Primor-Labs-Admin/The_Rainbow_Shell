# Vozes do The Rainbow Shell

Falas e sons de batalha criados para este projeto. Nada aqui foi extraído do jogo original.

| Pasta | O que é | Origem |
|---|---|---|
| `voz_crono` a `voz_robo` | Falas das técnicas de cada herói, em português e em inglês (`en/`) | Vozes sintéticas (ElevenLabs) |
| `voz_duplas` | Falas das técnicas duplas e triplas: diálogo e uníssono, em português e em inglês | Vozes sintéticas (ElevenLabs) |
| `inimigos_sons` | Falas dos chefes e sons dos inimigos (ataque, técnica, dor e derrota) | Falas: ElevenLabs. Sons: `tools/inimigos_sintetiza.py` |
| `reacao` | Piloto das reações do grupo: dor, amigo caído e outras situações | Vozes sintéticas (ElevenLabs) |
| `narracao` | Narração do vídeo com todas as técnicas; o jogo não usa estes arquivos | Voz sintética (ElevenLabs) feita com o clone da voz do autor, publicada por ele |

As pastas `voz_*` e `inimigos_sons` têm o formato dos módulos do lançador (`mod.json` e mapa de eventos). Os pacotes prontos,
`Vozes.trsmod` e `Inimigos.trsmod`, vêm com cada versão publicada. Os efeitos de golpe e a orquestra não estão nesta pasta.

## Reações do grupo (em teste)

O motor já sabe tocar as reações, mas o lançador ainda não as liga. Crono, Marle, Frog, Robo e Magus já estão no mapa; faltam Lucca e Ayla. Para testar, defina
`CT_VOZ_RAIZ` com o caminho desta pasta, `CT_VOZ_REACAO_MAPA` com o caminho de `reacao/reacao.tsv`, `CT_VOZES=1` e um
`CT_VOZ_MAPA` válido.

`CT_VOZ_REACAO` escolhe a frequência: 0 desligado, 1 pouco, 2 normal (padrão), 3 em qualquer golpe.

O mapa tem uma linha por fala, separada por TAB: personagem, situação (`dor` ou `caiu`) e arquivo. As situações `inicio`,
`quasemorte`, `vitoria` e `derrota` já têm áudio de piloto, mas o motor ainda não as usa. As reações só leem a luta e nunca mudam o
resultado. Teste: `motor/tests/ct_voz_reacao_test.py`.

## Modo Misto das duplas e triplas

`voz_duplas` oferece, além de Uníssono e Diálogo, a opção **Misto** (`eventos_voz_misto.txt`, e `eventos_voz_misto_en.txt` para o
jogo em inglês). O mapa junta as duas gravações: as linhas de uníssono levam a 6ª coluna `uni` e as de diálogo levam `dia`
(só em técnicas, na fase `abertura`). A cada golpe o motor (`motor/src/voz.c`) sorteia um dos dois: 25% dos golpes em diálogo, 75% em
uníssono, e nunca dois diálogos seguidos (o sorteio de 33% só vale depois de um uníssono). `CT_VOZ_MISTO_DIALOGO` muda a chance do
sorteio (0 a 100, só para teste). Sem as duas colunas para a mesma técnica o motor não sorteia e toca tudo, como antes. Teste:
`motor/tests/ct_voz_misto_test.py`. O pacote `Vozes.trsmod` precisa ser refeito para trazer as duas opções novas; um Vozes antigo
continua valendo e o lançador usa o uníssono no lugar do Misto.
