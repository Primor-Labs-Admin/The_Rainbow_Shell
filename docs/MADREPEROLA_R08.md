# Madrepérola R08 — candidata de distribuição (15/12/2026)

Base ab92984f, código R07 b3856df0 (CI 49548000375 success, 1009 verificações contabilizadas e prova Start adicional). Branch design/madreperola-r08, versão 1.0.8. Main 747b983c, tag/release v1.08 e outras edições preservadas. Não promover nem substituir arquivos públicos sem aprovação.

## Empacotamento
Reutiliza scripts oficiais, Godot 4.4.1, SDL2 2.30.10, MinGW-w64 e Python embutido já adotados. Build nativo CT_DATAFREE=ON/CT_SO_JOGO=ON, Linux x86_64 e Windows x86_64. Mod packages existentes da release v1.08, quatro hashes fixados na CI. Distribuição combinada com mods separados, sem alteração de conteúdo. Abalone padrão para perfil sem escolha. Preferências existentes e saves não migrados nesta mudança; instalações podem compartilhar perfil, não executar simultaneamente. Inclui instruções PT/EN, fonte Crimson Pro intacta e OFL no índice central LICENCAS.

CI de R08 repete a suíte R07, roda builds em paralelo, verifica hash externo e manifesto interno completo após extrair os arquivos, presença de binários, licença, fonte, versão e commit, ausência de extensões proibidas, módulos iguais aos publicados e permissões Linux. Smoke do Godot empacotado em perfil isolado no Linux e no runner Windows; isso não é execução completa pelo JOGAR, gameplay nem teste gráfico em Windows. Nome dos artefatos inclui R08 e SHA para não confundir com release anterior. Logs do compilador Windows preservados. Sem ROM disponível para auditoria diferencial de trechos ou gameplay; nenhuma ROM é solicitada ou publicada na CI.

## Critérios de aceite e limites
Aprovar somente resultados comprovados no SHA do candidato. Verificar o log completo, artefatos, checksums e status global. Não chamar build cruzado de teste de gameplay. Pendente de produtor: inspeção artística/auditiva, execução com ROM legal e perfil isolado, todas as rotas de jogo e saves, dispositivos físicos, FPS/frametime em hardware modesto, aprovação de release. Escala interna em células fixas segue pendente; não ampliar sem teste. Se CI falhar, corrigir e revalidar. Não publicar nova versão ou tag.

## Próximo lote pós-R08
Homologação do produtor com os pacotes candidatos (Linux e Windows), verificação de gameplay, desempenho, acessibilidade e comparação Abalone/Madrepérola. Somente após autorização explícita consolidar na main e atualizar distribuição, preservando a release anterior e checksums. Acompanhamento em docs/MADREPEROLA_R08.md.
