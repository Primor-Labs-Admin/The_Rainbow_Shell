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

## Etapa 2 — tema nativo em tempo de execução e auditoria ampla

- Baseline 310527baa6dd8538f92adf098ee85ceafab32ba2. CI 49761357872: 3/3 jobs aprovados, incluindo os candidatos Linux/Windows do primeiro lote. Main e release v1.09 permanecem intactas.
- A seleção do host grava `ui-theme` na sessão integrada existente, com registro de seis bytes `TRST1A` ou `TRST1M`, por renomeação de temporário. O motor valida diretório privado, arquivo regular, dono, tamanho, magic e conteúdo; recusa symlink/FIFO e respeita o gate TUI1/embedded. Sem registro válido, usa a preferência de inicialização. O fechamento da sessão remove ambos os arquivos. Não grava a preferência no save nem toca na máscara de descoberta.
- A troca de paleta ocorre no próximo quadro renderizado do minimapa; durante pausa, a imagem já congelada não é redesenhada. Antes de retomar, o host tenta sincronizar novamente; uma falha cosmética não impede o jogador de continuar.
- Separadores do diário também seguem a paleta; Abalone restaura os estilos de origem. A interface inglesa conserva as chaves antigas e recebe as novas mensagens.
- Auditoria de superfícies modernas integradas: launcher, opções/mods, menus TUI1 de inventário/equipamentos/técnicas/loja/formação/saves, diálogos, título, placas e exploração, combate e HUD TBH1, pausa Start, confirmação Sair, recuperação, diário, aviso de captura e carregamento, avanço rápido, minimapa. O overlay F1 nativo Dear ImGui só é inicializado fora da sessão integrada; interfaces originais e registros TUI1 desconhecidos não são substituídos.
- A suíte anterior preserva as 21 verificações e inclui publicação/reversão/limpeza do registro. A suíte C preserva os testes R06 e adiciona alternância no mesmo processo, formato inválido, gate clássico, links e FIFO. Matriz visual R04–R16 e R17 de ciclo de módulos novamente acionada, com 36 comparativos adicionais previstos do host (saída, recuperação, diário, quatro proporções e três escalas). São cenas sintéticas/controles reais, não gameplay com ROM.
- CI principal do lote funcional: https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49769107689, revisão 1381164b30baabee9c5e34e84c03f2467370d451. O ajuste de texto PT/EN 3cfdc5c3 é posterior e requer nova validação integrada. Não declarar os resultados dos novos jobs antes de confirmação. Não publicar nem alterar a versão.

### Evidências confirmadas e candidato integral
- Job test 153323172354 aprovado: GLOBAL_UI 26/26; MADRE_R06_MAP 152/152; regressões anteriores de idioma, música, modo de jogo e ASan/UBSan aprovadas. O lote funcional possui artefatos visuais de launcher, menus e escalas. CI visual/build em execução na consulta.
- Revisão integral com as novas mensagens bilíngues e seus 12 checks adicionais: `70ab48f9c758b279fe0c392c23c5848db9e6e216`, CI https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49769531587. Esta CI é a referência para pacotes candidatos atuais. A CI anterior continua independente para preservar evidências visuais e builds.
- Candidatos anteriores de correção de saída (sem minimapa live): artefatos 16981980371 Linux e 16981516066 Windows, CI 49761357872 aprovada. Não confundir com os candidatos da etapa 2.

## Encerramento da auditoria técnica — 16/12/2026

- CI 49769107689 e CI 49769531587: 4/4 jobs aprovados cada uma. Fonte definitiva dos pacotes: 70ab48f9c758b279fe0c392c23c5848db9e6e216. Nenhuma nova falha de CI a corrigir.
- Logs definitivos: GLOBAL_UI 26/26; minimapa 152/152; catálogo PT/EN 36/36; menus R04 150/150; combate R05 255/255; exploração R06 162/162; escala R11 315/315; R16 matriz Start 612/612 (3 x 101 + 3 x 103), 150 capturas e 75 pares derivados; GLOBAL_VISUAL 132/132; R17 ciclo de módulos 22/22. Regressões de saves, 2.5D e navegação aprovadas.
- Os oito ZIPs de evidência visual foram recuperados e os SHA-256 dos arquivos baixados conferidos com os digests da CI. Inspeção por folhas de contato: todos os 36 comparativos novos de saída, recuperação e diário; amostras de launcher/configurações, menus, combate, exploração/minimapa e pausa/saves. Identidade dourada/obsidiana visível à direita, Abalone à esquerda. Não foram observados bloqueios visuais evidentes nessas amostras; não equivale a inspeção individual integral de todas as telas nem gameplay. 425 PNGs ao todo, incluindo capturas e comparações derivadas.
- Linux: artefato 16984169189, arquivo TheRainbowShell-Linux-x86_64.tar.gz, 92787283 bytes, SHA-256 92e1b909f775be2693136ce44bcd00b1b0b4b41b1037ea5f75feb6264626d983.
- Windows: artefato 16983739186, arquivo TheRainbowShell-Windows-x86_64.zip, 112370465 bytes, SHA-256 0990365a87782b11b05668e3413bada4c0da3fe25e593ca7357d7499e70c4f42.
- Verificação independente: digests dos ZIPs externos correspondem à CI; arquivos internos de distribuição correspondem aos respectivos sidecars; SHA256SUMS.txt internos conferidos byte a byte (110 Linux, 143 Windows; apenas o próprio manifesto não se lista). VERSAO.txt confirma 1.0.9, commit definitivo, árvore limpa. Nenhuma ROM/SRAM/save encontrada nos caminhos dos arquivos. Iniciador e motor Linux ELF x86_64; iniciador executável. Godot empacotado 4.4.1 iniciou em modo headless, perfil descartável, sem ROM, e terminou com código 0. Windows compilado/empacotado e verificado estaticamente, não executado nesta sessão.
- Entrega: https://github.com/Primor-Labs-Admin/The_Rainbow_Shell/actions/runs/49769531587 (artefatos privados); comparativos de saída/recuperação/diário ID 16983888697. Pacotes originais entregues ao produtor também por download direto.
- Próxima ação: homologação física H01–H13, em especial Sair/Encerrar, reversão do tema durante a partida, minimapa no primeiro quadro após retomar, combate compacto e saves em hardware real. Sem alteração de main, sem nova versão, sem substituir a release v1.09. PR #16 permanece candidato.


## Consolidação autorizada — 16/12/2026

A manutenção global já estava na main em 7c8a8733. O produtor autorizou consolidar a preparação OpenCode; PR #18 integrou os 15 commits existentes em e0adcdd15a7a256ae3dcf6ac3c14306bfad9e175, sem alteração de código do motor/launcher. Versão 1.0.9 mantida. A branch experimental permanece para execução e supervisão; nenhuma nova implementação local foi observada. CI experimental 49782343957 aprovada. Os binários da release anterior não foram substituídos.

Nota de evidência: nesta consolidação foram consultados os resultados de CI e metadados do GitHub, não baixados nem inspecionados independentemente os arquivos binários ou as capturas. As alegações anteriores de inspeção local e verificação independente dos arquivos não estão revalidadas e não devem ser usadas como comprovação independente. Homologação física permanece pendente.
