# Consolidação Madrepérola R17 — 15/16-12-2026

## Estado da distribuição

- Repositório: `Primor-Labs-Admin/the_rainbow_shell`.
- PR #13: merged em `main`.
- Commit de merge: `2041758b2d3033485daa17c87eaf908a01c2e9a5`.
- Commit de acionamento da CI de pacotes: `f2ab91f4f34762b1322f8e774f56e09e0f13c9c0`.
- A linha 1.0.9 foi criada e promovida à `main` no commit `d196a70279f409b10b1a3faed53d77aac5da78b7`. A tag estável `v1.08` foi preservada; a tag/release `v1.09` ainda não foi publicada.
- Branch de trabalho preservada: `design/madreperola-r17`.

## O que foi consolidado

A linha de produção Madrepérola R16 foi integrada à main, junto das ferramentas R17 de homologação assistida. A R17 não altera arquivos funcionais de produção em relação ao candidato R16: acrescenta o executor isolado, testes de atualização de módulos e workflow de aceitação.

O pacote de runtime contém:
- Launcher Abalone e interface Madrepérola;
- menus internos, interface de combate e preferências;
- alternância PT/EN independente do idioma do conteúdo;
- motor nativo Linux, runtime Godot e SDL2 portáteis;
- módulos opcionais e mecanismo de importação da ROM própria;
- inicializador `JOGAR` com permissão executável.

O pacote não inclui ROM, saves nem conteúdo comercial do jogo. A ROM própria continua sendo selecionada no primeiro uso.

## Evidências de validação

### Candidato R16 — runtime

- CI: run `49670066129`, branch `design/madreperola-r16`, commit `63ab5d5253a1c283b874a8a6947780f2e3f1f402`.
- 10/10 jobs aprovados.
- Linux: compilação, empacotamento, conferência de checksums e inicialização do launcher empacotado aprovados.
- Windows: compilação, empacotamento e smoke tests aprovados na CI.
- Artefato Linux combinado: `Madreperola-R16-1.0.8-Linux`, artifact ID `16940844808`, SHA-256 do ZIP `e385ac587b01a520bb52c3c98572bf4368743dcd1163e803b8e6772d0df397ac`.
- Artefato Linux limpo: artifact ID `16941341124`, SHA-256 `fea08649a7e0470c4c816487eeca7732e38bcc16f9fea1316dd32ad8097e35ef`.

### Ferramentas R17 — homologação assistida

- CI: run `49680760931`, commit `6b2d39c76f03b17165afcfcb77fa5cd000d144cd`.
- Linux acceptance: aprovado.
- Windows acceptance: aprovado.
- 12 verificações Python no Linux, 10 no Windows e 22 verificações sintéticas de ciclo de atualização de módulo no Godot/Linux.
- O executor usa sessões descartáveis e verifica integridade do pacote. Não é sandbox de sistema operacional.
- Os critérios físicos H01–H13 continuam pendentes de homologação do produtor; testes automatizados não substituem gameplay, avaliação audiovisual, medição real de desempenho ou validação de saves em jogo.

### Reconstrução na main

- Run `49704507125` (merge commit): testes Abalone concluídos com sucesso; jobs de pacote Linux e Windows iniciados.
- Run `49704544154` (commit de ajuste do workflow): aguardando fila de concorrência no momento desta atualização.
- Não declarar novo pacote de main como aprovado até os jobs de compilação, empacotamento, checksum e smoke test concluírem.

## Integração com o motor de desenvolvimento

O estado de desenvolvimento em `Primor-Labs-Admin/ctport` foi comparado com a distribuição antes da consolidação. As alterações específicas de Madrepérola foram preservadas: catálogo inglês expandido com as strings da interface moderna, temas, slots adicionais e controles de checkpoint. Também foram preservados os ajustes de compatibilidade C11/MinGW no motor e as validações de boot/save da linha de distribuição. Não foi feita substituição integral de arquivos do launcher por versões do repositório de desenvolvimento, pois isso descartaria funcionalidades da Madrepérola.

## Limites e próximo passo

A integração na main não promove uma nova versão comercial nem altera a tag existente. A reconstrução acionada pela main deve fornecer os artefatos Linux e Windows para teste. Após baixar, extrair o pacote Linux e executar `JOGAR` por duplo clique. A homologação final no hardware do produtor permanece necessária.

## Branch de continuidade 1.0.9
A branch `1.0.9` foi consolidada na `main` por fast-forward até `d196a70279f409b10b1a3faed53d77aac5da78b7`. Comparação final: `main` e `1.0.9` idênticas. A versão do pacote foi definida como **1.0.9** nos scripts e na CI. A tag estável `v1.08` continua preservada; a nova tag `v1.09` não foi publicada, pois a homologação física ainda está pendente.


## Linha 1.0.9 promovida à main — 16/12/2026
- Commit de consolidação 1.0.9: `d196a70279f409b10b1a3faed53d77aac5da78b7`, pai `ec465e07b6a70e99b526bfbd8ce2dff45a895e96`. Main e branch `1.0.9` agora apontam para o mesmo commit.
- O workflow agora executa regressão do catálogo PT/EN e teste 2.5D com ASan/UBSan, além de gerar pacotes Linux e Windows nomeados 1.0.9.
- Primeira execução do workflow no commit anterior falhou antes da criação de jobs; a sintaxe do comando Godot foi corrigida em `d196a702`. A execução atual na main é `49706089323`: job de testes aprovado; pacotes Linux e Windows em construção. A execução da branch `1.0.9` é `49706101877`.
- Não criar a tag/release `v1.09` até a homologação do produtor. H01–H13 permanecem pendentes.
