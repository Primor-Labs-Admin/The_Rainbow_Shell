// ct_ui_descricao_test.c -- a description being typed: the visible share of the translated line, never a cut English one.
// Synthetic strings only.
// Build: cc -std=gnu11 -O2 -DCT_DATAFREE=1 -I motor/src motor/tests/ct_ui_descricao_test.c -lm -o teste && ./teste
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tables/menu_loader.h"
static int g_traduz;
const char* CtTextoSistema(const char* chave, const char* fallback) { (void)chave; return fallback; }
int CtTextoJogoAtivo(void) { return g_traduz; }
const char* CtTextoJogo(int cat, int id) { (void)cat; (void)id; return NULL; }
const char* CtTextoJogoTrocarCat(const char* s, int cat) {   // whole lines only, as the real table
  (void)cat;
  if (!strcmp(s, "Fills the cup")) return "Enche a xícara";
  if (!strcmp(s, "Two lines")) return "Duas\nlinhas";
  if (!strcmp(s, "Second half")) return "";
  return NULL;
}
#include "../src/ct_ui.c"
const char* CT_TBL_CONST ctLoaderChapter[CT_LOADER_CHAPTERS];
const char* CT_TBL_CONST ctLoaderEra[8];
static int g_n, g_falhas;
static void ck(int ok, const char* what) { g_n++; if (!ok) { g_falhas++; printf("FALHA %s\n", what); } }
static int utf8Inteiro(const char* s) {
  for (; *s; ) { unsigned char c = (unsigned char)*s++; int k = c < 0x80 ? 0 : c >= 0xC0 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : -1;
    if (k < 0) return 0; while (k--) if (((unsigned char)*s++ & 0xC0) != 0x80) return 0; }
  return 1;
}
int main(void) {
  char o[400]; const char* en = "Fills the cup"; const char* pt = "Enche a xícara"; int total = (int)strlen(en);
  g_traduz = 1;
  size_t antes = 0; int cresce = 1, prefixo = 1, inteiro = 1;
  for (int n = 1; n <= total; n++) {
    ck(CtUiDescLine(en, n, o, sizeof o) == 1, "something shows from the first letter");
    if (strlen(o) < antes) cresce = 0;
    antes = strlen(o);
    if (strncmp(o, pt, strlen(o))) prefixo = 0;
    if (!utf8Inteiro(o)) inteiro = 0;
  }
  ck(cresce, "never shrinks"); ck(prefixo, "always the start of the translation, never English"); ck(inteiro, "no half letter");
  ck(!strcmp(o, pt), "ends as the whole translation");
  ck(CtUiDescLine(en, -1, o, sizeof o) && !strcmp(o, pt), "-1 = the whole line");
  ck(CtUiDescLine(en, 99, o, sizeof o) && !strcmp(o, pt), "past the end = the whole line");
  ck(CtUiDescLine("Two lines", -1, o, sizeof o) && !strcmp(o, "Duas linhas"), "a line break is a space");
  ck(!CtUiDescLine("Second half", -1, o, sizeof o) && !o[0], "a line whose text went to the first one is empty");
  ck(CtUiDescLine("No entry", 2, o, sizeof o) && !strcmp(o, "No"), "no translation: the game's own letters");
  ck(!CtUiDescLine("", -1, o, sizeof o) && !CtUiDescLine(NULL, -1, o, sizeof o) && !CtUiDescLine(en, 0, o, sizeof o), "nothing to show");
  ck(CtUiTypedLine(en, total, o, sizeof o) == 2 && CtUiTypedLine(en, 3, o, sizeof o) == 1, "CtUiTypedLine keeps its answer");
  g_traduz = 0;
  ck(CtUiDescLine(en, 5, o, sizeof o) && !strcmp(o, "Fills"), "translation off: the original");
  char q[] = "x \x22y"; int achou = 0;                      // a quote is a code of the proportional font
  for (int c = 1; c < 256 && !achou; c++) { char u[8]; int k = CtUiDecodeVwfCode((unsigned char)c, u);
    if (k == 3 && !memcmp(u, "\xE2\x80\x9C", 3)) { q[2] = (char)c; achou = 1; } }
  ck(achou && CtUiDescLine(q, -1, o, sizeof o) && !strcmp(o, "x \xE2\x80\x9Cy"), "the quote decodes with the right table");
  printf("DESCRICAO: %d checks, %d failures\n", g_n, g_falhas);
  return g_falhas != 0;
}
