// ct_ui_menu_novo_test.c -- 1.1.0, data-free proof of the new interfaces' Y menu (docs/TUI1.md):
//  * the host's requests TRS_UI_ICONES / TRS_UI_RETRATOS only count with the Abalone interface on (TRS_UI_ABALONE=1);
//  * the menu layer turns the new icons (30-4D) and the character art (record 6) into TUI1 records in the right box,
//    and an erase over the art takes it away like any other record;
//  * a description typed letter by letter shows the same share of its translation, never the English start
//    (CtUiTypedLine); without a translation the original typing stays (negative control).
// Synthetic strings only; no game data.
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 TRS_UI_ICONES=1 TRS_UI_RETRATOS=1 ./teste ligado
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 ./teste pedido_nao        (the host did not ask: art and icons stay the game's)
//   TRS_EMBEDDED=1 TRS_UI_ICONES=1 TRS_UI_RETRATOS=1 ./teste sem_abalone   (no Abalone interface: nothing at all)
// Build: cc -std=gnu11 -O2 -I motor/src motor/tests/ct_ui_menu_novo_test.c motor/src/ct_ui_m.c -lm -o teste
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// ---- stubs (the PT table) ----
static int g_traduz;
const char* CtTextoSistema(const char* chave, const char* fallback) { (void)chave; return fallback; }
int CtTextoJogoAtivo(void) { return g_traduz; }
int CtTextoJogoTroca(void) { return g_traduz; }
const char* CtTextoJogo(int cat, int id) { (void)cat; (void)id; return NULL; }
const char* CtTextoJogoTrocarCat(const char* utf8, int cat) {
  (void)cat;
  if (!strcmp(utf8, "Restores 50 HP")) return "Restaura 50 HP";
  if (!strcmp(utf8, "Potion heals all")) return "Poção cura tudo";
  if (!strcmp(utf8, "Second line")) return "";            // went to the first line of its text
  return NULL;
}

#include "../src/ct_ui.c"
#include "ct_ui_m.h"   // ct_ui_m.c is its own unit (the build line links it)

static int g_ok, g_falhas;
static void ck(int cond, const char* what) {
  if (cond) { g_ok++; printf("OK    %s\n", what); }
  else { g_falhas++; printf("FALHA %s\n", what); }
}
static int conta(int type) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == type) n++; return n; }
static const Rec* acha(int type, int v1) { for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == type && g_rec[i].v1 == v1) return &g_rec[i]; return NULL; }
static int utf8_ok(const char* s) {
  for (const unsigned char* p = (const unsigned char*)s; *p; ) {
    int n = *p < 0x80 ? 1 : (*p >> 5) == 6 ? 2 : (*p >> 4) == 14 ? 3 : (*p >> 3) == 30 ? 4 : 0;
    if (!n) return 0;
    for (int k = 1; k < n; k++) if ((p[k] & 0xC0) != 0x80) return 0;
    p += n;
  }
  return 1;
}

// The menu's part: what menu.c sends for one screen when the host asked for the new art.
static void tela(void) {
  CtUiFrameBegin(); CtUiSetSpace(256, 224);
  CtUiMBegin();
  CtUiMPanel(8, 8, 112, 152, 0);
  for (int k = 0; k < 6; k++) CtUiMIcon(16 + 16 * k, 176, (k == 2 ? CT_UI_I_FITA_SEL : CT_UI_I_FITA) + k);
  CtUiMIcon(136, 70, CT_UI_I_AJUSTE + 3); CtUiMIcon(152, 70, CT_UI_I_CAIXA_ON); CtUiMIcon(136, 152, CT_UI_I_VELOZ);
  CtUiMArte(120, 24, 48, 48, CT_UI_ARTE_ROSTO, 0, 0);
  CtUiMArte(12, 14, 24, 42, CT_UI_ARTE_CORPO, 2, 1);
  CtUiMArte(120, 120, 16, 16, CT_UI_ARTE_ROSTO, 7, 0);
}

