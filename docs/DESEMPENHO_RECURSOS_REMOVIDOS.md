# Recursos removidos por desempenho (23/12/2026)

Pedido do Alysson: tirar o que deixava o jogo lento. O ZIP "Octopath UI v5 limpo" (outra ferramenta) serviu de proposta:
só `launcher_nativo.gd`, `importar_rom.gd` e `filtros_video.gd` foram aproveitados (aplicados sobre a main, sem sobrescrever
os arquivos visuais, que o v5 traz de uma base mais antiga).

Removidos: interpolação ("Movimentos suaves"), resolução interna 2x a 4x, xBR, TV analógica (NTSC), Cinematográfico,
CRT suave, LCD suave, Fundir pontilhado (dedither), MMPX, Modo profundidade 2.5D, Diorama 3D voxel e Ajuste automático.
Ficam: Original (nítido), Suavizado, Varredura suave, Tela ampla e Recorte de bordas, sempre em 1x.

- Preferências antigas gravadas (v2_010, xBR, voxel...) voltam sozinhas para `original` ao abrir o launcher.
- A fronteira com o motor (`importar_rom.gd`) só repassa efeitos 1x; voxel, MMPX, 2.5D e ajuste automático vão sempre desligados.
- O motor em C não foi alterado: o quadro 2x com interpolação (o maior custo de transporte) já deixa de ser pedido.
- Lista `ui` reescrita a cada quadro, cópia dupla no Windows e cache de camadas na neve: propostas NÃO aplicadas (sem medição; o
  arquivo `ui` leva o número do quadro e o host o pareia com a imagem, então pular a escrita exige mexer nos dois lados).

## Neve e névoa no motor (23/12/2026)

Perfil gprof do motor (Pico da Morte, 16:9, 1x): o mapa é refeito quase todo quadro (1621 refeituras em 1470 quadros) e isso
leva cerca de 55% da CPU; o arquivo `ui` e a entrega do quadro custam ~0 no Linux. Duas mudanças exatas em `scene.c`:
a linha de 8 pixels zerados de um tile não é desenhada, e a mistura de cores salta o pixel sem pixel da sub-tela
(nenhum dos dois ramos o usava). Prova: `tools/te_quadros_prova.py`, 10 salas (Pico da Morte, Monte Woe, pré-história,
Zeal, Black Omen, Palácio do Oceano...) em 16:9, 940 quadros cada, hashes iguais ao motor anterior; um mutante (pular
linha errada) é detectado. CPU do motor na rota do Pico (mediana de 6 execuções alternadas): 15,8 s para 14,5 s (-8%;
a nuvem varia ±10%, o ganho é pequeno).
