# Salas 3D: quem sumia e por onde sair (01/01/2027)

Relato do teste: o Crono sumia no quarto de cima da pousada de Truce, não dava para ver a saída desse quarto, e o
"balconista" do mercado não aparecia.

## Causas

- **Pousada (cena 12, `pousada2`).** A faixa da frente do quarto (16 pixels, a largura toda) é chão onde se anda, mas o
  piso 3D acaba antes dela. O arquivo da sala mandava para baixo da terra (altura -300) quem pisasse ali, para esconder o
  pessoal do térreo; só a frente da escada tinha exceção. Agora a exceção vale para a faixa inteira: os pés ficam atrás da
  borda do piso, como no jogo original. No desenho plano (que aparece enquanto a sala carrega) o defeito não existia.
- **Mercado (cena 17).** Antes de certo ponto da história o próprio jogo tira o vendedor; quem fica é um bicho branco em
  cima do balcão. Sem um `apoio`, ele ficava no chão, dentro do balcão. O mesmo valia para outros objetos sobre móveis:
  o bicho e o portal fechado no quarto da Lucca, a folha na mesa da cozinha dela, quem fica sobre o tambor da oficina e as
  latas da aposta na feira (cena 439).

## O que mudou

- `tools/corrige_salas.py PASTA` aplica os acertos nas salas prontas (a arte não fica no Git). Pode rodar de novo; `--conferir`
  só confere. Rodar na pasta `TRS_PRONTOS/dobra_viva/mundo_25d/salas` antes de montar o pacote.
- Linha nova `saida X D` no arquivo da sala (`motor/src/cenario_25d.h`): uma seta dourada no chão, que pulsa devagar e fica
  embaixo dos personagens. Está nas 17 salas com saída na borda da frente, onde não há porta à vista. `CT_SAIDAS=0` tira.
  Só muda a imagem: regras, colisão e saves são os mesmos. Motor antigo recusa a sala que tenha essa linha: motor e arte
  vão juntos no pacote.

## Segunda passada: andar atrás e na frente de tudo

Uma figura em cada lugar onde se pisa, nas salas em 3D e em imagem. Dois defeitos antigos do 3D consertados com `rampa`:
o Crono sumia na escada do salão da Lucca e afundava na do térreo do prefeito. O resto que some, some também no original
(atrás de portas, tendas e árvores). Falta: no fim da escada do prefeito os pés ainda entram um pouco no degrau.

## Conferido

- Varredura: uma figura em cada posição que os scripts das cenas usam (443 casos), antes e depois. Só os objetos listados
  acima mudaram, todos de quase nada para inteiros. Na faixa da pousada, fora da escada, de 0% para 89% à vista na primeira
  linha (a parte de baixo fica atrás da borda, como no original).
- No jogo, com a ROM do produtor e tela virtual: mercado no começo e mais adiante na história, entrar no quarto pela
  escada e sair pela seta; no processador e no caminho da placa de vídeo (OpenGL por software).
- `motor/tests/ct_sala_saida_test.c` (também com os verificadores de memória).
- Não conferido: placa de vídeo real; os objetos que só aparecem mais tarde (feira, casa da Lucca) foram conferidos com a
  figura de teste, não na cena de verdade.
