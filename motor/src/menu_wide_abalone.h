// menu_wide_abalone.h -- the Abalone's own pages (docs/INTERFACES_ABALONE_TIME_EGG.md). Included after menu_wide_temas.h.
// No windows and no fixed columns: words on the scene, one thing at a time. The left column holds the step the player is
// in and is replaced by the next one (member -> piece -> candidates; item -> who receives it); what the thing does is a
// caption at the foot; the character stands in the middle. Only the picture: state, rows and cursor are the game's.
// Panel kinds here: MENU the column's soft shade (no edge), MESSAGE the caption's band, SELECT the choice, 7 a hairline.
static int abM(int W) { return rbNarrow(W) ? 10 : 20; }          // the picture's margin
static int abCol(int W) { return rbNarrow(W) ? 138 : 180; }      // the column's width
static Box abOpen(const CtMenuHost* h, int W, const char* title, int w) {   // title, clock and gold; the column's shade
  const int m = abM(W); char t[32];
  if (w > 0) CtUiMPanel(m - 8, 32, w + 16, 146, CT_UI_P_MENU);
  rbL1(m, 11, 144, 14, CT_UI_C_TITLE, CT_UI_A_LEFT, title, 0);
  if (h) {
    tmClock(h, t, sizeof t); rbText(W - m - 104, 14, 32, 8, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    tmGold(h, t, sizeof t); rbL1(W - m - 64, 14, 64, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
  }
  return (Box){ m, 36, m + w, 174 };
}
static void abBand(int W) { CtUiMPanel(0, 182, W, 42, CT_UI_P_MESSAGE); }
static void abHint(int W, const char* u) {                       // a word of help, in the caption's place
  abBand(W); rbL1(abM(W), 197, W - 2 * abM(W), 8, CT_UI_C_DIM, CT_UI_A_CENTER, u, 0);
}
static void abCaption(int W, const char* name, const char* desc, int n) {   // the thing's name and what it does
  char u[400]; const int m = abM(W);
  abBand(W);
  if (name) rbL1(m, 187, W - 2 * m, 9, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, name, 1);
  if (!desc || !CtUiDescLine(desc, n, u, (int)sizeof u)) return;
  CtUiMTextLiteral(m, 202, (W - 2 * m) / 8, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
}
static void abFigure(const CtMenuHost* h, uint8_t* fb, int id, int cx, int feet, int k) {   // the character, large
  if (tmHasFace(id, 0)) tmFace(h, fb, id, cx - k / 2, feet - k, k); else rbSprite(h, fb, id, cx, feet, 2);
}
static void abPerson(const CtMenuHost* h, uint8_t* fb, const CtMenuPanel* p, Box b, int y, int hh, int on, int dim) {
  const int k = tmHasFace(p->charId, hh - 6) ? hh - 6 : 0, x = b.x0 + 12, tx = x + (k ? k + 7 : 0); char t[40];
  const int col = dim ? CT_UI_C_DIM : CT_UI_C_NORMAL;
  tmRow(b.x0, b.x1, y, hh - 2, on, 1);
  if (k) tmFace(h, fb, p->charId, x, y + 2, k);
  rbL1(tx, y + 3, b.x1 - tx - 30, 10, on ? CT_UI_C_HIGHLIGHT : col, CT_UI_A_LEFT, p->name ? p->name : "", 1);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p->lv); rbText(b.x1 - 30, y + 5, 26, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  snprintf(t, sizeof t, "%s %d/%d", rbWord("menu.grupo.hp", L.pv), p->hp, p->hpMax); rbText(tx, y + 16, 64, 7, col, CT_UI_A_LEFT, t);
  snprintf(t, sizeof t, "%s %d/%d", rbWord("menu.grupo.mp", L.pm), p->mp, p->mpMax);
  if (hh >= 34 && b.x1 - tx < 112) rbText(tx, y + 26, 64, 7, CT_UI_C_CYAN, CT_UI_A_LEFT, t); else rbText(b.x1 - 52, y + 16, 48, 7, CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
}
static void abReceivers(const CtMenuHost* h, uint8_t* fb, Box b, const CtMenuWideState* s, int slot) {   // the column: who receives it
  for (int k = 0; k < 3; k++) {
    CtMenuPanel p; if (!tmPartyMember(h, s, k, &p)) continue;
    abPerson(h, fb, &p, b, b.y0 + 2 + k * 45, 42, k == slot || s->all, 0);
    tmPop(s, k, b.x0, b.y0 + 2 + k * 45 + 28, tmW(b) - 6);
  }
}
static void abMembers(const CtMenuHost* h, uint8_t* fb, Box b, const CtMenuWideState* s) {   // the column: whose page
  CtMenuPanel p;
  for (int r = 0; r < 3; r++) if (tmRoster(h, s, r, &p)) abPerson(h, fb, &p, b, b.y0 + 2 + r * 45, 42, r == s->memRow, 0);
  tmScroll(b, b.y0 + 4, 132, 3, tmRosterCount(h, s), s->memScroll);
}

static void abMain(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int m = abM(W), cw = (W - 2 * m) / 6; CtMenuPanel p;
  Box b = abOpen(h, W, s->era && *s->era ? s->era : "", 0); b.x1 = b.x0 + (rbNarrow(W) ? 138 : 150);
  for (int k = 0; k < 3; k++) if (tmPartyMember(h, s, k, &p)) {   // the party, words only
    const int y = 44 + k * 38; abPerson(h, fb, &p, (Box){ b.x0 - 12, 0, b.x1, 0 }, y, 36, 0, 0);
  }
  abBand(W);
  for (int i = 0; i < 6; i++) {                                  // the options, one line along the foot
    const int on = i == s->opt, x = m + i * cw;
    if (on) CtUiMPanel(x + 2, 185, cw - 4, 18, CT_UI_P_SELECT);
    rbL1(x, on ? 188 : 190, cw, on ? 11 : 9, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, rbOption(i), 0);
  }
  rbL1(m, 208, W - 2 * m, 7, CT_UI_C_DIM, CT_UI_A_CENTER, rbHint(s->opt), 0);
}

static void abItem(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int tgt = s->target && s->cell >= 0x0C && s->cell < 0x0F ? s->cell - 0x0C : -1, w = rbNarrow(W) ? 178 : 210;
  char a[48], nm[32] = "", v[12], desc[64] = ""; Box b = abOpen(h, W, rbOption(1), w);
  if (s->descN > 0 && CtMenuItemDescText(s->descId, desc, sizeof desc)) CtMenuItemName(h->rom, h->romLen, s->descId, nm, sizeof nm);
  if (s->target) { abReceivers(h, fb, b, s, tgt); abCaption(W, nm, desc, s->descN); return; }
  for (int k = 0; k < 2; k++) {                                  // the game's two actions, at the title's right
    char u[200]; uint8_t l1[160]; const int on = s->cell == 0x0A + k, x = abM(W) + 74 + k * 66;
    gameLabel(h, 0x0C, k, k ? "Organize" : "Use/Move", a, sizeof a); uiUtf8(l1, toLatin1(a, 1, l1, sizeof l1), u, sizeof u);
    if (on) CtUiMPanel(x, 11, 64, 15, CT_UI_P_SELECT);
    if (x + 64 < W - abM(W) - 100) rbText(x, 15, 64, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, u);
    else if (on) rbText(x, 15, 64, 7, CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
  }
  int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
  for (int r = 0; r < 10; r++) {
    const int slot = s->scroll + r, y = b.y0 + r * 14, on = r == s->cell; long rec;
    if (slot < 0 || slot >= 0xF2) continue;
    tmRow(b.x0, b.x1, y, 13, on, 1);
    if (slot == s->picked && s->pickBlink) CtUiMCursor(b.x0 + 3, y + 3, CT_UI_K_ARROW);
    if (!ids[slot]) continue;
    rec = 0x0C0B5EL + 11L * ids[slot]; CtMenuItemName(h->rom, h->romLen, ids[slot], nm, sizeof nm);
    if (h->rom && h->romLen > rec) gameGlyph(h, fb, h->rom[rec], b.x0 + 12, y + 3);
    rbL1(b.x0 + 24, y + 2, w - 60, 9, CtMenuItemUsable(ids[slot]) ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, nm, 1);
    snprintf(v, sizeof v, "%d", cnts[slot]); rbText(b.x1 - 28, y + 2, 18, 9, CT_UI_C_NORMAL, CT_UI_A_RIGHT, v);
  }
  tmScroll(b, b.y0, 140, 10, 0xF2, s->scroll);
  abCaption(W, NULL, desc[0] ? desc : NULL, s->descN);
  if (s->descN > 0 && desc[0] && CtMenuItemCatName(h->rom, h->romLen, s->descId, nm, sizeof nm)) rbL1(abM(W), 189, W - 2 * abM(W), 7, CT_UI_C_DIM, CT_UI_A_CENTER, nm, 1);
}

static void abEquip(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  static const char* const key[4] = { "menu.rebirth.arma", "menu.rebirth.elmo", "menu.rebirth.armadura", "menu.rebirth.acessorio" };
  static const char* const nome[4] = { "Arma", "Elmo", "Armadura", "Acess\xC3\xB3rio" };
  const int nar = rbNarrow(W), ch = s->selChar & 7, w = nar ? 138 : 134, cand = s->sub == 2 && s->cand && s->cell >= 0 && s->cell < s->n ? s->cand[s->cell] : -1;
  const uint8_t* sh = h->mem + 0x2600 + (size_t)ch * 0x50; char t[48], nm[32] = "", desc[64] = ""; CtMenuPanel p;
  const int id = s->sub == 2 ? cand : s->sub == 1 ? sh[kGear[s->slot]] : -1;
  Box b = abOpen(h, W, s->sub == 2 ? rbWord(key[s->slot & 3], nome[s->slot & 3]) : rbOption(0), w);
  Box d = { W - abM(W) - 104, 44, W - abM(W), 174 };
  if (rbPanelOf(h, ch, &p)) {                                    // the character in the middle, the name at the feet
    const int cx = nar ? 0 : (b.x1 + d.x0) / 2, xp = sh[0x13] | sh[0x14] << 8 | sh[0x15] << 16, next = sh[0x2B] | sh[0x2C] << 8;
    if (cx) {
      abFigure(h, fb, ch, cx, 134, 92);
      rbL1(cx - 48, 138, 96, 11, CT_UI_C_NORMAL, CT_UI_A_CENTER, p.name ? p.name : "", 1);
      snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv); rbText(cx - 32, 152, 64, 7, CT_UI_C_DIM, CT_UI_A_CENTER, t);
      if (p.lv < 99) snprintf(t, sizeof t, "EXP %d / %d", xp, xp + next); else snprintf(t, sizeof t, "EXP %d", xp);
      rbText(cx - 48, 162, 96, 6, CT_UI_C_DIM, CT_UI_A_CENTER, t);
      tmExp(h, &p, cx - 30, 172, 60);
    }
  }
  if (!s->sub) abMembers(h, fb, b, s);
  else if (s->sub == 1) for (int i = 0; i < 4; i++) {
    const int y = b.y0 + 2 + i * 34, on = i == s->slot;
    tmRow(b.x0, b.x1, y, 31, on, 1);
    rbText(b.x0 + 12, y + 4, 80, 6, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(key[i], nome[i]));
    rbPiece(h, fb, sh[kGear[i]], b.x0 + 12, y + 14, w - 22, CT_UI_C_NORMAL);
  } else {
    for (int r = 0; r < 9 && s->scroll + r < s->n && r < 8; r++) {
      const int k = s->scroll + r, y = b.y0 + 2 + r * 17;
      tmRow(b.x0, b.x1, y, 15, k == s->cell, 1);
      rbPiece(h, fb, s->cand[k], b.x0 + 12, y + 4, w - 46, s->cand[k] == sh[kGear[s->slot]] ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL);
      snprintf(t, sizeof t, "%d", s->cnt[k]); rbText(b.x1 - 28, y + 4, 18, 8, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    }
    tmScroll(b, b.y0 + 2, 134, 8, s->n, s->scroll);
  }
  uint8_t now[11], neu[11], tmp[0x50];
  for (int i = 0; i < 11; i++) now[i] = neu[i] = sh[0x36 + i];
  if (cand >= 0) { memcpy(tmp, sh, sizeof tmp); tmp[kGear[s->slot]] = (uint8_t)cand; CtMenuRecalcDerived(tmp, neu); }
  tmStats(now, neu, cand >= 0, d, d.y0, 14);
  if (id > 0 && CtMenuEquipDesc(id, desc, sizeof desc) > 0) {
    CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm); abBand(W);
    rbL1(abM(W), 187, W - 2 * abM(W), 9, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, nm, 1); rbVwf(abM(W), 202, W - 2 * abM(W), 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, desc);
  } else abHint(W, rbHint(0));
}

static void abTechs(const CtMenuHost* h, uint8_t* fb, Box b, const CtMenuWideState* s, int cur, const int* ids, const int* mp, const int* dim, int n) {
  char t[32], nm[32];
  for (int r = 0; r < 8 && s->scroll + r < n; r++) {
    const int k = s->scroll + r, y = b.y0 + 2 + r * 17; const long rec = 0x0C15C4L + 11L * ids[k];
    tmRow(b.x0, b.x1, y, 15, k == cur, s->sub == 1);
    if (h->rom && h->romLen > rec && CtRomByte(h->rom, 0x400000L, rec) == 0x2F) gameGlyph(h, fb, 0x2F, b.x0 + 12, y + 4);
    CtMenuTechName(h->rom, h->romLen, ids[k], nm, sizeof nm); rbL1(b.x0 + 24, y + 3, tmW(b) - 68, 9, dim[k] ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_LEFT, nm, 1);
    snprintf(t, sizeof t, "%d %s", mp[k], rbWord("menu.grupo.mp", L.pm)); rbText(b.x1 - 42, y + 4, 32, 7, dim[k] ? CT_UI_C_DIM : CT_UI_C_CYAN, CT_UI_A_RIGHT, t);
  }
  tmScroll(b, b.y0 + 2, 134, 8, n, s->scroll);
}
static void abTech(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  static const char* const key[3] = { "menu.rebirth.simples", "menu.rebirth.duplas", "menu.rebirth.triplas" };
  static const char* const nome[3] = { "Simples", "Duplas", "Triplas" };
  const int nar = rbNarrow(W), ch = s->selChar & 7, w = abCol(W); char t[64], nm[32] = "", desc[64] = "";
  int ids[64], mp[64], grp[64], dim[64], n = CtMenuTechList(h, ch, s->tab, ids, mp, grp, dim, 64), c = 0;
  const int cur = s->sub && s->cell >= 0 && s->cell < n ? s->cell : -1; CtMenuPanel q; const uint8_t* const m = h->mem;
  Box b = abOpen(h, W, rbOption(2), nar && !s->sub ? 128 : w), d = { b.x1 + (nar ? 16 : 26), 36, W - abM(W), 174 };
  for (int i = 0; i < 3; i++) {                                  // the three kinds, at the title's right (Left / Right)
    const int x = abM(W) + (nar ? 70 : 96) + i * (nar ? 38 : 46);
    if (i == s->tab) CtUiMPanel(x, 11, nar ? 36 : 44, 15, CT_UI_P_SELECT);
    rbText(x, 15, nar ? 36 : 44, 7, i == s->tab ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, rbWord(key[i], nome[i]));
  }
  if (!s->sub) {                                                 // whose: the column, with their techs as a preview
    abMembers(h, fb, b, s); abTechs(h, fb, d, s, -1, ids, mp, dim, n); abHint(W, rbHint(2)); return;
  }
  if (cur >= 0) { CtMenuTechName(h->rom, h->romLen, ids[cur], nm, sizeof nm); if (CtMenuTechDesc(ids[cur], desc, sizeof desc) <= 0) desc[0] = 0; }
  if (s->sub == 2) { CtMenuWideState st = *s; st.all = cur >= 0 && CtMenuTechAllParty(ids[cur]); abReceivers(h, fb, b, &st, s->slot); }
  else abTechs(h, fb, b, s, cur, ids, mp, dim, n);
  if (cur < 0) { abHint(W, rbHint(2)); return; }
  // Who performs it, side by side at the right: one, two or three figures, each with what it spends of what it has.
  const int mask = h->rom && h->romLen > 0x0C2963L + grp[cur] ? CtRomByte(h->rom, 0x400000L, 0x0C2963L + grp[cur]) : 0;
  int who[3];
  for (int pass = 0; pass < 2; pass++) for (int k = 0; k < 9 && c < 3; k++)
    if (CtMenuPanelData(m, k, &q) && (pass ? q.charId != ch && (mask & 0x80 >> q.charId) : q.charId == ch)) who[c++] = k;
  const int cel = c ? tmW(d) / c : 0, size = cel - 6 > 80 ? 80 : cel - 6;
  for (int i = 0; i < c; i++) {
    CtMenuPanelData(m, who[i], &q); const int cx = d.x0 + i * cel + cel / 2, cost = CtMenuTechMp(q.charId, ids[cur], s->tab, m[0x2600 + (size_t)q.charId * 0x50 + 0x2A]);
    abFigure(h, fb, q.charId, cx, 128, size);
    rbL1(cx - cel / 2, 133, cel, 9, CT_UI_C_NORMAL, CT_UI_A_CENTER, q.name ? q.name : "", 1);
    snprintf(t, sizeof t, "%d / %d %s", cost, q.mp, rbWord("menu.grupo.mp", L.pm)); rbText(cx - cel / 2, 146, cel, 7, cost > q.mp ? CT_UI_C_WARN : CT_UI_C_CYAN, CT_UI_A_CENTER, t);
  }
  if (dim[cur] && s->tab == 0) {
    const uint8_t* sh = m + 0x2600 + (size_t)ch * 0x50;
    snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.faltam", "Pontos que faltam:"), sh[0x2D] | sh[0x2E] << 8); rbText(d.x0, 160, tmW(d), 7, CT_UI_C_LOW, CT_UI_A_CENTER, t);
  }
  abCaption(W, nm, desc, -1);
}

// The party at the left, the reserve at the right, the one pointed at standing between them.
static void abForm(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), w = nar ? 132 : 128, m = abM(W); CtMenuPanel p;
  Box b = abOpen(h, W, rbOption(4), w), d = { W - m - w, 36, W - m, 174 };
  for (int c = 0; c < (s->sub ? 2 : 1); c++) {
    Box k = c ? d : b; int row = 0; const int rh = c ? 21 : 42, n = c ? 6 : 3;
    if (c) CtUiMPanel(k.x0 - 8, 32, w + 16, 146, CT_UI_P_MENU);
    tmHeading(k.x0 + 12, k.y0 - 1, w - 16, c ? rbWord("menu.rebirth.reserva", "Reserva") : rbWord("menu.rebirth.no_grupo", "No grupo"));
    for (int i = 0; i < n; i++) {
      const int slot = c * 3 + i, y = k.y0 + 10 + row * rh;
      if (h->mem[0x2980 + slot] & 0x80 || !CtMenuPanelData(h->mem, slot, &p)) continue;
      const int on = slot == s->cell, lock = slot < 3 && h->glb && (h->glb[0x01DF] & (0x80 >> p.charId)); row++;
      if (!c) abPerson(h, fb, &p, k, y, rh, on, lock);
      else {
        char t[16]; tmRow(k.x0, k.x1, y, rh - 2, on, 1);
        const int f = tmHasFace(p.charId, 17) ? 17 : 0; if (f) tmFace(h, fb, p.charId, k.x0 + 12, y + 1, f);
        rbL1(k.x0 + 14 + (f ? f + 4 : 0), y + 5, 56, 9, on ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, p.name ? p.name : "", 1);
        snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv); rbText(k.x1 - 34, y + 6, 26, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
      }
      if (slot == s->picked && !on && s->pickBlink) CtUiMCursor(k.x0 + 1, y + rh / 2 - 4, CT_UI_K_ARROW);
    }
  }
  if (s->cell >= 0 && CtMenuPanelData(h->mem, s->cell, &p) && (!nar || !s->sub)) {
    const int cx = s->sub ? W / 2 : (b.x1 + d.x0) / 2 + (nar ? 60 : 0);
    if (!nar) { abFigure(h, fb, p.charId, cx, 134, s->sub ? 84 : 96); rbL1(cx - 40, 139, 80, 11, CT_UI_C_NORMAL, CT_UI_A_CENTER, p.name ? p.name : "", 1); }
    if (!s->sub) { const uint8_t* sh = h->mem + 0x2600 + (size_t)p.charId * 0x50; Box e = { W - m - 104, 44, W - m, 174 }; tmStats(sh + 0x36, sh + 0x36, 0, e, 44, 14); }
  }
  abHint(W, s->picked >= 0 ? rbWord("menu.rebirth.trocar_com", "Escolha com quem trocar") : rbWord("menu.rebirth.trocar", "Escolha quem vai trocar de lugar"));
}

// The nine saves at once: a column per page (Left / Right), a line per slot (Up / Down).
static void abSaves(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int load = s->screen == 7, page = CtMenuSavePageShown(), cur = page < 0 ? 0 : page, cols = page < 0 ? 1 : 3, m = abM(W); char t[96], u[64];
  const int top = load ? 52 : 36, gap = 6, cw = (W - 2 * m - (cols - 1) * gap) / cols, rh = (178 - top) / 3; CtMenuSaveSummary v;
  abOpen(load ? NULL : h, W, load ? rbWord("menu.rebirth.carregar", "Carregar") : rbOption(5), 0);
  if (load) {
    if (s->cell == 3) CtUiMPanel(W / 2 - 60, 32, 120, 16, CT_UI_P_SELECT);
    gameLabel(h, 0x15, 0, "New Game", t, sizeof t); rbL1(W / 2 - 60, 36, 120, 9, s->cell == 3 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, t, 1);
  }
  CtMenuHost at = *h; int seen = 0;
  for (int c = 0; c < cols; c++) {
    CtMenuHost g = *h; if (page >= 0 && c != cur) { if (!s->savePage[c]) g.sram = NULL; else { g.sram = s->savePage[c]; g.sramLen = 0x2000; } }
    for (int i = 0; i < CT_MENU_SAVE_SLOTS; i++) {
      const int x = m + c * (cw + gap), y = top + i * rh, on = c == cur && i == s->cell, used = CtMenuSaveSlot(&g, i, &v) && CtMenuSaveSlotValid(g.sram, g.sramLen, i);
      if (s->prompt && !on) continue;
      CtUiMPanel(x, y, cw, rh - 4, on ? CT_UI_P_SELECT : CT_UI_P_MENU);
      snprintf(t, sizeof t, "%d", c * 3 + i + 1); rbText(x + 5, y + 5, 16, 12, on ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_LEFT, t);
      if (!used) { rbText(x + 24, y + rh / 2 - 6, cw - 32, 8, CT_UI_C_DIM, CT_UI_A_CENTER, "\xE2\x80\x94"); continue; }
      if (on) { at = g; seen = 1; }
      rbVwf(x + 20, y + 5, cw - 24, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, CtMenuLoaderEra(v.locId));
      snprintf(t, sizeof t, "%02d:%02d", v.hh, v.mm); rbText(x + 20, y + 16, 40, 7, CT_UI_C_CYAN, CT_UI_A_LEFT, t);
      const char* d = page >= 0 && s->saveDates && c != cur ? s->saveDates[c * 3 + i] : CtMenuSaveDateShown(i);
      if (rh >= 40) rbText(x + 20, y + 27, cw - 24, 6, CT_UI_C_DIM, CT_UI_A_LEFT, d && *d ? d : "--/--/---- --:--");
      const uint8_t* sr = g.sram + CtMenuSaveSlotBase(i) + 0x0580;
      for (int j = 0; j < 3 && cw >= 100; j++) if (!(sr[j] & 0x80) && (sr[j] & 7) < 7 && tmHasFace(sr[j] & 7, 14)) tmFace(h, fb, sr[j] & 7, x + cw - 50 + j * 15, y + 14, 14);
    }
  }
  abBand(W);
  if (s->prompt) {
    const int x = m + (cur == 0 ? cw + 20 : 0), w = 168 < W - 2 * m - cw - 20 ? 168 : W - 2 * m - cw - 20;   // beside the save it would replace
    CtUiMPanel(x, 62, w, 82, CT_UI_P_MENU);
    rbWrap(x + 12, 72, w - 24, 9, 12, 2, CT_UI_C_NORMAL, rbWord("menu.rebirth.apagar", "Substituir o jogo salvo?"));
    for (int k = 0; k < 2; k++) {
      tmRow(x + 10, x + w - 10, 102 + k * 18, 16, s->prompt == 3 + k, 1);
      gameLabel(h, 0x25, 3 + k, k ? "No" : "Yes", t, sizeof t); rbL1(x + 26, 106 + k * 18, w - 44, 9, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1);
    }
    return;
  }
  if (!seen || !CtMenuSaveSlot(&at, s->cell, &v)) { rbL1(m, 197, W - 2 * m, 8, CT_UI_C_DIM, CT_UI_A_CENTER, load ? rbWord("menu.rebirth.dica_carregar", "Escolha o jogo para continuar") : rbWord("menu.rebirth.dica_salvar", "Escolha onde salvar"), 0); return; }
  rbVwf(m, 187, W - 2 * m, 9, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, CtMenuLoaderChapter(at.sram[CtMenuSaveSlotBase(s->cell) + 0x0603], 1));
  gameLabel(h, 0x02, 1, "G", u, sizeof u); snprintf(t, sizeof t, "%s %d     %d %s", rbWord("menu.grupo.nivel", L.nv), v.lv, v.gold, u); rbL1(m, 203, W - 2 * m, 7, CT_UI_C_NORMAL, CT_UI_A_CENTER, t, 1);
}

static void abShop(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuShop* const p = s->shop; char t[96], gl[24], nm[32] = "", desc[64] = "";
  if (p->sub >= 6) {                                             // the equip sub-mode: the Equip page over the shop's lists
    CtMenuWideState e = *s; const int k = p->sub == 6 ? p->cell - 0x0C : p->member;
    if (k < 0 || k >= p->nRoster) return;
    e.sub = p->sub - 6; e.selChar = p->roster[k] & 7; e.slot = p->slot & 3;
    e.memScroll = p->nParty > 3 ? (k < 1 ? 0 : k > p->nParty - 2 ? p->nParty - 3 : k - 1) : 0; e.memRow = k - e.memScroll;
    e.cand = p->eqCand; e.cnt = p->eqCnt; e.n = p->eqCount; e.scroll = p->eqScroll; e.cell = p->eqScroll + p->cell - 4;
    abEquip(h, fb, W, &e); return;
  }
  const int nar = rbNarrow(W), sell = p->sub == 3 || p->sub == 4 || (p->sub == 1 && p->cell == 9), open = p->sub != 1, many = p->sub >= 4, w = nar ? 156 : 190, m = abM(W);
  const uint32_t gold = h->mem[0x2C53] | h->mem[0x2C54] << 8 | (uint32_t)h->mem[0x2C55] << 16;
  gameLabel(h, 0x02, 1, "G", gl, sizeof gl);
  Box b = abOpen(h, W, rbWord("menu.rebirth.loja", "Loja"), w), d = { b.x1 + 26, 36, W - m, 174 };
  for (int i = 0; i < 2; i++) {
    const int x = m + 56 + i * 52, on = i == sell; if (on) CtUiMPanel(x, 11, 50, 15, CT_UI_P_SELECT);
    rbText(x, 15, 50, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, i ? rbWord("menu.rebirth.vender", "Vender") : rbWord("menu.rebirth.comprar", "Comprar"));
  }
  uint8_t ids[257], cnt[257]; int n = 0;
  if (!sell) for (; n < p->nList && n < 32; n++) ids[n] = p->list[n];
  else if (open) for (; n < p->nSell && n < 256; n++) { ids[n] = p->sellId[n]; cnt[n] = p->sellCnt[n]; }
  else for (int x = 0; x < 256; x++) if (CtMenuShopSellable(h->rom, h->romLen, h->mem[0x2400 + x])) { ids[n] = h->mem[0x2400 + x]; cnt[n++] = h->mem[0x2500 + x]; }
  const int at = !open ? 0 : sell ? p->sellScroll : p->buyScroll, row = !open ? -1 : many ? (sell ? p->sellRow : p->buyRow) : p->cell;
  const int id = open && row >= 0 && at + row < n ? ids[at + row] : 0, known = id && id == p->curId;
  if (id) { CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm); if (!CtMenuItemDescText(id, desc, sizeof desc)) desc[0] = 0; }
  if (many) {                                                    // the column becomes the counter
    const uint32_t end = sell ? gold + p->total : gold - p->total; const int cx = (b.x0 + b.x1) / 2;
    rbText(b.x0, 46, w, 9, CT_UI_C_NORMAL, CT_UI_A_CENTER, sell ? rbWord("menu.rebirth.vender_quantos", "Vender quantos?") : rbWord("menu.rebirth.comprar_quantos", "Comprar quantos?"));
    rbText(cx - 44, 76, 16, 12, p->qty > 1 ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xAB"); rbText(cx + 28, 76, 16, 12, p->qty + 1 < p->curMax1 ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
    snprintf(t, sizeof t, "%d", p->qty); rbText(cx - 28, 68, 56, 26, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
    static const char* const key[3] = { "menu.rebirth.preco", "menu.rebirth.total", "menu.rebirth.fica_com" };
    static const char* const nome[3] = { "Pre\xC3\xA7o", "Total", "Voc\xC3\xAA fica com" };
    for (int i = 0; i < 3; i++) {
      snprintf(t, sizeof t, "%u %s", (unsigned)(i == 0 ? (uint32_t)p->unit : i == 1 ? p->total : end > 9999999u ? 9999999u : end), gl);
      rbText(b.x0 + 12, 116 + i * 17, w - 84, 8, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(key[i], nome[i])); rbL1(b.x1 - 68, 116 + i * 17, 56, 9, i == 1 ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t, 1);
    }
  } else {
    for (int r = 0; r < 8 && at + r < n; r++) {
      const int k = ids[at + r], y = b.y0 + 2 + r * 17, price = sell ? CtMenuShopSellPrice(h->rom, h->romLen, k) : p->price[k], poor = !sell && (uint32_t)price > gold;
      tmRow(b.x0, b.x1, y, 15, r == row, 1);
      rbPiece(h, fb, k, b.x0 + 12, y + 4, w - 74 - (sell ? 16 : 0), poor ? CT_UI_C_DIM : CT_UI_C_NORMAL);
      if (sell) { snprintf(t, sizeof t, "x%d", cnt[at + r]); rbText(b.x1 - 74, y + 4, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t); }
      snprintf(t, sizeof t, "%d %s", price, gl); rbL1(b.x1 - 50, y + 4, 40, 8, poor ? CT_UI_C_DIM : CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, t, 1);
    }
    if (!n) rbText(b.x0 + 12, b.y0 + 6, w - 16, 8, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord("menu.rebirth.nada_vender", "Nada para vender"));
    tmScroll(b, b.y0 + 2, 134, 8, n, at);
  }
  if (!id) { abHint(W, rbWord("menu.rebirth.dica_loja", "Baixo: equipar o grupo")); return; }
  abCaption(W, nm, desc[strspn(desc, " ")] ? desc : NULL, -1);
  int have = 0; for (int x = 0; x < 256; x++) if (h->mem[0x2400 + x] == id) { have = h->mem[0x2500 + x]; break; }
  const int wear = CtMenuShopEquipMask(h->rom, h->romLen, id), xd = d.x1 - 46, xa = xd - (nar ? 44 : 50);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.na_bolsa", "Na bolsa:"), have); rbText(d.x0, d.y0, 80, 7, CT_UI_C_DIM, CT_UI_A_LEFT, t);
  if (!wear) return;
  rbText(xa - 2, d.y0 + 12, 48, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, rbWord("menu.rebirth.ataque", "Ataque")); rbText(xd - 2, d.y0 + 12, 48, 6, CT_UI_C_DIM, CT_UI_A_RIGHT, rbWord("menu.rebirth.defesa", "Defesa"));
  for (int k = 0, r = 0; k < p->nRoster && k < 7; k++) {        // only who can wear it
    const int c = p->roster[k] & 7, y = d.y0 + 23 + r * 17; if (!(wear & (0x80 >> c))) continue;
    const int f = !nar && tmHasFace(c, 15) ? 15 : 0; r++;
    if (f) tmFace(h, fb, c, d.x0, y, f);
    rbL1(d.x0 + (f ? f + 4 : 0), y + 4, xa - d.x0 - f, 8, known && p->eqBy[k] ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, CtGetName(c), 1);
    rbChange(xa, y + 4, p->atkOld[k], known ? p->atkNew[k] : p->atkOld[k]); rbChange(xd, y + 4, p->defOld[k], known ? p->defNew[k] : p->defOld[k]);
  }
}

static void abConfig(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const uint8_t* const c = h->mem + 0x0D86; const int edit = s->sub == 2, w = 236, x0 = (W - w) / 2; int cur = CT_MENU_CONFIG_ROWS - 1; char t[24]; (void)fb;
  if (!edit) for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) if (CtMenuConfigRowCell[i] == (s->cell == 5 ? 10 : s->cell)) cur = i;
  abOpen(h, W, rbOption(3), 0); CtUiMPanel(x0 - 10, 32, w + 20, 146, CT_UI_P_MENU);
  if (edit) {                                                    // the buttons take the page while they are being changed
    static const char* const bk[6] = { "menu.ajustes.botao.confirmar", "menu.ajustes.botao.cancelar", "menu.ajustes.botao.menu", "menu.ajustes.botao.correr", "menu.ajustes.botao.mapa", "menu.ajustes.botao.teleporte" };
    static const char* const bn[6] = { "Confirmar", "Cancelar", "Menu", "Correr", "Mapa", "Trocar grupo" };
    for (int i = 0; i < 6; i++) {
      const int y = 38 + i * 23; const char a = CtMenuConfigButton(h->mem, i, 0), b = CtMenuConfigButton(h->mem, i, 1);
      tmRow(x0, x0 + w, y, 20, s->cell == 15 + i, 1);
      rbText(x0 + 14, y + 6, 120, 9, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord(bk[i], bn[i]));
      snprintf(t, sizeof t, "%c", b); rbText(x0 + w - 40, y + 5, 24, 11, a != b ? CT_UI_C_CYAN : CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, t);
    }
    abHint(W, rbWord("menu.rebirth.dica_botoes", "Direita: trocar o bot\xC3\xA3o   B: pronto")); return;
  }
  const int rh = 140 / CT_MENU_CONFIG_ROWS, vx = x0 + w - 88;
  for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) {
    const int y = 36 + i * rh, on = i == cur, cell = CtMenuConfigRowCell[i], steps = cell == 10 ? c[5] : cell == 11 ? c[10] : cell == 6 ? c[6] : -1;
    tmRow(x0, x0 + w, y, rh - 1, on, 1);
    rbText(x0 + 12, y + 2, 132, 8, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(rbAjuste[i].key, rbAjuste[i].nome));
    if (steps >= 0) for (int k = 0; k < 8; k++) { snprintf(t, sizeof t, "%d", k + 1); rbText(vx + k * 10, y + (k == steps ? 1 : 3), 8, k == steps ? 10 : 6, k == steps ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_CENTER, t); }
    else rbText(vx, y + 2, 80, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, rbAjusteValor(cell, c, t, sizeof t));
  }
  abBand(W); rbText(abM(W), 190, W - 2 * abM(W), 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, rbWord(rbAjuste[cur].kd, rbAjuste[cur].dica));
  rbText(abM(W), 205, W - 2 * abM(W), 7, CT_UI_C_DIM, CT_UI_A_CENTER, cur == CT_MENU_CONFIG_ROWS - 1 && c[1] ? rbWord("menu.rebirth.dica_controle", "A: trocar os bot\xC3\xB5" "es   Esquerda: padr\xC3\xA3o") : rbWord("menu.rebirth.dica_ajustes", "Esquerda e direita: mudar   B: voltar"));
}

static void abModo(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {   // one over the other, in the middle
  const CtMenuWideNome* const p = s->name; const int on = p->row == 1; char t[200]; (void)h; (void)fb;
  rbText(W / 2 - 104, 42, 208, 16, CT_UI_C_TITLE, CT_UI_A_CENTER, CtTextoSistema("atb.titulo", "Battle Mode"));
  for (int i = 0; i < 2; i++) {
    if (i == on) CtUiMPanel(W / 2 - 60, 78 + i * 30, 120, 24, CT_UI_P_SELECT);
    rbText(W / 2 - 60, 83 + i * 30, 120, 13, i == on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, i ? CtTextoSistema("atb.espera", "WAIT") : CtTextoSistema("atb.ativo", "ACTIVE"));
  }
  rbWrap(W / 2 - 116, 146, 232, 8, 11, 3, CT_UI_C_NORMAL, rbLinha(t, sizeof t, on ? CtTextoSistema("atb.espera.texto", p->wait) : CtTextoSistema("atb.ativo.texto", p->active)));
  abHint(W, rbWord("menu.rebirth.dica_modo", "Cima e baixo: escolher   A: confirmar"));
}
static void abNome(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {   // the name on top, the letters below
  const CtMenuWideNome* const p = s->name; const int at = p->pos < 5 ? p->pos : 4, cw = 24, x0 = (W - 240) / 2, nx = W / 2 - 40; char u[8], t[200];
  if (p->charId < 7 && tmHasFace(p->charId, 0)) tmFace(h, fb, p->charId, nx - 56, 8, 50);
  else if (p->portrait) for (int j = 0; j < p->portrait[1]; j++) for (int i = 0; i < p->portrait[0]; i++) px(fb, nx - 56 + i, 8 + j, p->portrait + 2 + ((size_t)j * p->portrait[0] + i) * 3);
  rbText(nx, 8, 176 < W - nx ? 176 : W - nx - 4, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbLinha(t, sizeof t, CtTextoSistema("nome.instrucao", p->prompt)));
  for (int i = 0; i < 5; i++) {
    const int x = nx + i * 24; if (i == at && !p->msg) CtUiMPanel(x, 24, 22, 30, CT_UI_P_SELECT); else tmRule(x + 1, 53, 20);
    if (CtUiDecodeMenuCode(p->codes[i], u) && u[0] != ' ') CtUiMTextLiteral(x + 3, 29, 2, 18, CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
  }
  CtUiMPanel(x0 - 8, 62, 256, 118, CT_UI_P_MENU);
  for (int r = 0; r < 8; r++) for (int c = 0; c < 10; c++) {
    const int x = x0 + c * cw, y = 65 + r * 14, code = p->grid[r * 10 + c], esp = !CtUiDecodeMenuCode((uint8_t)code, u) || (u[0] == ' ' && !u[1]);
    if (!p->msg && r == p->gridRow && c == p->gridCol) CtUiMPanel(x, y, cw, 13, CT_UI_P_SELECT);
    if (!esp) CtUiMTextLiteral(x + 4, y + 1, 2, 10, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
    else if (r == 7) rbText(x, y + 3, 24, 6, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, rbWord("menu.rebirth.espaco", "Esp."));
  }
  abHint(W, p->msg ? rbWord("menu.rebirth.dica_comecar", "Qualquer bot\xC3\xA3o: come\xC3\xA7" "ar") : rbWord("menu.rebirth.dica_nome", "A: p\xC3\xB4r a letra   B: apagar   Start: confirmar"));
}
static void (*const abPages[11])(const CtMenuHost*, uint8_t*, int, const CtMenuWideState*) = { abMain, abEquip, abItem, abTech, abConfig, abForm, abSaves, abSaves, abShop, abModo, abNome };
