# Introdução em vídeo (jogo novo)

## Abertura em uso (desde 01/01/2027)

`abalone/project/video/introducao.ogv`: 36 s, 1280x720, 24 qps, Theora + Vorbis, 27 MB. Vídeo do produtor (`The_Rainbow_Shell_Introducao_v4`):
o mar, a Feira, a floresta, a casa e o Crono dormindo, com fade no fim.

- **Quando toca:** em um jogo novo, depois do nome do Crono e antes de a mãe o chamar. O sobrevoo original do mapa saiu.
- **Pular:** qualquer tecla, botão ou clique.
- **Não vale** no modo Original nem na recuperação: ali fica a abertura original.
- Vai no pacote (`scripts/te_pacote_final.sh`). Sem o arquivo, o jogo segue direto para a mãe.
- **Refazer:** `ffmpeg -i origem.mp4 -vf scale=1280:720:flags=lanczos -af "loudnorm=I=-18:TP=-2:LRA=11" -c:v libtheora -q:v 4 -g 48 -c:a libvorbis -ar 48000 -q:a 5 introducao.ogv`

## Como funciona

O lançador liga `TRS_INTRO_VIDEO=1`. Quando a cena 0 do jogo novo manda ir ao mapa-múndi, o motor não toca a panorâmica: publica o marcador
`intro-video` na pasta da sessão e espera `intro-video-done` (`fieldIntroVideo`, em `motor/src/field.c`). O lançador (`_intro_tick`) toca o vídeo por
cima da janela e responde ao fim ou ao pular. Sem resposta em 5 s, o motor segue.

O motor ainda sabe pedir vídeo na tela de título parada (`TRS_DEMO_VIDEO`) e em duas cenas da Feira (`TRS_CINE_VIDEO`), mas o lançador não liga
nenhum dos dois: os vídeos que usavam esses pontos saíram do projeto em 01/01/2027.
