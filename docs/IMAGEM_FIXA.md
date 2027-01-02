# A imagem do jogo num arquivo só

O motor entrega 60 imagens por segundo ao Abalone. Até aqui cada uma era um arquivo novo: criar, escrever, renomear. No Windows isso
custa mais que o próprio jogo (numa partida, de 63% a 75% do trabalho do motor foi troca de arquivos). Agora o motor abre **um** arquivo,
`quadros0`, na pasta da sessão, e escreve por cima dele a partida inteira: fica no cache de memória, sem criar nem renomear.

## Como não misturar duas imagens

São 4 lugares, e a imagem número N mora no lugar N % 4. O motor apaga o cabeçalho do lugar, escreve os pixels, põe o cabeçalho de volta e
só então anuncia o número no começo do arquivo. O Abalone confere o cabeçalho **antes e depois** de ler os pixels; se mudou, joga fora e
pega outra no próximo refresco. Quando a imagem cresce (cenas em HD), o motor abre `quadros1`, maior, e o velho aponta para ele.

O `FileAccess` guarda o último pedaço lido: voltar ao mesmo ponto pode devolver o número **velho** (no Linux acontece). Por isso cada
leitura de cabeçalho passa antes por outro ponto do arquivo (`_de_novo`). Não tire: a conferência deixaria de valer.

Formato, byte a byte: `motor/src/ct_quadro_fixo.h`. Leitor: `abalone/project/quadro_fixo.gd`.

## Reserva

- Se o arquivo não abre ou uma escrita falha, o motor volta ao caminho antigo (`fq0` a `fq3` e `frame`) até o fim da partida, e avisa no
  log. O Abalone olha o caminho antigo depois de 300 ms sem imagem nova.
- `TRS_IMAGEM_FIXA=0`, antes de abrir o launcher, desliga.
- Só no Windows. No Linux a sessão já fica em `/dev/shm`, e nada mudou.

Os dados da interface (`ui`) e os avisos (`pause`, `quit`...) continuam em arquivos próprios.

## Testes

```sh
cc -std=gnu11 -I motor/src motor/tests/ct_quadro_fixo_test.c -o q && ./q PASTA
QUADRO_TESTE=./q QUADRO_PASTA=PASTA godot --headless --path abalone/project --script res://test_quadro_fixo.gd
```

O segundo põe um leitor lento contra o motor escrevendo: as imagens atropeladas têm de ser recusadas, e nenhuma misturada pode passar.
