# Estados da pausa e datas por slot — R01

Base: Madrepérola R09 7a1ecfca3d7cf7a2627043fe7c545e09ee1e8fd6, descendente de main 747b983c8b39c30310dab41d758bf27ef72ce1ad, que já incorpora o trabalho de Claude. Versão de distribuição permanece 1.0.8.

- Três estados da pausa independentes dos nove jogos nativos. Estado 1 mantém ct_sram.srm.estado, sem migração; estados 2 e 3 usam sufixos fixos. Cada um tem seu próprio backup. Salvar e Salvar e sair exigem escolha, e substituição de estado existente exige confirmação. Estado inválido ou backup inválido bloqueia substituição. As regras originais de local, transição, luta e recuperação continuam no motor.
- O menu Jogar oferece seleção dos estados quando houver mais de um. Continuar jogo compara as datas de modificação dos arquivos, como antes. Em empate de segundos, preserva a ordem dos estados.
- Data nativa por slot: arquivo auxiliar TRSDATE1 (56 bytes: assinatura, SHA-256 dos bytes do slot, data local de gravação DD/MM/AAAA HH:MM). Não usa mtime da página para atribuir datas aos outros slots. Sem metadado válido, data desconhecida. Estado legado mostra mtime identificado como arquivo. Os dados SRAM não mudam de formato. Gravação do metadado é posterior e independente da gravação do jogo.
- Data exibida no launcher e na interface interna TUI1, Abalone/Madrepérola. Interface clássica em pixels mantém apresentação original. Estados da pausa seguem o modal existente, sem afirmar homologação visual.
- Branch de desenvolvimento isolada. Requer validação de motor e launcher, gameplay real, verificação visual em proporções suportadas e build Windows antes de distribuição. Sem promoção de main nem release.

## Integração e validação na release 1.0.9 (16/12/2026)

Os três estados independentes da pausa Start, datas locais e backups próprios foram incluídos na build integrada `d196a70279f409b10b1a3faed53d77aac5da78b7` e distribuídos na release `v1.09`:
https://github.com/Primor-Labs-Admin/the-rainbow-shell/releases/tag/v1.09

CI de regressão `49708343020`: 1/1 job aprovado. Resultados:
- Teste nativo de data/seleção de estado: 14 assertions aprovadas.
- Estado da pausa: 68 checks aprovados.
- Suítes Abalone: 5/5 aprovadas; DEV06 22, DEV0513 47, DEV071 23 e DEV0531 86 checks.
- DEV09 interface Abalone: 134 checks, zero falhas.

A execução anterior `49707910819` passou pelas suítes funcionais, mas falhou na geração de imagens porque o runner não tinha Pillow (`ModuleNotFoundError: PIL`). O workflow passou a instalar `python3-pil`; a execução posterior `49708343020` concluiu com sucesso. A falha era de dependência do ambiente de CI, não do código de saves ou da interface.

A build de distribuição usa `CT_DATAFREE=ON`; ROM e saves não são incorporados. A homologação física H01–H13 permanece pendente.

