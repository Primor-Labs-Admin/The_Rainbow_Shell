// ct_ui_b.c -- DEV09 frente B (combate): the battle's windows and letters as TUI1 records (ct_ui_b.h).
// Code written for this project. Presentation only: reads the fight's WRAM and the strip's image, writes nothing back;
// every call returns at once unless TRS_UI_ABALONE is on (CtUiOn).
//
// The strip's image (battle.h CT_BSTRIP_VRAM_SIZE): BG3 text rows 0..8, 32 words each (tile = 0x100 + menu-font code,
// palette (word >> 10) & 7: 2 = the white 29xx, 3 = the grey 2Dxx), rows 1..6 the list the NMI last posted (battle.c
// battleStripNmiUpload): $0CC0 the command level (bsRebuild / bsCmdLayer), $A6E1 the Tech list (bsTechHead), $0E80 the
// item list (bsItemList). The cells read below are the ones those builders write (battle.c, C1/0299-C1/1976).
#include "ct_ui_b.h"
#include "idioma.h"
#include "ct_ui.h"
#include "texto_jogo.h"
#include "battle.h"
#include "menu.h"            // CtMenuTechMembers
#include "romview.h"
#include "ct_te_minimap.h"   // CtTeUiTema: the interface chosen in the host, live
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the strip's image ----
static int cellCode(const uint8_t* v, int row, int col) {
  if (row < 0 || row > 8 || col < 0 || col > 31) return 0;
  return v[row * 0x40 + col * 2];
}
static int cellPal(const uint8_t* v, int row, int col) {
  if (row < 0 || row > 8 || col < 0 || col > 31) return 0;
  return (v[row * 0x40 + col * 2 + 1] >> 2) & 7;
}
static int romByte(long off) {
  long rl = 0; const uint8_t* r = CtBattleRom(&rl);
  return (r && off >= 0 && off < rl) ? CtRomByte(r, rl, off) : -1;
}
#define ROM_CC(a) (0x0C0000L + (long)(a))

