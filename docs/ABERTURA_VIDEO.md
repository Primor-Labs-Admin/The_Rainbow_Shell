# Introdução em vídeo (jogo novo)

Em um jogo novo, depois de dar o nome ao Crono, o The Rainbow Shell toca o vídeo `abalone/project/video/abertura.ogv`
no lugar da abertura original (o sobrevoo do mapa de 1000 d.C., a página "Crono! Bom dia" e a chegada ao quarto).
Terminado o vídeo, o jogo continua no quarto do Crono, pronto para andar.

- **Vídeo:** a abertura do canal **AiGamime** (youtube.com/@AIGamime, com autorização do autor; créditos dele em
  `AVISOS_DE_TERCEIROS.md` e em Configurações > Sobre). Usa os primeiros 2:17 do vídeo recebido (o que vem depois não
  encaixa na cena), com fade de 1 s no fim. 137 s, 640x360 (a resolução do original recebido, sem ampliar), 24 qps,
  Theora + Vorbis, 12,6 MB. O Godot toca Theora sem biblioteca extra. Para refazer a partir de um MP4:
  `ffmpeg -i origem.mp4 -t 137 -c:v libtheora -b:v 650k -g 48 -c:a libvorbis -q:a 3 abertura.ogv`
- **Pular:** qualquer tecla, botão do controle ou clique. F11 (tela cheia) continua valendo.
- **Opção:** Configurações > Geral > "Vídeos do canal AiGamime" (`.videos_aigamime`, padrão ligado; lê a chave antiga `.intro_video`). Desligada, vale a abertura original. Outros vídeos do canal leem a mesma opção.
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
