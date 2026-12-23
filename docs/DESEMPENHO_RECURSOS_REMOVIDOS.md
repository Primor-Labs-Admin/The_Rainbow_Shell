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

## Auditoria de opções (23/12/2026, consolidação "estabilidade e velocidade")
Motor real com a ROM importada, Pico da Morte (neve), 25 s, 1x, nuvem de 4 núcleos, sem Godot e sem GPU (CPU varia ±10%):

| Tela | p95 | quadros > 25 ms | CPU do motor |
|---|---|---|---|
| Original 4:3 (sem tela ampla) | 17,5 ms | 0 | 11,1 s |
| Tela ampla 16:10 | 17,7 ms | 1 | 15,7 s |
| Tela ampla 16:9 | 18,3 ms | 6 | 17,1 s |
| Tela ampla 21:9 | 20,1 ms | 10 | 20,2 s |

A tela ampla é a única opção ligável que ainda custa de forma medida (+40 a +80% de CPU do motor na neve, mais com a tela mais larga);
fica porque é o recurso central do produto e continua dentro dos 16,7 ms na maior parte dos quadros. Com o painel de interface por
quadro (`--ui`) a CPU não muda além do ruído. Ligados: 2.5D e voxel custam muito (tabela acima) e já estão fora do menu e forçados a
desligado. O `Extensoes.trsmod` ainda carrega os módulos `modo_25d` e `efeitos_video` (8 e 16 KB, inertes: escondidos do menu e
zerados ao abrir). Não foram retirados do pacote porque mudar o arquivo muda o hash fixado no lançador sem ganho de desempenho.
Não testado em jogo por mim: as demais opções do lançador (tema, interface Abalone, menu de batalha, cursor, Crono falante, vozes,
sons novos, magias mais rápidas, temporizacao, janelas transparentes, retratos). Não têm custo de desenho por construção, mas não
foram medidas uma a uma; o Godot e o PC do produtor nunca foram medidos.
