# A troca com o Abalone no Windows: imagem, interface e avisos

O motor entrega 60 imagens por segundo ao Abalone. Até aqui cada uma era um arquivo novo: criar, escrever, renomear. No Windows isso
custa mais que o próprio jogo (numa partida, de 63% a 75% do trabalho do motor foi troca de arquivos). Agora o motor abre **um** arquivo,
`quadros0`, na pasta da sessão, e escreve por cima dele a partida inteira, sem criar nem renomear.

Esse arquivo é também **memória do motor** (`ct_win_mapeia`): publicar uma imagem é copiá-la para lá, sem chamar o sistema. O Abalone lê
o arquivo como outro qualquer e vê a mesma memória, sem precisar de extensão nativa no Godot. Medido com imagens de 1592 x 896 (4,3 MB):
escrever caiu de 2,5 para 0,5 ms, e o disco, de 35 MB/s para menos de 1 MB/s.

## Como não misturar duas imagens

São 4 lugares, e a imagem número N mora no lugar N % 4. O motor apaga o cabeçalho do lugar, escreve os pixels, põe o cabeçalho de volta e
só então anuncia o número no começo do arquivo. O Abalone confere o cabeçalho **antes e depois** de ler os pixels; se mudou, joga fora e
pega outra no próximo refresco. Quando a imagem cresce (cenas em HD), o motor abre `quadros1`, maior, e o velho aponta para ele.

O `FileAccess` guarda o último pedaço lido: voltar ao mesmo ponto pode devolver o número **velho** (no Linux acontece). Por isso cada
leitura de cabeçalho passa antes por outro ponto do arquivo (`_de_novo`). Não tire: a conferência deixaria de valer.

Formato, byte a byte: `motor/src/ct_quadro_fixo.h`. Leitor: `abalone/project/quadro_fixo.gd`.

## Interface e avisos

- **Interface** (TUI1): mesmo formato, em `textos0`, com o cabeçalho `TUF1`. O Abalone volta a olhar o arquivo `ui` se ele aparecer.
- **Avisos** (`pause`, `quit`...): são uma dúzia de perguntas por quadro, quase sempre com "não" como resposta. O motor lista a pasta uma
  vez (`ct_win_pasta_tem`) e a lista serve às perguntas dos 4 ms seguintes. O que ele próprio cria ou renomeia conta na hora.
- **Tema e formato da janela** (`ui-theme`, `ui-janela`): só são reabertos quando a hora do arquivo muda.

## Reserva

- `TRS_FRAME_MAPA=0` volta à escrita comum no mesmo arquivo; é também o que acontece se o Windows recusar o mapeamento.

- Se o arquivo não abre ou uma escrita falha, o motor volta ao caminho antigo (`fq0` a `fq3` e `frame`) até o fim da partida, e avisa no
  log. O Abalone olha o caminho antigo depois de 300 ms sem imagem nova.
- `TRS_IMAGEM_FIXA=0`, antes de abrir o launcher, desliga.
- Só no Windows. No Linux a sessão já fica em `/dev/shm`, e nada mudou.

## Testes

```sh
cc -std=gnu11 -I motor/src motor/tests/ct_quadro_fixo_test.c -o q && ./q PASTA
QUADRO_TESTE=./q QUADRO_PASTA=PASTA godot --headless --path abalone/project --script res://test_quadro_fixo.gd
```

O segundo põe um leitor lento contra o motor escrevendo: as imagens atropeladas têm de ser recusadas, e nenhuma misturada pode passar.
