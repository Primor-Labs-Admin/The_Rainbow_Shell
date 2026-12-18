# R02 Auto — nenhuma pintura quadro a quadro

O usuário não deve ter de desenhar. O comando offline abaixo usa uma única
marionete geométrica autoral, sem ativos comerciais, com três poses automáticas;
produz quadros RGBA 4×, atlas, manifesto e GIF de revisão. É uma prova de pipeline,
não arte anime de qualidade final.

    python tools/sprite_studio_auto.py tools/sprite_studio_hd_demo.json minha_demo_hd

Requer somente Python e Pillow, como R01. No Linux/Windows use uma nova pasta de
saída. A arte de teste é gerada deterministicamente por código: mesma cabeça,
paleta, corpo, proporções e pivô em todos os quadros; braços e pernas se movem.
Pose desconhecida e célula incompatível são recusadas, sem ajuste silencioso.
Não usa IA paga, ROM, rede, referência visual comercial ou desenho manual.

    python -m unittest discover -s tests -p test_sprite_studio_auto.py -v

3 testes: geração integral, consistência e movimento determinístico, e recusa
de pose/tamanho incompatíveis. Todos passaram localmente.

## Próximas etapas de automação artística

1. Produzir um conceito original por personagem; gerar ou importar um único
   modelo 3D autorizado com rig e materiais cel-shading.
2. Construir um backend local de renderização headless, com câmera fixa, luz
   consistente, fundo transparente e poses de uma biblioteca de animação.
   O backend deve entregar os PNGs RGBA no formato R01; verificar Cel-shading e
   desempenho em CachyOS/Intel Arc antes de escolher ferramentas definitivas.
3. Montar associação entre pose e ID de quadro, usando metadados de autoria,
   observação R02 e revisão automática de caixa/pivô. Não é suficiente inferir
   identidade de um quadro a partir de posição ou igualdade de pixels.
4. Compor automaticamente as folhas e executar testes de consistência e
   continuidade; os erros entram em fila de re-renderização, e o usuário
   somente homologa o estilo e o resultado, não desenha.
5. Implementar R03 de renderização do motor em paralelo. A prova R02 não
   ativa a substituição gráfica; o atlas de teste não é pacote CTIX.

Este piloto tem apenas três poses originais. Ainda não gera animações de todos
os estados, rigs 3D, imagens por IA nem integra um pacote jogável. Esses são
requisitos seguintes, sem autorizar cobranças adicionais.
