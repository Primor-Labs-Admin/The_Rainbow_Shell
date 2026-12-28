# TUI1 — interface Abalone dentro do jogo (DEV09)

Decisão do produtor (2026-12-11): **toda** a interface do jogo (menus, opções, técnicas, itens, equipamento,
lojas, salvar, diálogos, combate, HUD, nomes, placas de era e de capítulo) passa a ser desenhada pelo Abalone, com
os painéis e a fonte lisa do Abalone. Nenhuma letra do jogo original deve restar na tela. Os comandos, as regras, os
índices e o tempo do jogo não mudam: só a apresentação.

## Como funciona

1. O motor continua rodando o jogo inteiro. Quando `TRS_UI_ABALONE=1` numa sessão integrada (`TRS_EMBEDDED=1`), as
   rotinas que desenhariam janela e letra **não pintam mais** no quadro: elas registram o que seria desenhado
   (`motor/src/ct_ui.h`).
   - Janela (painel) → `CtUiPanel(x,y,w,h,tipo,alfa)`
   - Letra/linha de texto → `CtUiText` / `CtUiTextMenuCodes` / `CtUiGlyph` (letras vizinhas da mesma linha e cor
     viram um texto só)
   - Mãozinha/cursor → `CtUiCursor`; barras HP/MP/ATB → `CtUiGauge`; ícones de equipamento → `CtUiIcon`
2. Nas telas de menu cheio (`CT_UI_MENU`) o motor limpa o fundo para a **cor-chave 255,0,254**, mantendo no quadro
   só o que é arte do jogo (personagens, retratos, sprites de ícone). O Abalone pinta o fundo e os painéis por baixo
   do quadro e as letras por cima.
3. No campo, no mapa-múndi e no combate (`CT_UI_FIELD`, `CT_UI_BATTLE`) o quadro é a cena; o Abalone desenha os
   painéis e as letras por cima.
4. O apresentador publica os registros do quadro (arquivo `ui` da pasta da sessão) **antes** do quadro (`frame`,
   TAF2), com o mesmo número de sequência. O Abalone casa os dois pelo número.
5. Desligado (`TRS_UI_ABALONE` ausente, motor fora do Abalone, modo clássico) = o motor desenha exatamente como antes.
6. 1.1.0 — arte própria das interfaces novas no menu do Y, só quando o Abalone pede (os dois pedidos só valem com
   `TRS_UI_ABALONE=1`):
   - `TRS_UI_ICONES=1`: os ícones-figura dos menus (fita do menu principal, ícone de troca, ícones, caixas e pontas
     da régua da tela de ajustes) deixam de ser pintados no quadro e viram registros 5 com os códigos 30–4D. O Abalone
     desenha cada um no estilo da interface escolhida (`abalone/project/icones_interface.gd`: Abalone, Madrepérola e
     o estilo retrô pronto para a terceira interface). O launcher pede sempre que a interface Abalone está ligada.
   - `TRS_UI_RETRATOS=1`: o retrato 48×48 (status, equipar, tela do nome), os bonecos (técnicas, formação, loja,
     alvo de item) e os rostinhos 16×16 (salvar e carregar) deixam de ser pintados e viram registros 6. O launcher só
     pede com a opção "Retratos e figuras novos" ligada e as 15 imagens do módulo carregadas (`retratos.gd`).
   - Descrições digitadas letra a letra (item, técnica, equipar, ajustes, loja): a tabela PT só conhece linhas
     inteiras, então o motor procura a linha inteira e mostra a mesma fração da tradução (`CtUiTypedLine`). Antes o
     começo em inglês aparecia por um instante.

As palavras vêm em UTF-8. Os nomes e textos do jogo em PT-BR vêm da tabela de texto do pacote Idioma
(`motor/src/texto_jogo.h`, `CT_TEXTO_JOGO`), indexada pelo id do jogo (item, técnica, inimigo, descrição, capítulo,
era, lugar, rótulo de menu, mensagem de batalha). Sem a tabela, sai o texto do jogo como sempre.

## Quadro TAF2 (arquivo `frame`)

| byte | campo |
|---|---|
| 0 | `TAF2` |
| 4 | u32 sequência |
| 8, 12 | u32 largura, altura da imagem (escala interna k já aplicada) |
| 16, 20 | u32 largura, altura lógicas (pixels do jogo: 256×224, ou a largura do widescreen × 224) |
| 24 | u32 proporção do pixel ×1000 (1167 = 4:3 do SNES; 1000 = pixel quadrado) |
| 28 | u32 marcas: bit 0 = depois da imagem vem o plano do mapa-múndi (só no tema Rebirth) |
| 32 | RGB24, linha a linha |

