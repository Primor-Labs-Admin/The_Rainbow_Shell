# The Rainbow Shell — manifesto central (DEV09)

> Desde 11/12/2026 09:06Z o produto se chama só **The Rainbow Shell** (decisão do produtor: a antiga edição "Time Egg"
> é a única). Este registro interno guarda o histórico com os nomes da época.

Atualizado em 2026-12-11 por Claude. Continua o `DEV08-MANIFESTO.md` (ler os dois). Ponto de partida de quem continuar:
ramo, commits, componentes com SHA-256, testes que rodaram de verdade, matriz em cinco estados e o que falta.

## 1. Onde está

| Item | Valor |
|---|---|
| Repositório | `Primor-Labs-Admin/ctport` (privado) |
| Ramo de integração (único) | `claude/project-thread-ivcna6` — o PR 61 foi juntado à main pelo produtor em 11/12/2026 00:29Z; o ramo continua sendo o de integração |
| Base DEV09 | `340b17e` (fim da DEV08) |
| Auditoria de partida | `docs/time-egg/DEV09-AUDITORIA.md` (commit `9f360a4`): critério dos 5 estados e fichas dos 39 itens |
| Interface Abalone no jogo | formato `docs/TUI1.md`; quadro nativo TAF2 (`motor/src/present.c`) |
| Main, Jerky, distribuição oficial | **não tocadas** |

Commits DEV09 (em ordem): `8ef47e1` quadro nativo TAF2 + filtros reais no Abalone · frentes D/T/M/B/G (interface Abalone
em diálogo, menus, combate, mapa-múndi, tela de nome; textos PT) juntadas em `360ad11`…`b4d3b62` · `eea9c3e` `6c51d9d`
`f28a2d7` ajustes do pacote · `c659f8d` filtro vale na hora, Z/X no Abalone · `8fe1f6f` `a670898` "Salvar #" e telas
clássicas legíveis · `0b0d74b` preparação pela ROM volta a funcionar (defeito do p8), avisos do menu no painel Abalone,
teste permanente de regressão real · `37f6443` setas de rolagem no estilo Abalone e este manifesto · `fb22638` painéis
do Abalone escurecem junto com a imagem (brilho no TUI1) · `f54f415` **derrota com tela larga não fecha mais o jogo** ·
`dfed6d9` `2532941` palavras em português usam o espaço vazio do painel em vez de encolher · `48bd523` item 16 (derrota)
no teste permanente · `e7a5383` `828a910` filtros xBR, TV analógica e Cinematográfico · `d8002ff` captura F12
pelo Abalone · `d1c821f` `54f3316` plano 1.0 e ordens ao ChatGPT · `0a4ba0d` **Ordem 1 do ChatGPT integrada** (PR 62,
`b0139b5`) · `1992344` Ordem 1 revisada e completada, **sem o título Time Egg** (ver `docs/time-egg/ORDEM1-REVISAO.md`) ·
`b285ea5` Ordem 2 do ChatGPT (PR 63, Crono falante) · `7f18f03` `44c517e` `d51525b` revisão, provas e teste permanente
`tests/rainbow/te27_homologacao.py` · `3fd5610` **as 3 falas aprovadas do Crono no jogo** (ver
`docs/time-egg/ORDEM2-HOMOLOGACAO.md`) · `8a9048f` Ordem 3 do ChatGPT juntada (PR 64, `e29c723`, diorama voxel) ·
`413c6a7` `fc9b476` `9d5c297` **diorama 3D de verdade**, estilo "Maquete" escolhido pelo produtor (ver
`docs/time-egg/ORDEM3-RELATORIO.md`).

## 2. O que mudou para o jogador (pedido do produtor de 01:24–01:32Z)

"Tudo que está na UI — HUD, jogo, diálogos — vai usar interface Abalone e fontes Abalone. Nenhuma letra do jogo original deve restar."

- **Interface Abalone dentro do jogo.** O motor não desenha mais janelas nem letras: publica o que há na tela (painéis,
  textos, cursor, barras, ícones) no arquivo `ui` da sessão (TUI1) e o Abalone desenha com o próprio estilo e a fonte lisa
  (`abalone/project/ui_abalone.gd`). Vale para diálogo, escolhas, baús, menus (Itens, Equipar, Técnicas, Ajustes, Grupo,
  Salvar), combate inteiro (um menu só; o painel antigo TBH1 não aparece), mapa-múndi (lugar e era), tela de nome,
  pausa e "Encerrar partida". Liga com o ajuste "Interface Abalone no jogo" (padrão ligado; `TRS_UI_ABALONE=1`).
