# Proposta: salas 3D transformadas em imagem (análise inicial; adotada: ver ECONOMIA_DE_RECURSOS.md)

Ideia do produtor: montar a sala em 3D, gravar o resultado como imagem e mostrar só a imagem, já que a câmera não gira.

- **Onde está o custo** (medido aqui, 4 núcleos, sem placa de vídeo, 4 salas, 1990 x 1120): câmera parada 1,6 a 2,7 ms por
  quadro; câmera andando 57 a 99 ms. Parado, o motor já reaproveita a sala pronta, ou seja, já trabalha com uma imagem.
- **O giro** está mesmo desligado (`CT_CENARIO_25D=520,0`). Mas a câmera anda e há perspectiva: ao andar, o que está perto
  desliza mais que o que está longe. Com uma imagem só, esse efeito some e a sala passa a deslizar inteira.
- **Disco e carga.** As peças 3D das salas somam 219 MB instalados, 190 MB deles só em listas de peças (texto), que precisam
  ser lidas ao entrar. Imagens prontas dispensam essas listas: é aí que a proposta mais ajuda.
- **Uma imagem só não basta.** É preciso outra com a profundidade de cada ponto; sem ela o personagem não passa atrás de
  balcão, cama ou grade. Luz e sombra nos personagens usam um arquivo separado, que continua.
- **O que muda na sala** (baú aberto, porta, cortina, bandeiras da feira) pede um recorte por estado.
- **Recomendação:** fazer uma sala de prova (mercado), comparar lado a lado e medir; se agradar, converter as salas de
  dentro. A feira, grande e cheia de bandeiras, fica por último. O 3D continua como fonte para gerar as imagens.
