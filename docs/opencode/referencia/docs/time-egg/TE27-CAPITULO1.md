# TE-27 — mais falas do Crono no capítulo 1

13/12/2026. Pedido do Alysson: "Dê mais falas para crono". Leitura escolhida: o mesmo Crono falante da Ordem 2 (página
extra "Crono: …" no fim de uma caixa de diálogo, só texto, só na interface Abalone, opção desligada por padrão), em mais
cenas, provadas uma a uma. Capítulo 1 = da casa do Crono até o portal para 2300. Nenhuma voz nova.

## 1. As 22 falas (aprovadas pelo produtor em 13/12, três cartões de decisão)

| Id | Cena | Local | Índice | História | Fala do Crono |
|---|---|---|---|---|---|
| C001 | quarto, a mãe acorda o Crono | 002 | 6 | 00 | Já acordei. Juro. |
| C004 | cozinha, a mãe manda voltar antes do jantar | 001 | 12 | 03 | Volto antes. |
| C005 | Feira, o esbarrão com a Marle | 1B7 | 38 | 03 | Tô inteiro. |
| C008 | Feira, a Marle volta do doce | 1B7 | 67 | 08 | Eu devia ter tomado café. |
| C009 | Telepod, a Lucca pede um voluntário | 008 | 86 | 0A | Beleza. Eu testo. |
| C010 | Telepod, a Lucca pergunta da Marle | 008 | 92 | 0A | Ela esbarrou em mim. |
| C012 | Telepod, a Lucca antes de abrir o portal | 008 | 115 | 0C | Deixa comigo. |
| C016 | portão do castelo de 600 d.C., o soldado | 078 | 1 | 0C | Só quero encontrar uma amiga. |
| C017 | quarto da rainha, a Marle se revela | 07A | 27 | 0F | Mais ou menos. |
| C019 | quarto da rainha, a Marle some | 07A | 34 | 0F | Marle! |
| C020 | salão do castelo, a Lucca chega | 078 | 86 | 10 | Achei. Aí ela sumiu. |
| C022 | catedral, o brasão da rainha | 081 | 6 | 12 | Então a rainha passou por aqui. |
| C026 | covil do Yakra, a Leene agradece | 0C6 | 39 | 15 | Chegamos a tempo. |
| C028 | quarto da rainha, a Marle volta | 07A | 108 | 1C | Princesa ou não, você paga a sua parte. |
| C030 | castelo de 1000 d.C., a prisão | 015 | 5 | 27 | Eu só trouxe ela de volta. |
| C031 | julgamento, o juiz | 01B | 138 | 2A | Eu não sequestrei ninguém. |
| C032 | cela, os guardas vêm buscar | 047 | 25 | 2D | Sério isso? |
| C034 | cela, o Zonker-38 da Lucca | 01E | 33 | 2D | Não é ruim. |
| C035 | ponte, o Tanque Dragão | 01C | 40 | 2E | Um tanque com cabeça de dragão. Claro. |
| C036 | salão, a Marle deixa o rei e chama o Crono | 015 | 33 | 2E | Tem certeza? |
| C037 | floresta, o portal para 2300 | 014 | 10 | 30 | Concordo. |

Local e história em hexadecimal, como no jogo. Com as 3 de 11/12 (C003, C011, C018), o catálogo tem 25 falas. A chave
completa de cada uma (FNV e tamanho do script, objeto, PC, opcode, tabela, SHA-256 do script e do texto) está em
`mods/idioma_textos/crono.txt` e em `ct_crono_proofs` (`motor/src/ct_crono_runtime.h`). O texto original das caixas
não vai para o Git.

## 2. Como as cenas foram achadas
- Rota automática do ligar (`motor/tools/playthrough/route.txt`) com `CT_TE27_TRACE=1`: cobre as pernas 00 a 22 (até a
  catedral). Depois o motor sai do trilho, como já se sabia.
- Pernas 23 a 39: o cartucho de referência (`tools/playthrough.py play`) grava o estado de cada perna, e o motor roda a
  perna SEMEADA nesse estado (o mesmo jeito do `cmp`). O quadro dentro da perna é o mesmo do ligar (conferido na catedral).
- Cada caixa lida com o texto em português do pacote Idioma, para escolher onde uma fala curta do Crono faz sentido.
- Regras de uma caixa válida: opcode BB/C1/C2 (nunca escolha), sem pausa nem fim automático no texto, Crono no grupo e
  visível, e a chave aparece uma vez só.
- Unicidade: nos 19 registros (ligar + pernas 23 a 39) há 326 caixas e 319 chaves diferentes; cada uma das 25 chaves do
  catálogo aparece exatamente uma vez, e nenhuma aparece com outra história.
- Recusadas: "Prepare-se" do Yakra e as falas dos guardas na fuga (a mesma caixa se repete), a cela "dias para a
  execução" (tem pausa) e o nome da Marle (precisa do nome dado pelo jogador).

## 3. A página extra não muda o jogo (prova de cada cena)
`tests/rainbow/te27_provar.py`. Para cada cena, três execuções do motor do pacote (Release, sem janela, determinístico),
semeadas na perna da cena e levadas até a perna seguinte quando a caixa fica no fim da perna:
- LIGADO: a rota com a fala (catálogo só com essa linha).
- ESPERA: sem a fala, e o jogador fica na última página original até o mesmo quadro em que o LIGADO fecha a caixa (tira o
  A que fechava a caixa e os A do meio; o último A fecha a caixa no mesmo quadro).
- DESLIGADO: a rota sem a fala (controle: a comparação tem de enxergar diferença).

