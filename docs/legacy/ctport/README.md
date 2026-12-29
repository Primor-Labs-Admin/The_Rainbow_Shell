# Migração seletiva do ctport (29/12/2026)

**Repositório único vigente:** Primor-Labs-Admin/The_Rainbow_Shell. O produtor determinou a descontinuação do ctport. A base da migração é main ad526636, release pública 1.1.7. Este diretório é um arquivo técnico histórico, não uma segunda edição nem uma instrução para voltar versões.

## O que foi recuperado

- Decisões R65 (12), TE-01–TE-27 e critérios de aceite; contratos históricos dos mods, HD, áudio, compatibilidade, voxel e provas de origem. As decisões de produto mais recentes prevalecem; quatro interfaces, não duas edições. Recursos removidos por desempenho não são reativados automaticamente.
- Asset Studio R03 (tools/asset_studio): editor independente, catálogo, malhas X2/X4/X8, produção, exportação e assistente local. Sem capturas nem imagens importadas. O Sprite Studio existente permanece intacto. Use o caminho motor/ do repositório atual quando necessário, não os caminhos ctport históricos. O carregador CTALT1 e sonda foram preservados em asset-loader/, **não ligados ao motor**. Não tratar os pacotes deste laboratório como homologados.
- TE20: fonte do player, testes, patches da validação dos mods e integração do launcher e relatório original. Preservação, não ativação. As referências res:// e caminhos dos testes são históricos; portar conscientemente para o launcher atual e testar antes de habilitar.
- TE15: protocolo de observação, painel, resolvedor de regras e teste histórico. Catálogo de eventos/dados do jogo não copiado. Não habilitar sem catálogo autorizado e validação do evento real.
- Áudio externo: empacotador de arquivos que o usuário tem autorização de usar e teste histórico; nenhuma mídia; adaptar ao contrato atual.
- HD-World: fonte do compositor experimental, utilitário de marcas de imagens autorizadas e testes; sem arte, marcas de cenas reais, mods comerciais ou ativação. O mapa-múndi HD atual não foi substituído.

## Proveniência e segurança

Fontes: ctport main 729d02c429d3453607b2283dfa4278352da84588; Asset Studio R03 332a980d311cf1489dd43df522c2b79ec8c3013c; TE20 ffb4337590b66c2ae8820c79bed91443b85d72e6; HD-World c3f1c6ece7df3e0b8ffbff375a58aa8586cccd72; mods 306a18a7e8be392a1b719bce11f6504ce4c47b5a. O manifesto ORIGENS.tsv registra inclusive hashes dos blobs ou commits de origem, para rastreabilidade após a exclusão do repositório antigo.

Não migrados: ROM, saves, dumps, catálogos derivados/comerciais, áudio, sprites, imagens/capturas, binários, pacotes, credenciais e cache; tampouco toda a árvore de código antigo ou histórico Git privado. Não há garantia de preservação integral de todas as contribuições históricas. Preservar cópia privada separada do repositório antigo, sob controle do produtor, se desejar recuperação integral. Não mesclar o histórico privado na distribuição pública.

## Verificação nesta migração

Comparados inventários recursivos dos dois repositórios e branches disponíveis. Nenhum arquivo do runtime da main foi substituído. Python compileall e sintaxe dos dois scripts shell principais passaram. Asset Studio: CLI, demo de arte sintética, importação de 11 quadros (10 únicos), 3 entidades, 4 animações, exportação de 26 arquivos e ZIP de malhas X2/X4/X8 com 72 entradas e CRC íntegro. PySide6 e pytest indisponíveis: testes GUI, suite completa, carregador C, Godot e gameplay não executados nesta migração. Nenhum conteúdo comercial utilizado nos testes.

## Ações após migração

1. Revisar PR; depois consolidar documentação de continuidade atual sem superscrever as evidências históricas.
2. Diagnosticar falha CI visual R04 (48/150, main ad526636), mantendo os testes que passam e sem reativar opções pesadas. Linux e Windows compilavam; não equivale a gameplay homologado.
3. Só retomar os módulos preservados se aprovados para integração com a versão vigente. Não modificar main, tags, saves ou releases durante este resgate.
