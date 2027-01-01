# Introdução em vídeo (jogo novo)

## Abertura em uso (desde 01/01/2027)

`abalone/project/video/introducao.ogv`: 36 s, 1280x720, 24 qps, Theora + Vorbis, 27 MB. Vídeo do produtor (`The_Rainbow_Shell_Introducao_v4`):
o mar, a Feira, a floresta, a casa e o Crono dormindo, com fade no fim.

- **Quando toca:** em um jogo novo, depois do nome do Crono e antes de a mãe o chamar. O sobrevoo original do mapa saiu.
- **Pular:** qualquer tecla, botão ou clique.
- **Não vale** no modo Original nem na recuperação: ali fica a abertura original.
- **Independe de `cinematicas`** e vai no pacote (`scripts/te_pacote_final.sh`). Sem o arquivo, o jogo segue direto para a mãe.
- **Refazer:** `ffmpeg -i origem.mp4 -vf scale=1280:720:flags=lanczos -af "loudnorm=I=-18:TP=-2:LRA=11" -c:v libtheora -q:v 4 -g 48 -c:a libvorbis -ar 48000 -q:a 5 introducao.ogv`

## Vídeos do canal AiGamime

> **DESLIGADO em 01/01/2027, até segunda ordem do produtor.** Nenhum dos quatro vídeos toca (abertura, demonstração da tela de
> título, choque de Crono e Marle, sumiço da Marle): valem as cenas originais do jogo, e a opção sai de Configurações > Geral.
> Para religar: `cinematicas := true` em `abalone/project/importar_rom.gd`. Os arquivos, o código do motor e a preferência de
> cada jogador (`.videos_aigamime`) ficam como estavam. O texto abaixo descreve o recurso quando ligado.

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

## Cinemáticas da Feira do Milênio (31/12)

Dois trechos do canal **AIGamime** (youtube.com/@AIGamime, com autorização do autor; créditos dele), 640x360, 24 qps, Theora + Vorbis,
tocados pelo mesmo canal do vídeo de abertura (marcador `intro-video`, conteúdo `choque` ou `marle`). Ligam com `TRS_CINE_VIDEO=1`
(o launcher liga quando um dos arquivos existe e a opção "Vídeos do canal AIGamime" está ligada, fora do modo Original e da
recuperação); qualquer tecla pula; cada um toca uma vez por sessão. A lista (`g_cines`) está em `motor/src/field.c`.

1. **O choque de Crono e Marle** (`video/choque_marle.ogv`, 11 s, 1,5 MB; trecho 0:20 a 0:31 do vídeo "Millenia Fair"). Toca na cena
   **1B7** (a Feira), tabela de diálogo 0x3CBA00, quando a **caixa 36 ABRE**: é a primeira fala depois da batida ("GIRL: Hey!!"; vêm
   depois 37 "Ouch, that hurt!", 38 "I'm so sorry! Are you okay?", 39 "Uh oh... My pendant!"). Medido no script da ROM
   (`c2 24` em 0x267 e `bb 25` em 0x26D da cena 1B7; a função 0x259 corre a animação da batida e abre essas caixas). O vídeo
   cobre a batida, a queda do pingente e o Crono ajudando a Marle a levantar; ao fim o jogo segue na caixa "Hey!!".
2. **O sumiço da Marle no Telepod** (`video/marle_sumico.ogv`, 12 s, 1,6 MB; trecho 03:08 a 03:20 do vídeo "Millenia 2", que acaba com ela
   no portal, antes de virar faíscas). Toca na cena **8**, tabela 0x3CBA00, quando a **caixa 101 FECHA** (Marle "What's happening? My
   pendant...it's..."): é o último instante com o sprite dela; em seguida o jogo continua com as faíscas e o pingente caindo no chão.
   Substitui o vídeo TE20_002A_Marle (25 s, 1280x720, com trilha do ElevenLabs), que segue no histórico do PR 149 e em
   `/mnt/project-files/marle-cinematica/`; para voltar a ele basta trocar o arquivo e o gatilho (caixa 100).

- **Refazer:** `ffmpeg -ss 20 -to 31 -i "Millenia Fair.mp4" -c:v libtheora -b:v 900k -g 48 -c:a libvorbis -q:a 3 choque_marle.ogv` e
  `ffmpeg -ss 188 -to 200 -i "Millenia 2.mp4" -af afade=t=in:d=0.05 -c:v libtheora -b:v 900k -g 48 -c:a libvorbis -q:a 3 marle_sumico.ogv`.
- **Testes:** `TRS_CINE_CHOQUE` / `TRS_CINE_MARLE` ="tabela:indice", `TRS_CINE_LOC_CHOQUE` / `TRS_CINE_LOC` (hex) trocam o ponto;
  `TRS_CINE_TRACE=1` imprime cada caixa aberta (`cine: loc XXX box table T index I`). Provado no motor (Xvfb, cena 1B7 por `--scene 439`,
  falando com um guarda da Feira): com o ponto trocado para a caixa 59, o marcador `choque` sai quando a caixa ABRE e o `marle` quando
  FECHA. **Não provado em jogo:** a batida real e a cena 8 (a Feira em jogo corrido exige a história até lá; a cena 1B7 carregada direto
  não arma a Marle). Quem testar: ligue `TRS_CINE_TRACE=1` e confira `cine: loc 1B7 ... index 36` na batida.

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
