# The Rainbow Shell 1.1.5 — jogo mais leve

Data: 23/12/2026 (America/Sao_Paulo). Parte da `main` com os PRs #80 a #84.

## O que muda desde a 1.1.0

| PR | O que muda |
|---|---|
| #80 | Removidos os recursos que deixavam o jogo lento: interpolação, resolução interna 2x a 4x, xBR, TV analógica, Cinematográfico, CRT, LCD, dedither, MMPX, Modo profundidade (2.5D), diorama voxel e ajuste automático. Ficam Nítido, Suavizado, Varredura suave, Tela ampla e Recorte de bordas, sempre em 1x. Escolhas antigas gravadas voltam sozinhas para o original. Detalhes e medidas: `docs/DESEMPENHO_RECURSOS_REMOVIDOS.md` |
| #81 | Laboratório de sprites: botão em Configurações > Mods > Criar; `tools/sprite_lab.py` e `tools/ctsprites.py` vão no kit do pacote |
| #82, #83 | Menu do Y em lista à esquerda com cartões do grupo (estilo Octopath), na paleta de cada interface; barra da tela de Itens; guia do laboratório de sprites |
| #84 | Motor: a composição do mapa (que a neve e a névoa refazem quase todo quadro) pula linhas zeradas e pixels sem sub-tela; quadros idênticos byte a byte em 10 salas, cerca de 8% menos CPU do motor |

Também entraram desde a 1.1.0 (PRs #55 a #78): neve, Jogabicho, Alívio, tradução falada, menus estilo Octopath com interface Time Egg, regras entre mods, efeitos suaves, voxel V8 (hoje removido do menu), sons dos inimigos (`Inimigos.trsmod`, opcional) e fundos do menu do Y.

## Como montar os pacotes

`TRS_VERSAO=1.1.5` (agora o padrão) em `scripts/te_pacote_final.sh` (Linux) e `scripts/te_pacote_windows.sh` (Windows), com os `.trsmod` do pacote: Extensoes, Idioma, Vozes e Widescreen. Os pacotes não entram no Git; confira os hashes do pacote que você publicar com `sha256sum`.
