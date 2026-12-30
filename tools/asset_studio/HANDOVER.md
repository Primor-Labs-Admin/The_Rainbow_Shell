# HANDOVER 3.0 (22/12/2026) — branch tools/asset-studio-r03

**Testado automaticamente:** 57 testes (pytest), inclusive o carregador em C com ASan/UBSan, `tools/trsmod.py
conferir` no pacote gerado e um ComfyUI falso local. Medido: painel com 10.000 quadros sintéticos abre em 0,91 s.

**Não rodado:** CachyOS real, uso com mouse, ComfyUI e Intel Arc B570 reais, catálogo da ROM real nesta versão,
jogo. `integrado` fica em 0: nada emite o recibo `jogo`.

**Pendente:** ligar `ct_alt` ao desenho (identificar o quadro montado, H2/H4); fluxo ComfyUI e escolha de modelos para
a B570; modelos de visão e controladores de contorno; leitura dos manifestos nativos do motor (sprites/indice.txt);
extração de batalha, magias, cenários, retratos, fontes e interface; decidir como arte alternativa entra na regra R59
dos três pacotes oficiais.

---

# Handover — Asset Studio R02

Pedidos atendidos: missão R01 (Sprite Archive), R02 (Asset Studio universal) e editor de malhas X2/X4/X8.
Branch: `tools/sprite-archive-r01` (ctport). Nada do motor, das branches estáveis ou dos saves foi alterado.

## Módulos (`rainbow_assets/`)
model, taxonomy, importers, ct_adapter, compose, export, hd, audit, editor (sem interface) · gui, gridgui (Qt) ·
demo (fixtures originais) · cli.

## Reaproveitado
- `ctport/motor/assets/sprites.py` e `ctlib.rom`: leitura, montagem dos quadros e animações (importado, não copiado).
- Formato `trs-frame-layout/1` do `tools/sprite_studio_hd.py` do The_Rainbow_Shell.

## Verificado em 22/12/2026 (ambiente de nuvem, Linux, Qt sem tela)
- `pytest tests`: 40 testes aprovados (também a partir do ZIP extraído); só fixtures sintéticas.
- Importação local da ROM de referência, em pasta temporária apagada depois: 504 registros, 9.698 quadros, 9.020
  animações, 0 falhas de leitura. Conferência visual por amostragem de 6 sprites. Não homologado quadro a quadro.

## Não verificado
CachyOS real, duplo clique num gerenciador de arquivos, Windows, uso com mouse por uma pessoa, durações contra o
jogo rodando, integração com o motor.

## Próximos passos
1. Extratores de batalha, efeitos, cenários/tilesets, retratos, fontes e interface.
2. Transferência entre resoluções de uma sequência inteira (hoje é por quadro; quadro duplicado numa escala não
   aparece na linha do tempo das outras).
3. Projetar a ponte do `rainbow-replacement` para `.trsmod` junto com o motor.
4. Homologação artística pelo produtor.
