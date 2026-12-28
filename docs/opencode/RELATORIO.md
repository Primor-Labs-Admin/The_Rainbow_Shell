# Relatório de execução OpenCode

Estado inicial: aguardando execução local. A auditoria e as referências já foram preparadas no GitHub. Nenhuma implementação do agente nem teste novo foi observado nesta etapa. Registrar cada lote com SHA, comandos e saídas, limitações e critérios pendentes.

## Combate de ação retirado (28/12/2026, branch `work/main-atual`)

A pedido do usuário, a luta voltou ao original. Este commit desfaz `4097c80`, `85bef60` e `10a9a5b`: saem a opção "Combate de ação" do launcher, o combo do Crono no motor, o documento e o teste próprios. O código fica no histórico.

- Código: motor e launcher ficaram iguais a `d773f13`, sem sobra da opção.
- Compilação: `cmake --build build/motor --target TheRainbowShell`, no macOS.
- Luta automática: 2500 quadros, com registro e 81 imagens idênticos aos do motor anterior ao combate de ação.
- Launcher, em cópia isolada: `test_interface_language`, `test_menu_organizado` e `test_menu_octopath`, sem falhas.
- Próximo lote: a definir pelo usuário. O passo 2 do combate de ação foi cancelado.

## Barra de vida dos inimigos (28/12/2026, branch `work/main-atual`)

Opção nova, desligada por padrão: uma barra com a vida que resta embaixo de cada inimigo (`docs/BARRA_INIMIGO.md`).

- Teste sintético: `ct_ui_batalha_compacta_test.c`, modo `inimigos`, 6 verificações sem falhas; modos clássico e compacto e `ct_ui_batalha_classica_test.c` sem falhas. Os dois arquivos não ligavam por faltar um substituto de `CtTextoJogoTroca`, incluído agora. O modo `rebirth` tem 2 falhas nas listas de técnicas, iguais com o código anterior.
- Launcher, em cópia isolada: `test_interface_language` 64, `test_menu_organizado` 86, `test_menu_octopath` 53, sem falhas.
- Luta automática de 2500 quadros: desligada, registro e 81 imagens idênticos aos do motor anterior; ligada, idênticos aos da mesma luta com a interface e sem a opção.
- Posição: em 311 quadros com inimigo em movimento, a barra ficou sempre centrada na sombra dele.
- Gameplay pelo launcher no macOS, em cópia dos dados, com vida dos inimigos aumentada só no motor de teste: a barra baixa com os golpes e some na derrota, nos temas Rebirth e Abalone, a 60 quadros por segundo.
- Sem teste: chefes, inimigos voadores ou muito grandes, Windows e Linux. Aprovação humana pendente.
- Próximo lote: ajustes depois do teste do usuário.
