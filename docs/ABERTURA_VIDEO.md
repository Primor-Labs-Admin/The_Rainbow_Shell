# Introdução em vídeo (jogo novo)

Em um jogo novo, depois de dar o nome ao Crono, o The Rainbow Shell toca o vídeo `abalone/project/video/abertura.ogv`
no lugar da abertura original (o sobrevoo do mapa de 1000 d.C., a página "Crono! Bom dia" e a chegada ao quarto).
Terminado o vídeo, o jogo continua no quarto do Crono, pronto para andar.

- **Vídeo:** versão 4 do Alysson (nascer do sol no mar, feira com o sino, floresta, casa no penhasco, Crono dormindo), com música própria de abertura criada no ElevenLabs no lugar do áudio original (flow `trs_musica_abertura_1_folk-orquestral-84bpm`, folk orquestral calmo, instrumental, fade de 1 s no começo e 2,5 s no fim). 36 s, 1280x720, 24 qps, Theora + Vorbis, 10 MB (o original em H.264 1080p tem 60 MB). O Godot toca Theora
  sem biblioteca extra. Para refazer a partir de um MP4:
  `ffmpeg -i origem.mp4 -vf scale=1280:720 -c:v libtheora -b:v 2200k -g 48 -c:a libvorbis -q:a 2 abertura.ogv`
- **Pular:** qualquer tecla, botão do controle ou clique. F11 (tela cheia) continua valendo.
- **Opção:** Configurações > Geral > "Introdução em vídeo" (padrão ligado). Desligada, vale a abertura original.
  Não vale no modo Original (clássico) nem na recuperação.
- **Como funciona:** o launcher liga `TRS_INTRO_VIDEO=1` para o motor. Quando a cena 0 do jogo novo manda ir ao mapa-múndi
  (op 0xE0, loc >= 0x1F0), o motor não toca a panorâmica: usa o mesmo atalho do `CT_NGSKIP` (quarto do Crono, loc 2, flags
  levados), publica o marcador `intro-video` na pasta da sessão e espera `intro-video-done` (`fieldIntroVideo`, em
  `motor/src/field.c`), com simulação e áudio parados. O launcher (`_intro_tick`) pega o marcador, toca o vídeo por cima
  da janela, mantendo 16:9, e responde `intro-video-done` ao fim ou ao pular. Se o launcher não pegar o marcador em 5 s,
  o motor segue sem vídeo.
- **Sem vídeo no pacote** (arquivo ausente): a variável não é ligada e o jogo toca a abertura original.
- **Limite conhecido:** a página de texto que o jogo mostra entre o sobrevoo e o quarto também é pulada (é o atalho que
  o motor já tinha, tratado como "estado pós-cinemática"). Não foi possível testar o motor aqui (sem a ROM do jogo):
  a prova do ponto de entrada no quarto precisa ser feita em jogo.

## Demonstração da tela de título parada (30/12)

Na tela de título original, se o jogador não aperta nada, o jogo cai na demonstração (attract: sobrevoo, lutas, corrida).
No The Rainbow Shell essa demonstração é trocada pelo vídeo `abalone/project/video/demonstracao.ogv` (vídeo "Abertura"
do canal [AIGamime](https://www.youtube.com/@AIGamime), usado com a autorização dele; 2:03, 640x360, Theora + Vorbis,
15 MB; refazer: `ffmpeg -i Abertura.mp4 -c:v libtheora -b:v 900k -g 48 -c:a libvorbis -q:a 3 demonstracao.ogv`).

- **Como funciona:** quando a sequência do título termina SEM Start (`$7F0060 = 0`: tempo esgotado ou L+R), o motor, em vez
  de reiniciar para a demonstração, publica o marcador `intro-video` com o conteúdo `demo`, espera `intro-video-done`
  (mesmo mecanismo do vídeo de abertura, `fieldHostVideo` em `motor/src/field.c`) e então faz o reset a frio de volta ao
  título. O launcher escolhe o arquivo pelo conteúdo do marcador (`_intro_tick`).
- **Liga:** `TRS_DEMO_VIDEO=1` (launcher, mesma condição da abertura em vídeo; vai passar a obedecer à opção
  "Vídeos do canal AIGamime"). Qualquer tecla pula o vídeo; volta ao título.
- **Não provado em jogo:** o motor compila, mas não há ROM nem janela aqui. A prova é: deixar o título parado, ver o vídeo,
  ouvir o som voltar e ver o título de novo.
- **Créditos:** AIGamime (AVISOS_DE_TERCEIROS.md, README).