- **Português em tudo que o jogador vê.** Tabela `mods/idioma_textos` (TRSTXT/1, 1.379 textos) dentro do Idioma.trsmod.
  O mapa inglês→PT é montado na máquina do jogador a partir dos dados dele; nenhum texto do jogo fica no repositório.
- **Imagem.** O quadro do jogo vai inteiro para o Abalone (TAF2) e é ampliado lá com os filtros de verdade; o CRT vale na
  hora em que é escolhido (antes só o Enter aceitava e sair cancelava a prévia). A comparação janela própria × integrada
  mostrou as mesmas cores (o defeito era só a escala): a janela integrada foi mantida.
- **Derrota em combate não fecha mais o jogo.** Com a tela 16:9 (o padrão), quando a equipe toda caía o motor fechava
  sozinho ("buffer overflow detected", código 6) — defeito que vinha desde a DEV08 e estava no p9 entregue. Achado no
  jogo real e localizado com AddressSanitizer: as passadas de prioridade da imagem da luta andavam a largura da tela larga
  sobre a imagem de 256 pixels. Agora a derrota espera o botão como o original, a tela escurece e o jogo volta ao título.
- **Lojas** em português e no estilo Abalone (Comprar, Vender, preços, descrição "Restaura 50 HP"); palavras maiores que
  as originais ("Comprar" no lugar de "Buy") usam o espaço livre do painel em vez de encolher.
- **Fuga** conferida contra o jogo original (interface desligada): o painel da luta fica aceso durante a corrida e o
  escurecimento, igual ao original; não é defeito.
- **Três filtros novos de imagem** no seletor "Estilo da imagem": **Contornos suaves (xBR)**, que alisa as diagonais e
  curvas da arte em qualquer escala (não só 2x/3x/4x); **TV analógica (cabo composto)**, em que a cor escorre um pouco
  para os lados, o pontilhado de 1 pixel se funde como no cabo de vídeo e há linhas e máscara leve de tubo; e
  **Cinematográfico** (o que o R65-02 pedia: brilho suave em volta das luzes fortes, cor de cinema e vinheta). Os três são
  só do Abalone: o motor fica no perfil original e a escolha é gravada (`.filtro_abalone`). Código próprio; a nota de
  licença está no topo de `abalone/project/filtros_video.gd` (ideia do xBR de Hyllian, MIT; nada do blargg snes_ntsc
  LGPL nem de shaders GPL do libretro).
- **Captura de tela (F12)** grava o que o jogador vê: filtro, painéis e letras do Abalone, no tamanho da janela, na
  pasta de saves da edição, com o aviso "Captura salva" (que não entra na imagem). Antes, com a interface Abalone, o PNG
  vinha do motor sem nenhuma letra e com o magenta da cor-chave nos menus.
- **Salvar em ponto de salvar dentro de mapa** funciona (slot 5 gravado em `ct_sram.srm.page2`, aparece no Abalone como
  "Jogo 5" com captura e carrega). Era a pendência 2 da DEV08.

## 3. Componentes do pacote `TheRainbowShell-Linux-x86_64.tar.gz` (p21, commit `9d5c297`)

Até o p16 o arquivo se chamava `TheRainbowShell-TimeEgg-Linux-x86_64.tar.gz` (pasta `TheRainbowShell-TimeEgg/`).

