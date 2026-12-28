// menu_wide_temas.h -- the Time Egg's and the Abalone's own arrangement of the menu's pages (docs/INTERFACES_ABALONE_TIME_EGG.md).
// Included by menu_wide.c after the Rebirth pages, whose data helpers (rbWord, rbL1, gameLabel...) it uses. As there, only
// the picture: the state is the game's, the records go to the host and no rule, cursor or RAM is touched.
//
// Time Egg: the six options stay in a column at the left, the place, clock and gold in a seal at the top right, the open
// page in a drawer at the right and the party in a dock at the foot; between them the scene shows.
// Abalone: the options stand on the scene with no window; a page is a list and its detail side by side.
// Panel kinds on these pages: MENU a window, COMMAND a member's card, 6 the card pointed at, MESSAGE the seal / the foot
// line, SELECT the row taken, 7 a thin rule. A row that is not taken has no box of its own.
enum { TM_ON = 6, TM_RULE = 7 };
typedef struct { Box l, d, desc; } TmGeo;    // the list, the detail and the line for what the thing pointed at does
static int tmEgg(void) { return CtTeUiTema() == 'E'; }
static int tmW(Box b) { return b.x1 - b.x0; }
static void tmRule(int x, int y, int w) { CtUiMPanel(x, y, w, 1, TM_RULE); }
static void tmClock(const CtMenuHost* h, char* t, int cap) {
  const uint8_t* m = h->mem; int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402]; if (m[0x406]) { hh = 99; mm = 59; }
  snprintf(t, (size_t)cap, "%02d:%02d", hh, mm);
}
static void tmGold(const CtMenuHost* h, char* t, int cap) {
  char g[24]; const uint8_t* m = h->mem; gameLabel(h, 0x02, 1, "G", g, sizeof g);
  snprintf(t, (size_t)cap, "%d %s", m[0x2C53] | m[0x2C54] << 8 | m[0x2C55] << 16, g);
}
static void tmRow(int x0, int x1, int y, int hh, int on, int hand) {   // the row taken; `hand` = it is where the cursor is
  if (!on) return;
  CtUiMPanel(x0, y, x1 - x0, hh, CT_UI_P_SELECT);
  if (hand) CtUiMCursor(x0 + 1, y + hh / 2 - 4, CT_UI_K_ARROW);
}
static void tmTab(int x, int y, int w, int on, int hand, const char* u) {
  tmRow(x, x + w, y, 11, on, hand);
  rbText(x + (on && hand ? 9 : 3), y + 2, w - (on && hand ? 11 : 6), 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, u);
}
static void tmHeading(int x, int y, int w, const char* u) { rbText(x, y, w, 7, CT_UI_C_TITLE, CT_UI_A_LEFT, u); }
static void tmFace(const CtMenuHost* h, uint8_t* fb, int id, int x, int y, int k) {   // a k x k picture of the member
  if (CtUiRetratosNovos()) CtUiMArte(x, y, k, k, CT_UI_ARTE_ROSTO, id, 0);
  else if (CtUiRosto(id)) CtUiMIcon(x, y, 0xE000 | k << 4 | id);
  else if (k >= 30) rbSprite(h, fb, id, x + k / 2, y + k, 1);
}
static int tmHasFace(int id, int k) { return CtUiRetratosNovos() || CtUiRosto(id) || k >= 30; }
static const uint8_t* tmSheet(const CtMenuHost* h, int id) { return (rbSheets ? rbSheets : h->mem + 0x2600) + (size_t)(id & 7) * 0x50; }
static void tmExp(const CtMenuHost* h, const CtMenuPanel* p, int x, int y, int w) {   // the way to the next level, a thin line
  const uint8_t* sh = tmSheet(h, p->charId); int next = sh[0x2B] | sh[0x2C] << 8, need = 0; long at = 0x0C2632L + p->lv * 2;
  if (p->lv < 99 && h->rom && h->romLen > at + 1) need = CtRomByte(h->rom, 0x400000L, at) | CtRomByte(h->rom, 0x400000L, at + 1) << 8;
  if (need > 0) CtUiMGauge(x, y, w, 1, need > next ? need - next : 0, need, CT_UI_G_ATB);
}
// A member in x, y, w x hh: picture, name, level, HP and MP; from 40 lines up also the line of the experience.
enum { TM_PLAIN = 0, TM_CARD = 1 };          // TM_CARD: in a card of its own (else a plain row of a window)
static void tmMember(const CtMenuHost* h, uint8_t* fb, const CtMenuPanel* p, int x, int y, int w, int hh, int on, int hand, int style, int dim) {
  const int tall = hh >= 40, slim = tall && w < 104, k = slim ? 26 : hh - (tall ? 8 : 4),   // slim (4:3): a small picture, the level under it, the name whole
     face = tmHasFace(p->charId, k) ? k : 0, tx = x + (style || !hand ? 4 : 10) + (face ? face + 5 : 0), tw = x + w - 5 - tx;
  const int col = dim ? CT_UI_C_DIM : CT_UI_C_NORMAL; char t[32];
  if (style) CtUiMPanel(x, y, w, hh, on ? TM_ON : CT_UI_P_COMMAND); else if (on) CtUiMPanel(x, y, w, hh, CT_UI_P_SELECT);
  if (face) tmFace(h, fb, p->charId, tx - face - 5, slim ? y + 5 : y + (hh - k) / 2, k);
  if (on && hand) CtUiMCursor(style ? x - 4 : x + 1, y + hh / 2 - 4, CT_UI_K_ARROW);
  rbL1(tx, y + (tall ? 5 : 2), slim && face ? tw : tw - 24, tall ? 9 : 8, on && style ? CT_UI_C_HIGHLIGHT : col, CT_UI_A_LEFT, p->name ? p->name : "", 1);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p->lv);
  if (slim && face) rbText(x + 3, y + 34, k + 3, 7, CT_UI_C_DIM, CT_UI_A_CENTER, t);
  else rbText(x + w - 29, y + (tall ? 6 : 3), 24, tall ? 7 : 6, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  const int two = tall || tw < 70, y1 = y + (tall ? 17 : 11), half = (tw - 6) / 2;
  if (two && !tall) {                                           // a low, narrow row: the HP alone
    snprintf(t, sizeof t, "%s %d/%d", rbWord("menu.grupo.hp", L.pv), p->hp, p->hpMax); rbText(tx, y1, tw, 6, col, CT_UI_A_LEFT, t);
    if (hh >= 22) CtUiMGauge(tx, y1 + 8, tw, 1, p->hp, p->hpMax, CT_UI_G_HP);
    return;
  }
  for (int m = 0; m < 2; m++) {
    const int v = m ? p->mp : p->hp, vm = m ? p->mpMax : p->hpMax, gx = tall ? tx : tx + m * (half + 6), gy = tall ? y1 + m * 11 : y1, gw = tall ? tw : half;
    rbText(gx, gy, 16, 6, CT_UI_C_DIM, CT_UI_A_LEFT, m ? rbWord("menu.grupo.mp", L.pm) : rbWord("menu.grupo.hp", L.pv));
    snprintf(t, sizeof t, "%d/%d", v, vm); rbText(gx + 12, gy, gw - 12, tall ? 7 : 6, col, CT_UI_A_RIGHT, t);
    CtUiMGauge(gx, gy + 8, gw, tall ? 2 : 1, v < 0 ? 0 : v, vm < 0 ? 0 : vm, m ? CT_UI_G_MP : CT_UI_G_HP);
  }
  if (tall) tmExp(h, p, tx, y + hh - 5, tw);
}
static void tmPop(const CtMenuWideState* s, int slot, int x, int y, int w) {   // what a use gave back, over the member
  int amt = s->target && s->popAmt ? s->popAmt[slot][s->popPool == 2] : -1; char a[12];
  if (amt < 0) return;
  snprintf(a, sizeof a, "+%d", amt); rbText(x, y, w, 11, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, a);
}
static int tmPartyMember(const CtMenuHost* h, const CtMenuWideState* s, int slot, CtMenuPanel* p) {
  if (!CtMenuPanelData(h->mem, slot, p)) return 0;
  if (s->target && s->shown) { p->hp = s->shown[slot][0]; p->mp = s->shown[slot][1]; }
  return 1;
}
// Time Egg: the three at the foot. With `roster` the member window of Equip and Tech, else the party.
static int tmRoster(const CtMenuHost* h, const CtMenuWideState* s, int r, CtMenuPanel* p) {   // row r of the member window
  const uint8_t* m = h->mem; int n = s->shop ? s->shop->nParty : 0, k = s->memScroll + r;
  while (!s->shop && n < 9 && n < m[0x0085] && m[0x0D5F + n] != 0xFF) n++;
  if (k >= n) return 0;
  return s->shop ? rbPanelOf(h, s->shop->roster[k] & 7, p) : CtMenuPanelData(m, m[0x0D68 + k], p);
}
static int tmRosterCount(const CtMenuHost* h, const CtMenuWideState* s) {
  const uint8_t* m = h->mem; int n = s->shop ? s->shop->nParty : 0;
  while (!s->shop && n < 9 && n < m[0x0085] && m[0x0D5F + n] != 0xFF) n++;
  return n;
}
static void tmDock(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s, int roster, int slot, int hand) {
  const int more = roster && tmRosterCount(h, s) > 3, gap = 6, room = W - 12 - 2 * gap - (more ? 12 : 0), w = room / 3 > 136 ? 136 : room / 3, x0 = (W - 3 * w - 2 * gap - (more ? 12 : 0)) / 2;
  for (int i = 0; i < 3; i++) {
    CtMenuPanel p; const int x = x0 + i * (w + gap), on = i == slot || (!roster && s->target && s->all);
    if (!(roster ? tmRoster(h, s, i, &p) : tmPartyMember(h, s, i, &p))) continue;
    tmMember(h, fb, &p, x, 172, w, 47, on, on && hand, TM_CARD, 0);
    if (!roster) tmPop(s, i, x, 160, w - 4);
  }
  if (roster && s->memScroll > 0) CtUiMCursor(x0 + 3 * w + 2 * gap + 4, 180, CT_UI_K_SCROLL_UP);
  if (roster && s->memScroll + 3 < tmRosterCount(h, s)) CtUiMCursor(x0 + 3 * w + 2 * gap + 4, 202, CT_UI_K_SCROLL_DOWN);
}
static void tmNav(int opt, int hand) {
  CtUiMPanel(6, 6, 80, 14 + 6 * 17 + 6, CT_UI_P_MENU);
  tmHeading(14, 11, 64, rbWord("menu.rebirth.titulo", "Menu principal"));
  tmRule(12, 21, 68);
  for (int i = 0; i < 6; i++) {
    const int y = 23 + i * 17, on = i == opt;
    tmRow(9, 83, y, 16, on, hand);
    rbL1(20, y + 4, 60, 9, on ? CT_UI_C_NORMAL : hand ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, rbOption(i), 0);
  }
}
static void tmSeal(const CtMenuHost* h, int W, const char* era) {   // the place in time, the clock, the gold
  char t[32]; const int w = era && *era ? 196 : 104, x = W - 6 - w;
  CtUiMPanel(x, 6, w, 15, CT_UI_P_MESSAGE);
  if (era && *era) rbL1(x + 8, 10, 88, 7, CT_UI_C_TITLE, CT_UI_A_LEFT, era, 0);
  tmClock(h, t, sizeof t); rbText(W - 6 - 96, 10, 32, 7, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
  tmGold(h, t, sizeof t); rbL1(W - 6 - 60, 10, 53, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
}
// The frame of a page. `opt` = the menu's option it belongs to, -1 = none (shop, load, a new game); `dock` = the party
// stands at the foot (Time Egg). `part` = the list's share of the width, in hundredths.
static TmGeo tmPage(const CtMenuHost* h, int W, int opt, const char* title, int dock, int part, const char* hint) {
  TmGeo g; const int nar = rbNarrow(W); char t[32];
  if (tmEgg()) {
    const int nav = opt >= 0 && !nar, x0 = nav ? (W >= 480 ? W * 30 / 100 : 104) : nar ? 6 : W * 12 / 100, x1 = nav || nar ? W - 6 : W - W * 12 / 100, y0 = 25, y1 = dock ? 167 : 219;
    if (nav) tmNav(opt, 0);
    if (h) tmSeal(h, W, NULL);
    CtUiMPanel(x0, y0, x1 - x0, y1 - y0, CT_UI_P_MENU);
    rbL1(x0 + 8, y0 + 5, 80, 10, CT_UI_C_TITLE, CT_UI_A_LEFT, title, 0);
    tmRule(x0 + 6, y0 + 18, x1 - x0 - 12);
    const int mid = x0 + (x1 - x0) * part / 100;
    g.l = (Box){ x0 + 6, y0 + 22, mid, y1 - 5 }; g.d = (Box){ mid + 9, y0 + 22, x1 - 8, y1 - 5 };
    g.desc = (Box){ x0 + 84, y0 + 6, x1 - 8, y0 + 16 };
    if (hint && *hint) rbL1(g.desc.x0, g.desc.y0, tmW(g.desc), 7, CT_UI_C_DIM, CT_UI_A_RIGHT, hint, 0);
    return g;
  }
  const int m = nar ? 8 : 14, mid = m + (W - 2 * m - 6) * part / 100;
  rbL1(m + 2, 9, 128, 13, CT_UI_C_TITLE, CT_UI_A_LEFT, title, 0);
  CtUiMPanel(m, 28, mid - m, 168, CT_UI_P_MENU); CtUiMPanel(mid + 6, 28, W - m - mid - 6, 168, CT_UI_P_MENU);
  g.l = (Box){ m + 5, 34, mid - 5, 191 }; g.d = (Box){ mid + 14, 34, W - m - 8, 191 };
  g.desc = (Box){ m + 2, 203, W - m - 104, 213 };
  if (hint && *hint) rbL1(g.desc.x0, g.desc.y0, tmW(g.desc), 7, CT_UI_C_DIM, CT_UI_A_LEFT, hint, 0);
  if (h) {
    tmClock(h, t, sizeof t); rbText(W - m - 98, 203, 32, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
    tmGold(h, t, sizeof t); rbL1(W - m - 60, 203, 56, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
  }
  return g;
}
// What something does, over as many lines as it needs. `n` = the letters typed so far, -1 = all.
static int tmDesc(Box b, int y, const char* s, int n, int rows) {
  char u[400]; int k;
  if (!CtUiDescLine(s, n, u, (int)sizeof u)) return 0;
  rbWrapLiteral = 1; k = rbWrap(b.x0, y, tmW(b), 7, 10, rows, CT_UI_C_NORMAL, u); rbWrapLiteral = 0;
  return k;
}
static void tmScroll(Box l, int y, int hh, int rows, int n, int at) {
  if (n <= rows) return;
  if (at > 0) CtUiMCursor(l.x1 - 7, y - 5, CT_UI_K_SCROLL_UP);
  if (at + rows < n) CtUiMCursor(l.x1 - 7, y + hh - 4, CT_UI_K_SCROLL_DOWN);
}
static void tmPair(int x, int y, int w, const char* name, const char* v, int col) {
  rbText(x, y, w - 40, 7, CT_UI_C_DIM, CT_UI_A_LEFT, name); rbL1(x + w - 64, y, 64, 7, col, CT_UI_A_RIGHT, v, 1);
}

// ---- Main ----
static void tmMain(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int sel = s->selChar >= 0 ? s->selChar : h->mem[0x2980] & 7; int slot = -1; CtMenuPanel p; char t[32];
  for (int k = 0; k < 3 && s->opt == 0; k++) if (CtMenuPanelData(h->mem, k, &p) && p.charId == sel) slot = k;
  if (tmEgg()) {
    tmNav(s->opt, 1); tmSeal(h, W, s->era); tmDock(h, fb, W, s, 0, slot, 0);
    rbL1(14, 134, rbNarrow(W) ? 128 : 176, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbHint(s->opt), 0);
    return;
  }
  const int nar = rbNarrow(W), w = nar ? 146 : 164, x = W - 14 - w, m = nar ? 10 : 18;
  if (s->era && *s->era) rbL1(m, 14, 160, 14, CT_UI_C_TITLE, CT_UI_A_LEFT, s->era, 0);
  tmClock(h, t, sizeof t); rbText(x + w - 104, 17, 32, 8, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
  tmGold(h, t, sizeof t); rbL1(x + w - 64, 17, 64, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
  for (int i = 0; i < 6; i++) {
    const int y = 62 + i * 19, on = i == s->opt;
    tmRow(m - 4, m + 92, y, 17, on, 1);
    rbL1(m + 7, y + 3, 80, 11, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(i), 0);
  }
  rbL1(m, 203, 176, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbHint(s->opt), 0);
  for (int k = 0; k < 3; k++) if (tmPartyMember(h, s, k, &p)) tmMember(h, fb, &p, x, 62 + k * 50, w, 46, k == slot, 0, TM_CARD, 0);
}
// The party as rows of the Abalone's detail window (who receives the item or the tech).
static void tmPartyRows(const CtMenuHost* h, uint8_t* fb, Box b, int y, const CtMenuWideState* s, int slot) {
  const int hh = (b.y1 - y) / 3 > 34 ? 34 : (b.y1 - y) / 3;
  for (int k = 0; k < 3; k++) {
    CtMenuPanel p; const int on = k == slot || (s->target && s->all);
    if (!tmPartyMember(h, s, k, &p)) continue;
    tmMember(h, fb, &p, b.x0 - 4, y + k * hh, tmW(b) + 8, hh - 2, on, on, TM_PLAIN, 0);
    tmPop(s, k, b.x0, y + k * hh - 4, tmW(b));
  }
}

// ---- Items ----
static void tmItem(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int egg = tmEgg(), nar = rbNarrow(W), tgt = s->target && s->cell >= 0x0C && s->cell < 0x0F ? s->cell - 0x0C : -1;
  TmGeo g = tmPage(h, W, 1, rbOption(1), 1, 58, NULL); char a[48], nm[32], cat[24], v[12], desc[64];
  const int ax = egg ? g.desc.x1 - 146 : g.l.x0, ay = egg ? g.desc.y0 - 2 : g.l.y0, aw = egg ? 72 : (tmW(g.l) - 4) / 2;
  for (int k = 0; k < 2; k++) {                                // the game's two actions
    char u[200]; uint8_t l1[160]; gameLabel(h, 0x0C, k, k ? "Organize" : "Use/Move", a, sizeof a); uiUtf8(l1, toLatin1(a, 1, l1, sizeof l1), u, sizeof u);
    tmTab(ax + k * (aw + 2), ay, aw, s->cell == 0x0A + k && !s->target, 1, u);
  }
  const int top = egg ? g.l.y0 : g.l.y0 + 15, rh = (g.l.y1 - top) / 10;
  int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
  for (int r = 0; r < 10; r++) {
    const int slot = s->scroll + r, y = top + r * rh, on = r == s->cell && !s->target, ty = y + (rh - 8) / 2; long rec;
    if (slot < 0 || slot >= 0xF2) continue;
    tmRow(g.l.x0, g.l.x1, y, rh, on, 1);
    if (slot == s->picked && s->pickBlink) CtUiMCursor(g.l.x0 + 3, y + rh / 2 - 4, CT_UI_K_ARROW);
    if (!ids[slot]) continue;
    rec = 0x0C0B5EL + 11L * ids[slot];
    CtMenuItemName(h->rom, h->romLen, ids[slot], nm, sizeof nm);
    if (h->rom && h->romLen > rec) gameGlyph(h, fb, h->rom[rec], g.l.x0 + 11, ty);
    rbL1(g.l.x0 + 22, ty, nar ? 80 : tmW(g.l) - 88, 8, CtMenuItemUsable(ids[slot]) ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, nm, 1);
    if (!nar && CtMenuItemCatName(h->rom, h->romLen, ids[slot], cat, sizeof cat)) rbL1(g.l.x1 - 70, ty + 1, 40, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, cat, 1);
    snprintf(v, sizeof v, "%d", cnts[slot]); rbText(g.l.x1 - 28, ty, 18, 8, CT_UI_C_NORMAL, CT_UI_A_RIGHT, v);
  }
  tmScroll(g.l, top, 10 * rh, 10, 0xF2, s->scroll);
  int y = g.d.y0 + 2;
  if (s->descN > 0 && CtMenuItemDescText(s->descId, desc, sizeof desc)) {
    CtMenuItemName(h->rom, h->romLen, s->descId, nm, sizeof nm);
    rbL1(g.d.x0, y, tmW(g.d), 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nm, 1);
    if (CtMenuItemCatName(h->rom, h->romLen, s->descId, cat, sizeof cat)) rbL1(g.d.x0, y + 12, tmW(g.d), 6, CT_UI_C_DIM, CT_UI_A_LEFT, cat, 1);
    tmRule(g.d.x0, y + 21, tmW(g.d));
    tmDesc(g.d, y + 25, desc, s->descN, egg ? 6 : 3);
  }
  if (egg) tmDock(h, fb, W, s, 0, tgt, 1); else tmPartyRows(h, fb, g.d, g.d.y0 + 60, s, tgt);
}

// ---- Equip ----
// The Abalone's member window: three plain rows over the list. Returns the line under it.
static int tmMembers(const CtMenuHost* h, uint8_t* fb, Box l, const CtMenuWideState* s) {
  const int rh = 19; CtMenuPanel p; char t[24];
  for (int r = 0; r < 3; r++) {
    if (!tmRoster(h, s, r, &p)) continue;
    const int y = l.y0 + r * rh, on = r == s->memRow, face = tmHasFace(p.charId, rh - 3) ? rh - 3 : 0;
    if (on && !s->sub) tmRow(l.x0, l.x1, y, rh - 1, 1, 1);
    if (face) tmFace(h, fb, p.charId, l.x0 + 10, y + 1, face);
    rbL1(l.x0 + 14 + face, y + 5, 72, 8, on && s->sub ? CT_UI_C_HIGHLIGHT : on || !s->sub ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, p.name ? p.name : "", 1);
    snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv); rbText(l.x1 - 44, y + 5, 32, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  }
  tmScroll(l, l.y0 + 2, 3 * rh - 2, 3, tmRosterCount(h, s), s->memScroll);
  tmRule(l.x0, l.y0 + 3 * rh + 1, tmW(l));
  return l.y0 + 3 * rh + 4;
}
static void tmStats(const uint8_t now[11], const uint8_t neu[11], int cmp, Box d, int y, int step) {
  static const uint8_t ordem[9] = { 7, 8, 0, 1, 2, 3, 4, 5, 6 };   // attack and defence first
  const int w = tmW(d); char v[8];
  for (int r = 0; r < 9; r++) {
    const int i = ordem[r], yy = y + r * step + (r > 1 ? 2 : 0), dif = cmp && neu[i] != now[i];
    if (i >= 7) rbText(d.x0, yy, w - 56, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, i == 7 ? rbWord("menu.rebirth.ataque", "Ataque") : rbWord("menu.rebirth.defesa", "Defesa"));
    else rbL1(d.x0, yy, w - 56, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbStat(i), 0);
    snprintf(v, sizeof v, "%d", now[i]);
    if (!dif) { rbText(d.x1 - 24, yy, 24, 7, CT_UI_C_NORMAL, CT_UI_A_RIGHT, v); continue; }
    rbText(d.x1 - 56, yy, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, v);
    rbText(d.x1 - 31, yy, 8, 7, CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
    snprintf(v, sizeof v, "%d", neu[i]); rbText(d.x1 - 24, yy, 24, 7, neu[i] > now[i] ? CT_UI_C_CYAN : CT_UI_C_LOW, CT_UI_A_RIGHT, v);
  }
}
static void tmEquip(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  static const char* const key[4] = { "menu.rebirth.arma", "menu.rebirth.elmo", "menu.rebirth.armadura", "menu.rebirth.acessorio" };
  static const char* const nome[4] = { "Arma", "Elmo", "Armadura", "Acess\xC3\xB3rio" };
  const int egg = tmEgg(), ch = s->selChar & 7, cand = s->sub == 2 && s->cand && s->cell >= 0 && s->cell < s->n ? s->cand[s->cell] : -1;
  const uint8_t* sh = h->mem + 0x2600 + (size_t)ch * 0x50; char t[48], desc[64]; CtMenuPanel p;
  const int id = s->sub == 2 ? cand : s->sub == 1 ? sh[kGear[s->slot]] : -1, has = id > 0 && CtMenuEquipDesc(id, desc, sizeof desc) > 0;
  TmGeo g = tmPage(h, W, s->shop ? -1 : 0, rbOption(0), 1, 56, has ? NULL : rbHint(0));
  if (has) rbVwf(g.desc.x0, g.desc.y0, tmW(g.desc), 7, CT_UI_C_NORMAL, egg ? CT_UI_A_RIGHT : CT_UI_A_LEFT, desc);
  if (s->sub < 2) {
    const int y0 = egg ? g.l.y0 : tmMembers(h, fb, g.l, s), rh = (g.l.y1 - y0) / 4;
    for (int i = 0; i < 4; i++) {                              // what is worn, slot by slot
      const int y = y0 + i * rh, on = s->sub == 1 && i == s->slot, ty = y + (rh - 18) / 2;
      tmRow(g.l.x0, g.l.x1, y, rh - 1, on, 1);
      rbText(g.l.x0 + 11, ty, 80, 6, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(key[i], nome[i]));
      rbPiece(h, fb, sh[kGear[i]], g.l.x0 + 11, ty + 9, tmW(g.l) - 30, CT_UI_C_NORMAL);
    }
  } else {                                                     // the pieces that fit the slot, under the one in use
    const int top = g.l.y0 + 14, rh = (g.l.y1 - top) / 8;
    rbPiece(h, fb, sh[kGear[s->slot]], g.l.x0 + 11, g.l.y0 + 1, tmW(g.l) - 64, CT_UI_C_HIGHLIGHT);
    rbText(g.l.x1 - 42, g.l.y0 + 2, 32, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, rbWord("menu.rebirth.em_uso", "Em uso"));
    tmRule(g.l.x0, g.l.y0 + 12, tmW(g.l));
    for (int r = 0; r < 8 && s->scroll + r < s->n; r++) {
      const int k = s->scroll + r, y = top + r * rh, on = k == s->cell, ty = y + (rh - 8) / 2;
      tmRow(g.l.x0, g.l.x1, y, rh, on, 1);
      rbPiece(h, fb, s->cand[k], g.l.x0 + 11, ty, tmW(g.l) - 50, CT_UI_C_NORMAL);
      snprintf(t, sizeof t, "%d", s->cnt[k]); rbText(g.l.x1 - 28, ty, 18, 8, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    }
    tmScroll(g.l, top, 8 * rh, 8, s->n, s->scroll);
  }
  uint8_t now[11], neu[11], tmp[0x50];
  for (int i = 0; i < 11; i++) now[i] = neu[i] = sh[0x36 + i];
  if (cand >= 0) { memcpy(tmp, sh, sizeof tmp); tmp[kGear[s->slot]] = (uint8_t)cand; CtMenuRecalcDerived(tmp, neu); }
  int y = g.d.y0;
  if (rbPanelOf(h, ch, &p)) {
    const int k = egg ? 0 : 38, xp = sh[0x13] | sh[0x14] << 8 | sh[0x15] << 16, next = sh[0x2B] | sh[0x2C] << 8;
    if (k) tmFace(h, fb, ch, g.d.x0, y, k);
    const int x = g.d.x0 + (k ? k + 6 : 0);
    if (!egg) {
      rbL1(x, y + 1, g.d.x1 - x - 26, 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, p.name ? p.name : "", 1);
      snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv); rbText(g.d.x1 - 24, y + 2, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
      snprintf(t, sizeof t, "%s %d/%d", rbWord("menu.grupo.hp", L.pv), p.hp, neu[9] | neu[10] << 8); rbText(x, y + 13, g.d.x1 - x, 6, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
      snprintf(t, sizeof t, "%s %d/%d", rbWord("menu.grupo.mp", L.pm), p.mp, p.mpMax); rbText(x, y + 22, g.d.x1 - x, 6, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
    }
    if (p.lv < 99) snprintf(t, sizeof t, "EXP %d / %d", xp, xp + next); else snprintf(t, sizeof t, "EXP %d", xp);
    rbText(x, y + (egg ? 1 : 31), g.d.x1 - x, 6, CT_UI_C_DIM, CT_UI_A_LEFT, t);
    y += egg ? 12 : 44;
    tmRule(g.d.x0, y - 2, tmW(g.d));
  }
  tmStats(now, neu, cand >= 0, g.d, y + 2, egg ? 11 : 12);
  if (egg) tmDock(h, fb, W, s, 1, s->memRow, !s->sub);
}

// ---- Techs ----
static void tmTech(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  static const char* const key[3] = { "menu.rebirth.simples", "menu.rebirth.duplas", "menu.rebirth.triplas" };
  static const char* const nome[3] = { "Simples", "Duplas", "Triplas" };
  const int egg = tmEgg(), ch = s->selChar & 7; char t[64], nm[32], desc[64];
  TmGeo g = tmPage(h, W, 2, rbOption(2), 1, 54, s->sub ? NULL : rbHint(2));
  int ids[64], mp[64], grp[64], dim[64], n = CtMenuTechList(h, ch, s->tab, ids, mp, grp, dim, 64);
  const int cur = s->sub && s->cell >= 0 && s->cell < n ? s->cell : -1, ty0 = egg ? g.l.y0 : tmMembers(h, fb, g.l, s), tw = tmW(g.l) / 3;
  for (int i = 0; i < 3; i++) tmTab(g.l.x0 + i * tw, ty0, tw - 2, i == s->tab, 0, rbWord(key[i], nome[i]));   // Left / Right
  const int top = ty0 + 14, rh = (g.l.y1 - top) / 8;
  for (int r = 0; r < 8 && s->scroll + r < n; r++) {
    const int k = s->scroll + r, y = top + r * rh, on = k == cur, ty = y + (rh - 8) / 2, col = dim[k] ? CT_UI_C_DIM : CT_UI_C_NORMAL; const long rec = 0x0C15C4L + 11L * ids[k];
    tmRow(g.l.x0, g.l.x1, y, rh, on, s->sub == 1);
    if (h->rom && h->romLen > rec && CtRomByte(h->rom, 0x400000L, rec) == 0x2F) gameGlyph(h, fb, 0x2F, g.l.x0 + 11, ty);
    CtMenuTechName(h->rom, h->romLen, ids[k], nm, sizeof nm); rbL1(g.l.x0 + 22, ty, tmW(g.l) - 66, 8, col, CT_UI_A_LEFT, nm, 1);
    snprintf(t, sizeof t, "%d %s", mp[k], rbWord("menu.grupo.mp", L.pm)); rbText(g.l.x1 - 42, ty, 32, 7, dim[k] ? CT_UI_C_DIM : CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
  }
  tmScroll(g.l, top, 8 * rh, 8, n, s->scroll);
  int y = g.d.y0 + 1; CtMenuPanel p, q; int c = 0; const uint8_t* const m = h->mem;
  if (cur >= 0) {
    CtMenuTechName(h->rom, h->romLen, ids[cur], nm, sizeof nm);
    rbL1(g.d.x0, y, tmW(g.d), 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nm, 1);
    if (dim[cur] && s->tab == 0) {                             // the points it still needs, as the sheet says
      const uint8_t* sh = m + 0x2600 + (size_t)ch * 0x50;
      snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.faltam", "Pontos que faltam:"), sh[0x2D] | sh[0x2E] << 8);
      rbText(g.d.x0, y + 12, tmW(g.d), 6, CT_UI_C_LOW, CT_UI_A_LEFT, t);
    } else {
      snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.custo", "Custo"), mp[cur]); rbText(g.d.x0, y + 12, tmW(g.d), 6, CT_UI_C_DIM, CT_UI_A_LEFT, t);
    }
    tmRule(g.d.x0, y + 21, tmW(g.d));
    if (CtMenuTechDesc(ids[cur], desc, sizeof desc) > 0) tmDesc(g.d, y + 25, desc, -1, 2);
  }
  if (s->sub == 2) {                                           // who receives it
    CtMenuWideState st = *s; st.all = cur >= 0 && CtMenuTechAllParty(ids[cur]);
    if (egg) tmDock(h, fb, W, &st, 0, s->slot, 1); else tmPartyRows(h, fb, g.d, g.d.y0 + 58, &st, s->slot);
    if (!egg) return;
  } else if (egg) tmDock(h, fb, W, s, 1, s->memRow, !s->sub);
  // who performs it: the caster first, then the partners, with what each one spends
  const int mask = cur >= 0 && h->rom && h->romLen > 0x0C2963L + grp[cur] ? CtRomByte(h->rom, 0x400000L, 0x0C2963L + grp[cur]) : 0;
  y = g.d.y0 + (cur >= 0 ? 50 : 1); const int ph = egg ? 20 : 30;
  for (int pass = 0; pass < 2 && cur >= 0; pass++) for (int k = 0; k < 9 && c < 3; k++)
    if (CtMenuPanelData(m, k, &q) && (pass ? q.charId != ch && (mask & 0x80 >> q.charId) : q.charId == ch)) {
      const int yy = y + c++ * ph, f = tmHasFace(q.charId, ph - 4) ? ph - 4 : 0, cost = CtMenuTechMp(q.charId, ids[cur], s->tab, m[0x2600 + (size_t)q.charId * 0x50 + 0x2A]);
      if (f) tmFace(h, fb, q.charId, g.d.x0, yy + 1, f);
      rbL1(g.d.x0 + f + (f ? 5 : 0), yy + (ph - 9) / 2, 56, 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, q.name ? q.name : "", 1);
      snprintf(t, sizeof t, "%d/%d", cost, q.mp);              // what it costs over what there is: red when it is not enough
      rbText(g.d.x1 - 40, yy + (ph - 9) / 2, 40, 7, cost > q.mp ? CT_UI_C_WARN : CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
    }
  if (cur < 0 && !egg && rbPanelOf(h, ch, &p)) tmMember(h, fb, &p, g.d.x0 - 4, g.d.y0, tmW(g.d) + 8, 46, 0, 0, TM_PLAIN, 0);
}

// ---- The party ----
static void tmForm(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const char* hint = s->picked >= 0 ? rbWord("menu.rebirth.trocar_com", "Escolha com quem trocar") : rbWord("menu.rebirth.trocar", "Escolha quem vai trocar de lugar");
  TmGeo g = tmPage(h, W, s->sub ? -1 : 4, rbOption(4), 0, 50, hint); CtMenuPanel p;
  for (int c = 0; c < 2; c++) {
    Box b = c ? g.d : g.l; const int n = c ? 6 : 3; int have = 0, row = 0;
    if (c && !s->sub) break;
    for (int i = 0; i < n; i++) have += !(h->mem[0x2980 + c * 3 + i] & 0x80);
    tmHeading(b.x0 + (c ? 0 : 4), b.y0, tmW(b) - 8, c ? rbWord("menu.rebirth.reserva", "Reserva") : rbWord("menu.rebirth.no_grupo", "No grupo"));
    tmRule(b.x0, b.y0 + 10, tmW(b));
    int rh = have ? (b.y1 - b.y0 - 13) / have : 0; if (rh > 46) rh = 46;
    for (int i = 0; i < n; i++) {
      const int slot = c * 3 + i;
      if (h->mem[0x2980 + slot] & 0x80 || !CtMenuPanelData(h->mem, slot, &p)) continue;
      const int on = slot == s->cell, up = slot == s->picked, lock = slot < 3 && h->glb && (h->glb[0x01DF] & (0x80 >> p.charId)), y = b.y0 + 13 + row++ * rh;
      tmMember(h, fb, &p, b.x0 - (c ? 4 : 0), y, tmW(b) + (c ? 4 : 0), rh - 1, on, on, TM_PLAIN, lock);
      if (up && !on && s->pickBlink) CtUiMCursor(b.x0 - (c ? 3 : -1), y + rh / 2 - 4, CT_UI_K_ARROW);
    }
  }
  if (!s->sub && s->cell >= 0 && CtMenuPanelData(h->mem, s->cell, &p)) {   // the X menu's page: the one pointed at
    const uint8_t* sh = h->mem + 0x2600 + (size_t)p.charId * 0x50;
    rbL1(g.d.x0, g.d.y0, tmW(g.d), 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, p.name ? p.name : "", 1);
    tmRule(g.d.x0, g.d.y0 + 12, tmW(g.d));
    tmStats(sh + 0x36, sh + 0x36, 0, g.d, g.d.y0 + 17, 14);
  }
}

// ---- Save and load ----
static void tmSaves(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int load = s->screen == 7, nar = rbNarrow(W), page = CtMenuSavePageShown(); char t[96], u[96];
  TmGeo g = tmPage(load ? NULL : h, W, load ? -1 : 5, load ? rbWord("menu.rebirth.carregar", "Carregar") : rbOption(5), 0, 55,
                   s->prompt ? NULL : load ? rbWord("menu.rebirth.dica_carregar", "Escolha o jogo para continuar") : rbWord("menu.rebirth.dica_salvar", "Escolha onde salvar"));
  int top = g.l.y0;
  if (page >= 0) {                                             // the nine slots, three a page: Left / Right
    const int w = tmW(g.l) / 3;
    for (int i = 0; i < 3; i++) { snprintf(t, sizeof t, "%d - %d", i * 3 + 1, i * 3 + 3); tmTab(g.l.x0 + i * w, top, w - 2, i == page, 0, t); }
    top += 14;
  }
  if (load) {
    const int on = s->cell == 3;
    tmRow(g.l.x0, g.l.x1, top, 13, on, 1); gameLabel(h, 0x15, 0, "New Game", t, sizeof t);
    rbL1(g.l.x0 + 12, top + 3, tmW(g.l) - 24, 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1); top += 15;
  }
  const int rh = (g.l.y1 - top) / 3;
  for (int i = 0; i < CT_MENU_SAVE_SLOTS; i++) {
    CtMenuSaveSummary v; const int y = top + i * rh, on = i == s->cell, x = g.l.x0 + 34, w = tmW(g.l) - 38;
    const int used = CtMenuSaveSlot(h, i, &v) && CtMenuSaveSlotValid(h->sram, h->sramLen, i);
    tmRow(g.l.x0, g.l.x1, y, rh - 1, on, !s->prompt);
    if (i) tmRule(g.l.x0, y - 1, tmW(g.l));
    snprintf(t, sizeof t, "%d", i + 1 + (page < 0 ? 0 : page * 3)); rbText(g.l.x0 + 9, y + rh / 2 - 9, 20, 15, used ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, t);
    const char* c = CtMenuLoaderChapter(used ? h->sram[CtMenuSaveSlotBase(i) + 0x0603] : 0, used);
    const int y0 = y + (rh - 33) / 2;
    rbVwf(x, used ? y0 : y + rh / 2 - 5, w, 8, used ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, c);
    if (!used) continue;
    rbVwf(x, y0 + 12, w - 34, 7, CT_UI_C_DIM, CT_UI_A_LEFT, CtMenuLoaderEra(v.locId));
    snprintf(t, sizeof t, "%02d:%02d", v.hh, v.mm); rbText(g.l.x1 - 40, y0 + 12, 32, 7, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    const char* d = CtMenuSaveDateShown(i); rbText(x, y0 + 23, w, 6, CT_UI_C_DIM, CT_UI_A_LEFT, *d ? d : "--/--/---- --:--");
  }
  if (s->cell < 0 || s->cell >= CT_MENU_SAVE_SLOTS) return;
  CtMenuHost hp = *h; CtMenuSaveSummary v; if (h->sramPanel) hp.sram = h->sramPanel;
  const int used = CtMenuSaveSlot(&hp, s->cell, &v) && CtMenuSaveSlotValid(hp.sram, hp.sramLen, s->cell), w = tmW(g.d); int y = g.d.y0 + 1;
  if (used) {
    rbVwf(g.d.x0, y, w, 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, CtMenuLoaderEra(v.locId)); tmRule(g.d.x0, y + 13, w);
    snprintf(t, sizeof t, "%02d:%02d", v.hh, v.mm); tmPair(g.d.x0, y + 17, w, rbWord("menu.rebirth.tempo", "Tempo"), t, CT_UI_C_NORMAL);
    gameLabel(h, 0x02, 1, "G", u, sizeof u); snprintf(t, sizeof t, "%d %s", v.gold, u); rbL1(g.d.x0, y + 28, w, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1);
    snprintf(t, sizeof t, "%s %d", nar ? "" : rbWord("menu.rebirth.salvo", "Vezes salvo:"), v.saveNo); rbText(g.d.x0 + w - 72, y + 28, 72, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  }
  y += 40;
  if (s->prompt) {                                             // the overwrite question, in the party's place
    rbWrap(g.d.x0, y + 6, w, 8, 11, 2, CT_UI_C_NORMAL, rbWord("menu.rebirth.apagar", "Substituir o jogo salvo?"));
    for (int k = 0; k < 2; k++) {
      const int on = s->prompt == 3 + k; tmRow(g.d.x0, g.d.x1, y + 34 + k * 17, 15, on, 1);
      gameLabel(h, 0x25, 3 + k, k ? "No" : "Yes", t, sizeof t); rbL1(g.d.x0 + 14, y + 38 + k * 17, w - 20, 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1);
    }
    return;
  }
  if (!used) return;
  const uint8_t* sr = hp.sram + CtMenuSaveSlotBase(s->cell); const int mh = (g.d.y1 - y) / 3; int n = 0;
  rbSheets = sr + 0x0200;
  for (int j = 0; j < 3; j++) {
    const int id = sr[0x0580 + j]; CtMenuPanel q; if (id & 0x80 || (id & 7) > 6) continue;
    const uint8_t* sh = sr + 0x0200 + (size_t)(id & 7) * 0x50; memset(&q, 0, sizeof q);
    q.charId = id & 7; q.lv = sh[0x12]; q.name = CtGetName(id & 7); q.hp = sh[3] | sh[4] << 8; q.mp = sh[7] | sh[8] << 8; q.mpMax = sh[9] | sh[10] << 8;
    q.hpMax = sh[0x3F] | sh[0x40] << 8; if (q.hpMax < q.hp) q.hpMax = sh[5] | sh[6] << 8;
    tmMember(h, fb, &q, g.d.x0 - 4, y + n++ * mh, w + 8, mh - 2, 0, 0, TM_PLAIN, 0);
  }
  rbSheets = NULL;
}

// ---- The shop ----
static void tmShop(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuShop* const p = s->shop; char t[96], gl[24], nm[32], desc[64];
  if (p->sub >= 6) {                                           // the equip sub-mode is the Equip page over the shop's lists
    CtMenuWideState e = *s; const int k = p->sub == 6 ? p->cell - 0x0C : p->member;
    if (k < 0 || k >= p->nRoster) return;
    e.sub = p->sub - 6; e.selChar = p->roster[k] & 7; e.slot = p->slot & 3;
    e.memScroll = p->nParty > 3 ? (k < 1 ? 0 : k > p->nParty - 2 ? p->nParty - 3 : k - 1) : 0; e.memRow = k - e.memScroll;
    e.cand = p->eqCand; e.cnt = p->eqCnt; e.n = p->eqCount; e.scroll = p->eqScroll; e.cell = p->eqScroll + p->cell - 4;
    tmEquip(h, fb, W, &e); return;
  }
  const int nar = rbNarrow(W), sell = p->sub == 3 || p->sub == 4 || (p->sub == 1 && p->cell == 9), open = p->sub != 1, many = p->sub >= 4;
  const uint32_t gold = h->mem[0x2C53] | h->mem[0x2C54] << 8 | (uint32_t)h->mem[0x2C55] << 16;
  TmGeo g = tmPage(h, W, -1, rbWord("menu.rebirth.loja", "Loja"), 0, 52,
                   many ? rbWord("menu.rebirth.dica_quantidade", "Esquerda e direita: 1   Cima e baixo: 10") : !open ? rbWord("menu.rebirth.dica_loja", "Baixo: equipar o grupo")
                   : sell ? rbWord("menu.rebirth.dica_vender", "Escolha o que vender") : rbWord("menu.rebirth.dica_comprar", "Escolha o que comprar"));
  const int lw = tmW(g.l), tab = lw / 2; gameLabel(h, 0x02, 1, "G", gl, sizeof gl);
  tmTab(g.l.x0, g.l.y0, tab - 2, !sell, !open, rbWord("menu.rebirth.comprar", "Comprar"));
  tmTab(g.l.x0 + tab, g.l.y0, tab - 2, sell, !open, rbWord("menu.rebirth.vender", "Vender"));
  rbText(g.l.x0 + 3, g.l.y0 + 15, lw - 8, 6, CT_UI_C_DIM, CT_UI_A_CENTER, rbWord("menu.rebirth.equipar_grupo", "Equipar o grupo"));
  tmRule(g.l.x0, g.l.y0 + 24, lw);
  uint8_t ids[257], cnt[257]; int n = 0;
  if (!sell) for (; n < p->nList && n < 32; n++) ids[n] = p->list[n];
  else if (open) for (; n < p->nSell && n < 256; n++) { ids[n] = p->sellId[n]; cnt[n] = p->sellCnt[n]; }
  else for (int x = 0; x < 256; x++) if (CtMenuShopSellable(h->rom, h->romLen, h->mem[0x2400 + x])) { ids[n] = h->mem[0x2400 + x]; cnt[n++] = h->mem[0x2500 + x]; }
  const int at = !open ? 0 : sell ? p->sellScroll : p->buyScroll, row = !open ? -1 : many ? (sell ? p->sellRow : p->buyRow) : p->cell, top = g.l.y0 + 27, rh = (g.l.y1 - top) / 8;
  for (int r = 0; r < 8 && at + r < n; r++) {
    const int id = ids[at + r], y = top + r * rh, on = r == row, ty = y + (rh - 8) / 2;
    const int price = sell ? CtMenuShopSellPrice(h->rom, h->romLen, id) : p->price[id], poor = !sell && (uint32_t)price > gold;
    tmRow(g.l.x0, g.l.x1, y, rh, on, !many);
    rbPiece(h, fb, id, g.l.x0 + 11, ty, sell ? lw - 88 : lw - 72, poor ? CT_UI_C_DIM : CT_UI_C_NORMAL);
    if (sell) { snprintf(t, sizeof t, "x%d", cnt[at + r]); rbText(g.l.x1 - 72, ty, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t); }
    snprintf(t, sizeof t, "%d %s", price, gl); rbL1(g.l.x1 - 48, ty, 40, 7, poor ? CT_UI_C_DIM : CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
  }
  if (!n) rbText(g.l.x0 + 11, top + 4, lw - 16, 8, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord("menu.rebirth.nada_vender", "Nada para vender"));
  tmScroll(g.l, top, 8 * rh, 8, n, at);
  const int id = open && row >= 0 && at + row < n ? ids[at + row] : 0, known = id && id == p->curId, w = tmW(g.d); int y = g.d.y0 + 1;
  if (!id) { tmPartyRows(h, fb, g.d, y, s, -1); return; }
  CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm); rbL1(g.d.x0, y, w, 9, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nm, 1); tmRule(g.d.x0, y + 13, w);
  if (CtMenuItemDescText(id, desc, sizeof desc) && desc[strspn(desc, " ")]) tmDesc(g.d, y + 17, desc, -1, 2);
  int have = 0; for (int x = 0; x < 256; x++) if (h->mem[0x2400 + x] == id) { have = h->mem[0x2500 + x]; break; }
  const int wear = CtMenuShopEquipMask(h->rom, h->romLen, id);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.na_bolsa", "Na bolsa:"), have); rbText(g.d.x0, y + 39, w / 2, 7, CT_UI_C_DIM, CT_UI_A_LEFT, t);
  if (wear && known) { snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.equipados", "Equipados:"), p->equipped); rbText(g.d.x0 + w / 2, y + 39, w / 2, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t); }
  y += 52;
  if (many) {                                                  // how many, and what it comes to
    const uint32_t end = sell ? gold + p->total : gold - p->total;
    rbText(g.d.x0, y, w, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, sell ? rbWord("menu.rebirth.vender_quantos", "Vender quantos?") : rbWord("menu.rebirth.comprar_quantos", "Comprar quantos?"));
    CtUiMPanel(g.d.x0 + 14, y + 13, w - 28, 22, CT_UI_P_SELECT);
    rbText(g.d.x0 + 20, y + 19, 16, 9, p->qty > 1 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xAB");
    rbText(g.d.x1 - 36, y + 19, 16, 9, p->qty + 1 < p->curMax1 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
    snprintf(t, sizeof t, "%d", p->qty); rbText(g.d.x0 + 36, y + 16, w - 72, 14, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
    static const char* const key[3] = { "menu.rebirth.preco", "menu.rebirth.total", "menu.rebirth.fica_com" };
    static const char* const nome[3] = { "Pre\xC3\xA7o", "Total", "Voc\xC3\xAA fica com" };
    for (int i = 0; i < 3; i++) {
      snprintf(t, sizeof t, "%u %s", (unsigned)(i == 0 ? (uint32_t)p->unit : i == 1 ? p->total : end > 9999999u ? 9999999u : end), gl);
      rbText(g.d.x0, y + 43 + i * 14, w - 60, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(key[i], nome[i]));
      rbL1(g.d.x1 - 56, y + 43 + i * 14, 56, 8, i == 1 ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t, 1);
    }
    return;
  }
  if (!wear) { tmPartyRows(h, fb, g.d, y, s, -1); return; }
  const int xd = g.d.x1 - 46, xa = xd - (nar ? 44 : 50), step = (g.d.y1 - y - 9) / 7;   // gear: what it would change on each member
  rbText(xa - 2, y, 48, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, rbWord("menu.rebirth.ataque", "Ataque")); rbText(xd - 2, y, 48, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, rbWord("menu.rebirth.defesa", "Defesa"));
  for (int k = 0; k < p->nRoster && k < 7; k++) {
    const int c = p->roster[k] & 7, yy = y + 10 + k * step, use = known && p->eqBy[k], can = (wear & (0x80 >> c)) != 0;
    rbL1(g.d.x0, yy, xa - g.d.x0, 7, use ? CT_UI_C_HIGHLIGHT : can ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, CtGetName(c), 1);
    if (!can) { rbText(xa + 28, yy, 18, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, "-"); rbText(xd + 28, yy, 18, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, "-"); continue; }
    rbChange(xa, yy, p->atkOld[k], known ? p->atkNew[k] : p->atkOld[k]); rbChange(xd, yy, p->defOld[k], known ? p->defNew[k] : p->defOld[k]);
  }
}

// ---- The settings ----
static void tmConfig(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const uint8_t* const c = h->mem + 0x0D86; const int edit = s->sub == 2; int cur = CT_MENU_CONFIG_ROWS - 1; char t[24]; (void)fb;
  if (!edit) for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) if (CtMenuConfigRowCell[i] == (s->cell == 5 ? 10 : s->cell)) cur = i;
  TmGeo g = tmPage(h, W, 3, rbOption(3), 0, 62, edit ? rbWord("menu.rebirth.dica_botoes", "Direita: trocar o bot\xC3\xA3o   B: pronto")
                   : cur == CT_MENU_CONFIG_ROWS - 1 && c[1] ? rbWord("menu.rebirth.dica_controle", "A: trocar os bot\xC3\xB5" "es   Esquerda: padr\xC3\xA3o")
                   : rbWord("menu.rebirth.dica_ajustes", "Esquerda e direita: mudar   B: voltar"));
  const int rh = (g.l.y1 - g.l.y0) / CT_MENU_CONFIG_ROWS, vw = rbNarrow(W) ? 66 : 74, vx = g.l.x1 - vw - 3;
  for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) {
    const int y = g.l.y0 + i * rh, on = i == cur, cell = CtMenuConfigRowCell[i], ty = y + (rh - 8) / 2, steps = cell == 10 ? c[5] : cell == 11 ? c[10] : cell == 6 ? c[6] : -1;
    tmRow(g.l.x0, g.l.x1, y, rh - 1, on, !edit);
    rbText(g.l.x0 + 11, ty, vx - g.l.x0 - 12, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord(rbAjuste[i].key, rbAjuste[i].nome));
    if (steps >= 0) for (int k = 0; k < 8; k++) {              // 1..8, the one in use lit
      snprintf(t, sizeof t, "%d", k + 1);
      rbText(vx + k * vw / 8, ty, 8, k == steps ? 9 : 6, k == steps ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_CENTER, t);
    } else rbText(vx, ty, vw, 7, on ? CT_UI_C_NORMAL : CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, rbAjusteValor(cell, c, t, sizeof t));
  }
  const int w = tmW(g.d); int y = g.d.y0 + 1;
  rbWrap(g.d.x0, y, w, 7, 10, 5, CT_UI_C_NORMAL, rbWord(rbAjuste[cur].kd, rbAjuste[cur].dica));
  static const char* const bk[6] = { "menu.ajustes.botao.confirmar", "menu.ajustes.botao.cancelar", "menu.ajustes.botao.menu", "menu.ajustes.botao.correr", "menu.ajustes.botao.mapa", "menu.ajustes.botao.teleporte" };
  static const char* const bn[6] = { "Confirmar", "Cancelar", "Menu", "Correr", "Mapa", "Trocar grupo" };
  y += 56; tmHeading(g.d.x0, y, w, rbWord("menu.rebirth.botoes", "Bot\xC3\xB5" "es")); tmRule(g.d.x0, y + 10, w); y += 13;
  const int bh = (g.d.y1 - y) / 6;
  for (int i = 0; i < 6; i++) {
    const int yy = y + i * bh, on = edit && s->cell == 15 + i, ty = yy + (bh - 8) / 2; const char a = CtMenuConfigButton(h->mem, i, 0), b = CtMenuConfigButton(h->mem, i, 1);
    tmRow(g.d.x0 - 6, g.d.x1 + 3, yy, bh, on, 1);
    rbText(g.d.x0 + (edit ? 5 : 0), ty, w - 32, 7, edit || c[1] ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(bk[i], bn[i]));
    snprintf(t, sizeof t, "%c", edit ? b : a); rbText(g.d.x1 - 18, ty, 16, 8, edit && a != b ? CT_UI_C_CYAN : CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, t);
  }
}

// ---- A new game: the battle mode and the name ----
static void tmModo(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuWideNome* const p = s->name; const int on = p->row == 1; char t[200]; (void)h; (void)fb;
  const char* const nome[2] = { CtTextoSistema("atb.ativo", "ACTIVE"), CtTextoSistema("atb.espera", "WAIT") };
  TmGeo g = tmPage(NULL, W, -1, CtTextoSistema("atb.titulo", "Battle Mode"), 0, 42, rbWord("menu.rebirth.dica_modo", "Cima e baixo: escolher   A: confirmar"));
  for (int i = 0; i < 2; i++) { const int y = g.l.y0 + 8 + i * 26; tmRow(g.l.x0, g.l.x1, y, 22, i == on, 1); rbText(g.l.x0 + 14, y + 6, tmW(g.l) - 18, 10, CT_UI_C_NORMAL, CT_UI_A_LEFT, nome[i]); }
  rbText(g.d.x0, g.d.y0 + 8, tmW(g.d), 11, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nome[on]);
  tmRule(g.d.x0, g.d.y0 + 24, tmW(g.d));
  rbWrap(g.d.x0, g.d.y0 + 32, tmW(g.d), 9, 14, 7, CT_UI_C_NORMAL, rbLinha(t, sizeof t, on ? CtTextoSistema("atb.espera.texto", p->wait) : CtTextoSistema("atb.ativo.texto", p->active)));
}
static void tmNome(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuWideNome* const p = s->name; const int at = p->pos < 5 ? p->pos : 4; char u[8], t[200];
  TmGeo g = tmPage(NULL, W, -1, rbWord("menu.rebirth.nome", "Nome"), 0, 32, p->msg ? rbWord("menu.rebirth.dica_comecar", "Qualquer bot\xC3\xA3o: come\xC3\xA7" "ar")
                   : rbWord("menu.rebirth.dica_nome", "A: p\xC3\xB4r a letra   B: apagar   Start: confirmar"));
  const int lw = tmW(g.l), cx = (g.l.x0 + g.l.x1) / 2, k = lw - 12 < 84 ? lw - 12 : 84;
  if (p->charId < 7 && tmHasFace(p->charId, 0)) tmFace(h, fb, p->charId, cx - k / 2, g.l.y0 + 4, k);
  else if (p->portrait) {                                      // (the Epoch, or no picture handed over: the game's portrait)
    const int w = p->portrait[0], hh = p->portrait[1], z = w * 2 <= lw ? 2 : 1;
    for (int j = 0; j < hh * z; j++) for (int i = 0; i < w * z; i++) px(fb, cx - w * z / 2 + i, g.l.y0 + 4 + j, p->portrait + 2 + ((size_t)(j / z) * w + i / z) * 3);
  }
  const int cel = (lw - 4) / 5;
  for (int i = 0; i < 5; i++) {                                // the letters so far
    const int x = cx - cel * 5 / 2 + i * cel, y = g.l.y1 - 44;
    if (i == at && !p->msg) CtUiMPanel(x, y, cel - 1, 20, CT_UI_P_SELECT); else tmRule(x + 1, y + 19, cel - 3);
    if (CtUiDecodeMenuCode(p->codes[i], u) && u[0] != ' ') CtUiMTextLiteral(x + (cel - 16) / 2, y + 3, 2, 13, CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
  }
  const int cw = tmW(g.d) / 10, rh = (g.d.y1 - g.d.y0 - 20) / 8, top = g.d.y0 + 20;
  rbText(g.d.x0, g.d.y0 + 3, tmW(g.d), 7, p->msg ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_LEFT, rbLinha(t, sizeof t, CtTextoSistema("nome.instrucao", p->prompt)));
  tmRule(g.d.x0, g.d.y0 + 15, tmW(g.d));
  for (int r = 0; r < 8; r++) for (int c = 0; c < 10; c++) {
    const int x = g.d.x0 + c * cw, y = top + r * rh, on = !p->msg && r == p->gridRow && c == p->gridCol, code = p->grid[r * 10 + c];
    const int esp = !CtUiDecodeMenuCode((uint8_t)code, u) || (u[0] == ' ' && !u[1]);
    if (on) CtUiMPanel(x, y, cw - 1, rh - 1, CT_UI_P_SELECT);
    if (!esp) CtUiMTextLiteral(x + (cw - 16) / 2, y + (rh - 10) / 2, 2, 9, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
    else if (r == 7) rbText(x - 1 + (cw - 24) / 2, y + (rh - 6) / 2, 24, 6, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, rbWord("menu.rebirth.espaco", "Esp."));
  }
}
static void (*const tmPages[11])(const CtMenuHost*, uint8_t*, int, const CtMenuWideState*) = { tmMain, tmEquip, tmItem, tmTech, tmConfig, tmForm, tmSaves, tmSaves, tmShop, tmModo, tmNome };
