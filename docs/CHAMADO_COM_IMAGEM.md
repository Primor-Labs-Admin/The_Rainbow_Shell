# Enviar chamado com imagem

Na janela Enviar chamado, a linha **Imagem (opcional)** oferece a tela da pausa atual e a última captura do F12. Começa em
"Nenhuma"; a escolhida aparece em miniatura antes do envio. Nada é enviado sozinho.

1. O launcher reduz a imagem a 1280 pontos de largura e grava um JPEG novo de até 1,5 MB.
2. O recebedor (`ferramentas_canal/recebedor_imagens.gs`) guarda o JPEG numa pasta privada do Drive e devolve o id.
3. O texto vai ao formulário de sempre, com o link no campo "Link de imagem ou vídeo". Só quem tem acesso à pasta abre.

Se a imagem falhar, o texto também não vai e continua na janela. Se só o texto falhar, a imagem não é mandada de novo.

## Ligar o recebedor
A linha Imagem fica escondida enquanto `RECEBEDOR`, em `abalone/project/chamado.gd`, estiver vazio.

1. Em script.google.com, com a conta do canal: Novo projeto, colar `recebedor_imagens.gs`, salvar.
2. Escolher a função `preparar`, Executar e autorizar. A pasta "Imagens dos chamados" aparece no Drive.
3. Implantar > Nova implantação > App da Web. Executar como: eu. Quem pode acessar: qualquer pessoa.
4. Pôr em `RECEBEDOR` o endereço que termina em `/exec`.

O endereço fica público junto com o código. Por isso o recebedor só aceita JPEG, até 1,5 MB e 200 por dia. Para parar tudo,
basta arquivar a implantação no Apps Script: o jogo continua mandando o texto com a imagem em "Nenhuma".

Teste sem rede externa: `GODOT=... tests/chamado_imagem_prova.sh`.
