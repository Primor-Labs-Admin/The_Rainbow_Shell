# Rainbow Shell Asset Studio (R02, desenvolvimento)

Ferramenta local e offline para catalogar, ver, editar e exportar recursos gráficos que você tem autorização para
usar. Não contém nenhum recurso de jogo.

## Produção (3.0)

- **📊 Produção**: contadores clicáveis, X2/X4/X8 separados, hierarquia, pacotes, animações incompletas, filtros,
  busca, histórico (JSON/CSV) e relatório. Atualiza sozinho.
- **Assistente** (no editor de malhas): candidatos para comparar e aplicar, travas de região, revisão de animação,
  excluir versão. Filtros locais funcionam já; IA só com um ComfyUI seu rodando e um fluxo seu.
- **Pacote .trsmod** com a arte aprovada e teste no carregador em C do motor (precisa de gcc e da pasta motor/).
- **O jogo ainda não desenha essa arte**: o carregador existe e é testado, mas não está ligado ao desenho.

Linha de comando: `painel relatorio historico descobrir identidades pacote testar-pacote gerar detectar`.

## Instalar e abrir

**CachyOS/Linux:** extraia o ZIP e dê dois cliques em `Rainbow_Asset_Studio.desktop` (ou em `iniciar.sh`; se o
gerenciador de arquivos perguntar, escolha *Executar*). Na primeira vez, sem PySide6/Pillow instalados, ele baixa
os dois para um ambiente próprio (precisa de internet só nessa vez). Alternativa: `sudo pacman -S pyside6
python-pillow`.

**Windows (não testado):** instale Python 3.10+ e dê dois cliques em `iniciar.bat`.

O catálogo padrão é a pasta `Rainbow_Shell_Asset_Archive` na sua pasta pessoal.

## Usar

1. **Demonstração** carrega formas originais para conhecer a ferramenta.
2. **Importar pasta…** aceita PNGs soltos, uma subpasta por animação, ou uma pasta com `rainbow.json`
   (ver `FORMATO.md`).
3. **Importar minha ROM…** lê os sprites de campo de Chrono Trigger (SNES USA). Pede a ROM e a pasta `motor/` de
   uma cópia do ctport.
4. À esquerda, escolha categoria, entidade e animação. No centro, reproduza, avance, amplie e troque o fundo.
5. Abas: **Quadro** (classificação manual e metadados), **Composição** (camadas e paletas), **HD** (comparação,
   âncora, estado artístico, manifesto), **Cobertura** (o que há e o que falta).
6. **✎ Editor de malhas**: X2, X4 e X8, cada um com arquivo, camadas, paleta, histórico, estado e salvamento
   próprios. Roda do mouse = zoom; botão do meio ou ferramenta `mao` = mover a tela; Ctrl+Z desfaz.

"Espelhar" vira a camada ativa; "simetria" pinta dos dois lados ao mesmo tempo.

## Linha de comando

    python -m rainbow_assets demo PASTA_NOVA
    python -m rainbow_assets importar --catalogo CAT FONTE --autorizado
    python -m rainbow_assets importar-ct --catalogo CAT --rom ROM.sfc --motor ctport/motor --autorizado
    python -m rainbow_assets cobertura --catalogo CAT
    python -m rainbow_assets exportar --catalogo CAT DESTINO [--zips] [--escala 4] [--magenta] [--webp]
    python -m rainbow_assets exportar-malhas --catalogo CAT malhas.zip [--escalas 2,4,8]

As exportações só escrevem em destino novo ou vazio.

## Testes

    python -m pip install pytest
    python -m pytest tests

## Limites conhecidos

- Da ROM saem só os sprites de **campo** (personagens, inimigos e demais registros). Batalha, magias, chefes em
  partes, cenários, tilesets, retratos, fontes e interface **não** são extraídos.
- Sprites sem identificação segura ficam em `18_Nao_Classificados`; ações sem nome documentado ficam sem atividade.
- Não há simulador de partículas: efeitos são vistos como sequências e camadas que a fonte descrever.
- O manifesto de substituição **não é** um `.trsmod` e o motor ainda não o consome.
- GIF guarda o tempo em passos de 10 ms e transparência de 1 bit; use WebP ou PNG para fidelidade.
- O editor transfere um quadro por vez entre resoluções.
- As medições de silhueta e oscilação são técnicas; não substituem a aprovação artística.
