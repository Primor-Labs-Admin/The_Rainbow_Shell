# Atualizações do launcher — Linux e Windows (1.0.9)

Branch candidata: fix/1.0.9-video-regressions-r01. Main, release e versão não foram alteradas.

O mesmo launcher Godot é usado pelos dois pacotes. Ao abrir uma distribuição com VERSAO.txt válido, faz uma consulta HTTPS assíncrona ao endpoint público releases/latest do repositório Primor-Labs-Admin/The_Rainbow_Shell. Limite de 5 s, 256 KiB, sem redirecionamento na consulta, sem token, sem envio de saves, ROM, mods, identidade ou caminhos locais. O GitHub recebe os metadados normais da conexão HTTP, incluindo endereço IP e user-agent. Modo headless e árvore sem metadados não consultam a rede.

Se houver release estável mais recente com o arquivo esperado para o sistema, o menu principal apresenta Baixar atualização, acessível por mouse, teclado e controle. Configurações > Sobre permite verificar manualmente e abrir o mesmo download. Só uma ação explícita abre o navegador do sistema, no link oficial construído a partir de tag validada e nome fixo do arquivo. Não instala, não substitui arquivos, não exige login, não muda saves. Falhas DNS, TLS, timeout, HTTP, JSON, ausência de pacote e limite da API não impedem iniciar a aventura. Não se consulta a rede continuamente durante o jogo.

Tags históricas v1.08 e v1.09 são interpretadas como 1.0.8 e 1.0.9. Recomenda-se vMAJOR.MINOR.PATCH para futuras releases para evitar ambiguidades. Pré-releases e drafts são ignorados; não oferecer downgrade. A distribuição atual usa VERSAO.txt para identificar a versão efetivamente instalada. Pacotes candidatos da mesma versão não são tratados como atualização da release pública.

## Testes
test_release_updates.gd cobre versões, metadados, plataforma, dados inválidos, link hostil, ausência de rede e limites da API. test_global_ui_theme.gd exercita visibilidade do botão, navegação e retorno ao estado sem atualização no launcher real, com resposta sintética. CI da branch executará os testes e os builds de ambos os sistemas. Homologação visual e conexão real no Linux/Windows ainda pendentes; não declarar aprovação antes de evidências.