| Componente | SHA-256 |
|---|---|
| Pacote p21 (44.248.755 B): Ordem 3 integrada, diorama voxel 3D (opção desligada por padrão; estilo "Maquete"); módulos iguais ao p18 | `815a4768f4d7ec584d43ca45860edc7a5a84a2109c5c4fbe9aa33cf9ce4266f1` |
| Kit da primeira execução do p21 (fonte do commit `9d5c297`) | `3016ed38e923c0966fcd4666b05fae5e03f7fce2da89ee0769633e4a3e476d24` |
| Motor do p21 | `a32ba29f88c0fdda5371d4271ede517e01c3ada4cd33b17334f42545b37b7dda` |
| Pacote p20 (44.248.568 B, commit `fc9b476`), só para a regressão com a ROM (16/16); substituído pelo p21 | `87d8f71df43ec62c8f5533e9400cef4e6df5fb00187ff35af025f9eca88527ef` |
| Pacote p18 (44.213.396 B): Ordem 2 integrada, Crono falante com as 3 falas aprovadas (opção desligada por padrão) | `67f175c272fd2e38a4c50ef27e879181cb519a3eaf9d9b74f830be82fa2fc1ef` |
| Kit da primeira execução do p18 (fonte do commit `3fd5610`) | `37da7d858e8e0125a1bb9f5e466c5ae313bc71d9221ff7909f212302f045d6e8` |
| Motor do p18 | `64c6d2ea6b21bde13fecef29d1d0598946dbfa7a4e691562686f7a8f9ab0fcbf` |
| Pacote p17 (44.199.762 B): Ordem 1 integrada, nome só The Rainbow Shell, pastas antigas do jogador copiadas na 1ª abertura | `61eb77eefbee9fd74f94fab4d1c23fff8c7273bd3c0a0485f13501bc7b195056` |
| Kit da primeira execução `kit/setup/kit/motor-fonte.tar` (fonte do commit `1992344`) | `bcf4be5c998da561327bc2c5c1f41c5b0b2e99e21891baff9232070418cb01d1` |
| Motor `motor/TheRainbowShell-motor` do p17 (alvo CMake `TheRainbowShell`) | `8b78a59615cc7ae580ac1dcfaa3819db8ea52a3c50b6be6bd52da4f826bc58fc` |
| Pacote p16 (44.192.329 B): filtros xBR, TV analógica e Cinematográfico no Abalone | `19ff59085765f6fd757988726645de442f73ed0e3dbe02845c0f0928eea839cf` |
| Kit do p16 (fonte do commit `828a910`) | `4fa3f7733a2c51b5ddc03251a3c7de12352cc2f3cdb6fba15b27272f47e3a38f` |
| Motor do p16 (= p14) | `4617d01b4f2c6d2068a112fc75b039c9de6cf003161749089cbaf64662c16d54` |
| Pacote p14 (44.187.090 B, commit `48bd523`), entregue antes; sem os filtros novos | `2d4a76d8641de744df574a760781fc2a47e8d5655e10428ee2a754b6b7703e83` |
| Kit do p14 (fonte do commit `48bd523`) | `3eb246136aeb170e0faecb7f4607e49140df6e07991a9021314344ed2230e521` |
| Pacote p9 (44.184.703 B, commit `0b0d74b`), entregue antes; **tem o defeito da derrota** | `e5bd3fc76bae4ca8a37dca43971c03402fe14a9ca93837ee780bf1dd208d48b7` |
| Pacote p8 (commit `a670898`), **substituído**: a preparação pela ROM não terminava | `d3538e4d4672861e65d076e791183e31611ade05edd8dded6edaf2c5ae91e308` |
| Kit do p9 (fonte do commit `0b0d74b`) | `1f57d9bc41fd779329061666f5ecaab819a24fc388b32261f85d0b937692c2a7` |
| Motor do p9 | `4ef84aa29490ae6e1dc61780a32c508529d25edd49c759d94982a5bdf7063df0` |
| SDL2 2.30.10 `motor/lib/libSDL2-2.0.so.0` | `f8104c1d7fbe51298c50b570505d76a7a3ef837b4732f7fdf6fa1191504f95ac` (igual à DEV08) |
| Godot 4.4.1 release `runtime/godot` | `820f3fec74869f088dc4509737a5d30a8b54208a75d148ec26da9e0e839d9d9a` (igual à DEV08) |
| Idioma.trsmod do p18 (com `idioma_textos` e o `crono.txt` das 3 falas aprovadas) | `65234b718fcdce6e5b0eb5c9dfb67b25010368c8fb09f93d9e0721bf273b1f0c` |
| Idioma.trsmod do p17 (sem `crono.txt`) | `d517d4022398a4455396dff7c856f779243f4bb3a2c2fc91b8142708f23cfba4` |
| Vozes.trsmod (R14.1) | `24a3ebf65dfce0828b6e38ee72669ac27de14c5cad3bc6552c42fbe978f4e3ec` |
| Widescreen.trsmod | `9cc31655975de0ce6631e3e3d208b26910ca89169af41ff2e2686106d45b0d18` |
| Extensoes.trsmod | `6b3f14d6ff1514dab8d938d56223b94114bfc17550b0128b99c45cdaeffce72d` |

Montagem: `bash scripts/te_pacote_final.sh SAIDA MOTOR SDL GODOT_DIR MODS ROM` (a ROM só é lida para auditar).
Auditoria do p18: pacote 1.133 arquivos, **0 proibidos** (11 falsos positivos, 5 aceitos); Idioma 0 (36 falsos positivos), Vozes 0, Widescreen 0, Extensoes 0.
Cópias do p21: `/mnt/project-files/time-egg/dev09/` (substituiu o p18 ali; tar.gz + `.sha256` + JUNTAR + relatório reg21 + relatório reg20 do p20 com a ROM + telas) e Drive "Time Egg (Claude) - backups e pacotes" > "The Rainbow Shell - pacote Linux p21 (diorama voxel 3D, candidato 1.0) - privado, não publicar" (id `1wP-YD3V4KRS3rqSR-fe-MxtbKjoDSc8d`: 7 partes + SHA256SUMS + JUNTAR + manifesto + relatórios reg21 e reg20). O p18 continua na pasta dele no Drive.

