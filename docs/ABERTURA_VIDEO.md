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

## Cinemática do sumiço da Marle (30/12)

`abalone/project/video/marle_sumico.ogv` (TE20_002A_Marle, 25 s, 1280x720, Theora + Vorbis, 7,7 MB) com trilha sonora nova do
ElevenLabs (flow `TRS cinematica sumico da Marle`, 1 take). Toca no Telepod da Feira (loc 008), logo antes de a Marle sumir.

- **Gatilho (medido na ROM, 31/12):** o script da cena 8 usa a tabela de diálogo 0x3CBA00; as caixas 99 (Taban "Todos os sistemas ligados!"),
  **100 (Lucca "Begin energy transfer!")** e 101 (Marle "What's happening? My pendant...it's...", quando ela some no portal)
  vêm em sequência. O vídeo toca quando a **caixa 100 fecha**, e em seguida o jogo continua com o portal e a Marle sumindo.
  O motor usa o mesmo canal do vídeo de abertura (marcador `intro-video` com o conteúdo `marle`, como `1` e `demo`); o launcher toca
  `res://video/marle_sumico.ogv`. Liga com `TRS_CINE_VIDEO=1` (o launcher liga sempre que o arquivo existe, fora do modo Original e da recuperação), sem depender da opção "Vídeos do canal AIGamime", porque a cena é nossa; qualquer tecla pula; uma vez por sessão.
- **Testes:** `TRS_CINE_MARLE="tabela:indice"` e `TRS_CINE_LOC` (hex) trocam o ponto; `TRS_CINE_TRACE=1` imprime cada caixa aberta
  (`cine: loc XXX box table T index I`). Provado no motor (jogo novo, Xvfb): com o ponto trocado para uma caixa do quarto do Crono, o
  marcador `marle` sai quando a caixa fecha e o jogo segue. A cena 8 em si não foi percorrida em jogo (a Feira exige a história até lá).

## Demonstração da tela de título parada (30/12)

Na tela de título original, se o jogador não aperta nada, o jogo cai na demonstração (attract: sobrevoo, lutas, corrida).
No The Rainbow Shell essa demonstração é trocada pelo vídeo `abalone/project/video/demonstracao.ogv` (vídeo "Abertura"
do canal [AIGamime](https://www.youtube.com/@AIGamime), usado com a autorização dele; 2:03, 640x360, Theora + Vorbis,
15 MB; refazer: `ffmpeg -i Abertura.mp4 -c:v libtheora -b:v 900k -g 48 -c:a libvorbis -q:a 3 demonstracao.ogv`).

- **Como funciona:** quando a sequência do título termina SEM Start (`$7F0060 = 0`: tempo esgotado ou L+R), o motor, em vez
  de reiniciar para a demonstração, publica o marcador `intro-video` com o conteúdo `demo`, espera `intro-video-done`
  (mesmo mecanismo do vídeo de abertura, `fieldHostVideo` em `motor/src/field.c`) e então faz o reset a frio de volta ao
  título. O launcher escolhe o arquivo pelo conteúdo do marcador (`_intro_tick`).
- **Liga:** `TRS_DEMO_VIDEO=1` (launcher, mesma condição da abertura em vídeo: opção "Vídeos do canal AIGamime", Configurações > Geral). Qualquer tecla pula o vídeo; volta ao título.
- **Não provado em jogo:** o motor compila, mas não há ROM nem janela aqui. A prova é: deixar o título parado, ver o vídeo,
  ouvir o som voltar e ver o título de novo.
- **Créditos:** AIGamime (AVISOS_DE_TERCEIROS.md, README).
