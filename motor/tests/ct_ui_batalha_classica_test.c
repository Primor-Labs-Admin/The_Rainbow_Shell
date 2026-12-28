// ct_ui_batalha_classica_test.c -- data-free proof that the classic Abalone battle cards never lose the hand while a
// seat is choosing (the producer's report of 13/12/2026: in the first Lavos fight "the cursor was nowhere, but someone
// was choosing: confirming made the character act"). A synthetic fight (WRAM, the strip's image, a fake ROM holding only
// made-up tables) goes through CtUiBattleHudPublish; the TUI1 records are read back. No game data.
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 ./teste        (TRS_UI_BATALHA unset: the classic cards)
// Build: tests/cursor_classico_prova.sh (ct_ui.c and ct_ui_b.c compiled in, with stubs; -DCT_UI_B_ALT="path" compiles
// another ct_ui_b.c instead -- the negative control against the code before the fix).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// ---- stubs (the ROM, the PT table) ----
static uint8_t g_rom[0x100000];
const uint8_t* CtBattleRom(long* lenOut) { if (lenOut) *lenOut = (long)sizeof g_rom; return g_rom; }
uint8_t CtRomByte(const uint8_t* rom, long romLen, long off) { return (off >= 0 && off < romLen) ? rom[off] : 0; }
const char* CtTextoSistema(const char* chave, const char* fallback) { (void)chave; return fallback; }
int CtTextoJogoAtivo(void) { return 0; }
int CtTextoJogoTroca(void) { return 1; }
int CtIdioma(void) { return 0; }
int CtBattleEnemyName(int id, char* out, int cap) { return snprintf(out, (size_t)cap, "Foe%d", id); }
const char* CtTextoJogo(int cat, int id) { (void)cat; (void)id; return NULL; }
const char* CtTextoJogoTrocarCat(const char* utf8, int cat) { (void)utf8; (void)cat; return NULL; }

// Only the Rebirth theme's tech list asks these two (menu.c, battle.c): an empty list here.
int CtBattleTechListEntry(const uint8_t* m, int seat, int i, int* grey, int* cost) {
  (void)m; (void)seat; (void)i; *grey = 0; *cost = 0; return 0xFF;
}
int CtMenuTechMembers(int techId) { (void)techId; return 0; }
int CtBattleFoeBeaten(int id) { (void)id; return 0; }
int CtMenuDescText(int kind, int id, char* out, int cap) { (void)kind; (void)id; (void)cap; out[0] = 0; return 0; }

#include "../src/ct_ui.c"
#ifdef CT_UI_B_ALT
#include CT_UI_B_ALT
#else
#include "../src/ct_ui_b.c"
#endif

static int g_ok, g_falhas;
static void ck(int cond, const char* what) {
  if (cond) { g_ok++; printf("OK    %s\n", what); }
  else { g_falhas++; printf("FALHA %s\n", what); }
}