// Menu-font codes -> one clean UTF-8 line: letters, digits and punctuation as ct_ui decodes them; icons, frame tiles and
// cleared cells become one space; trimmed. Returns the length.
static int decodeCodes(const uint8_t* c, int n, char* out, int cap) {
  int w = 0;
  for (int i = 0; i < n && w < cap - 8; i++) {
    char u[8]; int k = (c[i] == 0xFF || c[i] == 0xEF) ? 0 : CtUiDecodeMenuCode(c[i], u);
    if (!k) { if (w && out[w - 1] != ' ') out[w++] = ' '; continue; }
    memcpy(out + w, u, (size_t)k); w += k;
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
  int s = 0; while (out[s] == ' ') s++;
  if (s) { memmove(out, out + s, (size_t)(w - s + 1)); w -= s; }
  return w;
}
static int rowText(const uint8_t* v, int row, int c0, int n, char* out, int cap) {
  uint8_t c[32]; if (n > 32) n = 32;
  for (int i = 0; i < n; i++) c[i] = (uint8_t)cellCode(v, row, c0 + i);
  return decodeCodes(c, n, out, cap);
}
// A run of digit cells (the menu font's D4-DD or the battle's small 73-7C; blanks FF / 00 skipped): the number, or -1.
static int rowNumber(const uint8_t* v, int row, int c0, int n) {
  int val = -1;
  for (int i = 0; i < n; i++) {
    int k = cellCode(v, row, c0 + i), d = (k >= 0xD4 && k <= 0xDD) ? k - 0xD4 : (k >= 0x73 && k <= 0x7C) ? k - 0x73 : -1;
    if (d >= 0) val = (val < 0 ? 0 : val * 10) + d;
  }
  return val;
}
// The game's hand (BG3 60 61 over 62 63) anywhere in columns c0..c1 of the entry's two rows.
static int handAt(const uint8_t* v, int rowUp, int c0, int c1) {
  for (int r = rowUp; r <= rowUp + 1; r++)
    for (int c = c0; c <= c1; c++) { int k = cellCode(v, r, c); if (k >= 0x60 && k <= 0x63) return 1; }
  return 0;
}

// ---- the party, from the fight's WRAM ----
static int r16(const uint8_t* m, int a) { return m[a] | (m[a + 1] << 8); }
static int seatName(const uint8_t* m, int seat, char* out, int cap) {
  int x = romByte(ROM_CC(0xF837) + seat);                      // the seat's five codes at $9412 (bsRebuild, C1/0311)
  if (x < 0) x = seat * 10;
  uint8_t c[5];
  for (int i = 0; i < 5; i++) c[i] = m[(0x9412 + x + i) & 0xFFFF];
  return decodeCodes(c, 5, out, cap);
}
static int seatBlock(int seat) {                               // CC/F8ED: the seat's stat block offset (bsSeatHp)
  int lo = romByte(ROM_CC(0xF8ED) + seat * 2), hi = romByte(ROM_CC(0xF8ED) + seat * 2 + 1);
  return (lo < 0 || hi < 0) ? seat * 0x80 : (lo | (hi << 8));
}
static int atbFill(const uint8_t* m, int seat) {              // C1/06F0's fill, 0..32: 0x20 - ((timer << 8) / max >> 3)
  unsigned t = m[0x99DD + seat], mx = m[0x9F22 + seat];
  unsigned q = mx ? ((t << 8) & 0xFFFF) / mx : 0xFFFF;
  int f = 0x20 - (int)((q >> 3) & 0xFF);
  return f < 0 ? 0 : f > 32 ? 32 : f;
}

static const char* sis(const char* key, const char* fallback) { return CtTextoSistema(key, fallback); }

void CtUiBattleFrame(int spaceW, int* x0, int* w) {
  int ww = spaceW >= 380 ? 372 : spaceW - 16;
  if (ww < 200) ww = spaceW - 8;
  if (x0) *x0 = (spaceW - ww) / 2;
  if (w) *w = ww;
}

// ---- the HUD ----
enum { HUD_H = 48, ROW0 = 4, ROWH = 14 };

// The command windows of the command level: seat a's is CC/FA41 (CC/FA6B with Comb) at text column 6a, rows 1..6
// (bsCmdWindow). Matched on the shown image (columns 6a+2..6a+5: the hand's columns are cleared by C1/0872 and a next
// window overlaps column 6a+6). Returns a bit per seat; combo bit per seat in *combo.
static int cmdWindows(const uint8_t* v, int* combo) {
  int mask = 0; *combo = 0;
  for (int a = 0; a < 3; a++)
    for (int t = 0; t < 2; t++) {
      long tb = ROM_CC(t ? 0xFA6B : 0xFA41);
      int ok = 1;
      for (int r = 0; r < 6 && ok; r++)
        for (int c = 2; c <= 5 && ok; c++) {
          int want = romByte(tb + r * 7 + c);
          if (want < 0 || cellCode(v, 1 + r, 6 * a + c) != want) ok = 0;
        }
      if (ok) { mask |= 1 << a; if (t) *combo |= 1 << a; break; }
    }
  return mask;
}

static void partyPanel(const CtUiBattleHud* in, int px, int y, int pw, int techCost) {
  const uint8_t* m = in->mem; const uint8_t* v = in->vram;
  const int wide = pw >= 170;
  CtUiPanel(px, y, pw, HUD_H, CT_UI_P_MENU, in->alpha);
  int lay = m[0x9F20];
  for (int s = 0, k = 0; s < 3; s++) {
    if (!m[0x96F5 + s]) continue;
    int ry = y + ROW0 + ROWH * (k++);
    int blk = seatBlock(s);
    int hp = r16(m, 0x5E30 + blk), hpMax = r16(m, 0x5E32 + blk), mp = r16(m, 0x5E34 + blk), mpMax = r16(m, 0x5E36 + blk);
    // Lit: on the command level the name cells' palette (29 = lit, C1/08E8 -- the seat choosing, or an ally being
    // targeted); in a list the seat whose list it is ($95D5).
    // (Only where the cell still holds the name: a command window over it -- seat 2's covers column 13 -- is white.)
    int nx = romByte(ROM_CC(0xF837) + s), nc = lay == 1 ? 20 : 13;
    int named = in->src == 0x0CC0 && nx >= 0 && cellCode(v, 2 + 2 * s, nc) == m[(0x9412 + nx) & 0xFFFF];
    int lit = named ? (cellPal(v, 2 + 2 * s, nc) == 2) : (m[0x95D5] == s);
    int low = hp == 0 || (hpMax >> 3) >= hp;
    char nm[48]; seatName(m, s, nm, sizeof nm);
    CtUiText(px + (wide ? 8 : 5), ry, 5, CT_UI_S_MENU, hp == 0 ? CT_UI_C_DIM : lit ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL,
             CT_UI_A_LEFT, nm);
    char t[32];
    if (wide) {
      CtUiText(px + 52, ry, 2, CT_UI_S_MENU, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.hp", "HP"));
      snprintf(t, sizeof t, "%d/%d", hp, hpMax);
      CtUiText(px + 64, ry, 6, CT_UI_S_MENU, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
      CtUiGauge(px + 66, ry + 10, 46, 2, hp, hpMax, CT_UI_G_HP);
      CtUiText(px + 116, ry, 2, CT_UI_S_MENU, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.mp", "MP"));
      snprintf(t, sizeof t, "%d", mp);
      CtUiText(px + 126, ry, 2, CT_UI_S_MENU, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
      CtUiGauge(px + 128, ry + 10, 14, 2, mp, mpMax, CT_UI_G_MP);
    } else {
      snprintf(t, sizeof t, "%d", hp);
      CtUiText(px + 44, ry, 4, CT_UI_S_MENU, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
      CtUiGauge(px + 48, ry + 10, 28, 2, hp, hpMax, CT_UI_G_HP);
      snprintf(t, sizeof t, "%d", mp);
      CtUiText(px + 78, ry, 2, CT_UI_S_MENU, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
      CtUiGauge(px + 80, ry + 10, 14, 2, mp, mpMax, CT_UI_G_MP);
    }
    // The Tech list's MP window: each paying seat's cost of the tech under the hand (C1/0DDC, columns 29-30).
    int cost = techCost ? rowNumber(v, 2 + 2 * s, 29, 2) : -1;
    if (cost >= 0) {
      snprintf(t, sizeof t, "\xE2\x88\x92%d", cost);
      CtUiText(px + (wide ? 146 : 96), ry, 3, CT_UI_S_MENU, CT_UI_C_LOW, CT_UI_A_LEFT, t);
    } else if (lay) {                                          // layouts 1 / 2 have the gauge (C1/0492), 0 has none
      int f = atbFill(m, s);
      CtUiGauge(px + pw - (wide ? 30 : 24), ry + 3, wide ? 24 : 20, 3, f, 32, CT_UI_G_ATB);
    }
  }
}

// The classic cards. Which seats have a card, who chooses and on which row come from the fight's own state, not only from
// the strip's picture, so the hand never vanishes while someone is choosing (the producer's report of 13/12: "the cursor
// was nowhere, but someone was choosing: confirming made the character act"). The picture still gives the words and,
// when the chooser's window is recognised with the hand on it, the hand's row (the cartridge's moment); else the row
// is the seat's command cursor $95DC+seat, or `row` (1 / 2: the Tech / item list opening, $95DB before its picture).
// While the target is chosen ($9609) the row stays lit without the hand: the hand is over the target.
static void commandPanels(const CtUiBattleHud* in, int x, int y, int w, int mask, int known, int combo, int chooser,
                          int target, int row) {
  const uint8_t* v = in->vram; const uint8_t* m = in->mem;
  int n = (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1);
  int cw = (w + 4) / n - 4; if (cw > 72) cw = 72;
  static const char* key[3] = { "batalha.comando.ataque", "batalha.comando.tecnica", "batalha.comando.item" };
  for (int a = 0, i = 0; a < 3; a++) {
    if (!(mask >> a & 1)) continue;
    const int seen = known >> a & 1;                           // the seat's window is on the strip's picture
    int sel = -1;
    if (seen && !(a == chooser && target))
      for (int r = 0; r < 3; r++) if (handAt(v, 1 + 2 * r, 6 * a, 6 * a + 1)) sel = r;
    if (a == chooser && sel < 0) sel = row >= 0 ? row : m[0x95DC + a] <= 2 ? m[0x95DC + a] : 0;
    const int hand = sel >= 0 && !(a == chooser && target);
    int wx = x + i++ * (cw + 4);
    CtUiPanel(wx, y, cw, HUD_H, CT_UI_P_COMMAND, in->alpha);
    for (int r = 0; r < 3; r++) {
      char g[32] = "";
      if (seen) rowText(v, 2 + 2 * r, 6 * a + 2, 5, g, sizeof g);    // the cartridge's word, as the fallback
      const char* word = (r == 1 && seen && (combo >> a & 1)) ? sis("batalha.comando.combo", g[0] ? g : "Comb")
                                                      : sis(key[r], g[0] ? g : (r == 0 ? "Att." : r == 1 ? "Tech" : "Item"));
      int ry = y + ROW0 + ROWH * r;
      if (r == sel && hand) CtUiCursor(wx + 3, ry, CT_UI_K_HAND);
      CtUiText(wx + 13, ry, (cw - 15) / 8, CT_UI_S_MENU, r == sel ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, word);
    }
  }
}

static void enemyPanel(const CtUiBattleHud* in, int x, int y, int w) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_MENU, in->alpha);
  for (int k = 0; k < 3; k++) {                                // C1/04DC: names packed from row 2, columns 1..11
    char t[64];
    if (rowText(v, 2 + 2 * k, 1, 11, t, sizeof t)) {
      CtUiPreferir(CT_TXT_INIMIGO);                            // "Slash" here is the enemy, not Crono's tech
      CtUiText(x + 10, y + ROW0 + ROWH * k, (w - 14) / 8, CT_UI_S_MENU, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
      CtUiPreferir(-1);
    }
  }
}

static int listHand(int seat, int level, int found);
static int listHandRow(const uint8_t* v, int seat, int level) {
  int found = -1;
  for (int k = 0; k < 3; k++) if (handAt(v, 1 + 2 * k, 0, 2)) found = k;
  return listHand(seat, level, found);
}

static void techPanel(const CtUiBattleHud* in, int x, int y, int w, int seat) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_SELECT, in->alpha);
  const int handRow = listHandRow(v, seat, 1);
  for (int k = 0; k < 3; k++) {                                // three entries, two rows each (C1/0B0B)
    int up = 1 + 2 * k, lo = up + 1, ry = y + ROW0 + ROWH * k;
    int hand = k == handRow;
    if (hand) CtUiCursor(x + 3, ry, CT_UI_K_HAND);
    // A header (C1/0B3A: CC/FB4B's 18 codes from column 3 of the lower row, "[Double ...]" / "[Triple ...]").
    int hdr = -1;
    for (int t = 0; t < 2 && hdr < 0; t++) {
      int ok = 1;
      for (int i = 0; i < 0x12 && ok; i++) { int want = romByte(ROM_CC(0xFB4B) + t * 0x12 + i); if (want < 0 || cellCode(v, lo, 3 + i) != want) ok = 0; }
      if (ok) hdr = t;
    }
    char g[64];
    if (hdr >= 0) {
      rowText(v, lo, 3, 0x12, g, sizeof g);
      CtUiText(x + 12, ry, (w - 16) / 8, CT_UI_S_MENU, CT_UI_C_TITLE, CT_UI_A_LEFT,
               hdr ? sis("batalha.tecnicas.triplas", g) : sis("batalha.tecnicas.duplas", g));
      continue;
    }
    if (!rowText(v, lo, 6, 11, g, sizeof g)) continue;        // an empty entry
    int grey = 0;                                              // C1/0EE1: the unusable tech's cells grey (2D)
    for (int c = 6; c < 17; c++) { int k2 = cellCode(v, lo, c); if (k2 && k2 != 0xFF) { grey = cellPal(v, lo, c) == 3; break; } }
    CtUiPreferir(CT_TXT_TECNICA);
    CtUiText(x + 12, ry, (w - 16) / 8, CT_UI_S_MENU, grey ? CT_UI_C_DIM : hand ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL,
             CT_UI_A_LEFT, g);
    CtUiPreferir(-1);
  }
}

static void itemPanel(const CtUiBattleHud* in, int x, int y, int w, int seat) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_SELECT, in->alpha);
  const int roomy = w >= 150;
  const int handRow = listHandRow(v, seat, 2);
  for (int k = 0; k < 3; k++) {                                // C1/09B0: name 3..12, ':' 14, count 15-16, "Item" 22-25
    int up = 1 + 2 * k, lo = up + 1, ry = y + ROW0 + ROWH * k;
    int hand = k == handRow;
    if (hand) CtUiCursor(x + 3, ry, CT_UI_K_HAND);
    char g[64];
    if (!rowText(v, lo, 3, 10, g, sizeof g)) continue;
    int grey = cellPal(v, lo, 14) == 3;                         // attribute 2D: not usable by the chooser
    int col = grey ? CT_UI_C_DIM : hand ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL;
    int right = x + w - (roomy ? 40 : 8);
    CtUiText(x + 12, ry, (right - 28 - x - 12) / 8, CT_UI_S_MENU, col, CT_UI_A_LEFT, g);
    int cnt = rowNumber(v, lo, 15, 2);
    if (cnt >= 0) { char t[16]; snprintf(t, sizeof t, "%d", cnt); CtUiText(right - 24, ry, 3, CT_UI_S_MENU, col, CT_UI_A_RIGHT, t); }
    if (roomy && cellCode(v, lo, 22) != 0 && cellCode(v, lo, 22) != 0xFF)
      CtUiText(x + w - 36, ry, 4, CT_UI_S_MENU, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.item.tipo", "Item"));
  }
  // The scroll arrows (C1/18B0: glyph 7F at row 2 / row 6, column 30).
  if (cellCode(v, 2, 30) == 0x7F) CtUiCursor(x + w - 10, y + 2, CT_UI_K_ARROW);
  if (cellCode(v, 6, 30) == 0x7F) CtUiCursor(x + w - 10, y + HUD_H - 10, CT_UI_K_ARROW);
}

// ---- the compact menu (CtUiBattleCompact; docs/MENU_BATALHA_COMPACTO.md) ----
// The producer's choice of 2026-12-13 ("Lista ao lado", the mock-up A): no strip; the party as three small cards in the
// top-right corner (name, HP, MP, thin gauges, READY), and the list the seat is choosing from -- the three commands, the
// Tech list or the item list -- as a short list of thin rows right beside that seat's sprite (on its left when there is
// room, else on its right), under a tag with its name and over a one-line hint. Same inputs, rows, hand and lists as the
// strip: only the place and the look change.
int CtUiBattleCompact(void) {
  static int v = -1;
  if (v < 0) { const char* e = getenv("TRS_UI_BATALHA"); v = (e && !strcmp(e, "compacto")) ? 1 : 0; }
  return v;
}

// The Rebirth theme's arrangement of the compact menu (docs/REBIRTH_COMBATE.md): the party stacked in the bottom-right
// corner, the list in the bottom-left one, both against the strip's edge of the screen (the top when the strip is there).
// Same rows, words and hand as the compact menu. Asked anew every call: the theme may change during the fight.
int CtUiBattleRebirth(void) { return CtUiBattleCompact() && CtTeUiTema() == 'R'; }
static int g_rebParty;                                       // the Tech / Item list is open: the party gets its panel too
// The Time Egg's and the Abalone's arrangements (docs/INTERFACES_ABALONE_TIME_EGG.md): the same rows, words, hand and sources
// as the compact menu in other places. Time Egg: the party in a dock of three cards along the strip's edge, and the
// list comes out of the chooser's card. Abalone: the list in the lower left corner, the party three plain lines at the right.
static int fixedTheme(void) { const int t = CtUiBattleCompact() && CtUiOn() ? CtTeUiTema() : 0; return t == 'A' || t == 'E' ? t : 0; }
int CtUiBattleFixo(void) { return fixedTheme() != 0; }
int CtUiBattleOver(void) { return fixedTheme() == 'A'; }
static int g_fix, g_fixTop;                             // this publish: the theme, and 1 = the groups stand at the top
enum { EG_H = 32, EG_GAP = 6, EG_EDGE = 4, AB_ROW = 14, AB_EDGE = 10, AB_LIST = 90,
       AB_Y = 108, AB_OVER = 14, AB_ROWS = 5, AB_CARD_W = 138, AB_CARD_H = 35, AB_CARD_GAP = 3, AB_CARD_TOP = 6 };   // (Abalone, 29/12: cards at the top right; the list opens over the commands)
static int eggWidth(int spaceW) { const int w = (spaceW - 12 - 2 * EG_GAP) / 3; return w > 112 ? 112 : w; }
static int eggLeft(int spaceW, int s) { const int w = eggWidth(spaceW); return (spaceW - 3 * w - 2 * EG_GAP) / 2 + s * (w + EG_GAP); }
static int g_reb, g_rebTop;                             // this publish: on, and the first line of both groups
enum { RB_W = 104, RB_H = 19, RB_GAP = 1, RB_EDGE = 8, RB_OUT = 8, RB_RIM = 4, RB_LIST = 100, RB_Y = 148, RB_HEAD = 11, RB_FACE_UP = 5,
       RB_SWITCH_H = 14, RB_SWITCH_TOP = 12 };               // the strip over the list, and how far it pushes the list at the top

enum { CK_W = 80, CK_H = 22, CK_GAP = 2, CK_TOP = 4, CK_EDGE = 4 };   // the party cards
enum { CL_ROW = 12, CL_GAP = 0, CL_HEAD = 10, CL_PAD = 3, CL_HINT = 10 };   // the list beside the seat (one panel)
enum { CL_ALPHA = 224 };   // the list's least opacity: the Abalone menus' near-solid panel, even with see-through windows
enum { CT_S_SMALL = 4, CT_S_NAME = 5, CT_S_ROW = 6, CT_S_HP = 7 };   // text sizes (the menu grid's 8 is the strip's)
// The Abalone's own, larger (the producer's ask of 29/12: the letters fill their rows).
#define ROW_H (g_fix == 'A' ? 16 : (int)CL_ROW)
#define HEAD_H (g_fix == 'A' ? 13 : (int)CL_HEAD)
#define HINT_H (g_fix == 'A' ? 14 : (int)CL_HINT)
#define ROW_S (g_fix == 'A' ? 12 : (int)CT_S_ROW)
#define ROW_DY (g_fix == 'A' ? 2 : 3)
#define HAND_DY (g_fix == 'A' ? 4 : 2)

int CtUiBattleCardsBottom(int spaceW, int* x) {        // the cards' left edge and the line under them (3 seats)
  if (fixedTheme() == 'A') { if (x) *x = spaceW - AB_CARD_TOP - AB_CARD_W; return AB_CARD_TOP + 3 * (AB_CARD_H + AB_CARD_GAP); }
  if (CtUiBattleRebirth() || CtUiBattleFixo()) { if (x) *x = spaceW; return 0; }   // (none at the top)
  if (x) *x = spaceW - CK_EDGE - CK_W;
  return CK_TOP + 3 * (CK_H + CK_GAP);
}

static void rebirthCards(const CtUiBattleHud* in, int chooser, int readyMask, int techCost) {
  const uint8_t* m = in->mem; const uint8_t* v = in->vram;
  const int lay = m[0x9F20];
  int x0 = in->spaceW - RB_EDGE - RB_W;
  int y = g_rebTop;
  if (g_rebParty) {                                          // a panel like the list's: the heading, and the cards on it
    int n = 0; for (int s = 0; s < 3; s++) n += m[0x96F5 + s] != 0;
    const int top = y == RB_Y ? y - RB_HEAD : y - RB_FACE_UP;   // (the cards stay put at the bottom, and move down at the top)
    y = top + RB_HEAD;
    x0 += RB_OUT - RB_RIM;                                   // (narrower than a card: the rim on the right is the list's on its left)
    CtUiPanel(x0, top, RB_W - RB_OUT + RB_RIM, RB_HEAD + n * (RB_H + RB_GAP) - RB_GAP, CT_UI_P_MEMBERS, 255);
    CtUiText(x0 + RB_W - RB_OUT + RB_RIM - 5 - 48, top + 2, 6, CT_S_NAME, CT_UI_C_TITLE, CT_UI_A_RIGHT,
             sis("batalha.membros", CtIdioma() == CT_IDIOMA_PT ? "Membros" : "Members"));
  } else
    CtUiPanel(x0, y - 4, RB_W, 2, CT_UI_P_BANNER, 255);      // the line over the party; it also marks the leaning group
  for (int s = 0; s < 3; s++) {
    if (!m[0x96F5 + s]) continue;
    int blk = seatBlock(s);
    int hp = r16(m, 0x5E30 + blk), hpMax = r16(m, 0x5E32 + blk), mp = r16(m, 0x5E34 + blk), mpMax = r16(m, 0x5E36 + blk);
    int active = s == chooser, low = hp == 0 || (hpMax >> 3) >= hp, fill = atbFill(m, s), x = active || g_rebParty ? x0 - RB_OUT : x0;
    char nm[48], t[32]; seatName(m, s, nm, sizeof nm);
    CtUiPanel(x, y, RB_W, RB_H, active ? CT_UI_P_COMMAND : CT_UI_P_MENU, 255);
    CtUiText(x + 5, y + 3, 4, CT_S_ROW, hp == 0 ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_LEFT, nm);
    CtUiText(x + 34, y + 5, 1, CT_S_SMALL, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.hp", "HP"));
    snprintf(t, sizeof t, "%d", hp);                                     // junto do rótulo, campo de 3 dígitos (máx 999)
    CtUiText(x + 46, y + 2, 3, CT_UI_S_MENU, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
    CtUiText(x + 73, y + 5, 1, CT_S_SMALL, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.mp", "MP"));
    snprintf(t, sizeof t, "%d", mp);
    CtUiText(x + 85, y + 2, 2, CT_S_HP, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
    CtUiGauge(x + 5, y + 11, 61, 2, hp, hpMax, CT_UI_G_HP);               // 2: barra mais grossa (o rastro do dano é do host, tema Rebirth)
    CtUiGauge(x + 73, y + 11, 26, 2, mp, mpMax, CT_UI_G_MP);
    if (lay) CtUiGauge(x + 5, y + 14, 61, 3, fill, 32, CT_UI_G_ATB);   // layouts 1 / 2 show the gauge (C1/0492)
    int cost = techCost ? rowNumber(v, 2 + 2 * s, 29, 2) : -1;          // the Tech list's MP window (C1/0DDC)
    if (cost >= 0) {
      snprintf(t, sizeof t, "\xE2\x88\x92%d %s", cost, sis("batalha.mp", "MP"));
      CtUiText(x + 73, y + 14, 3, CT_S_SMALL, CT_UI_C_LOW, CT_UI_A_LEFT, t);
    } else if (hp > 0 && ((readyMask >> s & 1) || (lay && fill >= 32)))
      CtUiText(x + 73, y + 14, 3, CT_S_SMALL, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, sis("batalha.pronto", "READY"));
    y += RB_H + RB_GAP;
  }
}
// The Abalone's party (the producer's ask of 29/12/2026): HP over MP, one card per member, stacked in the top right corner.
static void abaloneCards(const CtUiBattleHud* in, int chooser, int readyMask, int techCost) {
  const uint8_t* m = in->mem; const int lay = m[0x9F20], x = in->spaceW - AB_CARD_TOP - AB_CARD_W, R = x + AB_CARD_W - 6, L = x + 60;
  int y = AB_CARD_TOP;
  for (int s = 0; s < 3; s++) {
    if (!m[0x96F5 + s]) continue;
    const int blk = seatBlock(s), hp = r16(m, 0x5E30 + blk), hpMax = r16(m, 0x5E32 + blk), mp = r16(m, 0x5E34 + blk), mpMax = r16(m, 0x5E36 + blk);
    const int on = s == chooser, low = hp == 0 || (hpMax >> 3) >= hp, fill = atbFill(m, s);
    const int ready = hp > 0 && ((readyMask >> s & 1) || (lay && fill >= 32)), cost = techCost ? rowNumber(in->vram, 2 + 2 * s, 29, 2) : -1;
    char nm[48], t[32]; seatName(m, s, nm, sizeof nm);
    CtUiPanel(x, y, AB_CARD_W, AB_CARD_H, on ? CT_UI_P_COMMAND : CT_UI_P_MENU, on ? 255 : in->alpha / 2);
    CtUiText(x + 6, y + 4, 6, 10, hp == 0 ? CT_UI_C_DIM : on ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, nm);
    if (lay) CtUiGauge(x + 6, y + 18, 46, 3, fill, 32, CT_UI_G_ATB);
    if (cost >= 0) { snprintf(t, sizeof t, "\xE2\x88\x92%d %s", cost, sis("batalha.mp", "MP")); CtUiText(x + 6, y + 24, 6, 8, CT_UI_C_LOW, CT_UI_A_LEFT, t); }
    else if (ready) CtUiText(x + 6, y + 24, 6, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, sis("batalha.pronto", "READY"));
    CtUiText(L, y + 5, 2, 8, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.hp", "HP"));
    snprintf(t, sizeof t, "%d", hp); CtUiText(R - 40, y + 3, 5, 11, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    CtUiGauge(L, y + 15, R - L, 2, hp, hpMax, CT_UI_G_HP);
    CtUiText(L, y + 20, 2, 8, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.mp", "MP"));
    snprintf(t, sizeof t, "%d", mp); CtUiText(R - 40, y + 18, 5, 11, CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
    CtUiGauge(L, y + 30, R - L, 2, mp, mpMax, CT_UI_G_MP);
    y += AB_CARD_H + AB_CARD_GAP;
  }
}
static void fixedCards(const CtUiBattleHud* in, int chooser, int readyMask, int techCost) {
  if (g_fix == 'A') { abaloneCards(in, chooser, readyMask, techCost); return; }
  const uint8_t* m = in->mem; const int egg = g_fix == 'E', lay = m[0x9F20], nar = in->spaceW < 340;
  const int w = egg ? eggWidth(in->spaceW) : nar ? 118 : 164, y0 = g_fixTop ? (egg ? EG_EDGE : AB_EDGE) : egg ? 224 - EG_EDGE - EG_H : 224 - AB_EDGE - 3 * AB_ROW;
  int row = 3 - !!m[0x96F5] - !!m[0x96F6] - !!m[0x96F7];                  // (a smaller party stands on the last lines)
  if (!egg && row < 3) CtUiPanel(in->spaceW - AB_EDGE - w - 4, y0 + row * AB_ROW - 3, w + 10, (3 - row) * AB_ROW + 4, CT_UI_P_COMMAND, in->alpha);
  for (int s = 0; s < 3; s++) {
    if (!m[0x96F5 + s]) continue;
    const int blk = seatBlock(s), hp = r16(m, 0x5E30 + blk), hpMax = r16(m, 0x5E32 + blk), mp = r16(m, 0x5E34 + blk), mpMax = r16(m, 0x5E36 + blk);
    const int on = s == chooser, low = hp == 0 || (hpMax >> 3) >= hp, fill = atbFill(m, s), id = m[0x2980 + s] & 7;
    const int ready = hp > 0 && ((readyMask >> s & 1) || (lay && fill >= 32)), cost = techCost ? rowNumber(in->vram, 2 + 2 * s, 29, 2) : -1;
    const int ink = hp == 0 ? CT_UI_C_DIM : on ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL;
    char nm[48], t[32], c[32]; seatName(m, s, nm, sizeof nm);
    snprintf(c, sizeof c, "\xE2\x88\x92%d %s", cost, sis("batalha.mp", "MP"));
    if (egg) {
      const int x = eggLeft(in->spaceW, s), face = CtUiRosto(id) ? 26 : 0, tx = x + 5 + (face ? face + 3 : 0), tw = x + w - 6 - tx;
      CtUiPanel(x, y0, w, EG_H, on ? CT_UI_P_FRAME : CT_UI_P_COMMAND, on ? 255 : in->alpha);
      if (face) CtUiIcon(x + 4, y0 + 3, 0xE000 | face << 4 | id);
      CtUiText(tx, y0 + 4, tw / 8, CT_S_ROW, ink, CT_UI_A_LEFT, nm);
      if (cost >= 0 && tw > 60) CtUiText(tx + tw - 32, y0 + 5, 4, CT_S_SMALL, CT_UI_C_LOW, CT_UI_A_RIGHT, c);
      else if (ready && tw > 60) CtUiText(tx + tw - 40, y0 + 5, 5, CT_S_SMALL, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, sis("batalha.pronto", "READY"));
      snprintf(t, sizeof t, "%d", hp); CtUiText(tx, y0 + 12, 3, CT_S_HP, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
      snprintf(t, sizeof t, "%d", mp); CtUiText(tx + tw - 16, y0 + 12, 2, CT_S_HP, CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
      CtUiGauge(tx, y0 + 21, tw * 3 / 5 - 2, 1, hp, hpMax, CT_UI_G_HP); CtUiGauge(tx + tw * 3 / 5 + 2, y0 + 21, tw - tw * 3 / 5 - 2, 1, mp, mpMax, CT_UI_G_MP);
      if (lay) CtUiGauge(tx, y0 + 25, tw, 2, fill, 32, CT_UI_G_ATB);
    } else {
      const int x = in->spaceW - AB_EDGE - w, y = y0 + row++ * AB_ROW;
      if (on) CtUiPanel(x - 4, y - 1, w + 6, AB_ROW - 1, CT_UI_P_SELECT, 255);
      CtUiText(x + 2, y + 3, 5, CT_S_HP, ink, CT_UI_A_LEFT, nm);
      snprintf(t, sizeof t, "%d", hp); CtUiText(x + 42, y + 2, 3, CT_UI_S_MENU, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
      CtUiGauge(x + 42, y + 11, 24, 1, hp, hpMax, CT_UI_G_HP);
      snprintf(t, sizeof t, "%d", mp); CtUiText(x + 74, y + 3, 2, CT_S_HP, CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
      CtUiGauge(x + 74, y + 11, 16, 1, mp, mpMax, CT_UI_G_MP);
      if (cost >= 0) CtUiText(x + w - (nar ? 24 : 40), y + 4, nar ? 3 : 5, CT_S_NAME, CT_UI_C_LOW, CT_UI_A_RIGHT, c);
      else if (lay) CtUiGauge(x + 98, y + 6, w - 98, 2, fill, 32, CT_UI_G_ATB);
      else if (ready) CtUiText(x + w - (nar ? 24 : 40), y + 4, nar ? 3 : 5, CT_S_SMALL, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, sis("batalha.pronto", "READY"));
    }
  }
}
static int compactCards(const CtUiBattleHud* in, int chooser, int readyMask, int techCost) {
  if (g_fix) { fixedCards(in, chooser, readyMask, techCost); return 0; }
  if (g_reb) { rebirthCards(in, chooser, readyMask, techCost); return 0; }
  const uint8_t* m = in->mem; const uint8_t* v = in->vram;
  int x = in->spaceW - CK_EDGE - CK_W, y = CK_TOP, lay = m[0x9F20];
  for (int s = 0; s < 3; s++) {
    if (!m[0x96F5 + s]) continue;
    int blk = seatBlock(s);
    int hp = r16(m, 0x5E30 + blk), hpMax = r16(m, 0x5E32 + blk), mp = r16(m, 0x5E34 + blk), mpMax = r16(m, 0x5E36 + blk);
    int active = s == chooser, low = hp == 0 || (hpMax >> 3) >= hp, fill = atbFill(m, s);
    CtUiPanel(x, y, CK_W, CK_H, active ? CT_UI_P_COMMAND : CT_UI_P_MENU, active ? in->alpha : in->alpha / 2);   // (a veil)
    char nm[48], t[32]; seatName(m, s, nm, sizeof nm);
    CtUiText(x + 5, y + 2, 5, CT_S_NAME, hp == 0 ? CT_UI_C_DIM : active ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, nm);
    int cost = techCost ? rowNumber(v, 2 + 2 * s, 29, 2) : -1;   // the Tech list's MP window (C1/0DDC, columns 29-30)
    if (cost >= 0) {
      snprintf(t, sizeof t, "\xE2\x88\x92%d %s", cost, sis("batalha.mp", "MP"));
      CtUiText(x + CK_W - 45, y + 3, 5, CT_S_SMALL, CT_UI_C_LOW, CT_UI_A_RIGHT, t);
    } else if (hp > 0 && ((readyMask >> s & 1) || (lay && fill >= 32)))
      CtUiText(x + CK_W - 45, y + 3, 5, CT_S_SMALL, CT_UI_C_TITLE, CT_UI_A_RIGHT, sis("batalha.pronto", "READY"));
    CtUiText(x + 5, y + 11, 2, CT_S_SMALL, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.hp", "HP"));
    snprintf(t, sizeof t, "%d", hp);
    CtUiText(x + 12, y + 9, 4, CT_S_HP, low ? CT_UI_C_WARN : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    CtUiText(x + 49, y + 11, 2, CT_S_SMALL, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.mp", "MP"));
    snprintf(t, sizeof t, "%d", mp);
    CtUiText(x + CK_W - 29, y + 10, 3, CT_S_ROW, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    CtUiGauge(x + 5, y + 18, 39, 1, hp, hpMax, CT_UI_G_HP);
    CtUiGauge(x + 49, y + 18, CK_W - 54, 1, mp, mpMax, CT_UI_G_MP);
    if (lay) CtUiGauge(x + 5, y + 20, CK_W - 10, 1, fill, 32, CT_UI_G_ATB);   // layouts 1 / 2 show the gauge (C1/0492)
    y += CK_H + CK_GAP;
  }
  return y;
}

// Where the list of w x h (the tag and the rows) goes for the seat: beside its sprite (the bracket's span: foot-36..
// foot+4, foot-12..foot+12) on the side that covers the least of the fight -- the others' sprites (the allies at
// $1D0C/$1D23 + 0..2, the enemies at + 3..10; present when $96F5 is set and $9FF7 bit 7 clear), never the seat's own
// sprite nor the party cards. The hint (hw wide, 0 = none) hangs under the list, away from the seat, and counts less.
// The sides in order of preference: 0 left (as the mock-up), 1 right, 2 below, 3 above. Returns the side.
static int boxOverlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
  int w = (ax + aw < bx + bw ? ax + aw : bx + bw) - (ax > bx ? ax : bx);
  int h = (ay + ah < by + bh ? ay + ah : by + bh) - (ay > by ? ay : by);
  return w > 0 && h > 0 ? w * h : 0;
}
static int coverScore(const CtUiBattleHud* in, int seat, int x, int y, int w, int h, int weight) {
  const uint8_t* m = in->mem;
  int fx = in->footX[seat], fy = in->footY[seat], score = 8 * boxOverlap(x, y, w, h, fx - 12, fy - 36, 24, 40);
  for (int o = 0; o < 11; o++) {
    if (o == seat || !m[0x96F5 + o] || (m[0x9FF7 + o] & 0x80)) continue;
    score += weight * boxOverlap(x, y, w, h, in->footX[o] - 14, in->footY[o] - 32, 28, 36);
  }
  int cx, cb = CtUiBattleCardsBottom(in->spaceW, &cx);
  return score + 4 * boxOverlap(x, y, w, h, cx, 0, in->spaceW - cx, cb);
}
static void hintPlace(const CtUiBattleHud* in, int side, int x, int y, int w, int h, int hw, int* hx, int* hy) {
  *hx = side == 0 ? x + w - hw : side == 1 || g_fix == 'A' ? x : x + (w - hw) / 2;
  *hy = y + h + 2;
  if (*hy + HINT_H > 222) *hy = y - HINT_H - 2;
  if (*hx + hw > in->spaceW - 4) *hx = in->spaceW - 4 - hw;
  if (*hx < 4) *hx = 4;
}
// The Tech list keeps off the window with the tech's description, which opens at the screen's side opposite to the strip's
// (field.c battleResultsRender): at the foot when the strip is at the top, else at the top (the producer's report of
// 26/12: the list lay over the words). The other lists have no such window; the name shown
// while the target is chosen does.
enum { CL_TOP = 4, CL_FOOT = 220, CL_TOP_TECH = 36, CL_FOOT_TECH = 180 };
static int g_clTop = CL_TOP, g_clFoot = CL_FOOT;
static void clOffDescription(const CtUiBattleHud* in, int on) {
  g_clTop = on && in->y0 >= 100 ? CL_TOP_TECH : CL_TOP; g_clFoot = on && in->y0 < 100 ? CL_FOOT_TECH : CL_FOOT;
}
static int compactPlace(const CtUiBattleHud* in, int seat, int w, int h, int hw, int* ox, int* oy) {
  if (g_fix) {                                               // a place of its own, not beside the seat
    const int hh = hw ? CL_HINT + 2 : 0;
    if (g_fix == 'A') { *ox = AB_EDGE; *oy = AB_Y; return 2; }
    *ox = eggLeft(in->spaceW, seat) + (w > eggWidth(in->spaceW) && seat ? (eggWidth(in->spaceW) - w) / (seat == 1 ? 2 : 1) : 0);
    *oy = g_fixTop ? EG_EDGE + EG_H + 3 : 224 - EG_EDGE - EG_H - 3 - h - hh; return 2;
  }
  int fx = in->footX[seat], fy = in->footY[seat];
  int cx, cb = CtUiBattleCardsBottom(in->spaceW, &cx);
  const int want[4][2] = { { fx - 14 - 8 - w, fy - 16 - h / 2 }, { fx + 14 + 4, fy - 16 - h / 2 },
                           { fx - w / 2, fy + 8 }, { fx - w / 2, fy - 36 - 6 - h - (hw ? 2 + CL_HINT : 0) } };
  int best = -1, bestScore = 0;
  for (int k = 0; k < 4; k++) {
    int x = want[k][0], y = want[k][1];
    if (x + w > in->spaceW - 4) x = in->spaceW - 4 - w;
    if (x < 4) x = 4;
    if (y + h > g_clFoot) y = g_clFoot - h;
    if (y < g_clTop) y = g_clTop;
    // (beside the seat, sliding clear of the description is no fault of that side: the list stays beside it)
    const int wy = k < 2 && (g_clTop != CL_TOP || g_clFoot != CL_FOOT) ? y : want[k][1];
    if (x + w > cx - 2 && y < cb + 2) y = cb + 4;
    int score = coverScore(in, seat, x, y, w, h, 2) + 4 * (abs(x - want[k][0]) + abs(y - wy));
    if (hw) { int hx, hy; hintPlace(in, k, x, y, w, h, hw, &hx, &hy); score += coverScore(in, seat, hx, hy, hw, CL_HINT, 1); }
    if (best < 0 || score < bestScore) { best = k; bestScore = score; *ox = x; *oy = y; }
  }
  return best;
}

// The list in the look of the Abalone's own menus (the producer's ask of 13/12: "em estilo de menu Abalone"): one
// near-solid panel (menu.gd _painel), the seat's name on top as the launcher's small spaced capitals ("MENU
// PRINCIPAL"), the rows inside without boxes of their own, the hint under it. Returns the first row's line; *x the
// list's left edge, *side where it went (compactPlace).
// The Rebirth submenus (Tech, Item): one tall panel holding the list's name, the chooser's MP and the rows; an entry
// gets its dark row only when there is one, and the row taken sticks out to the right.
static int g_rebSub;                                         // this list: 0 the commands / the target, 1 Tech, 2 Item
static void rebirthRow(int x, int w, int ry) { if (g_rebSub && g_reb) CtUiPanel(x + 4, ry, w - 2, CL_ROW - 1, CT_UI_P_MENU, 255); }
// The chooser, when the host has a face for it, or -1.
enum { RB_FACE_W = 28 };                                     // the face on the name's band, and how much taller it makes it
static int rebirthFace(const CtUiBattleHud* in, int seat) {
  const int id = in->mem[0x2980 + seat] & 7;
  return CtUiRosto(id) ? id : -1;
}
// The face at the right end of a band that starts at y and is h tall.
static void rebirthFaceAt(int face, int right, int y, int h) {
  if (face >= 0) CtUiIcon(right - RB_FACE_W, y, 0xE000 | h << 4 | face);   // E000 | height << 4 | charId
}
// The strip over the list: the other two on the sides Left / Right goes to, the chooser's name between them. On an icon
// the host draws (D000 | left charId | right charId << 3, 7 = none | 40 / 80 the left / right one is ready | the
// chooser's place among the party << 8 | how many they are << 10).
static int g_rebSwitch;                                      // this publish has it
static int rebirthHasSwitch(const CtUiBattleHud* in, int seat) {
  if (!g_reb || rebirthFace(in, seat) < 0) return 0;
  for (int d = 1; d < 3; d++) { int o = (seat + d) % 3; if (in->mem[0x96F5 + o] && rebirthFace(in, o) >= 0) return 1; }
  return 0;
}
static void rebirthSwitch(const CtUiBattleHud* in, int seat, int x, int w, int y) {
  const uint8_t* m = in->mem;
  const int left = (seat + 2) % 3, right = (seat + 1) % 3;
  int code = 0xD000, place = 0, n = 0;
  code |= m[0x96F5 + left] && rebirthFace(in, left) >= 0 ? rebirthFace(in, left) : 7;
  code |= (m[0x96F5 + right] && rebirthFace(in, right) >= 0 ? rebirthFace(in, right) : 7) << 3;
  if (m[0xA6D9 + left] != 0xFF) code |= 0x40;
  if (m[0xA6D9 + right] != 0xFF) code |= 0x80;
  for (int s = 0; s < 3; s++) if (m[0x96F5 + s]) { if (s < seat) place++; n++; }
  char nm[48]; seatName(m, seat, nm, sizeof nm);
  CtUiTroca(x, y, w, code | place << 8 | n << 10);
  CtUiText(x + w / 2 - 20, y + 2, 5, CT_S_ROW, CT_UI_C_NORMAL, CT_UI_A_CENTER, nm);
}
static int rebirthSubFrame(const CtUiBattleHud* in, int seat, int w, int rows) {
  const int x = RB_EDGE, blk = seatBlock(seat);
  const int y = g_rebTop - (g_rebTop == RB_Y ? (rows - 3) * CL_ROW + 12 : 0);   // at the bottom it grows upwards, over its note
  const int face = rebirthFace(in, seat), up = face >= 0 ? RB_FACE_UP : 0;
  CtUiPanel(x, y - up, w, up + CL_HEAD + rows * CL_ROW + 4, CT_UI_P_BANNER, 255);
  rebirthFaceAt(face, x + w, y - up, up + CL_HEAD - 1);
  CtUiText(x + 5, y + 2 - up / 2, 5, CT_S_NAME, CT_UI_C_TITLE, CT_UI_A_LEFT,
           g_rebSub == 1 ? sis("batalha.comando.tecnica", "Tech") : sis("batalha.comando.item", "Item"));
  if (g_rebSub == 1) {
    char t[48];
    snprintf(t, sizeof t, "%s %d / %d", sis("batalha.mp", "MP"), r16(in->mem, 0x5E34 + blk), r16(in->mem, 0x5E36 + blk));
    CtUiText(x + w - 5 - 48 - (face >= 0 ? RB_FACE_W - 2 : 0), y + 2 - up / 2, 6, CT_S_NAME, CT_UI_C_TITLE, CT_UI_A_RIGHT, t);
  }
  return y + CL_HEAD;
}
static int g_head = CL_HEAD;                            // the open list's own first line
static int compactFrame(const CtUiBattleHud* in, int seat, int w, int rows, const char* hint, int* ox, int* side) {
  if (g_fix == 'A' && g_rebSub) {                            // over the commands, a little to the side: they stay in sight behind it
    const int oy = AB_Y + HEAD_H + ROW_H - 1;
    CtUiPanel(AB_EDGE + AB_OVER, oy, w, 3 + rows * ROW_H + 3, CT_UI_P_MENU, 255);
    g_head = 3; *ox = AB_EDGE + AB_OVER; *side = 2; return oy + 3;
  }
  if (g_reb && g_rebSub) { g_head = CL_HEAD; *ox = RB_EDGE; *side = 2; return rebirthSubFrame(in, seat, w, rows); }
  if (g_reb) {                                               // a light band with the name, a dark box per row, the hint
    char who[48]; seatName(in->mem, seat, who, sizeof who);
    const int sw = g_rebSwitch;
    if (sw) snprintf(who, sizeof who, "%s", sis("batalha.comandos", CtIdioma() == CT_IDIOMA_PT ? "Comandos" : "Commands"));
    const int rx = RB_EDGE, ry = g_rebTop;
    const int face = rebirthFace(in, seat), up = face >= 0 ? RB_FACE_UP : 0, bh = CL_HEAD - 1 + up;
    CtUiPanel(rx, ry - up, w, bh, CT_UI_P_BANNER, 255);
    if (sw) rebirthSwitch(in, seat, rx, w, ry - up - RB_SWITCH_H - 1);
    rebirthFaceAt(face, rx + w, ry - up, bh);
    CtUiText(rx + 5, ry + 2 - up / 2, (w - 16 - (face >= 0 ? RB_FACE_W - 10 : 0)) / 8, CT_S_NAME, CT_UI_C_TITLE, CT_UI_A_LEFT, who);
    for (int r = 0; r < rows; r++) CtUiPanel(rx, ry + CL_HEAD + r * CL_ROW, w, CL_ROW - 1, CT_UI_P_MENU, 255);
    if (hint && *hint) {
      const int hy = ry + CL_HEAD + rows * CL_ROW + 1;
      CtUiPanel(rx, hy, w + 20, CL_HINT, CT_UI_P_MESSAGE, 255);
      CtUiText(rx + 5, hy + 2, (w + 12) / 8, CT_S_NAME, CT_UI_C_NORMAL, CT_UI_A_LEFT, hint);
    }
    g_head = CL_HEAD; *ox = rx; *side = 2;                                     // (not beside the seat: no arrow to it)
    return ry + CL_HEAD;
  }
  g_head = g_fix == 'E' ? 6 : HEAD_H;                      // (the Time Egg's list hangs from the card that has the name)
  const int h = g_head + rows * ROW_H + (rows - 1) * CL_GAP + CL_PAD;
  int hw = 0;
  if (hint && *hint) {                                       // its width from its letters (size 5: ~4 px each)
    int n = 0; for (const char* c = hint; *c; c++) if ((*c & 0xC0) != 0x80) n++;
    hw = g_fix == 'A' ? 7 * n + 12 : 4 * n + 10; if (hw < w) hw = w; if (hw > (g_fix == 'A' ? 240 : 150)) hw = g_fix == 'A' ? 240 : 150;
  }
  int x, y;
  *side = compactPlace(in, seat, w, h, hw, &x, &y);
  const int a = in->alpha > CL_ALPHA ? in->alpha : CL_ALPHA;
  char nm[48]; seatName(in->mem, seat, nm, sizeof nm);
  CtUiPanel(x, y, w, h, CT_UI_P_MENU, a);
  if (g_fix != 'E') CtUiHeading(x + 6, y + (g_fix == 'A' ? 3 : 2), (w - 10) / 8, g_fix == 'A' ? 8 : CT_S_SMALL, CT_UI_C_TITLE, CT_UI_A_LEFT, nm);
  if (hw) {
    int hx, hy; hintPlace(in, *side, x, y, w, h, hw, &hx, &hy);
    CtUiPanel(hx, hy, hw, HINT_H, CT_UI_P_MESSAGE, a);
    CtUiText(hx + 5, hy + (g_fix == 'A' ? 3 : 2), (hw - 8) / 8, g_fix == 'A' ? 8 : CT_S_SMALL + 1, CT_UI_C_NORMAL, CT_UI_A_LEFT, hint);
  }
  *ox = x;
  return y + g_head;
}
// The row taken: the Abalone's highlight (the selection bar with its turquoise-to-magenta stripe, inside the panel)
// and the hand (no hand while the target is chosen: the bar dims); with the list on the seat's left, the mock-up's
// arrow from the row to the seat (in the compact menu it stands for the bracket's).
static void compactRowMark(const CtUiBattleHud* in, int x, int w, int ry, int sel, int lock, int side) {
  if (sel && g_reb) {
    CtUiPanel(g_rebSub ? x + 6 : x, ry, w, CL_ROW - 1, CT_UI_P_SELECT, lock ? 120 : 255);
    if (!lock) CtUiCursor(g_rebSub ? x + 7 : x + 4, ry + 2, CT_UI_K_HAND);
  } else if (sel) {
    CtUiPanel(x + 2, ry, w - 4, ROW_H, CT_UI_P_SELECT, lock ? in->alpha / 2 : 255);
    if (!lock) CtUiCursor(x + 4, ry + HAND_DY, CT_UI_K_HAND);
    if (side == 0) CtUiCursor(x + w + 2, ry + 2, CT_UI_K_ARROW);
  }
}

// The command level. Who and which row come from the fight's own state, not from the strip's picture, so the list and
// its hand never vanish while someone is choosing (the producer's report of 13/12: in the first Lavos fight the hand
// sometimes disappeared although a seat was choosing): the row is the hand's on the seat's window when that window is
// recognised (cmdWindows), else the seat's command cursor $95DC+seat; `row` >= 0 forces it (the Tech / item list
// opening: $95DB 1 / 2 before its picture is up). While the target is chosen ($9609) the row stays marked, dimmed,
// without the hand. The words: the PT table's, else the window's own (only when recognised), else the English.
static void compactCommands(const CtUiBattleHud* in, int seat, int mask, int combo, int target, int row) {
  const uint8_t* v = in->vram; const uint8_t* m = in->mem;
  static const char* key[3] = { "batalha.comando.ataque", "batalha.comando.tecnica", "batalha.comando.item" };
  static const char* dica[3] = { "batalha.dica.ataque", "batalha.dica.tecnica", "batalha.dica.item" };
  static const char* dicaEn[3] = { "Strike with the equipped weapon", "Choose a tech", "Use an item" };
  const int known = mask >> seat & 1;
  int sel = row;
  if (sel < 0 && known && !target) for (int r = 0; r < 3; r++) if (handAt(v, 1 + 2 * r, 6 * seat, 6 * seat + 1)) sel = r;
  if (sel < 0) sel = m[0x95DC + seat] <= 2 ? m[0x95DC + seat] : 0;
  const int isCombo = known && (combo >> seat & 1);
  const char* hint = target ? NULL
                   : (sel == 1 && isCombo) ? sis("batalha.dica.combo", "Double or triple tech") : sis(dica[sel], dicaEn[sel]);
  const int w = g_reb ? RB_LIST : g_fix == 'A' ? AB_LIST : g_fix ? eggWidth(in->spaceW) : 54;
  int x, side, ry0 = compactFrame(in, seat, w, 3, hint, &x, &side);
  for (int r = 0; r < 3; r++) {
    int ry = ry0 + r * (ROW_H + CL_GAP);
    char g[32] = "";
    if (known) rowText(v, 2 + 2 * r, 6 * seat + 2, 5, g, sizeof g);   // the cartridge's word, as the fallback
    const char* word = (r == 1 && isCombo) ? sis("batalha.comando.combo", g[0] ? g : "Comb")
                                           : sis(key[r], g[0] ? g : (r == 0 ? "Att." : r == 1 ? "Tech" : "Item"));
    if (g_fix == 'A' && target && r) continue;                 // (under the list that opened over them)
    compactRowMark(in, x, w, ry, r == sel, target, side);
    CtUiText(x + 14, ry + ROW_DY, (w - 16) / 8, ROW_S, r == sel && target ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_LEFT, word);
  }
}

// The hand inside the Tech / item list is the strip's (the list's own cursor); a frame or a few without it (the
// picture being redrawn) keep the last row, so the bar does not blink.
static int g_cHoldSeat = -1, g_cHoldLevel, g_cHoldRow = -1, g_cHoldAge;
static int listHand(int seat, int level, int found) {
  if (found >= 0) { g_cHoldSeat = seat; g_cHoldLevel = level; g_cHoldRow = found; g_cHoldAge = 0; return found; }
  if (g_cHoldSeat == seat && g_cHoldLevel == level && g_cHoldRow >= 0 && ++g_cHoldAge <= 8) return g_cHoldRow;
  return -1;
}

// The Rebirth lists show up to RB_ROWS entries, not the strip's three. They read the fight's own lists and cursors, and
// keep a window of their own over them: it moves only when the cursor would leave it. The fight still scrolls by its three.
enum { RB_ROWS = 6 };
static int g_rebSeat = -1, g_rebKind, g_rebFirst;
static int rebirthWindow(int seat, int cur, int count, int rows) {
  if (g_rebSeat != seat || g_rebKind != g_rebSub) { g_rebSeat = seat; g_rebKind = g_rebSub; g_rebFirst = 0; }
  if (g_rebFirst > count - rows) g_rebFirst = count - rows;
  if (g_rebFirst < cur - rows + 1) g_rebFirst = cur - rows + 1;
  if (g_rebFirst > cur) g_rebFirst = cur;
  if (g_rebFirst < 0) g_rebFirst = 0;
  return g_rebFirst;
}
// The words about the entry taken, under its list, in up to two lines. Read from the game's own description table, not from
// the message window: the game shuts that window when the player moves the menu (Y) and only writes it again when the hand
// moves, so the description was lost there.
enum { RB_NOTE_W = 144, RB_NOTE_COLS = 34, RB_NOTE_LINE = 8 };
static int g_noteX = RB_EDGE, g_noteW = 0, g_noteDry, g_noteY, g_noteH;   // (dry: only where it would go)
static int noteOver(int ry) { return g_fix == 'A' && g_noteH && ry + ROW_H - 3 > g_noteY && ry + 3 < g_noteY + g_noteH; }   // this row is under it
static void rebirthNote(int cat, int id, int y) {
  const int ab = g_fix == 'A', cols = ab ? (g_noteW > 0 ? (g_noteW - g_noteX - 22) * 4 / 27 : 32) : RB_NOTE_COLS, line = ab ? 12 : RB_NOTE_LINE;
  char t[256], *s = t;
  const char* pt = CtTextoJogo(cat, id);
  if (pt && *pt) snprintf(t, sizeof t, "%s", pt);
  else if (!CtMenuDescText(cat == CT_TXT_DESC_TECNICA, id, t, sizeof t)) return;
  int chars = 0, cut = -1;                                   // two lines: at the last blank that fits
  for (char* p = t; *p; p++) {
    if (*p == '\n') *p = ' ';
    if (*p == ' ' && chars <= cols) cut = (int)(p - t);
    if ((*p & 0xC0) != 0x80) chars++;
  }
  const int two = chars > cols && cut > 0;
  int nw = RB_NOTE_W;
  if (ab) { nw = 14 + (two ? cols : chars) * 27 / 4; if (nw < 70) nw = 70; const int h = 5 + line * (two ? 2 : 1); if (y + h > 222) y -= h + ROW_H + 1; g_noteY = y; g_noteH = h; if (g_noteDry) return; }   // (over the row when there is no room under it)
  CtUiPanel(g_noteX, y, nw, (ab ? 5 : 4) + line * (two ? 2 : 1), ab ? CT_UI_P_MESSAGE : CT_UI_P_NOTE, 255);
  if (two) t[cut] = 0;
  for (int k = 0; k <= two; k++, s = t + cut + 1)
    CtUiTextLiteral(g_noteX + 5, y + (ab ? 3 : 2) + k * line, (nw - 6) / 8, ab ? 8 : CT_S_ROW, CT_UI_C_NORMAL, CT_UI_A_LEFT, s);
}
static int rebirthRows(int count) { if (g_fix == 'A') return count < 1 ? 1 : count > AB_ROWS ? AB_ROWS : count; return count < 3 ? 3 : count > RB_ROWS ? RB_ROWS : count; }
static int romText(long off, int n, char* out, int cap) {
  uint8_t c[32];
  out[0] = 0;
  for (int i = 0; i < n; i++) { int b = romByte(off + i); if (b < 0) return 0; c[i] = (uint8_t)b; }
  return decodeCodes(c, n, out, cap);
}
static void rebirthName(int cat, int id, long off, int n, int x, int ry, int cols, int color) {
  char g[64]; const char* pt = CtTextoJogo(cat, id);
  romText(off, n, g, sizeof g);
  CtUiPreferir(cat);
  CtUiText(x + 16, ry + ROW_DY, cols, ROW_S, color, CT_UI_A_LEFT, pt && *pt ? pt : g);
  CtUiPreferir(-1);
}
// The faces of a dual / triple tech's members, the chooser first, on an icon the host draws from the player's pictures
// (F000 | three charIds of 3 bits, 7 = none | 200 the row taken | 400 not usable now).
static void rebirthFaces(const CtUiBattleHud* in, int seat, int tech, int x, int y, int hand, int grey) {
  const uint8_t* m = in->mem;
  int mask = CtMenuTechMembers(tech), me = m[0x2980 + seat] & 7, id[3] = { 7, 7, 7 }, n = 0;
  if (me < 7 && mask & 0x80 >> me) id[n++] = me;
  for (int c = 0; c < 7 && n < 3; c++) if (c != me && mask & 0x80 >> c) id[n++] = c;
  if (n < 2) return;                                         // a single tech
  CtUiIcon(x, y, 0xF000 | id[0] | id[1] << 3 | id[2] << 6 | (hand ? 0x200 : 0) | (grey ? 0x400 : 0));
}
static void rebirthTech(const CtUiBattleHud* in, int seat) {
  const uint8_t* m = in->mem; const int ab = g_fix == 'A';
  const int w = ab ? 176 : RB_LIST, count = m[0xA02A + seat], cur = m[0x95EB + seat] + m[0x95DF + seat], rows = rebirthRows(count);
  int first = rebirthWindow(seat, cur, count, rows), g, c;
  if (first > 0 && first == cur && CtBattleTechListEntry(m, seat, first - 1, &g, &c) >= 0xFC) first = --g_rebFirst;   // its heading too
  int x, side, ry = compactFrame(in, seat, w, rows, NULL, &x, &side);
  if (first > 0) CtUiCursor(rebirthFace(in, seat) >= 0 ? x + 28 : x + w / 2 - 4, ry - g_head + 1, CT_UI_K_SCROLL_UP);   // (between the name and the MP)
  if (first + rows < count) CtUiCursor(x + w / 2 - 4, ry + rows * ROW_H - 1, CT_UI_K_SCROLL_DOWN);
  { int gr, co, id = CtBattleTechListEntry(m, seat, cur, &gr, &co);
    if (!ab && cur < count && id < 0xFB) rebirthNote(CT_TXT_DESC_TECNICA, id, ry + rows * ROW_H + 7); }
  const int ry0 = ry; g_noteH = 0; g_noteW = in->spaceW; g_noteDry = 1;
  if (ab) { int gr, co, id = CtBattleTechListEntry(m, seat, cur, &gr, &co); if (cur < count && id < 0xFB) { g_noteX = x + 18; rebirthNote(CT_TXT_DESC_TECNICA, id, ry0 + (cur - g_rebFirst + 1) * ROW_H); g_noteX = RB_EDGE; } }
  g_noteDry = 0;
  for (int k = 0; k < rows && first + k < count; k++, ry += ROW_H) {
    int grey, cost, id = CtBattleTechListEntry(m, seat, first + k, &grey, &cost);
    if (first + k != cur && noteOver(ry)) continue;
    if (id == 0xFC || id == 0xFD) {
      char t[64]; romText(ROM_CC(0xFB4B) + (id == 0xFD ? 0x12 : 0), 0x12, t, sizeof t);
      rebirthRow(x, w, ry);
      CtUiText(x + 8, ry + ROW_DY, (w - 10) / 8, ROW_S, CT_UI_C_TITLE, CT_UI_A_LEFT,
               id == 0xFD ? sis("batalha.tecnicas.triplas", t) : sis("batalha.tecnicas.duplas", t));
      continue;
    }
    if (id >= 0xFB) continue;                                // an empty entry
    const int hand = first + k == cur;
    if (!hand) rebirthRow(x, w, ry);
    compactRowMark(in, x, w, ry, hand, 0, side);
    if (ab && cost >= 0) {
      char t[32]; snprintf(t, sizeof t, "%d", cost);
      CtUiText(x + w - 32, ry + ROW_DY, 3, ROW_S, grey ? CT_UI_C_DIM : CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
    } else if (hand && cost >= 0) {
      char t[32]; snprintf(t, sizeof t, "%s %d", sis("batalha.mp", "MP"), cost);
      CtUiText(x + w - 26, ry + ROW_DY, 3, CT_S_NAME, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    }
    rebirthName(CT_TXT_TECNICA, id, ROM_CC(0x15C4) + id * 11L, 11, x, ry, (w - (ab ? 48 : 15)) / 8, grey ? CT_UI_C_DIM : CT_UI_C_NORMAL);
    rebirthFaces(in, seat, id, x + w + (hand ? 7 : 3), ry, hand, grey);   // against the row's end
  }
  if (ab) { int gr, co, id = CtBattleTechListEntry(m, seat, cur, &gr, &co);
    if (cur < count && id < 0xFB) { g_noteX = x + 18; rebirthNote(CT_TXT_DESC_TECNICA, id, ry0 + (cur - g_rebFirst + 1) * ROW_H); g_noteX = RB_EDGE; } }
}
// The fight's item records: $1580 + 5 x k (id, -, flags, count, who may use it), k up to FC (C1/09B0, C1/14C2).
static void rebirthItems(const CtUiBattleHud* in, int seat) {
  const uint8_t* m = in->mem;
  const int w = g_fix == 'A' ? 160 : 108, cur = m[0x95E6] + m[0x95E5], mine = romByte(ROM_CC(0xF9FB) + seat);
  int count = 0;
  for (int k = 0; k <= 0xFC; k++) if (m[0x1580 + 5 * k] && m[0x1583 + 5 * k]) count = k + 1;
  const int rows = rebirthRows(count), first = rebirthWindow(seat, cur, count, rows);
  int x, side, ry = compactFrame(in, seat, w, rows, NULL, &x, &side);
  if (first > 0) CtUiCursor(x + w - 11 - (rebirthFace(in, seat) >= 0 ? RB_FACE_W : 0), ry - g_head + 1, CT_UI_K_SCROLL_UP);
  if (first + rows < count) CtUiCursor(x + w - 11, ry + rows * ROW_H - 1, CT_UI_K_SCROLL_DOWN);
  const int ry0 = ry, noted = cur <= 0xFC && m[0x1580 + 5 * cur] && m[0x1583 + 5 * cur];
  if (g_fix != 'A' && cur <= 0xFC && m[0x1580 + 5 * cur] && m[0x1583 + 5 * cur]) rebirthNote(CT_TXT_DESC_ITEM, m[0x1580 + 5 * cur], ry + rows * ROW_H + 7);
  g_noteH = 0; g_noteW = in->spaceW;
  if (g_fix == 'A' && noted) { g_noteDry = 1; g_noteX = x + 18; rebirthNote(CT_TXT_DESC_ITEM, m[0x1580 + 5 * cur], ry0 + (cur - first + 1) * ROW_H); g_noteX = RB_EDGE; g_noteDry = 0; }
  for (int k = 0; k < rows && first + k <= 0xFC; k++, ry += ROW_H) {
    const uint8_t* r = m + 0x1580 + 5 * (first + k);
    const int hand = first + k == cur, entry = r[0] && r[3];
    if (entry && !hand) rebirthRow(x, w, ry);
    compactRowMark(in, x, w, ry, hand, 0, side);
    if (!entry || (!hand && noteOver(ry))) continue;
    const int col = (r[2] & 0x80) && mine >= 0 && !(r[4] & mine) ? CT_UI_C_DIM : CT_UI_C_NORMAL;   // not usable by the chooser
    rebirthName(CT_TXT_ITEM, r[0], ROM_CC(0x0B5E) + r[0] * 11L + 1, 10, x, ry, (w - (g_fix == 'A' ? 48 : 33)) / 8, col);
    char t[16]; snprintf(t, sizeof t, "%d", r[3]);
    CtUiText(x + w - (g_fix == 'A' ? 32 : 23), ry + ROW_DY, g_fix == 'A' ? 3 : 2, ROW_S, col, CT_UI_A_RIGHT, t);
  }
  if (g_fix == 'A' && noted) { g_noteX = x + 18; rebirthNote(CT_TXT_DESC_ITEM, m[0x1580 + 5 * cur], ry0 + (cur - first + 1) * ROW_H); g_noteX = RB_EDGE; }
}

static void compactTech(const CtUiBattleHud* in, int seat) {
  const uint8_t* v = in->vram;
  const int w = 100;
  clOffDescription(in, 1);
  int x, side, ry0 = compactFrame(in, seat, w, 3, NULL, &x, &side);
  clOffDescription(in, 0);
  int found = -1;
  for (int k = 0; k < 3; k++) if (handAt(v, 1 + 2 * k, 0, 2)) found = k;
  const int handRow = listHand(seat, 1, found);
  for (int k = 0; k < 3; k++) {                                // three entries, two rows each (C1/0B0B), as techPanel
    int up = 1 + 2 * k, lo = up + 1, ry = ry0 + k * (CL_ROW + CL_GAP);
    int hand = k == handRow;
    int hdr = -1;
    for (int t = 0; t < 2 && hdr < 0; t++) {
      int ok = 1;
      for (int i = 0; i < 0x12 && ok; i++) { int want = romByte(ROM_CC(0xFB4B) + t * 0x12 + i); if (want < 0 || cellCode(v, lo, 3 + i) != want) ok = 0; }
      if (ok) hdr = t;
    }
    char g[64];
    if (hdr >= 0) {
      rowText(v, lo, 3, 0x12, g, sizeof g);
      CtUiText(x + 8, ry + 3, (w - 10) / 8, CT_S_ROW, CT_UI_C_TITLE, CT_UI_A_LEFT,
               hdr ? sis("batalha.tecnicas.triplas", g) : sis("batalha.tecnicas.duplas", g));
      continue;
    }
    const int entry = rowText(v, lo, 6, 11, g, sizeof g);
    compactRowMark(in, x, w, ry, hand, 0, side);
    if (!entry) continue;
    int grey = 0;                                              // C1/0EE1: the unusable tech's cells grey (2D)
    for (int c = 6; c < 17; c++) { int k2 = cellCode(v, lo, c); if (k2 && k2 != 0xFF) { grey = cellPal(v, lo, c) == 3; break; } }
    CtUiPreferir(CT_TXT_TECNICA);                              // "Heal" in a Tech list is the tech, not the item
    CtUiText(x + 13, ry + 3, (w - 15) / 8, CT_S_ROW, grey ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_LEFT, g);
    CtUiPreferir(-1);
  }
}

static void compactItems(const CtUiBattleHud* in, int seat) {
  const uint8_t* v = in->vram;
  const int w = 108;
  int x, side, ry0 = compactFrame(in, seat, w, 3, NULL, &x, &side);
  int found = -1;
  for (int k = 0; k < 3; k++) if (handAt(v, 1 + 2 * k, 0, 2)) found = k;
  const int handRow = listHand(seat, 2, found);
  for (int k = 0; k < 3; k++) {                                // C1/09B0: name 3..12, ':' 14, count 15-16
    int up = 1 + 2 * k, lo = up + 1, ry = ry0 + k * (CL_ROW + CL_GAP);
    int hand = k == handRow;
    char g[64];
    const int entry = rowText(v, lo, 3, 10, g, sizeof g);
    compactRowMark(in, x, w, ry, hand, 0, side);
    if (!entry) continue;
    int col = cellPal(v, lo, 14) == 3 ? CT_UI_C_DIM : CT_UI_C_NORMAL;   // attribute 2D: not usable by the chooser
    CtUiText(x + 13, ry + 3, (w - 15 - 18) / 8, CT_S_ROW, col, CT_UI_A_LEFT, g);
    int cnt = rowNumber(v, lo, 15, 2);
    if (cnt >= 0) { char t[16]; snprintf(t, sizeof t, "%d", cnt); CtUiText(x + w - 7 - 16, ry + 3, 2, CT_S_ROW, col, CT_UI_A_RIGHT, t); }
  }
  if (cellCode(v, 2, 30) == 0x7F) CtUiCursor(x + w - 11, ry0 - g_head + 1, CT_UI_K_SCROLL_UP);   // (C1/18B0's arrows: on
  //  the heading's line and on the panel's lower edge)
  if (cellCode(v, 6, 30) == 0x7F) CtUiCursor(x + w - 11, ry0 + 3 * CL_ROW + 2 * CL_GAP + CL_PAD - 4, CT_UI_K_SCROLL_DOWN);
}

// Target selection: the confirmed command, not the old VRAM list or its hand.
static void compactTarget(const CtUiBattleHud* in, int seat, int level) {
  const uint8_t* m = in->mem;
  char name[64] = "";
  const char* label = NULL;
  int cat = -1, id = -1, n = 0;
  long offset = 0;
  if (level == 1) {
    id = m[0x9EE3];   // resolved single, double or triple tech
    if (id > 0 && id < 117) {
      cat = CT_TXT_TECNICA; n = 11; offset = ROM_CC(0x15C4) + id * 11L;
    }
    label = sis("batalha.comando.tecnica", "Tech");
  } else if (level == 2) {
    id = m[0x9F35];   // confirmed item, not the inventory cursor
    if (id > 0 && id < 242) {
      cat = CT_TXT_ITEM; n = 10; offset = ROM_CC(0x0B5E) + id * 11L + 1;
    }
    label = sis("batalha.comando.item", "Item");
  } else {
    label = sis("batalha.comando.ataque", "Attack");
  }
  if (n) {
    uint8_t codes[11];
    int valid = 1;
    for (int i = 0; i < n; i++) {
      int c = romByte(offset + i);
      if (c < 0) { valid = 0; break; }
      codes[i] = (uint8_t)c;
    }
    if (valid && decodeCodes(codes, n, name, sizeof name)) label = name;
    // Prefer the confirmed ID's name, even when the strip is a frame late.
    const char* pt = CtTextoJogo(cat, id);
    if (pt && *pt) label = pt;
  }
  int chars = 0;
  for (const unsigned char* p = (const unsigned char*)label; *p; p++)
    if ((*p & 0xC0) != 0x80) chars++;
  if (g_reb) {                                               // the command being aimed, lit in the list's place
    int rx, rs, ry = compactFrame(in, seat, RB_LIST, 1, NULL, &rx, &rs);
    CtUiPanel(rx, ry, RB_LIST, CL_ROW - 1, CT_UI_P_SELECT, 255);
    CtUiPreferir(cat);
    CtUiText(rx + 13, ry + 3, (RB_LIST - 15) / 8, CT_S_ROW, CT_UI_C_NORMAL, CT_UI_A_LEFT, label);
    CtUiPreferir(-1);
    if (n) rebirthNote(cat == CT_TXT_TECNICA ? CT_TXT_DESC_TECNICA : CT_TXT_DESC_ITEM, id, ry + CL_ROW + 1);
    return;
  }
  if (g_fix == 'A') {                                        // the command being aimed, over the commands like its list
    const int lw = 28 + 9 * chars, ox = AB_EDGE + AB_OVER, oy = AB_Y + HEAD_H + ROW_H - 1;
    CtUiPanel(ox, oy, lw, ROW_H + 6, CT_UI_P_MENU, 255); CtUiPanel(ox + 2, oy + 3, lw - 4, ROW_H, CT_UI_P_SELECT, 255);
    CtUiPreferir(cat); CtUiText(ox + 10, oy + 3 + ROW_DY, (lw - 12) / 8, ROW_S, CT_UI_C_NORMAL, CT_UI_A_LEFT, label); CtUiPreferir(-1);
    return;
  }
  // Size to the actual UTF-8 label; keep one centered line and the Abalone frame.
  int w = 16 + 6 * chars;
  if (w < 56) w = 56;
  if (w > 184) w = 184;
  if (w > in->spaceW - 8) w = in->spaceW - 8;
  const int h = 18;                                          // (the list's letter fits whole: at 16 the host shrank it)
  int x, y;
  clOffDescription(in, 1);                                     // (the tech's description stays up, or the target's name)
  compactPlace(in, seat, w, h, 0, &x, &y);
  clOffDescription(in, 0);
  CtUiPanel(x, y, w, h, CT_UI_P_MENU, in->alpha > CL_ALPHA ? in->alpha : CL_ALPHA);
  CtUiPreferir(cat);
  CtUiText(x + 4, y + 6, (w - 8) / 8, CT_S_ROW, CT_UI_C_NORMAL, CT_UI_A_CENTER, label);
  CtUiPreferir(-1);
  // No menu hand, arrow, scroll arrows, heading, hint or selection bar.
  // The actual target cursor is published independently by field.c.
}

// Who chooses: $95D5 (the current actor, FF = none), as the fight keeps it; a picture with a command window holding the
// hand but no actor in $95D5 (a test, a seed) lets that window's seat choose. What: $95DB (0 the commands, 1 the Tech
// list, 2 the items) and $9609 (the target's choice). The lists' contents are the strip's (src A6E1 / 0E80).
static void compactPublish(const CtUiBattleHud* in) {
  const uint8_t* m = in->mem;
  g_fix = fixedTheme(); g_fixTop = g_fix == 'E' && in->y0 < 100;       // (the Abalone's commands stay in the lower left corner)
  g_rebSub = 0; g_reb = CtUiBattleRebirth(); g_rebTop = in->y0 < 100 ? 10 : RB_Y;
  int combo = 0, mask = in->src == 0x0CC0 ? cmdWindows(in->vram, &combo) : 0;
  int chooser = m[0x95D5];
  if (chooser >= 3 || !m[0x96F5 + chooser]) chooser = -1;
  if (chooser < 0 && in->src == 0x0CC0)
    for (int a = 0; a < 3 && chooser < 0; a++)
      if (mask >> a & 1) for (int r = 0; r < 3; r++) if (handAt(in->vram, 1 + 2 * r, 6 * a, 6 * a + 1)) { chooser = a; break; }
  const int target = m[0x9609] != 0;
  // While a target is chosen from a list, the fight stashes the list's level in $A86B (level + 1) and $95DB reads 0.
  // Only the Rebirth arrangement reads the stash; the other themes keep their label ("Attack") as it was.
  const int level = (g_reb || g_fix == 'A') && target && !m[0x95DB] && m[0xA86B] ? m[0xA86B] - 1 : m[0x95DB];
  const int sub = !(g_reb || g_fix == 'A') || target || chooser < 0 || in->footY[chooser] <= 0 ? 0
                : level == 1 && in->src == 0xA6E1 ? 1 : level == 2 && in->src == 0x0E80 ? 2 : 0;
  g_rebParty = g_reb && sub != 0;
  compactCards(in, chooser, mask, !target && in->src == 0xA6E1 && level == 1);
  if (chooser < 0 || in->footY[chooser] <= 0) return;
  g_rebSwitch = !target && !sub && rebirthHasSwitch(in, chooser);   // only where Left / Right changes who chooses
  if (g_rebSwitch && g_rebTop != RB_Y) g_rebTop += RB_SWITCH_TOP; 
  if (g_fix == 'A' && (target || sub)) compactCommands(in, chooser, mask, combo, 1, level == 1 ? 1 : level == 2 ? 2 : 0);   // behind, dimmed
  if (target) { compactTarget(in, chooser, level); return; }
  g_rebSub = sub;
  if (g_rebSub == 1) rebirthTech(in, chooser);
  else if (g_rebSub == 2) rebirthItems(in, chooser);
  else if (level == 1 && in->src == 0xA6E1) compactTech(in, chooser);
  else if (level == 2 && in->src == 0x0E80) compactItems(in, chooser);
  else compactCommands(in, chooser, mask, combo, 0, level == 1 ? 1 : level == 2 ? 2 : -1);
}

// ---- the enemies' HP bars (docs/BARRA_INIMIGO.md) ----
int CtUiBattleFoeBars(void) {
  static int v = -1;
  if (v < 0) { const char* e = getenv("TRS_BARRA_INIMIGO"); v = e && !strcmp(e, "1") ? 1 : e && !strcmp(e, "2") ? 2 : 0; }
  return v;
}
enum { FB_W = 34, FB_H = 2, FB_DY = 5, FB_FOOT = 217, FB_NAME = 8 };   // (the name's line, over the bar)
enum { FB_HOLD = 30, FB_DRAIN = 45, FB_BLINK = 24 };   // frames: the lost HP stays, then drains; a blinking hand's gap
static struct { int hp, trail, hold, named, open; } g_foe[8];   // open: its HP is shown, not a "?"

// The enemy's turn, 0-255: its ATB timer ($AFAB, FF = held) against the load C1/BD6F gives it ($B158, haste, slow).
static int foeTurn(const uint8_t* m, int x, int b) {
  int t = m[0xAFAB + x], top = m[0xB158 + x];
  if (t == 0xFF) return 0;
  if ((m[b + 0x20] | m[b + 0x25]) & 0x80) top >>= 1;
  if (m[b + 0x1E] & 0x20) top <<= 1;
  if (top < t) top = t;
  return top > 0 ? 255 * (top - t) / top : 255;
}
// Shown for the enemies the target hand can reach (C1/2045: present, not hidden, not leaving); a beaten one keeps its
// bar while the last blow drains. The enemy under the hand carries its name, which takes a line and moves the bar down.
static void foeBars(const CtUiBattleHud* in) {
  const uint8_t* m = in->mem;
  for (int k = 0; k < 8; k++) {
    const int x = 3 + k, b = 0x5FAD + k * 0x80;
    const int hp = r16(m, b + 3), top = r16(m, b + 5);
    // The first hand is steady; with several targets the others blink, and their names must not.
    if (!(in->foeHand >> 8)) g_foe[k].named = 0;            // (no hand on an enemy)
    if (in->foeHand >> (8 + k) & 1) g_foe[k].named = FB_BLINK + 1;
    else if (in->foeHand >> k & 1) g_foe[k].named = FB_BLINK;
    else if (g_foe[k].named > FB_BLINK) g_foe[k].named = 0;
    else if (g_foe[k].named) g_foe[k].named--;
    if (!m[0x96F5 + x] || (m[0x9FF7 + x] & 0x80) || top <= 0) { g_foe[k].hp = g_foe[k].trail = g_foe[k].open = 0; continue; }
    // Decided while it stands: the first one beaten falls with its HP unknown, the others of its kind show theirs. The
    // item that reads the HP reads it here too.
    const int digits = m[0x9F34] && m[0x9F29 + x];
    if (hp > 0) g_foe[k].open = CtUiBattleFoeBars() == 1 || digits || CtBattleFoeBeaten(m[b]);
    if (hp >= g_foe[k].trail) { g_foe[k].trail = hp; g_foe[k].hold = 0; }
    else if (hp < g_foe[k].hp) g_foe[k].hold = hp ? FB_HOLD : 0;
    else if (g_foe[k].hold > 0) g_foe[k].hold--;
    else { g_foe[k].trail -= top / FB_DRAIN + 1; if (g_foe[k].trail < hp) g_foe[k].trail = hp; }
    g_foe[k].hp = hp;
    if ((!g_foe[k].open && hp <= 0) || g_foe[k].trail <= 0 || in->foeY[k] <= 0 || (hp > 0 && (m[0xA0A8 + x] || m[0xA09B + x]))) continue;
    char name[32] = "";
    // As the game's own box (C1/19D7-1A47): no name for the ids E1:DE80 marks; the HP too with the item that reads it.
    if (hp > 0 && g_foe[k].named && romByte(0x21DE80L + m[b]) <= 0) CtBattleEnemyName(m[b], name, sizeof name);
    int y = in->foeY[k] + FB_DY + (name[0] ? FB_NAME : 0);
    if (y > FB_FOOT) y = FB_FOOT;
    if (!g_foe[k].open) { CtUiFoeGauge(in->foeX[k] - FB_W / 2, y, FB_W, FB_H, 0, 0, 0, foeTurn(m, x, b), name, 0); continue; }
    CtUiFoeGauge(in->foeX[k] - FB_W / 2, y, FB_W, FB_H, hp > top ? top : hp, top,
                 g_foe[k].trail >= top ? 255 : 255 * g_foe[k].trail / top, hp > 0 ? foeTurn(m, x, b) : 0, name, digits);
  }
}

// ---- the technique's name over who uses it (Rebirth theme; docs/REBIRTH_COMBATE.md) ----
enum { SK_LIFE = 100, SK_IN = 6, SK_OUT = 20, SK_MAX = 30, SK_GAP = 4, SK_LINE = 10, SK_TOP = 10, SK_LEAP = 12, SK_CARDS = 67, SK_CARDS_W = 84, SK_LIST_W = 77 };   // frames; letters; pixels
static struct { char name[96]; int t, h, up; } g_skill[11];   // t: frames left; h: the figure's height when it began; up: its leap
int CtUiBattleSkill(int mask, const char* name) {
  if (!mask) { memset(g_skill, 0, sizeof g_skill); return 0; }
  if (!CtUiOn() || !CtUiBattleRebirth() || !name) return 0;
  while (*name == ' ') name++;
  int n = 0;
  for (const char* p = name; *p; p++) { if (*p == '\n') return 0; n += (*p & 0xC0) != 0x80; }
  if (!n || n > SK_MAX || strlen(name) >= sizeof g_skill[0].name) return 0;
  for (int c = 0; c < 11; c++) if (mask >> c & 1) { snprintf(g_skill[c].name, sizeof g_skill[c].name, "%s", name); g_skill[c].t = SK_LIFE; g_skill[c].h = g_skill[c].up = 0; }
  return 1;
}
void CtUiBattlePartySkill(const uint8_t* m, int seat, int tech) {
  if (!CtUiOn() || !CtUiBattleRebirth() || !m || seat < 0 || seat > 2) return;
  int mask = 1 << seat;
  const int who = CtMenuTechMembers(tech);
  for (int s = 0; s < 3; s++) if (m[0x96F5 + s] && m[0x2980 + s] < 7 && who & 0x80 >> m[0x2980 + s]) mask |= 1 << s;
  char g[64]; const char* pt = CtTextoJogo(CT_TXT_TECNICA, tech);
  romText(ROM_CC(0x15C4) + tech * 11L, 11, g, sizeof g);
  CtUiBattleSkill(mask, pt && *pt ? pt : g);
}
static void skillNames(const CtUiBattleHud* in) {
  int lx[11], ly[11], lw[11], n = 0;
  for (int c = 0; c < 11; c++) {
    if (g_skill[c].t <= 0) continue;
    const int t = g_skill[c].t--, age = SK_LIFE - t;
    if (!in->mem[0x96F5 + c] || in->liveY[c] <= 0) continue;
    const int tall = in->liveY[c] - in->headY[c];
    if (!g_skill[c].h && in->headY[c] && tall >= 16 && tall <= 120) g_skill[c].h = tall;
    // A swing or a raised arm must not shake the name; a leap takes it along (the foot stays on the ground).
    const int up = g_skill[c].h && in->headY[c] && tall > g_skill[c].h + SK_LEAP ? tall - g_skill[c].h : 0, d = up - g_skill[c].up;
    g_skill[c].up += abs(d) < 3 ? d : d / 2;
    int chars = 0; for (const char* p = g_skill[c].name; *p; p++) chars += (*p & 0xC0) != 0x80;
    int x = in->liveX[c], w = 3 * chars + 16, y = in->liveY[c] - (g_skill[c].h ? g_skill[c].h : 38) - g_skill[c].up - SK_GAP;
    if (y < SK_TOP) y = SK_TOP;
    // Beside the panels, never under them: the party's cards on the right, the list on the left while somebody chooses.
    // (SK_CARDS, SK_CARDS_W, SK_LIST_W: as the host draws them, at three quarters of this layout: combate.gd ESCALA)
    const int half = 3 * chars / 2 + 6, atTop = in->y0 < 100;
    if (atTop ? y < SK_CARDS : y > 224 - SK_CARDS) {
      const int right = in->spaceW - RB_EDGE - SK_CARDS_W - half, left = RB_EDGE + SK_LIST_W + half;
      if (x > right) x = right;
      else if (in->mem[0x95D5] < 3 && x < left) x = left;
    }
    for (int k = 0, dir = -1, tries = 0; k < n && tries < 12; k++)   // two members side by side: one name over the other
      if (abs(lx[k] - x) < (lw[k] + w) / 2 && abs(ly[k] - y) < SK_LINE) {
        if (ly[k] + dir * SK_LINE < SK_TOP) dir = 1;        // (no room above: below, from there on)
        y = ly[k] + dir * SK_LINE; k = -1; tries++;
      }
    lx[n] = x; ly[n] = y; lw[n++] = w;
    CtUiSkillName(x, y, c >= 3, age < SK_IN ? 255 * (age + 1) / SK_IN : t < SK_OUT ? 255 * t / SK_OUT : 255, g_skill[c].name);
  }
}

// ---- the rewards piled on the right (Rebirth theme; docs/REBIRTH_COMBATE.md) ----
enum { RW_MAX = 48, RW_ROWS = 7, RW_W = 106, RW_H = 11, RW_STEP = 13, RW_IN = 8, RW_STAY = 90, RW_READ = 10, RW_OUT = 15 };
static struct { char words[160]; int kind, age; } g_reward[RW_MAX];
static int g_rewardN, g_rewardLeft, g_rewardY = 40;         // left: frames before it is gone, from the last line on
int CtUiBattleReward(int kind, const char* words) {
  if (kind < 0) { g_rewardN = g_rewardLeft = 0; return 0; }
  if (!CtUiOn() || !CtUiBattleRebirth() || !words || g_rewardN >= RW_MAX) return 0;
  char one[160]; int n = 0;
  for (const char* p = words; *p && n < (int)sizeof one - 1; p++) {   // one line, single blanks
    const char c = *p == '\n' ? ' ' : *p;
    if (c == ' ' && (!n || one[n - 1] == ' ')) continue;
    one[n++] = c;
  }
  while (n && one[n - 1] == ' ') n--;
  one[n] = 0;
  if (!n) return 0;
  const char* pt = CtTextoJogoTroca() ? CtTextoJogoTrocarCat(one, -1) : NULL;
  snprintf(g_reward[g_rewardN].words, sizeof g_reward[0].words, "%s", pt && *pt ? pt : one);
  g_reward[g_rewardN].kind = kind; g_reward[g_rewardN++].age = 0;
  g_rewardLeft = RW_STAY + RW_READ * (g_rewardN < RW_ROWS ? g_rewardN : RW_ROWS);   // (more lines, more time to read)
  return 1;
}
static void rewards(int spaceW) {
  if (g_rewardLeft <= 0) { g_rewardN = 0; return; }
  g_rewardLeft--;
  const int alpha = g_rewardLeft < RW_OUT ? 255 * g_rewardLeft / RW_OUT : 255;
  const int first = g_rewardN > RW_ROWS ? g_rewardN - RW_ROWS : 0;   // (the oldest make room)
  for (int i = first; i < g_rewardN; i++) {
    const int age = g_reward[i].age < RW_IN ? ++g_reward[i].age : RW_IN;
    CtUiReward(spaceW - RB_EDGE - RW_W, g_rewardY + (i - first) * RW_STEP, RW_W, RW_H, g_reward[i].kind, alpha * age / RW_IN, g_reward[i].words);
  }
}
void CtUiBattleRewardsField(int spaceW, int talk) {
  if (!g_rewardN) return;
  if (talk) { g_rewardN = 0; return; }
  rewards(spaceW);
}

void CtUiBattleHudPublish(const CtUiBattleHud* in) {
  if (!CtUiOn() || !in || !in->mem || !in->vram) return;
  if (CtUiBattleRebirth()) {                                  // (the strip may be away while a technique plays)
    skillNames(in);
    if (g_rewardN) { g_rewardY = in->y0 < 100 ? 70 : 40; rewards(in->spaceW); }   // (clear of the party's cards)
  }
  if (in->bandLines <= 0) return;
  int x0, w; CtUiBattleFrame(in->spaceW, &x0, &w);
  // The iris (battle_hud_band_anim.md): the band opens about the strip's centre; while it is not whole, only the panel
  // band shows, as the strip's window shows only its band.
  int vt = in->bandTop > in->y0 ? in->bandTop : in->y0;
  int vb = in->bandTop + in->bandLines < in->y0 + HUD_H ? in->bandTop + in->bandLines : in->y0 + HUD_H;
  if (vb <= vt) return;
  if (CtUiBattleFoeBars()) foeBars(in);                       // (first: every panel lies over them)
  if (CtUiBattleCompact()) { compactPublish(in); return; }   // (no strip: shown while any of its band is, not only whole)
  if (vb - vt < HUD_H) { CtUiPanel(x0, vt, w, vb - vt, CT_UI_P_MENU, in->alpha); return; }
  int y = in->y0;
  const int pw = w >= 340 ? 176 : 128;
  int px = x0 + w - pw, mw = w - pw - 4;
  // Who chooses: $95D5 (FF = none) as the fight keeps it; what: $95DB (0 the commands, 1 the Tech list, 2 the items)
  // and $9609 (the target's choice). The lists show while the fight is in them and their picture is up (src A6E1 /
  // 0E80); every other frame with a chooser is the command level. The cards: the windows the picture shows, the seats
  // queued for a turn ($A6D9+seat = seat) and the chooser's, always.
  const uint8_t* m = in->mem;
  int chooser = m[0x95D5];
  if (chooser >= 3 || !m[0x96F5 + chooser]) chooser = -1;
  const int level = m[0x95DB], target = m[0x9609] != 0;
  partyPanel(in, px, y, pw, in->src == 0xA6E1);
  int combo = 0, known = in->src == 0x0CC0 ? cmdWindows(in->vram, &combo) : 0;
  if (chooser < 0 && in->src == 0x0CC0)                       // (a picture with a hand but no actor: a test, a seed)
    for (int a = 0; a < 3 && chooser < 0; a++)
      if (known >> a & 1) for (int r = 0; r < 3; r++) if (handAt(in->vram, 1 + 2 * r, 6 * a, 6 * a + 1)) { chooser = a; break; }
  if (chooser < 0 && in->src == 0xA6E1) { techPanel(in, x0, y, mw, -1); return; }
  if (chooser < 0 && in->src == 0x0E80) { itemPanel(in, x0, y, mw, -1); return; }
  // (the list stays up while its tech's / item's target is chosen, as on the strip: its hand is then over the target)
  if (chooser >= 0 && level == 1 && in->src == 0xA6E1) { techPanel(in, x0, y, mw, chooser); return; }
  if (chooser >= 0 && level == 2 && in->src == 0x0E80) { itemPanel(in, x0, y, mw, chooser); return; }
  int mask = known;
  for (int a = 0; a < 3; a++) if (m[0xA6D9 + a] == a && m[0x96F5 + a]) mask |= 1 << a;
  if (chooser >= 0) mask |= 1 << chooser;
  if (mask) commandPanels(in, x0, y, mw, mask, known, combo, chooser, target, target ? -1 : level == 1 ? 1 : level == 2 ? 2 : -1);
  else enemyPanel(in, x0, y, mw);
}

void CtUiBattleMessage(int top, int lines, int spaceW, int alpha, const char* text) {
  if (!CtUiOn() || lines <= 0) return;
  int x0, w; CtUiBattleFrame(spaceW, &x0, &w);
  if (fixedTheme() == 'A') top = AB_CARD_TOP;                   // (the Abalone's commands are at the foot)
  if (CtUiBattleCompact()) {                                   // the compact menu: beside the party cards, not under them
    int cx, cb = CtUiBattleCardsBottom(spaceW, &cx);
    if (top < cb + 2 && x0 + w > cx - 4) w = cx - 4 - x0;
  }
  if (lines < 24) { CtUiPanel(x0, top, w, lines, CT_UI_P_MESSAGE, alpha); return; }   // (the window's iris)
  CtUiPanel(x0, top, w, 24, CT_UI_P_MESSAGE, alpha);
  if (!text || !*text) return;
  // One clean line: the window's breaks become spaces, and a run of the padding blanks the window lays out in columns
  // (a target's name, then its HP) becomes two.
  char one[512]; int n = 0, sp = 0;
  for (const char* p = text; *p && n < (int)sizeof one - 1; p++) {
    char c = (*p == '\n') ? ' ' : *p;
    if (c == ' ') { if (++sp > 2) continue; } else sp = 0;
    one[n++] = c;
  }
  one[n] = 0;
  CtUiText(x0 + 10, top + 6, (w - 20) / 8, CT_UI_S_DIALOGUE, CT_UI_C_NORMAL, CT_UI_A_LEFT, one);
}

void CtUiBattlePopup(int centerX, int y, int kind, int value) {
  if (!CtUiOn()) return;
  char t[16];
  if (kind == 1) snprintf(t, sizeof t, "%s", sis("batalha.popup.errou", "Miss"));
  else snprintf(t, sizeof t, "%d", value < 0 ? -value : value);
  CtUiText(centerX - 24, y - 2, 6, CT_UI_S_DIALOGUE, kind == 2 ? CT_UI_C_CYAN : CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
}
// O rótulo "Crítico/Critical" acima do número de dano crítico: cor WARN marca o registro; só o host Rebirth o estiliza
// (os temas claros o descartam), por isso é exclusivo do Rebirth.
void CtUiBattleCritico(int centerX, int y) {
  if (!CtUiOn()) return;
  CtUiText(centerX - 24, y - 11, 6, CT_UI_S_DIALOGUE, CT_UI_C_WARN, CT_UI_A_CENTER,
           sis("batalha.critico", CtIdioma() == CT_IDIOMA_PT ? "Cr\xC3\xADtico" : "Critical"));
}
