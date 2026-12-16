# Estados da pausa e datas por slot — R01

Base: Madrepérola R09 7a1ecfca3d7cf7a2627043fe7c545e09ee1e8fd6, descendente de main 747b983c8b39c30310dab41d758bf27ef72ce1ad, que já incorpora o trabalho de Claude. Versão de distribuição permanece 1.0.8.

- Três estados da pausa independentes dos nove jogos nativos. Estado 1 mantém ct_sram.srm.estado, sem migração; estados 2 e 3 usam sufixos fixos. Cada um tem seu próprio backup. Salvar e Salvar e sair exigem escolha, e substituição de estado existente exige confirmação. Estado inválido ou backup inválido bloqueia substituição. As regras originais de local, transição, luta e recuperação continuam no motor.
- O menu Jogar oferece seleção dos estados quando houver mais de um. Continuar jogo compara as datas de modificação dos arquivos, como antes. Em empate de segundos, preserva a ordem dos estados.
- Data nativa por slot: arquivo auxiliar TRSDATE1 (56 bytes: assinatura, SHA-256 dos bytes do slot, data local de gravação DD/MM/AAAA HH:MM). Não usa mtime da página para atribuir datas aos outros slots. Sem metadado válido, data desconhecida. Estado legado mostra mtime identificado como arquivo. Os dados SRAM não mudam de formato. Gravação do metadado é posterior e independente da gravação do jogo.
- Data exibida no launcher e na interface interna TUI1, Abalone/Madrepérola. Interface clássica em pixels mantém apresentação original. Estados da pausa seguem o modal existente, sem afirmar homologação visual.
- Branch de desenvolvimento isolada. Requer validação de motor e launcher, gameplay real, verificação visual em proporções suportadas e build Windows antes de distribuição. Sem promoção de main nem release.
