// ct_ui_falante_test.c -- the speaker mark of a dialogue line (TUI1 record 2, v1 bit 1 / v2). Synthetic strings only.
// Build: cc -std=gnu11 -O2 -DCT_DATAFREE=1 -I motor/src motor/tests/ct_ui_falante_test.c -lm -o teste && TRS_EMBEDDED=1 TRS_UI_ABALONE=1 ./teste
//   (and once more as ./teste figuras, with TRS_EMBED_DIR = an empty folder)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tables/menu_loader.h"
const char* CtTextoSistema(const char* chave, const char* fallback) { (void)chave; return fallback; }
int CtTextoJogoAtivo(void) { return 0; }
int CtTextoJogoTroca(void) { return 0; }
const char* CtTextoJogo(int cat, int id) { (void)cat; (void)id; return NULL; }
const char* CtTextoJogoTrocarCat(const char* utf8, int cat) { (void)utf8; (void)cat; return NULL; }
#include "../src/ct_ui.c"
#include "../src/ct_ui_d.c"
const char* CT_TBL_CONST ctLoaderChapter[CT_LOADER_CHAPTERS];
const char* CT_TBL_CONST ctLoaderEra[8];
static int g_n, g_falhas;
static void ck(int ok, const char* what) { g_n++; if (!ok) { g_falhas++; printf("FALHA %s\n", what); } }
static int f(const char* s) { return CtUiDFalante(s, (int)strlen(s)); }
// The Rebirth theme's standing figures without the new portraits: the faces are still the game's, handed over as before.
static int figuras(void) {
  static uint8_t um[2 + 48 * 48 * 3] = { 48, 48 }; const uint8_t* sete[8] = { um, um, um, um, um, um, um, um };
  setenv("TRS_UI_PERSONAGENS", "0123456", 1); unsetenv("TRS_UI_RETRATOS");
  ck(!CtUiRosto(0), "figures alone are not faces");
  CtUiRostosPublicar(sete);
  ck(CtUiRosto(0) && CtUiRosto(6) && !CtUiRosto(7), "the game's portraits, with the theme's figures on");
  printf("FALANTE figuras: %d checks, %d failures\n", g_n, g_falhas);
  return g_falhas != 0;
}
int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "figuras")) return figuras();
  setenv("TRS_UI_RETRATOS", "1", 1);
  ck(f("Lucca: Oi!") == 6, "name");
  ck(f("Old Man: Hello") == 8, "two words");
  ck(f("Guarda 1: Alto!") == 9, "digit");
  ck(f("Jos\xF6: Oi") == 5, "accented font code");
  ck(f("Hello there") == 0, "no colon");
  ck(f("Escolha:") == 0 && f("Escolha: ") == 0, "colon that ends the line");
  ck(f("Are 12:30 ok") == 0, "a time");
  ck(f("Well, you know: no") == 0, "a sentence");
  ck(f("one: two") == 0, "lower case");
  ck(f("Este texto muito comprido aqui: nao") == 0, "too long");
  ck(f("") == 0 && CtUiDFalante(NULL, 3) == 0, "empty");
  ck(CtUiOn(), "TUI1 on");
  CtUiFrameBegin();
  CtUiDFilaTextoFalante(8, 141, 29, CT_UI_S_DIALOGUE, 0, 0, "Luc", 6);
  CtUiDFilaTexto(8, 157, 29, CT_UI_S_DIALOGUE, 0, 0, "Oi");
  CtUiDFilaPublicar(15);
  ck(g_nrec == 2 && g_rec[0].v1 == CT_UI_T_FALANTE && g_rec[0].v2 == 6, "marked record");
  ck(g_nrec == 2 && g_rec[1].v1 == 0 && g_rec[1].v2 == 0, "plain record unchanged");
  // the faces of the Rebirth interface: the host's own pictures, or the game's portraits once they were handed over
  setenv("TRS_UI_PERSONAGENS", "02", 1);
  ck(CtUiRosto(0) && !CtUiRosto(1) && CtUiRosto(2) && !CtUiRosto(7) && !CtUiRosto(-1), "the host's own pictures");
  setenv("TRS_UI_PERSONAGENS", "", 1);
  const uint8_t* nenhum[8] = { 0 }; CtUiRostosPublicar(nenhum);
  ck(!CtUiRosto(0), "no portraits: no faces");
  printf("FALANTE: %d checks, %d failures\n", g_n, g_falhas);
  return g_falhas != 0;
}