Cópias do p18: `/mnt/project-files/time-egg/dev09/` (substituiu o p17 ali; tar.gz + `.sha256` + relatório reg18) e Drive "Time Egg (Claude) - backups e pacotes" > "The Rainbow Shell - pacote Linux p18 (Crono falante, 16 de 16 com ROM)" (id `1z27ADqE5MuJ_O7sxHBtCntDpzK-gTXQh`: 7 partes + SHA256SUMS + JUNTAR + manifesto + relatório). O p17 continua na pasta dele no Drive.
Auditoria do p17: pacote 1.129 arquivos, **0 proibidos** (11 falsos positivos, 5 aceitos); módulos iguais ao p16 (mesmos SHA-256).
Cópias do p17: `/mnt/project-files/time-egg/dev09/` (substituiu o p16 ali; tar.gz + `.sha256` + relatório reg9 + telas) e Drive "Time Egg (Claude) - backups e pacotes" > "The Rainbow Shell - pacote Linux p17 (Ordem 1 integrada, sem Time Egg, 16 de 16 com ROM)" (id `1u7KWTKAWCw5Bjd977F2qfGySvR1mGTdu`: 7 partes + SHA256SUMS + JUNTAR + manifesto + revisão + relatório). O p16 continua na pasta dele no Drive.
Auditoria do p16 (igual à do p14, p9 e p8): pacote 1.125 arquivos, **0 proibidos** (11 falsos positivos de contagem, 5 aceitos documentados em
`motor/ORIGEM.md`); Idioma 0 (36 falsos positivos), Vozes 0, Widescreen 0, Extensoes 0. As duas tabelas de 25 B que a
auditoria acusou na DEV09 viraram cálculo (`f28a2d7`). Pacote sem ROM, sem `ct_assets.dat`, sem `.ctmd`, sem saves.
Cópias: `/mnt/project-files/time-egg/dev09/` (tar.gz do p16 + `.sha256` + relatório da regressão de 16 itens + telas) e Drive "Time Egg (Claude) - backups e pacotes" > "DEV09 - pacote Linux p16 (16 de 16 com ROM, filtros novos)" (o p14 continua na pasta dele). A captura F12 (`d8002ff`) e os documentos do plano 1.0 (`d1c821f`) ficam para o próximo pacote, depois da Ordem 1 do ChatGPT.

## 4. Testes que rodaram de verdade (DEV09)

Ambiente: Ubuntu 24.04 na nuvem, Xvfb 1920×1080, Mesa llvmpipe, PulseAudio com saída nula, openbox. ROM legítima do
produtor só em cópia; saves só em cópia.

### 4.1 Teste permanente de regressão real — `tests/rainbow/dev09_regressao_real.py`

Trava contra perder os 15 recursos mostrados na DEV08, mais o item 16 (derrota em combate, desde `48bd523`). Abre o **pacote** numa casa vazia, roda o `JOGAR`, aperta teclas
pelo X como um jogador e confere o efeito nos arquivos que o jogo escreve (quadro TAF2, interface TUI1, saves, registros,
módulos instalados). Cada item sai PASSOU / FALHOU / NÃO RODOU, com evidência e captura. Controle negativo embutido:
cada item tem condição de falha explícita (ex.: slot errado, inglês no diálogo, quadro 4:3, sessão que sobra).

```
python3 -I tests/rainbow/dev09_regressao_real.py --pacote PACOTE.tar.gz --srm saves/2026-11-26_ctsave01_sequestro.srm \
    --saida /tmp/reg --rom rom/ct_usa.sfc --display :99 --pulse unix:/caminho/pulse/native
```

