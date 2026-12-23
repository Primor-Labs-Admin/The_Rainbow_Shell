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
