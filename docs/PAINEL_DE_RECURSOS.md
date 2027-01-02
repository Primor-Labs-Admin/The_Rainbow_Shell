# Painel de recursos, perfil e memória do motor (F3)

**F3**, em qualquer tela do launcher ou durante a partida, abre e fecha um painel com o que cada parte do programa está
gastando. Atualiza uma vez por segundo. Não muda regras, imagem, som nem saves; o que medir custa está em [Custo](#custo).

| Tecla, com o painel aberto | O que faz |
|---|---|
| F3 | fecha |
| F4 | nas funções: congela e continua. Na memória: segue os ponteiros e grava o **mapa** |
| F5 | troca de página: recursos, funções, memória |
| F8 | abre no navegador o relatório da página: a sessão em linhas no tempo, o gráfico das chamadas ou o mapa da memória |

**Mouse:** clique nas abas e nos botões de baixo; arraste o painel pelo topo; use a roda nas listas longas; passe por cima de um quadro,
função, mod ou bloco para ver os detalhes. Clique fora do painel vai para o jogo, como sempre.
Tudo aparece em árvore: clique num galho para abrir ou fechar. Em funções e memória, **Lista** mostra só os maiores. A largura e a letra são
fixas; o que não cabe rola.

## O diagnóstico

No topo da página de recursos, olhando os últimos 5 segundos, até três frases dizem o que está errado, **onde começar** e com que certeza. São regras fixas, em
`abalone/project/diagnostico.gd`: engasgo ou lentidão, troca de arquivos com o launcher, função pesada, arquivo disputado ou que não grava,
placa de vídeo, scripts e processador do launcher. A função culpada só aparece depois de abrir a página das
funções, porque só ela liga o perfil. Com pouco tempo de medida ele espera; quando nada pesa, diz que nada se destaca.
Os limites são escolhas iniciais, a calibrar com mais máquinas.

## Achar o que pesa

1. Deixe o jogo na cena lenta com o painel aberto. O **gráfico** tem um traço por quadro; vermelho é quadro acima de 16,7 ms.
2. **Lento sempre?** Olhe a parte com a maior barra. **Engasgo de vez em quando?** Olhe "no pior": quanto cada parte levou no pior
   quadro daquele segundo. Anote a cena.
3. Vá à página das **funções** e continue jogando: ela anda sozinha, com a média dos últimos 10 segundos. **F4** congela. "Gastam nelas mesmas" são as funções onde o processador está; "pesam com tudo o que
   chamam" mostra de quem é a culpa.
4. **F8** grava o que está na tela e mostra quem chamou quem. Cada perfil fica em `perfis`, na pasta de dados, com data e cena: compare antes e depois da mudança.
5. Para arquivo e linha, compile o motor com `-DCMAKE_C_FLAGS=-g`, grave com ele e rode
   `python3 -I tools/perfil_linhas.py PERFIL.txt MOTOR`. Separa também as funções que o compilador embutiu em outras.

Sem o launcher, `CT_PERFIL=ARQUIVO` grava a execução inteira do motor e escreve o arquivo na saída.

## Achar memória esquecida e ponteiro solto

**Só na build de desenvolvimento:** `cmake ... -DCT_DEV_MEMORIA=ON`. O pacote do jogador não traz o mapa, e a página diz isso.

1. Sem partida, vá à página da memória e aperte **F4**: a próxima partida abre **com guardas** (vale até fechar o launcher). O jogo fica mais lento.
2. Jogue até o ponto suspeito (trocar de sala, abrir e fechar um menu) e aperte **F4**. O relatório também marca o momento.
3. Repita a ação e aperte F4 de novo. **F8** abre o relatório:

| Bloco do relatório | O que quer dizer |
|---|---|
| Erros | alguém escreveu depois do fim de um bloco, deu `free` duas vezes no mesmo (o segundo não acontece: derrubaria o jogo) ou escreveu num bloco já liberado |
| Ponteiros soltos | uma variável ou um bloco ainda guarda o endereço de algo já liberado. Só é defeito se for usado; zere depois do `free` |
| Memória perdida | bloco vivo que nenhuma variável alcança: `free` esquecido, e ninguém mais pode dar |
| Cresceu desde a marca | reservado depois da marca e ainda vivo. Se cresce a cada repetição, é vazamento, mesmo que alguém o alcance |
| Quem mais ocupa / mais reserva | os donos da memória, e quem chama `malloc` demais por segundo |
| Variáveis globais | os vetores fixos do motor, que ocupam o jogo inteiro |

Memória liberada é preenchida com `DD`: um número estranho como `0xDDDDDDDD` na tela ou num travamento é uso depois do `free`.
Sem guardas, a página conta só o que foi reservado depois de aberta, e o motor desliga o mapa 10 segundos depois de você sair dela: bom para ver o que cresce, sem deixar o jogo lento.
Sem o launcher: `CT_MEMORIA=1 CT_MEMORIA_SAIDA=ARQUIVO`.

## O que aparece

| Bloco | Números | De onde vêm |
|---|---|---|
| Launcher | processador, memória, telas por segundo, tempo de programa, de desenho e da placa por tela, memória de vídeo | Godot e sistema |
| Motor | processador, memória, trabalho por quadro (média, 99% e pior), quadros sem imagem, pausas, tempo de cada parte | motor, só na partida |
| Mods ligados | tamanho em disco e, na partida, o tempo da parte do motor que faz o trabalho do mod | launcher e motor |

- **Processador** é em % de **um** núcleo (pode passar de 100%). "Sistema" é a fatia gasta dentro do Windows ou do Linux, o que
  inclui o driver de vídeo: se ela domina, o gasto não está no código do launcher.
- **Envio e espera** é o tempo entregando a imagem do jogo à placa. Com a sincronização da tela ligada, o driver segura o programa ali
  até a tela estar pronta: perto de 15 ms é normal e não é lentidão. Fica fora dos "scripts".
- **Partes do motor:** regras e montagem da tela, mapa, imagem e personagens, modo 2.5D, mapa-múndi em HD, salas em HD, som,
  vozes e entrega da imagem. Não se contam duas vezes: a soma delas é o trabalho do quadro. Um quadro tem 16,7 ms.
- **Quadros de 250 ms ou mais** (pausa, carga) ficam fora das médias e aparecem em "pausas".

## Primeira medida numa partida real (01/01/2027)

Casa do Crono, interface Abalone, Windows, 10 s: 9,3 ms de trabalho por quadro, e **63% disso é a troca de arquivos com o launcher**:

| Função | ms por quadro | O que faz |
|---|---|---|
| `CtPresentEmbedFlush` | 3,38 | grava a imagem e troca o nome do arquivo |
| `CtUiWrite` | 1,43 | grava o registro da interface |
| `CtEmbedTake` | 0,99 | procura arquivos de aviso, um por um |

Num quadro lento, a entrega da imagem levou 14,2 ms. Memória: 97 MB reservados, 61,6 MB deles em sons de mod já abertos
(`CtExternalPcmWav`), mais 156 MB de variáveis globais. Sem erro de memória até a tela do nome. É uma máquina e uma cena só.

## Custo

| Situação | O que o jogo paga |
|---|---|
| Painel fechado | algumas leituras de relógio por quadro e cinco consultas de arquivo por segundo |
| Recursos | mais um arquivo pequeno por segundo |
| Funções | o fio do jogo é interrompido cerca de mil vezes por segundo, por alguns microssegundos. Montar e gravar o texto é em outro fio |
| Memória (build de desenvolvimento) | cada `malloc` e `free` anota a pilha: microssegundos por chamada. F4 para o jogo enquanto segue os ponteiros |

No Windows, interromper o jogo no instante em que ele carrega uma DLL poderia, em tese, travá-lo; nunca aconteceu nos testes. Por isso o
perfil só roda com a página das funções aberta.

## Limites

- O tempo ao lado de um mod é o da **parte inteira** do motor. Dois mods da mesma parte (as vozes, por exemplo) mostram o mesmo
  número, e a parte também trabalha um pouco sem eles. Para saber o custo exato de um mod, compare com ele desligado.
- Mods de texto, menus e regras aparecem como "sem medida própria": o custo está diluído nas regras.
- O tempo das salas e do mapa-múndi em HD é o que o quadro esperou por eles, com ou sem placa de vídeo.
- "Programa, por tela" é a soma dos `_process`; o trabalho do próprio painel fica fora. "Desenho e espera da tela" pode incluir
  a espera do monitor: 16 ms ali com o processador baixo é espera, não gasto.
- O perfil é por **amostras**: não conta chamadas, e função muito rápida pode não aparecer. Vê só o fio principal do motor; o que
  os fios auxiliares fazem aparece como espera de quem os chamou. Scripts do launcher não entram.
- O motor é compilado com otimização: uma função pequena pode aparecer dentro de quem a chamou (o passo 5 separa).

- **Memória:** vê o que o código do motor reserva. SDL, driver de vídeo e Godot não entram ("processo inteiro" mostra a soma). A busca de
  ponteiros é conservadora: um número igual a um endereço conta como ponteiro, então um bloco perdido pode escapar. Ao contrário, bloco
  guardado só na pilha de outro fio ou dentro de uma biblioteca aparece como perdido por engano. Com guardas, os
  últimos 16 mil blocos liberados (até 64 MB) ficam de quarentena: o processo ocupa esse tanto a mais, e só eles são reconhecidos.
- Escrita **antes** do começo do bloco, leitura fora dele e uso de variável não iniciada não são vistos: para isso, `-fsanitize=address,undefined`.

## Relatório

Enquanto o painel está aberto, `recursos.csv`, na pasta de dados, ganha uma linha por segundo (separador `;`). Só números:
nenhum texto do jogo, save ou caminho. Recomeça cada vez que o painel abre: copie antes de abrir de novo.

## Como funciona

- `motor/src/ct_recursos.c`: um relógio por parte, com `CtRecIni(parte)` e `CtRecFim()` em volta do trabalho, só no fio principal.
  O Abalone deixa o marcador `recursos-quer` na pasta da sessão a cada segundo; o motor responde com o arquivo `recursos`. Sem
  pedido, nada é gravado. Cada medição custou 34 ns na máquina abaixo.
- `motor/src/ct_perfil.c`: a cada 0,5 a 1,5 ms, ao acaso, lê a pilha do fio principal. No Windows outro fio o suspende por um instante; no
  Linux é um sinal de relógio. Com o marcador `perfil-vivo` fica ligado e
  grava o arquivo `perfil`, com a árvore de endereços, a cada segundo; fora da página das funções, está desligado. A árvore de chamadas tem lugar para
  65 mil nós: o que não couber é contado como perdido, e o painel avisa. Em outro fio, `CtPerfilFundo` monta e grava o texto. macOS: não tem.
- `motor/src/ct_memoria.c`: o ligador troca `malloc`, `calloc`, `realloc`, `free` e `strdup` de todo o motor pelos de lá (`--wrap`, em
  `motor/CMakeLists.txt`), só com `-DCT_DEV_MEMORIA=ON`. Não existe no MSVC nem no macOS.
- `simbolos.txt`, ao lado do motor: os nomes das funções e das variáveis globais, de `tools/motor_simbolos.py`, feito antes do `strip`. Sem ele saem endereços.
- `abalone/project/perfil.gd` soma por função e `memoria.gd` cuida do mapa; os dois e a sessão preenchem `relatorio_modelo.html`,
  que abre sem internet.
- `TheRainbowShell-motor --recursos-de PID`: uma linha por segundo com o processador e a memória de um processo. Existe porque o
  Godot não sabe perguntar isso ao sistema. O painel o abre quando liga e o encerra quando desliga.
- `abalone/project/painel_recursos.gd`: junta tudo; `painel_desenho.gd` desenha. Um mod novo com parte própria entra em `PARTE_DO_MOD`.

## Testes

```sh
cc -std=c11 -D_GNU_SOURCE -DCT_RECURSOS_SO_CONTAS -I motor/src motor/tests/ct_recursos_test.c motor/src/ct_recursos.c -lm -o t && ./t
cc -std=gnu11 -O1 -I motor/src motor/tests/ct_perfil_test.c motor/src/ct_perfil.c -o p && ./p
cc -std=gnu11 -O1 -pthread -Wno-use-after-free -DCT_MEMORIA_WRAP -I motor/src motor/tests/ct_memoria_test.c motor/src/ct_memoria.c \
   -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=strdup -o m && ./m
godot --headless --path abalone/project --script res://test_painel_recursos.gd
```

**Conferido em 01/01/2027** (Windows 11, i9-9900K, RTX 2080 Ti): os quatro testes (os três em C também no Linux); o painel no menu, em tela
cheia e em janela; painel e gráfico com um motor de mentira de custos conhecidos (3,00 / 2,50 / 1,50 / 0,80 ms por quadro saíram
2,98 / 2,60 / 1,47 / 0,79). Numa partida real (jogo novo até a casa do Crono, Windows): as três páginas, o
perfil e a memória com e sem guardas. **Não conferido:** batalha, mapa-múndi e cenários em HD, o painel com partida no Linux, os pacotes montados pelos
scripts com `simbolos.txt`, e o macOS (sem medida de processador e memória).