| Rodada | Resultado |
|---|---|---|
| reg3, p8, `--dados` (dados prontos) | **PASSOU 14 · FALHOU 0 · NÃO RODOU 1** (item 2 exige `--rom`) |
| reg4, p8, `--rom` (preparação pela tela) | **FALHOU no item 2**: "o extrator parou (código 512)". O `ct.exe` que a primeira execução compila na máquina do jogador não ligava (menu.c/battle.c chamam a interface Abalone, cujos fontes só estavam no alvo Cronolux). O pacote é montado com `CT_SO_JOGO=ON` e não compila o `ct`: só esta rodada pega o defeito. Corrigido em `0b0d74b`. |
| reg5, p9, `--rom` | **PASSOU 15 · FALHOU 0 · NÃO RODOU 0**; preparação em 13,7 min com `ct_assets.dat` = `b5900939…` (o hash fixado) |
| der9, p9, `--so-derrota` (controle negativo do item 16) | **item 16 FALHOU**: "buffer overflow" na espera da derrota — o defeito do p9 |
| der13, p13 (com `f54f415`), `--so-derrota` | **item 16 PASSOU**: motor vivo na espera; botão escureceu (brilho mínimo 0); título rodando (quadro 2687 → 3586) |
| reg6, p14, `--rom` | **PASSOU 16 · FALHOU 0 · NÃO RODOU 0**; preparação em 14,3 min com `ct_assets.dat` = `b5900939…`; derrota: brilho mínimo 0, título rodando (quadro 2162 → 3060) |
| reg8, p16, `--rom` | **PASSOU 16 · FALHOU 0 · NÃO RODOU 0**; preparação em 14,0 min com `ct_assets.dat` = `b5900939…`; derrota: brilho mínimo 0, título rodando (quadro 2690 → 3590) |
| reg9, p17 (`1992344`, sem Time Egg), `--rom` | **PASSOU 16 · FALHOU 0 · NÃO RODOU 0**; preparação em 21,3 min (mais lenta que os 14 min de antes; a máquina de teste tinha acabado de reiniciar, causa não investigada) com `ct_assets.dat` = `b5900939…`; saves na pasta nova `dados/saves` e ROM em `the-rainbow-shell/rom` (sem pasta `saves-time-egg`); derrota: brilho mínimo 0, título rodando (quadro 2073 → 2753) |
| reg18, p18 (`3fd5610`, Crono falante), `--rom` | **PASSOU 16 · FALHOU 0 · NÃO RODOU 0**; preparação em 16,7 min com `ct_assets.dat` = `b5900939…`; derrota: brilho mínimo 0, título rodando (quadro 2166 → 3062) |
| reg20, p20 (`fc9b476`, diorama voxel), `--rom` | **PASSOU 16 · FALHOU 0 · NÃO RODOU 0**; preparação em 16,7 min com `ct_assets.dat` = `b5900939…`; derrota: brilho mínimo 0, título rodando (quadro 2683 → 3581) |
| reg21, p21 (`9d5c297`, final da Ordem 3), `--dados` | **PASSOU 15 · FALHOU 0 · NÃO RODOU 1** (item 2 só com `--rom`; do p20 ao p21 só mudou o caminho do diorama ligado) |

Regra: antes de entregar um pacote, rodar a bateria com `--rom` (cerca de 35 min).

| # | Recurso | Evidência (reg3 e reg5) |
|---|---|---|
| 2 | Preparação pela ROM | reg5: `ct_assets.dat` = hash esperado `b5900939…` em 13,7 min, pela tela Jogar → Abrir ROM |
| 1 | JOGAR abre o Abalone | Godot do pacote no ar, menu desenhado |
| 3 | Instalação automática | 22 módulos (os 21 da DEV08 + `idioma_textos`), perfil gravado |
| 4 | Novo jogo | até a primeira fala, passando modo de batalha e nome |
| 5 | Importar `.srm` | origem 2 → jogo 1 byte a byte; arquivo de origem intacto |
| 6 | Carregar importado | motor no jogo 2 importado (quadro 171, campo); registro "from a save" |
| 7 | Salvar no jogo | jogo 3 gravado pelo menu (assinatura válida); jogos 1 e 2 intactos |
| 8 | Cópias de segurança | `ct_sram.srm.pre-import-*.srm` na substituição; `.bak` = conteúdo anterior ao gravar |
| 9 | Diálogo traduzido | "Crono… / Crono! / Bom dia, Crono!" na interface Abalone, sem palavra inglesa |
| 10 | Tela ampla real | quadro 398×224 (4:3 seria 256); registro "perfil 16:9 aceito" |
| 11 | Janelas transparentes | caixa de fala com opacidade 127/255; registro "janelas a 50%" |
| 12 | Menu moderno | abas PT (Equipar, Itens, Técnicas, Ajustes, Grupo, Salvar) na interface Abalone |
| 13 | Minimapa | 2.448 pixels da moldura no quadro do mapa-múndi |
| 14 | Sair para o Abalone | motor encerrado, sessão `/dev/shm` apagada, Abalone continua aberto |
| 15 | Vozes R14.1 | mapa com 247 eventos; Chute Triplo R14.1; 28 falas PT; 247 arquivos presentes |
| 16 | Derrota em combate | Abalone reaberto com `CT_BATTLE_PCHP=1` (gancho de teste do motor, inerte sem a variável: equipe com 1 de vida); luta da Floresta de Guardia perdida; motor vivo na espera; botão escurece (brilho TUI1 ≤ 4); volta ao título rodando |

