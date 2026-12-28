# Exploração no tema Rebirth

Com o jogador parado, no mapa-múndi ou dentro de um lugar, aparecem a equipe (vida e magia) embaixo, à direita, e o botão que abre o menu embaixo, à esquerda. Ao andar, os dois somem.

- O motor decide quando (`g_parado`, em `motor/src/field.c`): vale onde o botão do menu abriria o menu, sem direção apertada, por meio segundo. Diálogo, cena, transição, menu e luta zeram a contagem. Ele manda um registro 8 por membro (`docs/TUI1.md`), lido da ficha do personagem; nada na partida muda.
- `abalone/project/rebirth/campo.gd` desenha: aparece em 0,35 s e some em 0,15 s. Cartões retos e alinhados, o do primeiro em azul; HP abaixo de um oitavo fica vermelho.
- O botão mostrado é o que o jogador configurou para o menu, do teclado ou do controle, conforme o último que ele usou.
- Com o nome de um lugar ou época no canto, o botão do menu fica acima dele.

Os outros temas não mudam.
