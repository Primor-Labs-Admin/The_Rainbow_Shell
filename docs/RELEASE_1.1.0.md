# The Rainbow Shell 1.1.0 — candidata (handover R05–R09)

Data: 18/12/2026 (America/Sao_Paulo). Número escolhido pelo produtor para a próxima publicação ("A publicação nova
deverá ter número 1.1.0", 18/12). Ramo: `fix/1.0.9-video-regressions-r01` (PRs #20 a #25 e #27). `main` (`c3b9c9b`) e a
release estável `v1.09` não foram tocadas.

## O que muda desde a 1.0.9

| Etapa | O que muda | Registro |
|---|---|---|
| R01–R04 (antes deste handover) | Técnica tripla sem travar (#19), máscara de câmera ao vivo, larguras do voxel, 2.5D sem raios nulos, desempenho adaptativo, consulta opcional de atualização | `docs/HANDOVER_VIDEO_REGRESSIONS_R0*.md` |
| R05 | Rasterizador do voxel mais rápido, idêntico byte a byte ao R04 | `docs/HANDOVER_VOXEL_RASTER_R05.md` |
| Menu do Y | Ícones próprios nas interfaces Abalone e Madrepérola; descrição digitada sem piscar em inglês; retratos e figuras novas dos personagens (opção *Retratos e figuras novos*, ligada no perfil recomendado; arte no Extensoes R65, fora do Git) | PR #22 |
| R06 | 2.5D de ~21 ms para 4–6 ms por quadro, idêntico byte a byte ao R04, linhas em paralelo | `docs/HANDOVER_25D_PERF_R06.md` |
| R07 | Faixa cinza na luta das gárgulas (Monte Woe) em widescreen; floresta voltando para 2D no voxel; linha `[visual-resumo]`; modo visual seguro de uma sessão após saída inesperada | `docs/HANDOVER_ESTABILIDADE_R07.md` |
| R08 | Matriz de apresentação e sessões longas medidas; `diagnostico/MEDIR.sh` no pacote Linux | `docs/HANDOVER_MATRIZ_R08.md` |
| Vozes em inglês | Técnicas duplas e triplas em uníssono em inglês, com os nomes originais (aprovadas pelo produtor em 18/12); o lançador usa o inglês quando o jogo está em inglês e o português quando está em português; Robo e Frog com os efeitos aprovados; gravações no Vozes R14.9, fora do Git | PR #27 |
| R09 | Número 1.1.0; auditor do pacote reconhece contagem de 16 bits; figuras novas também no menu amplo do Y; pacotes candidatos | este documento |

## Pacotes candidatos

Montados do commit `5a8c63d52b84217846a233b6377a0817a1246708` (sem alterações locais), fora da CI porque levam o Extensoes R65 (com as
ilustrações do produtor) e o Vozes R14.9 (com as falas em inglês), que não vão para o Git nem para os artefatos da CI.
A CI do mesmo ramo monta os mesmos pacotes com o Extensoes R64 e o Vozes R14.8 da v1.08, que o lançador continua
aceitando.

| Arquivo | Bytes | SHA-256 |
|---|---|---|
| `TheRainbowShell-Linux-x86_64.tar.gz` | 97.620.864 | `1ca877d26dd0c3d1c51505d32f336f5e5cdae68d875afd63f581ef7329039cd5` |
| `TheRainbowShell-Windows-x86_64.zip` | 117.149.967 | `017695e3e1547ab30c40c82214ec0759b4556179885c0ce1866127c6de932ae7` |

Mods dentro dos pacotes (pasta `mods`, instalados na primeira abertura):

| Mod | SHA-256 | Observação |
|---|---|---|
| `Extensoes.trsmod` | `209624fdbb1ce608b6a8098ade187e054e350f5a8c8a2907e612224b033095d4` | R65 = R64 + módulo `retratos_novos` |
| `Idioma.trsmod` | `8728800347cecf06be4d063b096168fdda0d3bc16c469244d0e75876bac44499` | igual à 1.0.9 |
| `Vozes.trsmod` | `7cfebb5415501698b0eb1cb9704fb00e3d805887153bc557c51153c6bb6f2cb8` | R14.9 = R14.8 da 1.0.9 (`98dde596…`, ainda aceito) + uníssono em inglês; o resto igual byte a byte |
| `Widescreen.trsmod` | `9cc31655975de0ce6631e3e3d208b26910ca89169af41ff2e2686106d45b0d18` | igual à 1.0.9 |

## Provas

| Prova | Resultado |
|---|---|
| Regressão real do pacote Linux (Xvfb, ROM do produtor, save 01) | 16 de 16, preparação dos dados em 13,0 min; item 12 com 2 figuras novas nos cartões do menu do Y |
| Regressão real do pacote Windows (Wine 11) | 16 de 16 na 2ª passada (preparação 13,7 min). A 1ª passada do mesmo pacote deu 15 de 16: o item 13 leu um quadro do motor sem o minimapa, mas a captura de tela do mesmo momento mostra o minimapa; o mesmo item passou no Linux, no Wine com o pacote anterior e na 2ª passada |
| Auditoria contra a ROM | 0 trechos proibidos nos dois pacotes e nos 4 mods |
| Uníssono em inglês dentro do pacote Linux instalado | lançador do pacote: 60 técnicas em inglês com o jogo em inglês, 60 em português com o jogo em português (20/0); motor do pacote: 117/117 arquivos decodificados e 60/60 falas na agenda das técnicas, nos dois idiomas |
| Uníssono em inglês, preparo | 135 falas pelo roteiro; as 43 de Robo e Frog refeitas daqui batem com as aprovadas (43/43); alinhamento melhor em 75 de 75 vozes (correlação média 0,749 → 0,940) |
| CI do ramo (commit `5a8c63d`) | Linux, Windows, testes e visual verdes; `test_vozes_ingles` 30/0 |
| Testes locais | `ui_abalone_prova` 154/0, `test_interface_language` 36/0, `test_te_matriz` 18/0, `test_auditar_contagem16` 8/0 |
| Pacotes do commit anterior (`8d3381e`, sem o inglês) | Linux 16/16 e Wine 16/16, guardados como reserva |

## Classificação por critério do handover

| Critério | Situação |
|---|---|
| Técnicas triplas não travam (#19) | Testado automaticamente (0 de 16 medidas com pausa; controle negativo 7 de 8) — candidato |
| Recorte widescreen nas plataformas com correntes | Testado automaticamente (41 → 0 quadros com a faixa) — candidato; vídeo do produtor não visto |
| Floresta que cai para 2D | Testado automaticamente (22 → 0 trocas) — candidato |
| Desempenho 2.5D e voxel | Medido na nuvem (R05, R06, R08) — candidato; hardware do produtor não medido |
| Matriz 4:3 / 16:10 / 16:9 / 21:9 | Medida na nuvem (22 rodadas) — candidato; olho do produtor pendente |
| Sessão longa | 2 × 10 min na nuvem — candidato; Arc B570 e J4125 pendentes (`MEDIR.sh`) |
| Uníssono em inglês | Testado automaticamente (escolha por idioma 30/0 na CI; com o Vozes R14.9 real: 60 técnicas em inglês no plano do motor, 117/117 arquivos decodificados, 60/60 falas na agenda das técnicas) — candidato; luta em inglês não jogada, ouvido do produtor nas misturas pendente |
| Pacotes Linux e Windows de dois cliques | Testado automaticamente (regressão real no Xvfb e no Wine) — candidato |
| H01–H13 Madrepérola | **Bloqueado** para mim: dependem do produtor no hardware dele |
| Publicação | Preparada, não feita (decisão do produtor) |

## Limites conhecidos

- Nada foi medido ou jogado no hardware do produtor; a nuvem não tem GPU nem placa de som.
- O retrato da tela de nome foi conferido só aqui (sessões de teste e pacote), não em jogo pelo produtor.
- O vídeo do recorte widescreen não foi visto; a ligação com a faixa corrigida é provável, não confirmada.
- Textos dinâmicos e de mods podem não ter tradução inglesa.
- O 2.5D na escala 4× saiu mais barato que na 3× na matriz; não investigado.
- O uníssono em inglês foi conferido por medida (alinhamento, volume, agenda do motor), não ouvido numa luta em inglês.
  O Vozes R14.9 só funciona no jogo 1.1.0: um lançador anterior recusa o nome novo do mapa de vozes.

## Reversão

- Jogador: a 1.0.9 continua publicada; extrair a 1.0.9 numa pasta à parte e abrir por ela. Saves e dados ficam na
  pasta do usuário e servem às duas. A opção *Retratos e figuras novos* desligada volta à arte original sem trocar de
  versão; *Modo Original* desliga todos os aprimoramentos.
- Código: cada etapa é um PR separado para o ramo `fix/1.0.9-video-regressions-r01`; `git revert` do merge de um PR
  tira só aquela etapa. `main` não recebeu nada.

## Próximo passo

O produtor testa os pacotes (H01–H13), roda `bash diagnostico/MEDIR.sh` na Arc B570 e na J4125 e decide a
publicação: juntar o ramo na `main` e criar a página `v1.1.0` (passos prontos na pasta de entrega).

## Atualizações na main depois da publicação (23/12/2026), sem mudar o número da versão

O número vigente é **1.1.4** (a página publicada em 22/12; os scripts de pacote usam 1.1.4 por padrão). A `main` recebeu,
desde então, os PRs abaixo; pacotes feitos dela levam tudo isto, e a release publicada no GitHub só muda quando o produtor
substituir os arquivos dela.

| PR | O que muda |
|---|---|
| #80 | Removidos os recursos que deixavam o jogo lento: interpolação, resolução interna 2x a 4x, xBR, TV analógica, Cinematográfico, CRT, LCD, dedither, MMPX, Modo profundidade (2.5D), diorama voxel e ajuste automático. Ficam Nítido, Suavizado, Varredura suave, Tela ampla e Recorte de bordas, sempre em 1x. Escolhas antigas voltam sozinhas para o original. Medidas: `docs/DESEMPENHO_RECURSOS_REMOVIDOS.md` |
| #81 | Laboratório de sprites (Configurações > Mods > Criar) |
| #82, #83 | Menu do Y em lista à esquerda com cartões do grupo (estilo Octopath), na paleta de cada interface |
| #84 | Motor: composição do mapa mais leve na neve e névoa, quadros idênticos, cerca de 8% menos CPU do motor |
| #86 | Laboratório de sprites: ver a animação dos sprites (original e alterado) |
| #87 | Menu do Y em lista lateral vale também em 4:3, sem ligar opção |
| consolidação | Vozes dos sete chefes (Magus, Ozzie, Slash, Flea, Azala, Zeal, Dalton) no Inimigos.trsmod, com rodízio das falas de ataque e gancho de derrota; ver `docs/INIMIGOS_SONS.md` |