### 4.2 Provas automáticas da interface e dos textos

| Prova | Resultado |
|---|---|
| `tests/ui_abalone_prova.sh` (com DISPLAY) | **130 passaram, 0 falharam** em `1992344` (antes 116 em `d8002ff`; +14 da cópia das pastas antigas do jogador: saves, ROM e vídeo, com controle negativo e link recusado). Inclui avisos do menu, setas de rolagem, brilho do TUI1, folga das palavras e linhas empilhadas, filtros xBR, TV e Cinematográfico numa carta sintética, menu de vídeo e preferência gravada, captura F12 com o filtro e o painel do Abalone, com controles) |
| `tests/ui_abalone_prova.sh` (sem DISPLAY) | **91 passaram, 0 falharam** em `1992344` (antes 77; só a lógica) |
| `tests/ui_abalone_prova.sh` em `3fd5610` (Ordem 2) | **140 / 0** com tela e **101 / 0** sem tela (+10: aba Idioma, opção Crono falante e catálogo) |
| `tests/ui_abalone_prova.sh` em `413c6a7` (Ordem 3) | **150 / 0** com tela e **111 / 0** sem tela (+10 do ChatGPT: opção do diorama, gravação, troca para Nítido, conflitos) |
| `tests/rainbow/test_voxel_diorama.c` (ASan + UBSan, sala sintética) | **51 / 0** (com controle negativo: sem a correção da tampa, 55 pixels errados) |
| Diorama desligado × motor `f63e635`, rota até o quadro 34272 | **300/300 quadros iguais em 4:3 e 300/300 em 16:9**; estado inteiro do jogo ligado × desligado **6/6 igual** |
| `tests/rainbow/te27_homologacao.py` (motor real, catálogo aprovado) | **5 de 5**: C003, C011 e C018 sem mudar tempo, cena nem save; 12 de 12 controles; save recarregado |
| `tests/rainbow/test_crono_runtime.c` / `test_crono_catalog.c` | 73 / 0 e 19 cenários (catálogo real conferido contra a lista do motor) |
| `tests/rainbow/test_migrar_saves.py` | 8 de 8 (cópia das pastas antigas do Abalone, falha isolada por fonte, nome igual ao `project.godot`) |
| Testes sintéticos do motor (`ct_depth_test` e mais 5) | 6 de 6 em `1992344` (o `ct_depth_test` estava desatualizado desde `e464b21`; corrigido o teste, não o motor) |
| `tests/texto_jogo_prova.sh DADOS SAIDA` | 0 falhas (inclui "Save" + "#" em dois pedaços → "Salvar #", e par desconhecido que não se junta) |
| `ct_texto_jogo_test.c` | rótulo 354 espaçado e em dois pedaços |

### 4.2b Crono falante no Abalone real do p18 (Ordem 2)

Casa de teste nova, dados prontos copiados, sem saves. Opção ligada pelo próprio menu (Configurações > Idioma >
Crono falante), Jogar > Novo jogo; o motor do pacote recebeu só a rota automática do começo por um invólucro que
também grava o ambiente. Ligado: `TRS_CRONO_CATALOGO` = `crono.txt` instalado (igual ao aprovado) e, na cozinha,
"Crono: Eu não esqueci. Já tô indo." inteira na caixa do Abalone. Desligado (controle): ambiente sem catálogo, a
mesma fala da mãe ("Isso mesmo, Lucca!") aparece e nenhuma página do Crono. Telas no Drive privado. Detalhes:
`docs/time-egg/ORDEM2-HOMOLOGACAO.md` §10.

### 4.2c Diorama voxel no Abalone real (Ordem 3)

Pacote p19: opção ligada pelo menu (Configurações > Vídeo > "Diorama voxel (experimental)", aviso de troca para
Nítido), Novo jogo, F12 na casa do Crono e na Feira; desligada pelo menu, o jogo volta ao 2D. Pacote p21: diorama com
o filtro Cinematográfico por cima, vendedores visíveis nas tendas da Feira. 15 capturas no Drive privado (pasta
`1VPpeKpZWZ1Mo9qTdd053I-1WqEJ73XEi`). Detalhes: `docs/time-egg/ORDEM3-RELATORIO.md`.

### 4.3 Vistos no Abalone real (Xvfb), pacotes p6–p8