Passa quando: a página aparece uma vez no LIGADO e nenhuma no ESPERA; nos quadros 2 e 30 depois de a caixa fechar só os
bytes da caixa ($0129, $0131, $0134-36, $0215) podem diferir; 300, 1.000 e 2.500 quadros depois o estado inteiro (cena,
jogador, 128 KB de WRAM, VRAM) e a imagem são iguais; a parte que o save grava é igual em todos os quadros; e o DESLIGADO
difere. A definição antiga de ESPERA (só tirar os A que a página consome) falha quando o controle volta ao jogador logo
depois da caixa (C022): o jogador anda antes. A nova mede o que importa: a fala equivale a ler a última página mais devagar.

RESULTADOS (13/12, rodada final com o motor Release de produção, `resultado.json` em PASTA):

- PASSOU (19): C001 C004 C005 C008 C009 C010 C012 C016 C017 C019 C020 C022 C028 C030 C031 C032 C034 C035 C037.
  Em cada uma: a página aparece uma vez (LIGADO) e nenhuma (ESPERA); logo depois da caixa só os bytes da caixa diferem;
  depois da próxima caixa e nos quadros 300, 1.000 e 2.500 o estado inteiro e a imagem são iguais; o DESLIGADO difere.
- NÃO PROVADAS (3): C026, C029 e C036. Nelas a rota semeada não chega à caixa: LIGADO e DESLIGADO não mostram página
  nenhuma (C029 nem registra caixas). Sem prova, essas três ficam FORA do pacote de teste até serem provadas. Causa a
  investigar: a semente da perna não reproduz o trecho da rota original (a rota do ligar, que gerou as chaves, chega lá).
- Correções feitas durante a prova: a CtScene tem trechos de memória que o jogo não lê (cópia da fila da trava do som,
  sndElig/sndOrder) e que mudavam sem efeito; a prova ignora só esses bytes, conforme o tamanho da struct (tabela CENA).
  A regra "depois" passou a ser conferida depois da PRÓXIMA caixa da rota, não em quadros fixos.
- Motor da prova: `TRS_rota` (Release, CT_DATAFREE=ON, CT_SO_JOGO=ON, lista de provas do ramo).

## 4. Motor e pacote Idioma
- O motor Release deste ramo, compilado da main sem a mudança, dá exatamente o motor da 1.0.7 (Linux: SHA-256
  `ce513274…adea`; Windows: os mesmos bytes, fora a data e a soma de conferência do cabeçalho do .exe). A única diferença
  do motor novo é a lista `ct_crono_proofs`.
- Idioma.trsmod refeito a partir do da 1.0.7 com o `crono.txt` novo (refazer o da 1.0.7 dá o mesmo SHA-256
  `a82e646a…52cc`, então o empacotamento é determinístico): `06d71dee…d863`, em `PLAY_BUNDLED`.
- `tests/rainbow/test_crono_runtime.c` confere o catálogo real contra a lista do motor: 227 verificações, 0 falhas; com
  o texto de uma linha adulterado ou uma linha a menos, o teste para. `test_crono_catalog`: 19 cenários.

## 5. Como repetir
1. Preparar a árvore: `python3.11 motor/tools/setup.py --rom ROM --no-build --no-steam --workdir W --out O` e
   `ninja -C W/build TheRainbowShell`; estados do cartucho por perna: `python3.11 tools/playthrough.py play <perna>`
   (em W, até 39_arris_shop).
2. `python3 -I tests/rainbow/te27_provar.py --motor MOTOR --raiz W --dados O/ct_assets.dat --catalogo
   mods/idioma_textos/crono.txt --saida PASTA [--so C001,C004]` (cerca de 1 minuto por cena; estados e quadros ficam em
   PASTA, que não se publica).

## 6. O que não foi feito
- Homologação de olho no jogo, no PC do Alysson (pacote de teste entregue à parte).
- Capítulos seguintes (a partir de 2300): mesma ferramenta, próxima lista.

ATUALIZAÇÃO (13/12, 12:47Z): a rodada anterior não tinha a ROM local na variável `CT_ROM`, então o som da rota não era
semeado e 3 cenas (C026, C029, C036) não chegavam à caixa. Com `CT_ROM=<ct_usa.sfc local>` (só na máquina de prova, nunca no
Git), a rodada completa dá 20 de 22 (PASSOU: todas menos C029 e C035).
- C035: a janela da rota acabava antes da próxima caixa (o detector de fechamento não acha caixa depois de 30 quadros).
  Em aberto: estender a janela ou ajustar o detector; não é falha do jogo.
- C029: o que difere depois da próxima caixa é só o cursor de linha $0131 (LIGADO 00, ESPERA e DESLIGADO 01), que não vai
  ao save e a próxima caixa zera. A regra estrita da prova não aceita esse resíduo. Em aberto: decidir se o cursor entra na
  exceção (como nas caixas perto da fala) ou se C029 fica de fora.

RESULTADO FINAL (13/12, 12:58Z): 21 falas provadas, com a ROM local semeando o som da rota (`CT_ROM`).
- C029 ("Bora pra casa.") FORA a pedido do produtor (13/12, 12:53Z): a comparação mostrava só o cursor $0131 diferente
  depois da caixa seguinte. Tirada do catálogo, da lista do motor e da prova.
- C035: a rota não tem outra caixa depois dela na janela; o último quadro da rota vira o "final" (tudo igual). Passou.
- Pacote de teste: Idioma.trsmod novo (24 linhas no catálogo, SHA-256 8728800347cecf06be4d063b096168fdda0d3bc16c469244d0e75876bac44499), em PLAY_BUNDLED.