Plano do mapa-múndi: RGBA, um por pixel da imagem (R quantidade de nuvem, G claridade dela, B água, A luz do chão em
volta), e 32 bytes: 0 versão (1), 1 nuvem em meia soma, 2 brilho da tela (0–15), 3 mundo, 4–6 cor média da nuvem,
8–15 u16 x e y do mapa e x e y das nuvens no canto da imagem. Com nuvem no plano, a imagem vem sem ela.

Só com `TRS_FRAME_NATIVO=1`. O Abalone amplia o quadro com os filtros dele (`abalone/project/filtros_video.gd`:
nítido, suave, linhas, CRT, LCD). Sem a variável, o motor manda o TAF1 antigo (leitura do renderizador).

## Registros TUI1 (arquivo `ui`)

Cabeçalho, 24 bytes, little-endian:

| byte | campo |
|---|---|
| 0 | `TUI1` |
| 4 | u32 sequência (= a do quadro) |
| 8, 10 | u16 largura, altura do espaço (= tamanho lógico do quadro) |
| 12 | u8 tela: 0 campo, 1 menu cheio, 2 combate, 3 título |
| 13 | u8 versão = 1 |
| 14 | u16 número de registros |
| 16 | u8 brilho da tela + 1 (1–16, o INIDISP do jogo; 0 = não informado = cheio): o Abalone escurece painéis e letras junto com a imagem (fuga, derrota, fim de combate) |
| 17 | reservado (7 bytes) |

Cada registro: 20 bytes + texto UTF-8.

| byte | campo |
|---|---|
| 0 | u8 tipo: 1 painel, 2 texto, 3 cursor, 4 barra, 5 ícone, 6 arte de personagem (1.1.0), 7 minimapa, 8 membro da equipe |
| 1, 2, 3 | u8 a, b, c (ver abaixo) |
| 4, 6, 8, 10 | i16 x, y, w, h (pixels lógicos) |
| 12, 14 | u16 v1, v2 |
| 16 | u16 tamanho do texto em bytes |
| 18 | reservado |

- Painel: a = tipo (0 menu, 1 diálogo, 2 comandos do combate, 3 mensagem/ajuda, 4 barra de seleção, 5 faixa de
  título, 8 descrição sob a lista de combate e 9 painel da equipe com a lista aberta, só no arranjo Rebirth); b = opacidade 0–255.
- Texto: a = tamanho (8 menu, 12 diálogo, 16 título); b = cor (0 normal, 1 apagado, 2 destaque, 3 ciano/subiu,
  4 título, 5 aviso, 6 desceu); c = alinhamento (0 esquerda, 1 direita, 2 centro); w = largura da caixa (células×8).
  v1 bit 0 = título pequeno dos menus do Abalone: maiúsculas com as letras espaçadas (`CtUiHeading`; o menu de combate
  compacto usa no nome de quem age). Um Abalone antigo ignora o bit e desenha o texto normal.
  v1 bit 1 = linha de diálogo que abre com o nome de quem fala ("Nome: fala"); v2 = letras de "Nome:" na linha inteira,
  já digitadas ou não (`CtUiTextFalante`, `CtUiDFalante`). O texto não muda: só o tema Rebirth separa o nome.
- Cursor: a = 0 mão, 1 seta, 2 alvo, 3 seta de rolagem para cima, 4 seta de rolagem para baixo (caixa 8×8 em x, y).
- Barra: a = 0 HP, 1 MP, 2 ATB, 3 HP de um inimigo (sob os pés dele; só com `TRS_BARRA_INIMIGO` 1 ou 2); v1/v2 = valor/máximo.
  Na 3: b = vida antes do último golpe e c = quanto a vez dele já encheu, os dois de 0 a 255 da barra; texto = o nome,
  só enquanto ele é o alvo. v2 = 0: vida ainda desconhecida, o launcher escreve "?" no lugar dela.
- Ícone: v1 = código do ícone do jogo (20–2F, caixa 8×8) ou, com `TRS_UI_ICONES=1`, um ícone-figura das interfaces
  novas (caixa 16×16; 4C e 4D 16×8): 30–35 a fita do menu (personagem, itens, técnicas, ajustes, troca, salvar),
  38–3D os mesmos escolhidos, 40–49 os dez ícones da tela de ajustes, 4A caixa vazia, 4B caixa marcada, 4C e 4D as
  pontas "veloz" e "lento" da régua. Código desconhecido: o Abalone não desenha nada.
  Barra (tipo 4) com a = 4 ou 5: o nome da técnica sobre quem a usa, 4 na equipe e 5 num inimigo, só no arranjo Rebirth: x = o
  meio, y = a linha de baixo, v1 = opacidade (0–255), texto = o nome já traduzido.
  D000 + bits = a troca de personagem da luta, só no arranjo Rebirth: w = largura; 3 bits para quem está à esquerda, 3 para a
  direita (7 = ninguém), 40/80 = o da esquerda/direita está pronto, bits 8–9 o lugar de quem escolhe, 10–11 quantos são.
  Barra (tipo 4) com a = 6: uma linha do que a luta rendeu, só no arranjo Rebirth: x, y, w, h = a linha; v1 = opacidade
  (0 a 255); v2 = a mensagem do jogo (0 experiência, 1 pontos de técnica, 2 dinheiro, 3 item, 4 nível, 5 a 7 técnica
  aprendida), que escolhe o ícone; o texto = a frase.