Menus do jogo inteiros em PT e no estilo Abalone (Itens com quantidades, Equipar, Grupo, Ajustes, Salvar "Espaços",
Técnicas); diálogo; combate com um menu só, nomes de inimigos em PT, números de dano, CRT e tela ampla; pausa e
"Encerrar partida" novos; CRT aplicado e gravado (`efeitos_video: crt_mask`); salvar em ponto de salvar dentro de mapa;
instalação limpa do p8 (SHA256SUMS ok, 22 módulos, carregar, "Salvar #").

Depois (p11–p14): fuga (comparada com a interface desligada: igual ao original), derrota até o título e carregar de
novo (com AddressSanitizer: sem erro de memória), loja do Mercado de Truce (Comprar e Vender), menus Equipar/Itens/Técnicas.
Filtros novos (Abalone do commit dos filtros trocado na instalação de teste): xBR e TV analógica no mapa-múndi de 600 d.C.,
comparados com o nítido no mesmo lugar (a névoa que corre no mapa é do próprio jogo, aparece no nítido também).

**Não testado ainda:** finais, controle físico, GPU real, filtros suave/varredura/LCD um a um no jogo.

## 5. Matriz em cinco estados (R65 + TE-01–27)

Critério: `DEV09-AUDITORIA.md` §1 (HOMOLOGADO = visto funcionando em jogo real; INTEGRADO = ligado e alcançável, sem
prova em jogo; EXPERIMENTAL; DESENVOLVIDO_FORA; INEXISTENTE). Só mudaram os itens marcados ▲; os demais seguem as fichas
da auditoria.

Totais: **HOMOLOGADO 10 · INTEGRADO 8 · EXPERIMENTAL 10 · DESENVOLVIDO_FORA 3 · INEXISTENTE 8** (auditoria: 7 · 11 · 10 · 3 · 8).

| Item | Nome | Estado | Cobertura / nota |
|---|---|---|---|
| R65-01 | Widescreen nativo | HOMOLOGADO | parcial: campo, mundo e ▲combate vistos; sequências não vistas |
| R65-02 ▲ | Seletor único de filtros | HOMOLOGADO | parcial: CRT visto aplicado na hora e gravado; demais estilos não vistos um a um; TV analógica e Cinematográfico feitos (DEV09) |
| R65-03 | 2.5D nativo | EXPERIMENTAL | sem mudança |
| R65-04 | Transparência | HOMOLOGADO | parcial: diálogo a 50% (teste permanente item 11) |
| R65-05 | Movimentos suaves | INTEGRADO | sem mudança |
| R65-06 | Magias rápidas | EXPERIMENTAL | sem mudança |
| R65-07 ▲ | Idioma nativo | HOMOLOGADO | ampliado: diálogo, menus internos, nomes de itens/técnicas/inimigos, combate, salvar, mapa-múndi e ▲lojas em PT; finais não vistos |
| R65-08 ▲ | Vozes nativas | HOMOLOGADO | parcial: o produtor ouviu em combate no vídeo de 01:24Z ("vozes ficaram boas"); mapa 247 eventos no teste permanente |
| R65-09 | Sprites alternativos | EXPERIMENTAL | sem mudança |
| R65-10 | Música alternativa | INTEGRADO | sem conteúdo |
| R65-11 | Configuração sincronizada | INTEGRADO | filtro de vídeo agora vale na hora |
| R65-12 | Primeira execução | HOMOLOGADO | parcial: preparação e instalação (teste permanente itens 2 e 3) |
| TE-01 | Salvamento automático | EXPERIMENTAL | regra do produtor: só com prova de restauração segura |
| TE-02 | Salvamento rápido | EXPERIMENTAL | idem |
| TE-03 | Controles | INTEGRADO | Z/X agora também nos menus do Abalone; controle físico não testado |
| TE-04 | Volumes | INTEGRADO | sem mudança |
| TE-05 | Avanço rápido | EXPERIMENTAL | sem mudança |
| TE-06 | Retroceder | DESENVOLVIDO_FORA | sem mudança (regra do produtor) |
| TE-07 | Capturas PNG | INTEGRADO | F12 agora é do Abalone: grava a tela como o jogador vê (filtro, janelas e letras do Abalone) na resolução da janela; antes o PNG do motor saía sem as letras e com a cor-chave |
| TE-08 | Modo fotografia | INTEGRADO | sem mudança |
| TE-09 | Desempenho adaptativo | EXPERIMENTAL | sem mudança |
| TE-10 | Saves e backups | HOMOLOGADO | ampliado: importar, substituir com cópia, `.bak`, salvar no mapa-múndi e ▲em ponto de salvar dentro de mapa; exportar `.rsave` não provado |
| TE-11 | Acessibilidade | EXPERIMENTAL | sem mudança |
| TE-12 | Conflitos de mods | INTEGRADO | sem mudança |
| TE-13 | Galeria | INEXISTENTE | |
| TE-14 | Bestiário | INEXISTENTE | |
| TE-15 | Diário | EXPERIMENTAL | sem mudança |
| TE-16 | Voxel 3D | HOMOLOGADO | diorama 3D no jogo (Ordem 3), estilo "Maquete" escolhido pelo produtor; opção desligada por padrão; desligado = quadro idêntico |
| TE-17 ▲ | Menu interno moderno | HOMOLOGADO | ampliado: abas e submenus (Itens, Equipar, Técnicas, Ajustes, Grupo, Salvar) na interface Abalone; tela clássica de Técnicas ainda apertada |
| TE-18 ▲ | HUD de combate | HOMOLOGADO | parcial: combate inteiro na interface Abalone, um menu só; ▲fuga e derrota vistas (derrota no teste permanente, item 16) |
| TE-19 | Filtros ampliados | INTEGRADO | xBR (níveis 1 e 2, escala qualquer), TV analógica (NTSC) e Cinematográfico feitos aqui; xBR e TV vistos no jogo; falta ScaleFX |
| TE-20 | Cinemáticas | INEXISTENTE | |
| TE-21 | Minimapa | HOMOLOGADO | parcial: mapa-múndi (teste permanente item 13) |
| TE-22 | Conquistas | INEXISTENTE | |
| TE-23 | Finais | INEXISTENTE | |
| TE-24 | Inventário inteligente | INEXISTENTE | |
| TE-25 | Retratos HD | INEXISTENTE | |
| TE-26 | Correções comunitárias | INEXISTENTE | |
| TE-27 | Crono falante | HOMOLOGADO | 3 de 107 falas (C003, C011, C018), aprovadas pelo produtor; opção desligada por padrão |

