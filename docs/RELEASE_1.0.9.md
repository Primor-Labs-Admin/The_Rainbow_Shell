# The Rainbow Shell 1.0.9 — consolidação e distribuição

Data: 16/12/2026 (America/Sao_Paulo)

## Escopo consolidado

- Motor e interface Abalone atualizados; idioma de interface inglês/português independente do idioma dos diálogos.
- Correção da resolução da descrição completa das técnicas antes da tradução.
- Recuperação do fundo 2.5D sob sprites com busca linear por linha.
- Três estados independentes de pausa Start, cada um com data local e backup; nove slots nativos preservados e formato SRAM inalterado.
- Madrepérola R16 como tema visual opcional e reversível; Abalone permanece como padrão.
- Ferramentas de homologação assistida e regressão de atualização de módulos R17 preservadas no repositório-fonte.

## Evidências automatizadas

- Madrepérola R16: CI 49670066129, 10/10 jobs aprovados.
- Ferramentas R17: CI 49680760931, 2/2 jobs aprovados.
- Reconstrução pós-merge R17: CI 49704507125, 3/3 jobs aprovados, incluindo compilação e empacotamento Linux/Windows da linha integrada.
- A nova execução de pacote 1.0.9 deve validar explicitamente o catálogo de interface e a regressão 2.5D por ASan/UBSan.

## Limites conhecidos

- H01–H13 ainda requerem homologação física do produtor: gameplay, saves/recuperação em progresso real, dispositivos, áudio audível, desempenho em hardware real e aprovação artística.
- A interface inglesa tem catálogo inicial; strings dinâmicas e textos fornecidos por mods podem não estar traduzidos.
- A execução automatizada não equivale a uma sessão completa de gameplay.

## Distribuição

- Repositório oficial de distribuição: https://github.com/Primor-Labs-Admin/the-rainbow-shell
- Tag planejada: `v1.09`.
- Pacotes: Linux x86_64 (`.tar.gz`) e Windows x86_64 (`.zip`), com checksums SHA-256.
- Iniciadores de dois cliques: `JOGAR` no Linux e `JOGAR.exe` no Windows.
- A ROM, saves e dados extraídos não são incluídos. A importação da cópia própria do jogador ocorre localmente.

O commit exato do código-fonte usado na montagem é registrado em `VERSAO.txt` dentro de cada pacote e nos metadados da release.
