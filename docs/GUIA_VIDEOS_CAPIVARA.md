# Como fazer vídeos de divulgação com a Capivara Elétrica

Este kit é a capivara e a toca do vídeo do The Rainbow Shell 1.2.0, com as melhorias pedidas depois dele.
O vídeo já publicado não foi refeito.

**Onde está o kit:** os modelos, texturas e scripts não ficam no Git. Estão no Google Drive do produtor,
na pasta `Capivara Eletrica - kit de videos`:

- `kit-scripts-texturas-guia.zip`: scripts, texturas 2D, este guia e os prompts. Extraia numa pasta nova.
- `capivara-esqueleto.blend`, `capivara-ossos.blend`, `capivara-basecolor.jpg`, `capivara-normal.png`, `capivara-orm.jpg`: coloque dentro de uma pasta `capi/` ao lado dos scripts.

A pasta `video_1.2.0/` dentro do zip guarda os scripts do quarto e da capivara como estavam no vídeo.

## O que mudou em relação ao vídeo

- **Controle:** as manoplas agora apontam para o corpo dela (antes apontavam para fora).
- **Ossos:** 3 juntas em cada dedo, ombros, torção de braço, antebraço e coxa, queixo, orelhas, cachos, bochechas, barba, focinho, barriga e jaqueta. São 84 no total.
- **Aceno:** o antebraço gira no cotovelo, o pulso chega atrasado e cada dedo acompanha no seu tempo.
- **Gestos:** cotovelo, pulso e dedos se movem em sequência, com um leve passar do ponto.
- **Orelhas e cabelo:** balançam quando a cabeça se mexe. As orelhas dão uma sacudida de vez em quando.
- **Visual:** cell shading na capivara e no quarto, com pouco brilho.
- **Quarto:** paisagem pintada na janela, quadro com o logotipo original, quadro noturno, tapete e colcha estampados, cogumelos e trepadeiras.

## Arquivos

| Arquivo | O que é |
|---|---|
| `toca.py` | o quarto (chama `decor.py` no fim) |
| `capi.py` | a capivara, o controle, a cadeira e a função `posa()` |
| `cel.py`, `cel_sala.py` | cell shading da capivara e do quarto |
| `ossos.py` | cria `capi/capivara-ossos.blend` a partir do modelo original |
| `pinta.py` | pinta as texturas 2D em `tex/` |
| `render.py` | fotos paradas |
| `anim.py` | prévia de animação |
| `capi/` | modelo original, modelo com ossos e texturas |
| `PROMPTS-CHATGPT-HI3D.md` | pedidos prontos para novos sprites 2D e peças 3D |

## Como usar (Blender 5.3)

Dentro da pasta do kit:

```sh
# só se mudar ossos ou texturas
blender -b --factory-startup -noaudio -P ossos.py -- capi/capivara-esqueleto.blend capi/capivara-ossos.blend
python3 pinta.py

# fotos: pasta do kit, prefixo de saída, imagem da tela, câmeras
blender -b --factory-startup -noaudio -P render.py -- "$PWD" "$PWD/foto_" "$PWD/tex/logo.png" geral,webcam,ombro

# prévia do aceno: pasta do kit, pasta de saída, imagem da tela
blender -b --factory-startup -noaudio -P anim.py -- "$PWD" "$PWD/quadros" "$PWD/tex/logo.png"
```

Para voltar ao material realista do vídeo, sem cell shading: `ESTILO=real` antes do comando.

## A função `capi.posa(t, ...)`

`t` é o tempo em segundos. Chame uma vez por quadro e renderize.

| Parâmetro | O que faz |
|---|---|
| `e` | força da voz, de 0 a 1 |
| `boca` | (abertura, sorriso), tirados da fala quadro a quadro |
| `KL`, `KR` | gestos da mão esquerda e direita: `[(instante, nome), ...]` |
| `OLHA` | para onde olha: `[(instante, (lado, baixo)), ...]`, de -1 a 1 |
| `ENF` | quanto ela se anima: `[(instante, valor), ...]` |
| `pis` | piscada, de 0 a 1 |
| `treme` | dedões apertando botões |

Gestos: `joga`, `fala`, `aberta`, `aceno`, `peito`, `dois`, `aponta`, `joia`, `soco`.
Deixe o aceno durar pelo menos 2 segundos.

## Passo a passo de um vídeo novo

1. Escreva o roteiro, com cada cena anunciada antes de entrar.
2. Grave só o jogo real. Gravações ficam fora do GitHub.
3. Gere as falas e meça a força e a boca quadro a quadro.
4. Marque os gestos no tempo das falas. Evite repetir o mesmo gesto em seguida.
5. Renderize uma prévia pequena e assista antes do render final. Olhe mãos, controle, orelhas e cabelo.
6. Renderize a 30 quadros por segundo, todos os quadros.
7. Junte capivara, jogo e falas. Use o logotipo original, sem redesenhar.
8. **Inclua o pedido de apoio voluntário em todo vídeo do canal:** Ko-fi <https://ko-fi.com/capivaraeletrica> e Pix (a chave está no [README](../README.md)).
9. O produtor publica.

## Limites conhecidos

- O cell shading só funciona no motor EEVEE.
- Os cachos são parte da malha única: o movimento é leve de propósito, para não deformar o rosto.
- Os scripts de montagem do vídeo 1.2.0 (`anima.py`, `monta.py`, `plano.py`) não estão no kit; estão na pasta `video-capivara` do computador do produtor.
- `toca.py` e `capi.py` foram remontados do histórico da conversa que fez o vídeo.
- O aceno e o controle foram conferidos em fotos paradas. Nenhum vídeo foi gerado com estas mudanças: assista a uma prévia antes do primeiro.