HOMOLOGADO aqui é a prova feita por Claude no Abalone real (Xvfb), menos R65-08, que o produtor ouviu. Não substitui a
homologação do produtor no hardware dele.

## 6. Pendências reais, em ordem

1. Acabamentos da interface: tela clássica de Técnicas ainda apertada. (Derrota, fuga e lojas testadas; avisos do menu,
   setas de rolagem e brilho dos painéis já no estilo Abalone e no p14.)
2. Salvamento automático/rápido e retroceder (TE-01/02/06): só com prova de restauração segura e equivalente.
3. Filtros: falta ScaleFX (xBR, TV analógica e Cinematográfico feitos); HD-2D a avaliar em jogo (o voxel, TE-16, foi
   feito na Ordem 3).
4. TE inexistentes (13, 14, 20, 22–26).
5. Pacote final `TheRainbowShell-TimeEgg-Linux-x86_64.tar.gz` com homologação real e cópia no Drive.

### Desenvolvimento futuro (pedido do produtor em 11/12/2026, não é para agora)

- **Crono falante, capítulo a capítulo (depois da 1.0).** Ampliar as falas do Crono provando novos momentos um
  capítulo de cada vez, começando pelas candidatas C027, C067 e C108 (precisam de save ou rota até o santuário da
  catedral, local 083). Cada momento novo passa pelo mesmo caminho da Ordem 2: âncora real, prova de que a página
  não muda o jogo (`tests/rainbow/te27_homologacao.py`), controles negativos, aprovação da fala pelo produtor.

- **Nomes longos e nova localização PT-BR.** Como a interface Abalone desenha o texto, dá para romper o limite original
  de caracteres (técnicas, itens e lugares, hoje com cerca de 11 letras). Criar um catálogo de nomes longos e refazer a
  localização PT-BR com nomes melhores, sem a amarra do tamanho. O **Frog continua falando em português arcaico**.
  O jogo sem a interface Abalone (modo clássico) mantém os nomes curtos que cabem na fonte original.
- **Missões paralelas novas (sidequests).** Cenários montados pela IA recombinando tiles e sprites do próprio jogo (lidos
  da ROM do jogador, nunca distribuídos), com eventos, falas e vozes guiados pelo produtor. Pede um formato próprio de
  mapas e eventos, carregável por mod, e um jeito de entrar e sair dessas áreas sem mexer na história original.
- **Motor de gráficos procedurais.** Conversão automática dos sprites em etapas: primeiro vetorização (depixelização),
  depois volume (voxel/2.5D, ligando com o TE-16). O automático faz o grosso; o produtor aprova ou corrige os casos
  ruins numa tela de revisão. Tudo gerado na máquina do jogador, a partir da ROM dele.
