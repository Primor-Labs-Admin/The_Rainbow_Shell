# Madrepérola — correção global da UI (manutenção 1.0.9)

## Estado e rastreabilidade
- Relato do produtor: escolher Sair/Encerrar com Madrepérola mostrava o diálogo Abalone.
- Fonte do pacote oficial v1.09: d196a70279f409b10b1a3faed53d77aac5da78b7. A função `_embed_confirm_exit` nessa revisão não aplicava o tema ao diálogo.
- Base desta manutenção: 724fd13651c89aaf91c06b70e79b27356fcc29a8, que já contém uma correção pontual de saída posterior ao build.
- Branch isolada: fix/madreperola-global-ui. Não alterar main, 1.0.9, tag v1.09 nem a versão declarada.

## Implementação
- Uma função no host propaga o tema para launcher, TUI1 (campo, título, menu e combate), HUD TBH1, música de menu e painéis modernos do host.
- A fábrica única das confirmações entrega tema e escala antes de abrir o diálogo. A apresentação é aplicada após criação dos botões adicionais e antes do foco inicial; alternância preserva o índice de seleção.
- Pausa Start, escolha e substituição de estado, carregamento, saída, remoção de pacote, erros de início e recuperação de save usam a mesma preferência. Diário, botão de missões, aviso de captura, aviso de carregamento e indicador de avanço rápido foram incluídos.
- Estilos de origem preservados para reversão; tratamento de StyleBoxFlat e de outros StyleBox evita assumir que todos os controles usam o estilo Abalone.
- O minimapa nativo mantém o contrato R06: TRS_UI_THEME na inicialização da sessão; exige reinício da partida. O modo Original e interfaces nativas não cobertas por TUI1 permanecem intocados. O escopo não inclui alterar arte do jogo nem lógica de combate, saves ou regras.

## Validação
- Nova suíte `test_global_ui_theme.gd`: usa o host real em perfil descartável sem ROM, simula alternância e chama a janela real de saída, compara cores, foco, persistência, escala, botões dinâmicos, diário e aviso de captura.
- CI de validação e pacotes na revisão 828ed446df4673d00ccfc335e9a812cfd9f38e99: https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49761357872 (em execução na consulta inicial). Nenhum resultado final de build/homologação deve ser presumido.
- Próximos aceites: executar regressões R16/R17, comparar visualmente diálogos e HUDs nos dois temas e escalas 100/115/125; verificar combate compacto/clássico e menu Y, lojas, inventário, diálogo e minimapa em gameplay; validar Linux/Windows. O pacote estável v1.09 não foi substituído. Qualquer promoção ou publicação deve respeitar autorização do produtor.

## Evidência CI — consulta posterior
- Job `test` 153296799055 concluído com sucesso. Log: `GLOBAL_UI: 21 checks, 0 failures`; interface PT/EN 24 checks, 0 failures; launcher de música 21 checks, 0 failures; música e modo de jogo aprovados; regressão 2.5D com ASan/UBSan aprovada. Os builds Linux e Windows estavam em execução; nenhum pacote aprovado foi presumido.
