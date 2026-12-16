# The Rainbow Shell 1.0.9 — consolidação e distribuição

Data: 16/12/2026 (America/Sao_Paulo)

**Estado vigente:** v1.09 publicada no repositório de distribuição privado `Primor-Labs-Admin/the-rainbow-shell`. A publicação foi autorizada pelo produtor; a homologação física H01–H13 continua pendente. As evidências anteriores de candidato são históricas e não substituem os hashes da release oficial.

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
- A CI final 1.0.9 na main (run `49706696560`) aprovou 3/3 jobs: testes de menu/idioma, regressão 2.5D com ASan/UBSan e empacotamento Linux/Windows. Artefato Linux `16956754899`; SHA-256 do `.tar.gz`: `044dd0a050c4dc5673a891560053d90b0a44db81eb98f945363d89ca4bd573b7`. O pacote foi verificado e traz `JOGAR` executável e o aviso Madrepérola R16 identificado como 1.0.9.


## Publicação oficial 1.0.9 — 16/12/2026

A release estável `v1.09` foi publicada no repositório oficial `Primor-Labs-Admin/the-rainbow-shell`:
https://github.com/Primor-Labs-Admin/the-rainbow-shell/releases/tag/v1.09

- Linux x86_64: 92.786.539 bytes; SHA-256 `9d10c260a0da54bd00520c9e301fe98d8eeed6cc6b083f48defae39612e161f6`.
- Windows x86_64: 112.369.410 bytes; SHA-256 `17240a1fedef86b45ba9e73164d523f29af1d9f40cd9c58bf4de3bc0743b5d1c`.
- CI de publicação `49707096807`: 4/4 jobs aprovados.
- Revalidação pós-publicação `49708404876`: 3/3 jobs de validação/compilação aprovados conforme registro consolidado; publicação ignorada intencionalmente.
- Regressão de saves/launcher `49708343020`: 1/1 job aprovado, incluindo 14 assertions de data/slot, pausa com 68 checks, cinco suítes Abalone e DEV09 com 134 checks.
- A build foi fixada no commit integrado `d196a70279f409b10b1a3faed53d77aac5da78b7`; commits posteriores ajustaram somente workflows e documentação.
- O repositório de distribuição está privado. H01–H13 físicos continuam pendentes.

## Limites conhecidos

- H01–H13 ainda requerem homologação física do produtor: gameplay, saves/recuperação em progresso real, dispositivos, áudio audível, desempenho em hardware real e aprovação artística.
- A interface inglesa tem catálogo inicial; strings dinâmicas e textos fornecidos por mods podem não estar traduzidos.
- A execução automatizada não equivale a uma sessão completa de gameplay.

## Distribuição

- Repositório oficial de distribuição: https://github.com/Primor-Labs-Admin/the-rainbow-shell
- Tag publicada: `v1.09`; homologação física H01–H13 ainda pendente.
- Pacotes: Linux x86_64 (`.tar.gz`) e Windows x86_64 (`.zip`), com checksums SHA-256.
- Iniciadores de dois cliques: `JOGAR` no Linux e `JOGAR.exe` no Windows.
- A ROM, saves e dados extraídos não são incluídos. A importação da cópia própria do jogador ocorre localmente.

O commit exato do código-fonte usado na montagem é registrado em `VERSAO.txt` dentro de cada pacote e nos metadados da release.


## Registro histórico do candidato (anterior à publicação)

- Main e branch `1.0.9`: commit `86a50bbf1e67a5a62bd031d46b801d485207808a`.
- Build CI main: `49706696560`, 3/3 jobs aprovados.
- Artefato Linux: `16956754899`; checksum externo do tar.gz: `044dd0a050c4dc5673a891560053d90b0a44db81eb98f945363d89ca4bd573b7`.
- Naquele momento, a tag `v1.09` ainda não havia sido publicada. A publicação posterior está registrada acima; o artefato candidato não é o pacote oficial.