int main(int argc, char** argv) {
  const char* modo = argc > 1 ? argv[1] : "";
  if (!strcmp(modo, "ligado")) {
    ck(CtUiOn() && CtUiIconesNovos() && CtUiRetratosNovos(), "interface Abalone e os dois pedidos do host ligados");
    tela();
    CtUiMFlush(0, 0); CtUiMEnd();
    const Rec* f = acha(5, CT_UI_I_FITA_SEL + 2);
    ck(conta(5) == 9 && f && f->x == 48 && f->y == 176, "nove ícones novos publicados, o escolhido no lugar (técnicas)");
    const Rec* r = acha(6, 0);
    ck(r && r->a == CT_UI_ARTE_ROSTO && r->x == 120 && r->y == 24 && r->w == 48 && r->h == 48 && r->b == 0, "retrato do Crono na caixa 48x48 do status");
    const Rec* c = acha(6, 2);
    ck(c && c->a == CT_UI_ARTE_CORPO && c->w == 24 && c->h == 42 && (c->b & 1), "figura da Lucca apagada (fora da equipe) na caixa do boneco");
    const Rec* e = acha(6, 7);
    ck(e && e->w == 16 && e->h == 16, "rostinho 16x16 do Epoch");
    ck(conta(6) == 3, "três registros de arte");
    // erase over the portrait (the menu redraws a box): the art goes with it, like the game's pixels did
    tela();
    CtUiMErase(110, 20, 70, 60);
    CtUiMFlush(0, 0); CtUiMEnd();
    ck(conta(6) == 2 && !acha(6, 0), "apagar a área do retrato leva o registro de arte junto");
    // typed descriptions
    char out[256];
    g_traduz = 1;
    const char* en = "Restores 50 HP"; const char* pt = "Restaura 50 HP";
    int prefixos = 1, cresce = 1, ant = 0;
    for (int n = 1; n < (int)strlen(en); n++) {
      int k = CtUiTypedLine(en, n, out, sizeof out);
      size_t l = strlen(out);
      if (k != 1 || l == 0 || strncmp(out, pt, l)) { prefixos = 0; printf("  n=%d -> [%s]\n", n, out); }
      if ((int)l < ant) cresce = 0;
      ant = (int)l;
    }
    ck(prefixos, "digitando: cada passo é o começo da tradução, nunca o inglês");
    ck(cresce, "digitando: o texto só cresce");
    ck(CtUiTypedLine(en, 1, out, sizeof out) == 1 && !strcmp(out, "R"), "primeira letra: R");
    ck(CtUiTypedLine(en, 4, out, sizeof out) == 1 && !strcmp(out, "Rest") && strcmp(out, "Rest") == 0, "quatro letras: Rest (o mesmo nos dois idiomas)");
    ck(CtUiTypedLine(en, 6, out, sizeof out) == 1 && !strcmp(out, "Restau"), "seis letras: Restau, não Restor");
    ck(CtUiTypedLine(en, (int)strlen(en), out, sizeof out) == 2 && CtUiTypedLine(en, -1, out, sizeof out) == 2, "digitação acabada: a linha inteira, como sempre");
    ck(CtUiTypedLine(en, 0, out, sizeof out) == 0, "nada digitado: nada");
    int acentos = 1;
    for (int n = 1; n < 16; n++) { CtUiTypedLine("Potion heals all", n, out, sizeof out); if (!utf8_ok(out) || strncmp(out, "Poção cura tudo", strlen(out))) acentos = 0; }
    ck(acentos, "com acentos: nunca corta uma letra ao meio");
    ck(CtUiTypedLine("Second line", 3, out, sizeof out) == 0, "linha cuja tradução foi para a primeira: nada");
    ck(CtUiTypedLine("Unknown line", 3, out, sizeof out) == 1 && !strcmp(out, "Unk"), "linha sem tradução: digita o original");
    g_traduz = 0;
    ck(CtUiTypedLine(en, 6, out, sizeof out) == 1 && !strcmp(out, "Restor"), "controle negativo: sem a tabela PT a digitação é a do original");
  } else if (!strcmp(modo, "pedido_nao")) {
    ck(CtUiOn() && !CtUiIconesNovos() && !CtUiRetratosNovos(), "interface Abalone ligada sem os pedidos: arte e ícones do jogo");
  } else if (!strcmp(modo, "sem_abalone")) {
    ck(!CtUiOn() && !CtUiIconesNovos() && !CtUiRetratosNovos(), "sem a interface Abalone os pedidos não valem");
    tela();
    CtUiMFlush(0, 0); CtUiMEnd();
    ck(g_nrec == 0, "sem a interface Abalone nenhum registro");
  } else {
    fprintf(stderr, "modo: ligado | pedido_nao | sem_abalone\n");
    return 2;
  }
  printf("%s: %d ok, %d falhas\n", modo, g_ok, g_falhas);
  return g_falhas ? 1 : 0;
}