// ---- the synthetic fight ----
static uint8_t mem[0x10000];
static uint8_t vram[CT_BSTRIP_VRAM_SIZE];
static const uint8_t WIN[6][7] = {               // a command window's table, made up for the test (not the cartridge's)
  { 0xFF, 0xFF, 0x10, 0x11, 0x12, 0x13, 0xFF },
  { 0xFF, 0xFF, 0xA6, 0xC8, 0xC5, 0xC9, 0xFF },
  { 0xFF, 0xFF, 0x14, 0x15, 0x16, 0x17, 0xFF },
  { 0xFF, 0xFF, 0xB3, 0xBE, 0xBC, 0xC7, 0xFF },
  { 0xFF, 0xFF, 0x18, 0x19, 0x1A, 0x1B, 0xFF },
  { 0xFF, 0xFF, 0xA1, 0xC8, 0xC5, 0xCC, 0xFF },
};
static void cell(int row, int col, int code, int pal) {
  vram[row * 0x40 + col * 2] = (uint8_t)code;
  vram[row * 0x40 + col * 2 + 1] = (uint8_t)(pal << 2);
}
static void put16(int a, int v) { mem[a] = (uint8_t)v; mem[a + 1] = (uint8_t)(v >> 8); }
static void fight(void) {
  memset(mem, 0, sizeof mem); memset(vram, 0, sizeof vram); memset(g_rom, 0, sizeof g_rom);
  for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) g_rom[0x0CFA41 + r * 7 + c] = WIN[r][c];
  for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) g_rom[0x0CFA6B + r * 7 + c] = (uint8_t)(WIN[r][c] ^ 0x40);   // a combo window
  for (int s = 0; s < 3; s++) {
    g_rom[0x0CF837 + s] = (uint8_t)(s * 5);
    g_rom[0x0CF8ED + s * 2] = (uint8_t)((s * 0x80) & 0xFF); g_rom[0x0CF8ED + s * 2 + 1] = (uint8_t)((s * 0x80) >> 8);
    mem[0x96F5 + s] = 1;
    put16(0x5E30 + s * 0x80, 400); put16(0x5E32 + s * 0x80, 600);
    put16(0x5E34 + s * 0x80, 30); put16(0x5E36 + s * 0x80, 60);
    mem[0x99DD + s] = 20; mem[0x9F22 + s] = 40;
    mem[0xA6D9 + s] = 0xFF;
  }
  static const uint8_t names[15] = { 0xA2, 0xCB, 0xC8, 0xC7, 0xC8, 0xAC, 0xBA, 0xCB, 0xC5, 0xBE, 0xA0, 0xD2, 0xC5, 0xBA, 0xFF };
  memcpy(mem + 0x9412, names, sizeof names);
  mem[0x9F20] = 1;
  mem[0x95D5] = 0xFF;
}
// The seat's command window on the strip (and in the queue); the hand on a row, or none (-1).
static void window(int seat, int handRow) {
  for (int r = 0; r < 6; r++) for (int c = 2; c <= 5; c++) cell(1 + r, 6 * seat + c, WIN[r][c], 2);
  for (int r = 0; r < 3; r++) { cell(1 + 2 * r, 6 * seat, 0xFF, 2); cell(1 + 2 * r, 6 * seat + 1, 0xFF, 2); }
  if (handRow >= 0) { cell(1 + 2 * handRow, 6 * seat, 0x60, 2); cell(1 + 2 * handRow, 6 * seat + 1, 0x61, 2); }
  mem[0xA6D9 + seat] = (uint8_t)seat;
}
static void chooser(int seat, int row) { mem[0x95D5] = (uint8_t)seat; if (seat < 3) mem[0x95DC + seat] = (uint8_t)row; }
static CtUiBattleHud hud(int src) {
  CtUiBattleHud h; memset(&h, 0, sizeof h);
  h.mem = mem; h.vram = vram; h.src = src; h.bandTop = 160; h.bandLines = 48; h.y0 = 160; h.spaceW = 256; h.alpha = 220;
  return h;
}
static void publish(int src) { CtUiBattleHud h = hud(src); CtUiFrameBegin(); CtUiSetSpace(256, 224); CtUiBattleHudPublish(&h); }

// ---- reading the records back ----
static int hands(void) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_HAND) n++; return n; }
static int handRow(void) {                                     // the row of the (one) hand: (y - y0 - ROW0) / ROWH
  for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_HAND) return (g_rec[i].y - 160 - 4) / 14;
  return -1;
}
static int handX(void) { for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_HAND) return g_rec[i].x; return -1; }
static int cards(void) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_COMMAND) n++; return n; }
static int cardX(int k) {                                      // the k-th command card's left edge
  for (int i = 0, j = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_COMMAND && j++ == k) return g_rec[i].x;
  return -9999;
}
static int lists(void) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_SELECT) n++; return n; }
static int litRows(void) {                                      // texts in the command cards drawn lit
  int n = 0;
  for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && g_rec[i].b == CT_UI_C_HIGHLIGHT && g_rec[i].y >= 160 && g_rec[i].x < 120) n++;
  return n;
}