- Arte de personagem (tipo 6, só com `TRS_UI_RETRATOS=1`): a = 0 retrato (48×48 ou rostinho 16×16) ou 1 figura de
  corpo inteiro; b bit 0 = apagado (fora da equipe); x, y, w, h = a caixa que a arte do jogo ocupava; v1 = personagem
  (0 Crono, 1 Marle, 2 Lucca, 3 Robo, 4 Frog, 5 Ayla, 6 Magus, 7 Epoch). Um Abalone antigo ignora o tipo.
- Minimapa (só com o tema Rebirth; nos outros, o motor o pinta no quadro): a = 1 pequeno, 2 ampliado; v1/v2 = posição do
  jogador no mundo (1536 × 1024); texto = 384 letras hexadecimais, as 48 × 32 áreas de 32 pontos, linha a linha, quatro
  por letra (bit mais alto primeiro), 1 = já explorada (`CtUiMapa`); b = série do terreno, 0 = nenhum.
  O terreno é o arquivo `world-map` da pasta da sessão: "TWM1", u16 largura (384), u16 altura (256), u8 série, 3 zeros e
  RGB, o mundo inteiro a um quarto do tamanho. O app só o usa quando a série é a do registro; sem ele, as áreas aparecem
  em azul liso. O arquivo tem o mundo todo: quem o desenha é que cobre o que ainda não foi explorado.
- Membro da equipe (só com o tema Rebirth, tela 0): um por lugar ocupado, enquanto o jogador está parado há meio segundo e o
  menu poderia abrir; a falta deles é o pedido para sumir. a = lugar (0–2), b = personagem, v1/v2 = HP/máximo, x/y =
  MP/máximo, texto = nome (`CtUiEquipe`). Um Abalone antigo ignora o tipo.

## Ferramentas de teste (sem Godot)

- `tools/te_host.py`: faz o papel do Abalone (pasta de sessão, entrada TAI1, quadro TAF2, registros TUI1), roda um
  roteiro (`wait`, `press`, `hold`, `tap`, `shot`, `rec`, `quit`) e guarda os quadros. Usa sempre uma **cópia** do
  save. `TRS_UI_ICONES=1` e `TRS_UI_RETRATOS=1` no arquivo `--env` pedem a arte nova; `rec` grava também os registros 6.
- Provas sem dados do jogo: `motor/tests/ct_ui_menu_novo_test.c` (pedidos, registros 5/6, descrição digitada),
  `abalone/project/test_retratos.gd` (cabeçalho PNG, conjunto, módulo, pacote, plano, ícones nos três estilos) e a
  parte 2b de `test_ui_abalone.gd` (desenho com imagens sintéticas, opção do menu, ambiente da partida).
- `tools/tui1_ver.py`: desenha o quadro + registros como o Abalone desenharia (referência) e `--dump` lista os
  registros.

Exemplo:

```
python3 -I tools/te_host.py --motor build/TheRainbowShell --dados DADOS --sram SAVE.srm --saida /tmp/o \
  --slot 3 --ui --env motor_env.txt roteiro.txt
```

## Passagem dos quadros no Windows (`TRS_FRAME_FILA`)
No Linux o motor grava a imagem uma vez (`fq0`..`fq3`) e `frame` é um atalho para ela, em memória (`/dev/shm`). No Windows não havia
atalho: a imagem inteira era gravada duas vezes por quadro, e cada troca de nome esperava o disco (`MOVEFILE_WRITE_THROUGH`).
- Com `TRS_FRAME_FILA=1` (o Abalone liga só no Windows), `frame` tem só os 32 bytes do cabeçalho e a imagem está em `fq<número % 4>`.
  O Abalone confere o número dentro da fila; sem a imagem certa, mantém a anterior e tenta no refresco seguinte.
- Os arquivos da sessão são criados como temporários e trocados sem esperar o disco. Os **saves** continuam com a gravação garantida.
- Conferido no Linux com o motor real (60 quadros por segundo, 704 de 704 leituras certas) e compilado para Windows.
  Não medido num Windows de verdade.
