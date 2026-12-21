# The Rainbow Shell · HD-R01
## Inventário gráfico privado

Esta ferramenta lê o ct_assets.dat v3 já importado pelo motor. Usa somente Python 3.10+ e a biblioteca padrão. Não abre ROM, não altera a instalação, não escreve imagens e não acessa a rede.

No Linux, abra um terminal na pasta extraída e rode

    python3 -I -B tools/hd_r01.py

A busca considera o diretório atual e pastas usuais de dados e downloads, até oito níveis. Se houver várias cópias, seleciona a mais recente pela data de modificação e imprime o caminho. Para escolher explicitamente, use

    python3 -I -B tools/hd_r01.py --dat "/caminho/ct_assets.dat"

No Windows substitua python3 por py -3. Os resultados ficam em uma nova subpasta privada de Rainbow-HD na pasta pessoal. Mantenha os relatórios fora de repositórios públicos.

| Arquivo | Conteúdo |
|---|---|
| inventario.json | SHA-256 da entrada, contagens e avisos |
| sprites.csv | ID, folha, paleta, quadros, sequências, passos e blocos |
| folhas.csv | Compartilhamento e dimensões da folha original e em 4× |
| quadros.csv | Índice dos quadros declarados por sprite, se houver |
| recursos.csv | Tipo, ID, tamanho e SHA-256 de cada entrada selecionada |

A contagem de blocos distintos compara índices de cores antes da aplicação de paletas. Não autoriza substituir blocos iguais. As dimensões são da folha de blocos, não da pose. Os registros de animação cobrem somente o tipo 13. LZ e TABLE são fontes mistas. O catálogo identifica mapas, tilesets, retratos, fontes e outras entradas por tipo, sem decompor efeitos de batalha, atribuir poses a ações ou classificar todos os inimigos. O verificador cobre diretório, limites e animações e não certifica equivalência com a ROM.

## Auditoria e continuidade

Base pública consultada dca8d7e. A branch experimental 4e35951 compartilha com ela o leitor de sprites e assets.h. O Sprite Studio está na base pública. Esta entrega continua independente do renderizador e das configurações.

O caminho padrão de campo passa por fieldOamDraw. O desenho alternativo usa drawSprite e CtComposeSpriteHalves. A identificação por igualdade visual é ambígua. A HD-R02 deve comprovar a associação entre instância, quadro, fase, paleta, prioridade e espelhamento em campo. Testar dois atores idênticos sobrepostos, passagem sob cobertura e o retorno integral ao desenho atual quando faltar prova. Manter a ativação HD bloqueada até a validação.

Validação local em cópias parciais dos arquivos das duas bases

    python3 -W error -m unittest discover -s tests -p test_hd_r01.py

Oito testes sintéticos da rodada passaram. Na cópia da base pública, também passaram os oito testes existentes do Sprite Studio. A execução com dados do jogador, a compilação do motor e a homologação visual permanecem pendentes nesta rodada.
