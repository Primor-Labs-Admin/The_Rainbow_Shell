# Enviar chamado com imagem e som

Na janela Enviar chamado, a linha **Anexo (opcional)** oferece a tela da pausa atual, a última captura do F12 e o som dos
últimos 15 segundos. Começa em "Nenhum". A imagem escolhida aparece em miniatura e o som toca. Nada é enviado sozinho.

1. A imagem vira um JPEG novo, de até 1280 pontos de largura e 1,5 MB.
2. O motor guarda os últimos 15 segundos na memória (`motor/src/ct_som_recente.h`) e, ao pausar, grava um WAV na pasta da
   sessão, apagada ao fechar o jogo. É o som só do jogo, antes do volume; o microfone nunca é usado.
3. O recebedor (`ferramentas_canal/recebedor_anexos.gs`) guarda tudo numa pasta privada do Drive e devolve o id.
4. O texto vai ao formulário de sempre, com o link no campo "Link de imagem ou vídeo". Só quem tem acesso à pasta abre.

Se o anexo falhar, o texto também não vai e continua na janela. Se só o texto falhar, o anexo não é mandado de novo.

## Ligar o recebedor
A linha Anexo fica escondida, e o som não é guardado, enquanto `RECEBEDOR`, em `abalone/project/chamado.gd`, estiver vazio.
Ligado em 01/01/2027, na conta do canal. Para trocar de recebedor:

1. Em script.google.com, com a conta do canal: Novo projeto, colar `recebedor_anexos.gs`, salvar.
2. Escolher a função `preparar`, Executar e autorizar. A pasta "Anexos dos chamados" aparece no Drive.
3. Implantar > Nova implantação > App da Web. Executar como: eu. Quem pode acessar: qualquer pessoa.
4. Pôr em `RECEBEDOR` o endereço que termina em `/exec`.

O endereço fica público junto com o código. Por isso o recebedor só aceita JPEG e WAV, até 150 chamados e 400 MB por dia.
Para parar tudo, basta arquivar a implantação no Apps Script: o texto continua indo com o anexo em "Nenhum".

Teste sem rede externa: `GODOT=... tests/chamado_anexo_prova.sh`.
