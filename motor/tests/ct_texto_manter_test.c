// ct_texto_manter_test.c -- CT_TEXTO_MANTER: categorias que ficam com os nomes do jogo (nomes originais).
//   ct_texto_manter_test TABELA   (TRSTXT/1, ex.: idioma_textos_jogo/textos_jogo.txt do pacote Idioma)
// Sai 0 quando tudo confere. Não usa nenhum dado do jogo. Compile com texto_jogo.c e quatro funções vazias:
// CtUiDecodeMenuCode, CtUiDecodeVwfCode, CtRomByte e CtRomViewHas (só o mapa de texto do jogo as usa).
#include "texto_jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_falhas;
#define CONFERE(cond, ...) do { if (!(cond)) { g_falhas++; printf("FALHA %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "uso: %s TABELA\n", argv[0]); return 2; }
  // 1) sem CT_TEXTO_MANTER: tudo em português
  unsetenv("CT_TEXTO_MANTER");
  CtTextoJogoCarregarArquivo(argv[1]);
  int item = CtTextoJogoContagem(CT_TXT_ITEM), tec = CtTextoJogoContagem(CT_TXT_TECNICA), luga = CtTextoJogoContagem(CT_TXT_LUGAR),
      ini = CtTextoJogoContagem(CT_TXT_INIMIGO), desc = CtTextoJogoContagem(CT_TXT_DESC_ITEM), rot = CtTextoJogoContagem(CT_TXT_ROTULO);
  CONFERE(item > 0 && tec > 0 && luga > 0 && ini > 0 && desc > 0 && rot > 0, "a tabela deveria ter todas as categorias");
  CONFERE(CtTextoJogo(CT_TXT_ITEM, 1) != NULL, "item 1 em português");
  // 2) com CT_TEXTO_MANTER: nomes ficam, o resto não muda
  setenv("CT_TEXTO_MANTER", "ITEM,TECNICA,INIMIGO,LUGAR", 1);
  CtTextoJogoCarregarArquivo(argv[1]);
  CONFERE(CtTextoJogoAtivo(), "o modo PT continua ligado");
  CONFERE(CtTextoJogoContagem(CT_TXT_ITEM) == 0 && CtTextoJogoContagem(CT_TXT_TECNICA) == 0 &&
          CtTextoJogoContagem(CT_TXT_INIMIGO) == 0 && CtTextoJogoContagem(CT_TXT_LUGAR) == 0, "nomes não podem ser carregados");
  CONFERE(CtTextoJogo(CT_TXT_ITEM, 1) == NULL && CtTextoJogo(CT_TXT_TECNICA, 1) == NULL, "ids sem texto: o jogo mostra o dele");
  CONFERE(CtTextoJogoContagem(CT_TXT_DESC_ITEM) == desc && CtTextoJogoContagem(CT_TXT_ROTULO) == rot, "descrições e menus continuam em português");
  // 3) um nome só (prefixo parecido não pode casar: DESC_ITEM != ITEM)
  setenv("CT_TEXTO_MANTER", "LUGAR", 1);
  CtTextoJogoCarregarArquivo(argv[1]);
  CONFERE(CtTextoJogoContagem(CT_TXT_LUGAR) == 0 && CtTextoJogoContagem(CT_TXT_ITEM) == item && CtTextoJogoContagem(CT_TXT_DESC_ITEM) == desc, "só LUGAR some");
  setenv("CT_TEXTO_MANTER", "ITEM", 1);
  CtTextoJogoCarregarArquivo(argv[1]);
  CONFERE(CtTextoJogoContagem(CT_TXT_ITEM) == 0 && CtTextoJogoContagem(CT_TXT_DESC_ITEM) == desc, "ITEM não leva DESC_ITEM junto");
  printf(g_falhas ? "%d FALHA(S)\n" : "ok: nomes originais conferem\n", g_falhas);
  return g_falhas ? 1 : 0;
}
