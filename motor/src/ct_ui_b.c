// ct_ui_b.c -- DEV09 frente B (combate): the battle's windows and letters as TUI1 records (ct_ui_b.h).
// Code written for this project. Presentation only: reads the fight's WRAM and the strip's image, writes nothing back;
// every call returns at once unless TRS_UI_ABALONE is on (CtUiOn).
//
// The strip's image (battle.h CT_BSTRIP_VRAM_SIZE): BG3 text rows 0..8, 32 words each (tile = 0x100 + menu-font code,
// palette (word >> 10) & 7: 2 = the white 29xx, 3 = the grey 2Dxx), rows 1..6 the list the NMI last posted (battle.c
// battleStripNmiUpload): $0CC0 the command level (bsRebuild / bsCmdLayer), $A6E1 the Tech list (bsTechHead), $0E80 the
// item list (bsItemList). The cells read below are the ones those builders write (battle.c, C1/0299-C1/1976).
#include "ct_ui_b.h"
#include "ct_ui.h"
#include "texto_jogo.h"
#include "battle.h"
#include "romview.h"
#include <stdio.h>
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

static void commandPanels(const CtUiBattleHud* in, int x, int y, int w, int mask, int combo) {
  const uint8_t* v = in->vram;
  int n = (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1);
  int cw = (w + 4) / n - 4; if (cw > 72) cw = 72;
  static const char* key[3] = { "batalha.comando.ataque", "batalha.comando.tecnica", "batalha.comando.item" };
  for (int a = 0, i = 0; a < 3; a++) {
    if (!(mask >> a & 1)) continue;
    int wx = x + i++ * (cw + 4);
    CtUiPanel(wx, y, cw, HUD_H, CT_UI_P_COMMAND, in->alpha);
    for (int r = 0; r < 3; r++) {
      char g[32]; rowText(v, 2 + 2 * r, 6 * a + 2, 5, g, sizeof g);       // the cartridge's word, as the fallback
      const char* word = (r == 1 && (combo >> a & 1)) ? sis("batalha.comando.combo", g[0] ? g : "Comb")
                                                      : sis(key[r], g[0] ? g : (r == 0 ? "Att." : r == 1 ? "Tech" : "Item"));
      int ry = y + ROW0 + ROWH * r, hand = handAt(v, 1 + 2 * r, 6 * a, 6 * a + 1);
      if (hand) CtUiCursor(wx + 3, ry, CT_UI_K_HAND);
      CtUiText(wx + 13, ry, (cw - 15) / 8, CT_UI_S_MENU, hand ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, word);
    }
  }
}

static void enemyPanel(const CtUiBattleHud* in, int x, int y, int w) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_MENU, in->alpha);
  for (int k = 0; k < 3; k++) {                                // C1/04DC: names packed from row 2, columns 1..11
    char t[64];
    if (rowText(v, 2 + 2 * k, 1, 11, t, sizeof t))
      CtUiText(x + 10, y + ROW0 + ROWH * k, (w - 14) / 8, CT_UI_S_MENU, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
  }
}

static void techPanel(const CtUiBattleHud* in, int x, int y, int w) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_SELECT, in->alpha);
  for (int k = 0; k < 3; k++) {                                // three entries, two rows each (C1/0B0B)
    int up = 1 + 2 * k, lo = up + 1, ry = y + ROW0 + ROWH * k;
    int hand = handAt(v, up, 0, 2);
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
    CtUiText(x + 12, ry, (w - 16) / 8, CT_UI_S_MENU, grey ? CT_UI_C_DIM : hand ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL,
             CT_UI_A_LEFT, g);
  }
}

static void itemPanel(const CtUiBattleHud* in, int x, int y, int w) {
  const uint8_t* v = in->vram;
  CtUiPanel(x, y, w, HUD_H, CT_UI_P_SELECT, in->alpha);
  const int roomy = w >= 150;
  for (int k = 0; k < 3; k++) {                                // C1/09B0: name 3..12, ':' 14, count 15-16, "Item" 22-25
    int up = 1 + 2 * k, lo = up + 1, ry = y + ROW0 + ROWH * k;
    int hand = handAt(v, up, 0, 2);
    if (hand) CtUiCursor(x + 3, ry, CT_UI_K_HAND);
    char g[64];
    if (!rowText(v, lo, 3, 10, g, sizeof g)) continue;
    int grey = cellPal(v, lo, 14) == 3;                         // attribute 2D: not usable by the chooser
    int col = grey ? CT_UI_C_DIM : hand ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL;
    int right = x + w - (roomy ? 40 : 8);
    CtUiText(x + 12, ry, (right - 28 - x - 12) / 8, CT_UI_S_MENU, col, CT_UI_A_LEFT, g);
    int cnt = rowNumber(v, lo, 15, 2);
    if (cnt >= 0) { char t[8]; snprintf(t, sizeof t, "%d", cnt); CtUiText(right - 24, ry, 3, CT_UI_S_MENU, col, CT_UI_A_RIGHT, t); }
    if (roomy && cellCode(v, lo, 22) != 0 && cellCode(v, lo, 22) != 0xFF)
      CtUiText(x + w - 36, ry, 4, CT_UI_S_MENU, CT_UI_C_DIM, CT_UI_A_LEFT, sis("batalha.item.tipo", "Item"));
  }
  // The scroll arrows (C1/18B0: glyph 7F at row 2 / row 6, column 30).
  if (cellCode(v, 2, 30) == 0x7F) CtUiCursor(x + w - 10, y + 2, CT_UI_K_ARROW);
  if (cellCode(v, 6, 30) == 0x7F) CtUiCursor(x + w - 10, y + HUD_H - 10, CT_UI_K_ARROW);
}

void CtUiBattleHudPublish(const CtUiBattleHud* in) {
  if (!CtUiOn() || !in || !in->mem || !in->vram || in->bandLines <= 0) return;
  int x0, w; CtUiBattleFrame(in->spaceW, &x0, &w);
  // The iris (battle_hud_band_anim.md): the band opens about the strip's centre; while it is not whole, only the panel
  // band shows, as the strip's window shows only its band.
  int vt = in->bandTop > in->y0 ? in->bandTop : in->y0;
  int vb = in->bandTop + in->bandLines < in->y0 + HUD_H ? in->bandTop + in->bandLines : in->y0 + HUD_H;
  if (vb <= vt) return;
  if (vb - vt < HUD_H) { CtUiPanel(x0, vt, w, vb - vt, CT_UI_P_MENU, in->alpha); return; }
  int y = in->y0;
  const int pw = w >= 340 ? 176 : 128;
  int px = x0 + w - pw, mw = w - pw - 4;
  partyPanel(in, px, y, pw, in->src == 0xA6E1);
  if (in->src == 0xA6E1) { techPanel(in, x0, y, mw); return; }
  if (in->src == 0x0E80) { itemPanel(in, x0, y, mw); return; }
  int combo = 0, mask = cmdWindows(in->vram, &combo);
  if (mask) commandPanels(in, x0, y, mw, mask, combo);
  else enemyPanel(in, x0, y, mw);
}

void CtUiBattleMessage(int top, int lines, int spaceW, int alpha, const char* text) {
  if (!CtUiOn() || lines <= 0) return;
  int x0, w; CtUiBattleFrame(spaceW, &x0, &w);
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
