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

## Cinemática do sumiço da Marle (30/12)

`abalone/project/video/marle_sumico.ogv` (TE20_002A_Marle, 25 s, 1280x720, Theora + Vorbis, 7,7 MB) com trilha sonora nova do
ElevenLabs (flow `TRS cinematica sumico da Marle`, 1 take). Toca no Telepod da Feira (loc 008), logo antes de a Marle sumir.

- **Gatilho (medido na ROM, 31/12):** o script da cena 8 usa a tabela de diálogo 0x3CBA00; as caixas 99 (Taban "Todos os sistemas ligados!"),
  **100 (Lucca "Begin energy transfer!")** e 101 (Marle "What's happening? My pendant...it's...", quando ela some no portal)
  vêm em sequência. O vídeo toca quando a **caixa 100 fecha**, e em seguida o jogo continua com o portal e a Marle sumindo.
  O motor usa o mesmo canal do vídeo de abertura (marcador `intro-video` com o conteúdo `marle`); o launcher toca
  `res://video/marle_sumico.ogv`. Só com Geral > "Introdução em vídeo" ligada; uma vez por sessão.
- **Testes:** `TRS_CINE_MARLE="tabela:indice"` e `TRS_CINE_LOC` (hex) trocam o ponto; `TRS_CINE_TRACE=1` imprime cada caixa aberta
  (`cine: loc XXX box table T index I`). Provado no motor (jogo novo, Xvfb): com o ponto trocado para uma caixa do quarto do Crono, o
  marcador `marle` sai quando a caixa fecha e o jogo segue. A cena 8 em si não foi percorrida em jogo (a Feira exige a história até lá).
