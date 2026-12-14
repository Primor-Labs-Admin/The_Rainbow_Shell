# CI Windows — diagnóstico de compilação (1.0.8)

Execução 49260979071 (f5fd7db): testes Abalone e pacote Linux passaram; dependências Windows e os quatro hashes de mods passaram. Windows falhou após 69 s no empacotador, antes do primeiro relatório de DLLs. Os comandos CMake/Ninja redirecionavam a saída para arquivos não publicados. Não há diagnóstico suficiente para atribuir a falha ao C, MinGW ou ao linker.

Correção: preservar e imprimir logs em falha, com código de saída e linha do script, e publicar artefato diagnóstico mesmo se o job falhar. Não ocultar erros nem desabilitar auditorias. Nova execução da main para identificar a causa raiz. Versão, tag e release mantidas.

Pacote Linux anterior da CI: artifact 16737229476, associado exclusivamente ao commit f5fd7db; não equivale à atualização da release.