int main(void) {
  ck(CtUiOn(), "TUI1 ligado (TRS_EMBEDDED=1, TRS_UI_ABALONE=1)");
  ck(CtUiBattleCompact() == 0, "sem TRS_UI_BATALHA: menu clássico (cards)");

  // 1. the cartridge's moment: Crono's window on the strip with the hand on Attack -> the hand on Attack
  fight(); window(0, 0); chooser(0, 0); publish(0x0CC0);
  ck(cards() == 1 && hands() == 1 && handRow() == 0, "1 janela com a mão na faixa: card de Crono, mão em Atacar");

  // 2. measured in the 1999 fight (12 random sessions): after cancelling the target, Marle chooses again and the strip
  //    shows her window without the hand for 24 frames -> the hand stays on her row ($95DC+1 = Técnica)
  fight(); window(1, -1); window(2, -1); chooser(1, 1); publish(0x0CC0);
  ck(cards() == 2, "2 depois de cancelar o alvo: dois cards (Marle e Lucca na fila)");
  ck(hands() == 1 && handRow() == 1, "2 depois de cancelar o alvo: a mão fica na linha de Marle ($95DC+1), não some");
  ck(handX() >= cardX(0) && handX() < cardX(0) + 20, "2 a mão está no card de Marle (o primeiro), não no de Lucca");

  // 3. someone chooses but the picture shows no command window at all (not recognised): her card and the hand anyway
  fight(); chooser(0, 2); mem[0xA6D9] = 0; publish(0x0CC0);
  ck(cards() == 1 && hands() == 1 && handRow() == 2, "3 janela não reconhecida na faixa: card de Crono com a mão em Item");

  // 4. the target is being chosen: no hand on the cards (it is over the target), the command row stays lit
  fight(); window(0, -1); chooser(0, 0); mem[0x9609] = 1; publish(0x0CC0);
  ck(cards() == 1 && hands() == 0, "4 escolhendo o alvo: sem mão nos cards (a mão está no alvo)");
  ck(litRows() == 1, "4 escolhendo o alvo: a linha escolhida continua acesa");

  // 5. the Tech list opening ($95DB = 1) before its picture is up: the hand on Técnica, not gone
  fight(); window(0, -1); chooser(0, 1); mem[0x95DB] = 1; publish(0x0CC0);
  ck(hands() == 1 && handRow() == 1, "5 lista de técnicas abrindo: mão em Técnica");

  // 6. a stale list picture (src A6E1) while the fight is back on the commands ($95DB = 0): the cards, with the hand
  fight(); window(0, -1); chooser(0, 1); publish(0xA6E1);
  ck(lists() == 0 && cards() == 1 && hands() == 1, "6 faixa da lista atrasada, luta nos comandos: card com a mão");

  // 7. the Tech list up, its hand on the second entry; a few frames without the hand keep it; then it goes
  fight(); chooser(0, 1); mem[0x95DB] = 1;
  cell(3, 0, 0x60, 2); cell(3, 1, 0x61, 2); cell(4, 6, 0xA6, 2);
  publish(0xA6E1);
  ck(lists() == 1 && hands() == 1 && handRow() == 1, "7 lista de técnicas: mão na segunda");
  cell(3, 0, 0xFF, 2); cell(3, 1, 0xFF, 2);
  int held = 1;
  for (int f = 0; f < 8; f++) { publish(0xA6E1); held &= hands() == 1 && handRow() == 1; }
  ck(held, "7 lista de técnicas: 8 quadros sem a mão na faixa seguram a linha");
  publish(0xA6E1);
  ck(hands() == 0, "7 lista de técnicas: depois de 8 quadros a mão sai (a lista mudou de verdade)");

  // 8. nobody chooses, nobody queued: the enemies' names, no hand (as before)
  fight(); publish(0x0CC0);
  ck(cards() == 0 && hands() == 0, "8 ninguém escolhe: sem cards e sem mão");

  // 9. a seat in the queue whose window the picture does not show yet: its card too
  fight(); window(0, 0); chooser(0, 0); mem[0xA6DB] = 2; publish(0x0CC0);
  ck(cards() == 2 && hands() == 1 && handRow() == 0, "9 Lucca na fila sem janela na faixa: card dela também, mão só no de Crono");

  printf("cursor_classico: %d ok, %d falhas\n", g_ok, g_falhas);
  return g_falhas ? 1 : 0;
}
