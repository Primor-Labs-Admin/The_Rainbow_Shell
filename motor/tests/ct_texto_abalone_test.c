// ct_texto_abalone_test.c -- com TRS_UI_ABALONE=1 o motor usa textos_abalone.txt (ao lado de textos_jogo.txt) mesmo sem CT_TEXTO_ABALONE.
//   ct_texto_abalone_test PASTA_TEMPORARIA  [CASO: 1 = interface Abalone, 2 = clássica, 3 = CT_TEXTO_ABALONE ilegível (cai na tabela ao lado)]
// Cria duas tabelas mínimas na pasta (sem dados do jogo). Compile com texto_jogo.c e as quatro funções vazias do
// ct_texto_manter_test.c. Um processo por caso (a tabela carrega uma vez só).
#include "texto_jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void grava(const char* dir, const char* nome, const char* item) {
  char c[4096]; snprintf(c, sizeof c, "%s/%s", dir, nome);
  FILE* f = fopen(c, "wb"); if (!f) { perror(c); exit(2); }
  fprintf(f, "TRSTXT/1\nITEM\t134\t%s\n", item); fclose(f);
}
int main(int argc, char** argv) {
  if (argc < 3) { fprintf(stderr, "uso: %s PASTA CASO\n", argv[0]); return 2; }
  const char* dir = argv[1]; int caso = atoi(argv[2]);
  grava(dir, "textos_jogo.txt", "Elmo Prisma");
  grava(dir, "textos_abalone.txt", "Elmo Prismático");
  char p[4096]; snprintf(p, sizeof p, "%s/textos_jogo.txt", dir);
  setenv("CT_TEXTO_JOGO", p, 1);
  setenv("CT_TEXTO_ABALONE", caso == 3 ? "/nao/existe.txt" : "", 1);   // o launcher manda "" quando a comparação dele falha
  if (caso == 2) unsetenv("TRS_UI_ABALONE"); else setenv("TRS_UI_ABALONE", "1", 1);
  CtTextoJogoCarregar();
  const char* t = CtTextoJogo(CT_TXT_ITEM, 134);
  const char* esperado = caso == 2 ? "Elmo Prisma" : "Elmo Prismático";
  if (!t || strcmp(t, esperado)) { printf("FALHA caso %d: veio '%s', esperado '%s'\n", caso, t ? t : "(nulo)", esperado); return 1; }
  printf("ok caso %d: %s\n", caso, t);
  return 0;
}
