# R08 — Matriz de apresentação, sessões longas e medição na máquina do produtor

Data: 18/12/2026. Ramo de trabalho: `claude/project-thread-h8i5pa` (o ramo `fix/1.0.9-video-regressions-r01` está em
`8b2004d`, com o PR #24 do R07 juntado e CI verde). Versão do código: 1.0.9 neste lote; a próxima publicação será
1.1.0 (decisão do produtor, R09). `main` e a release estável não foram tocadas.

O handover pede a matriz 4:3, 16:9, 16:10 e 21:9 em Linux e Windows, uma sessão longa com logs e métricas, e a
situação exata de H01–H13 (Madrepérola). Pede também que nenhum FPS seja inventado: sem o hardware físico, preparar
pacote, roteiro de medição e diagnóstico, sem marcar a homologação física como feita.

## 1. Onde foi medido (e onde não foi)

| Item | Valor |
|---|---|
| Máquina | nuvem, Intel Xeon (4 CPUs lógicas), 15,7 GiB, sem GPU (Xvfb), Linux 6.18, glibc 2.39 |
| Motor | Release do ramo (CMake, `CT_DATAFREE=ON`, `CT_SO_JOGO=ON`), o mesmo que vai no pacote |
| Dados | preparados a partir da ROM do produtor, em pasta privada fora do Git |
| Save | cópia de um save local do produtor (Palácio do Oceano, arquivo 10, slot 1), em pasta privada |
| Interface | Abalone (`--ui`), sessão embutida como o Abalone a roda (`tools/te_host.py`) |

**Não medido:** a máquina do produtor (CachyOS, Intel Arc B570 10 GB, ~31 GiB, 12 CPUs), a máquina de referência
modesta (J4125) e o Windows físico. Os números abaixo são do motor (CPU) nesta nuvem; o desenho do Abalone na GPU
(escala, filtros, janela) não entra neles. Por isso não há aqui "FPS da máquina do produtor".

## 2. Matriz (22 rodadas)

Cada rodada: 14 s para abrir o save, depois 12 s andando (esquerda, direita, cima, baixo) e 4 s parado, com o pacing
dos quadros medido o tempo todo. Efeito do motor `v2_000` (o padrão do Abalone), salvo nas linhas de escala.
"Desenhado" conta os quadros do local jogado (loc 404) e da tela de título (loc 433/0); o título é sempre 4:3 e em
2D, por isso o total nunca é 100%. No local jogado: 2.5D 1.501 de 1.501, voxel 1.477 de 1.501 (24 de fade de
entrada), largura pedida 1.501 de 1.501.

| Caso | quadros/s | p95 ms | pior espera ms | esperas >25 ms | pausas >100 ms | desenhado | 2.5D ms (escala, p50/p95) | voxel ms (média/pior) | memória MiB |
|---|---|---|---|---|---|---|---|---|---|
| 4:3 2D | 60,3 | 18,4 | 19,4 | 0 | 0 | 2D | – | – | 55,6 → 55,6 |
| 4:3 2.5D leve | 60,3 | 18,6 | 27,1 | 1 | 0 | 2.5D 1634/1774 | 2× 3,4/4,2 | – | 59,1 → 59,1 |
| 4:3 2.5D luz | 60,3 | 18,9 | 19,8 | 0 | 0 | 2.5D 1634/1774 | 2× 3,4/4,0 | – | 57,2 → 58,9 |
| 4:3 voxel | 60,3 | 18,5 | 23,3 | 0 | 0 | voxel 1477/1774 | – | 3,7/5,4 | 58,7 → 58,8 |
| 16:10 2D | 60,3 | 18,3 | 21,8 | 0 | 0 | 2D | – | – | 55,7 → 55,8 |
| 16:10 2.5D leve | 60,3 | 18,7 | 20,6 | 0 | 0 | 2.5D 1633/1773 | 2× 4,6/5,3 | – | 60,3 → 60,3 |
| 16:10 2.5D luz | 60,3 | 18,6 | 22,9 | 0 | 0 | 2.5D 1634/1774 | 2× 4,6/5,5 | – | 60,0 → 61,7 |
| 16:10 voxel | 60,3 | 18,5 | 21,7 | 0 | 0 | voxel 1477/1774 | – | 4,2/6,7 | 59,7 → 61,3 |
| 16:9 2D | 60,3 | 18,4 | 20,5 | 0 | 0 | 2D | – | – | 56,0 → 56,6 |
| 16:9 2.5D leve | 60,3 | 18,6 | 21,8 | 0 | 0 | 2.5D 1634/1774 | 2× 4,9/5,5 | – | 61,3 → 62,9 |
| 16:9 2.5D luz | 60,3 | 18,6 | 20,1 | 0 | 0 | 2.5D 1634/1774 | 2× 4,9/5,7 | – | 61,3 → 63,0 |
| 16:9 voxel | 60,2 | 18,4 | 19,5 | 0 | 0 | voxel 1477/1774 | – | 3,9/5,1 | 61,9 → 61,9 |
| 21:9 2D | 60,3 | 18,4 | 20,7 | 0 | 0 | 2D | – | – | 57,4 → 58,2 |
| 21:9 2.5D leve | 60,3 | 18,6 | 21,2 | 0 | 0 | 2.5D 1634/1774 | 2× 6,0/6,8 | – | 64,5 → 66,2 |
| 21:9 2.5D luz | 60,3 | 18,6 | 21,8 | 0 | 0 | 2.5D 1634/1774 | 2× 6,0/6,8 | – | 64,4 → 66,1 |
| 21:9 voxel | 60,3 | 19,3 | 22,6 | 0 | 0 | voxel 1477/1774 | – | 4,1/6,3 | 63,9 → 64,5 |
| 16:9 2.5D luz escala 1× | 60,3 | 18,4 | 21,5 | 0 | 0 | 2.5D 1634/1774 | 1× 3,2/3,7 | – | 58,7 → 59,0 |
| 16:9 voxel escala 1× | 60,3 | 18,5 | 21,8 | 0 | 0 | voxel 1477/1774 | – | 3,8/10,1 | 61,3 → 61,4 |
| 16:9 2.5D luz escala 3× | 60,3 | 18,7 | 21,0 | 0 | 0 | 2.5D 1633/1773 | 3× 8,0/8,8 | – | 65,8 → 65,8 |
| 16:9 voxel escala 3× | 60,3 | 18,6 | 24,2 | 0 | 0 | voxel 1477/1774 | – | 3,8/6,0 | 64,6 → 64,6 |
| 16:9 2.5D luz escala 4× | 60,2 | 18,5 | 21,8 | 0 | 0 | 2.5D 1633/1773 | 4× 5,3/6,0 | – | 72,7 → 72,7 |
| 16:9 voxel escala 4× | 60,3 | 18,5 | 21,5 | 0 | 0 | voxel 1477/1774 | – | 3,9/5,5 | 67,9 → 67,9 |

Todas as rodadas terminaram com o motor fechando normalmente (`motor: 0`) e nenhum erro no log.

Leitura:

- **Ritmo:** 60,2–60,3 quadros/s em todas as 22. Em 22 × 16 s, um único intervalo passou de 25 ms (27,1 ms, 4:3
  2.5D leve) e nenhum passou de 100 ms.
- **2.5D:** o tempo do renderizador cresce com a largura (4:3 3,4 ms, 16:10 4,6, 16:9 4,9, 21:9 6,0 ms no p50, escala
  2) e com a escala (16:9, p50: 1× 3,2, 2× 4,9, 3× 8,0 e 4× 5,3 ms; o 4× mais barato que o 3× não foi investigado
  neste lote). Todos bem abaixo de 16,7 ms (um quadro a 60 Hz).
- **Voxel:** média 3,7–4,2 ms, pior 5,1–10,1 ms em todas as larguras e escalas.
- **Memória:** 55–73 MiB conforme o visual e a escala; nenhuma rodada cresceu mais de 2 MiB.

## 3. Sessões longas (2 × 10 min)

Roteiro em blocos de ~15 s repetidos por 10 minutos: anda 4 s para a esquerda e 4 s para a direita, abre o menu do Y
e fecha, memória medida a cada bloco (41 amostras).

| Sessão | quadros | quadros/s | pior espera ms | esperas >25 ms | pausas >100 ms | memória MiB (início → fim, máx.) | fim |
|---|---|---|---|---|---|---|---|
| Perfil recomendado (16:9, 2D, interface Abalone) | 26.521 | 60,27 | 23,7 | 0 | 0 | 55,8 → 55,8 (57,5) | `motor: 0` |
| Voxel (16:9, interface Abalone) | 26.515 | 60,3 | 44,2 | 1 | 0 | 61,2 → 60,5 (62,2) | `motor: 0` |

Nenhum erro no log (as linhas `ALSA lib ...` são a falta de placa de som nesta nuvem, não do jogo). Na sessão voxel,
o único intervalo acima de 25 ms (44,2 ms, andando para a direita no bloco 26 de 40) foi um quadro perdido, não uma
pausa. Fora do título, o diorama desenhou 28.813 quadros; os outros foram os do menu do Y aberto (o menu é sempre 2D)
e 4 a 5 quadros de reentrada por minuto. O voxel levou 3,7 ms em média e 16,5 ms no pior quadro da sessão.

## 4. Medição na máquina do produtor (`diagnostico/MEDIR.sh`)

O pacote Linux 1.1.0 traz a pasta `diagnostico/` com `MEDIR.sh`, `te_matriz.py` e `te_host.py`. Com o jogo fechado,
dentro da pasta `TheRainbowShell`:

```
bash diagnostico/MEDIR.sh 1        # 1 = espaço do jogo salvo (1 a 9), num campo ou cidade onde dá para andar
```

- Usa os dados já preparados pelo jogo (`~/.local/share/the-rainbow-shell/dados`, ou `TRS_DADOS`) e uma **cópia** do
  save; o save do jogador não muda. Recusa espaço vazio, jogo aberto e falta de dados, com a mensagem do que fazer.
- Roda as 22 rodadas e as 2 sessões longas (cerca de 31 minutos; `bash diagnostico/MEDIR.sh 1 0` pula as longas;
  `TRS_MEDIR_RAPIDO=1` faz só 16:9 em 2 minutos, para conferir se funciona).
- Grava só números em `~/rainbow-medicao-DATA/relatorio.md` e `dados.json`: sistema (CPU, memória, GPU por `lspci`),
  a tabela acima e as sessões longas. Nenhuma imagem do jogo, nenhum save, nenhum dado do jogo.
- Mede o motor. O desempenho do Abalone na GPU (Arc B570, J4125) precisa do olho do produtor ou de uma medição de
  quadros do Godot, que não existe ainda.

Prova da ferramenta: `tests/rainbow/test_te_matriz.py`, 17 verificações com arquivos sintéticos, na CI ao lado de
`test_25d_tempos.py` (inclui casos negativos: pasta vazia, motor que saiu antes, linha ilegível). Controle negativo:
trocar a soma de quadros desenhados pelo total faz o teste falhar.

## 5. Windows

A matriz usa `/dev/shm` e `/proc` do Linux; no Windows ela não roda. O pacote Windows 1.1.0 é conferido no Wine pela
regressão real de 16 itens (R09). Nada de desempenho foi medido em Windows físico.

## 6. H01–H13 (Madrepérola, `docs/MADREPEROLA_HOMOLOGACAO.md`)

Nenhum item foi homologado: todos continuam **pendentes do produtor**. O que existe de prova automática:

| Item | O que foi exercitado aqui (automático) | Falta (só o produtor) |
|---|---|---|
| H01 Inicialização, primeira execução | Regressão real do pacote 1.1.0 no Linux (Xvfb) e no Wine (R09): JOGAR abre, prepara pela ROM, instala módulos | Linux e Windows físicos |
| H02 Configurações PT/EN, tema | `ui_abalone_prova` (198 verificações), testes de tema na CI | Uso real, reabertura |
| H03 Diálogos, locais, eras | Item "diálogo traduzido" da regressão real | Leitura e sincronia em jogo |
| H04 Inventário, técnicas, loja | Menu do Y nas interfaces novas (`ui_abalone`, `name_ui_prova`), técnicas triplas sem travar (R07) | Operações em jogo |
| H05 Batalha compacta e clássica | Técnica tripla 0/16 pausas (R07); item "derrota" da regressão | Combate completo |
| H06 Minimapa | Item "minimapa" da regressão real | Histórico, escala, reinício |
| H07 Salvar, carregar, recuperação | Itens importar/carregar/salvar/backups da regressão; modo visual seguro (R07) | Progresso real |
| H08 Teclado, mouse, gamepad | Só teclas simuladas (xdotool e entrada da sessão) | Dispositivos reais |
| H09 Áudio | Item "vozes" da regressão (som num dispositivo nulo, não ouvido) | Ouvir |
| H10 4:3 / 16:9 / 16:10 / 21:9 | Esta matriz (22 rodadas), faixa do Monte Woe corrigida e medida (R07) | Olho do produtor nas 4 telas |
| H11 Hardware modesto, sessão longa | 2 × 10 min nesta nuvem (seção 3); `MEDIR.sh` pronto | Arc B570 e J4125 |
| H12 Inspeção artística | Nada | Tudo |
| H13 Motor limpo, mods opcionais | Instalação automática dos módulos (regressão), provas de mods na CI | Instalar, remover, restaurar |

## 7. Como repetir

```
python3 -I tools/te_matriz.py --motor BIN --dados DADOS --sram SAVE --slot N --saida PASTA_VAZIA [--rapido] [--longo MIN]
```

## 8. Limites

- Um save, um local (Palácio do Oceano). Locais mais pesados para o voxel (florestas, Monte Woe) foram medidos no R05
  e no R07, não nesta matriz.
- Nuvem sem GPU: o Abalone desenha por software no Xvfb; nenhum número aqui diz o FPS da janela do jogo.
- O som não foi ouvido (sem placa de som).

## Reversão

Só ferramentas, teste e a pasta `diagnostico/` do pacote: `git revert` do commit do R08 tira os três sem mexer no
jogo.

## Próximo passo

R09: pacotes 1.1.0 Linux e Windows com o Extensoes R65, regressão real nos dois, checksums e a publicação preparada.
O produtor roda `diagnostico/MEDIR.sh` na Arc B570 e na J4125 e envia `relatorio.md`.
