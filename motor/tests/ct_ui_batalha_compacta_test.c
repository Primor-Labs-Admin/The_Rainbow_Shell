// ct_ui_batalha_compacta_test.c -- data-free proof of the compact battle menu (docs/MENU_BATALHA_COMPACTO.md).
// A synthetic fight (WRAM, the strip's image, a fake ROM holding only the tables ct_ui_b.c reads) goes through
// CtUiBattleHudPublish / CtUiBattleMessage; the TUI1 records are checked where they land. No game data.
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 [TRS_UI_BATALHA=compacto] ./teste classico|compacto
// Build: tests/menu_batalha_prova.sh (ct_ui.c and ct_ui_b.c are compiled in this file, with stubs for the ROM and the
// text table, so the records can be read back).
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
int CtBattleEnemyName(int id, char* out, int cap) { return snprintf(out, (size_t)cap, "Foe%d", id); }
static int g_idioma;
int CtIdioma(void) { return g_idioma; }
static int g_known = -1;
int CtBattleFoeBeaten(int id) { return id == g_known; }
static int g_localized;
const char* CtTextoJogo(int cat, int id) { (void)cat; return g_localized && id == 2 ? "Localized action" : NULL; }
const char* CtTextoJogoTrocarCat(const char* utf8, int cat) { (void)utf8; (void)cat; return NULL; }
// Only the Rebirth theme's tech list asks these two (menu.c, battle.c): an empty list here.
int CtBattleTechListEntry(const uint8_t* m, int seat, int i, int* grey, int* cost) {
  *grey = 0; *cost = 2; return i >= 0 && i < m[0xA02A + seat] ? m[0x94D0 + i] : 0xFF;
}
static int g_members;
int CtMenuTechMembers(int techId) { (void)techId; return g_members; }
int CtMenuDescText(int kind, int id, char* out, int cap) {
  return snprintf(out, (size_t)cap, id == 9 ? "%s nine whose words need a second line" : "%s %d", kind ? "Tech" : "Item", id);
}

#include "../src/ct_ui.c"
#include "../src/ct_ui_b.c"

static int g_ok, g_falhas;
static void ck(int cond, const char* what) {
  if (cond) { g_ok++; printf("OK    %s\n", what); }
  else { g_falhas++; printf("FALHA %s\n", what); }
}

// ---- the synthetic fight ----
static uint8_t mem[0x10000];
static uint8_t vram[CT_BSTRIP_VRAM_SIZE];
static const uint8_t WIN[6][7] = {               // the command window's table, made up for the test (NOT the cartridge's
  { 0xFF, 0xFF, 0x10, 0x11, 0x12, 0x13, 0xFF },   //  CC:FA41): rows 1..6, columns 0..6; each entry's word on its lower
  { 0xFF, 0xFF, 0xA6, 0xC8, 0xC5, 0xC9, 0xFF },   //  row (read by rowText): "Golp"
  { 0xFF, 0xFF, 0x14, 0x15, 0x16, 0x17, 0xFF },
  { 0xFF, 0xFF, 0xB3, 0xBE, 0xBC, 0xC7, 0xFF },   //  "Tecn"
  { 0xFF, 0xFF, 0x18, 0x19, 0x1A, 0x1B, 0xFF },
  { 0xFF, 0xFF, 0xA1, 0xC8, 0xC5, 0xCC, 0xFF },   //  "Bols"
};
static void cell(int row, int col, int code, int pal) {
  vram[row * 0x40 + col * 2] = (uint8_t)code;
  vram[row * 0x40 + col * 2 + 1] = (uint8_t)(pal << 2);
}
static void put16(int a, int v) { mem[a] = (uint8_t)v; mem[a + 1] = (uint8_t)(v >> 8); }
static void fight(void) {
  memset(mem, 0, sizeof mem); memset(vram, 0, sizeof vram); memset(g_rom, 0, sizeof g_rom);
  for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) g_rom[0x0CFA41 + r * 7 + c] = WIN[r][c];
  for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) g_rom[0x0CFA6B + r * 7 + c] = WIN[r][c];   // CC:FA6B, the
  g_rom[0x0CFA6B + 3 * 7 + 2] = 0xA3; g_rom[0x0CFA6B + 3 * 7 + 3] = 0xCE;   //  combo window (made up): "Duc"+"n" on row 4
  for (int s = 0; s < 3; s++) {
    g_rom[0x0CF837 + s] = (uint8_t)(s * 5);                  // the names at $9412 + 0 / 5 / 10
    g_rom[0x0CF8ED + s * 2] = (uint8_t)((s * 0x80) & 0xFF); g_rom[0x0CF8ED + s * 2 + 1] = (uint8_t)((s * 0x80) >> 8);
    mem[0x96F5 + s] = 1;
    put16(0x5E30 + s * 0x80, 400 + s * 50); put16(0x5E32 + s * 0x80, 600);
    put16(0x5E34 + s * 0x80, 30 + s); put16(0x5E36 + s * 0x80, 60);
    mem[0x99DD + s] = (uint8_t)(s == 0 ? 0 : 20); mem[0x9F22 + s] = 40;   // seat 0: gauge full
  }
  static const uint8_t names[15] = { 0xA2, 0xCB, 0xC8, 0xC7, 0xC8,   // Crono
                                     0xAC, 0xBA, 0xCB, 0xC5, 0xBE,   // Marle
                                     0xA0, 0xD2, 0xC5, 0xBA, 0xFF }; // Ayla
  memcpy(mem + 0x9412, names, sizeof names);
  mem[0x9F20] = 1;                                           // the layout with the ATB gauge
  mem[0x95D5] = 0xFF;
}
static void openWindow(int seat, int handRow) {                // seat's command window on the strip, the hand on a row
  for (int r = 0; r < 6; r++) for (int c = 2; c <= 5; c++) cell(1 + r, 6 * seat + c, WIN[r][c], 2);
  if (handRow >= 0) { cell(1 + 2 * handRow, 6 * seat, 0x60, 2); cell(1 + 2 * handRow, 6 * seat + 1, 0x61, 2); }
  mem[0x95D5] = (uint8_t)seat; mem[0x95DC + seat] = (uint8_t)(handRow < 0 ? 0 : handRow);
}
static CtUiBattleHud hud(int src, int footX0, int footY0) {
  CtUiBattleHud h; memset(&h, 0, sizeof h);
  h.mem = mem; h.vram = vram; h.src = src; h.bandTop = 160; h.bandLines = 48; h.y0 = 160; h.spaceW = 256; h.alpha = 220;
  h.footX[0] = footX0; h.footY[0] = footY0; h.footX[1] = 50; h.footY[1] = 70; h.footX[2] = 200; h.footY[2] = 100;
  return h;
}

// ---- reading the records back ----
static const char* txt(const Rec* r) { static char b[256]; int n = r->len < 255 ? r->len : 255; memcpy(b, g_pool + r->text, (size_t)n); b[n] = 0; return b; }
static int count(int type, int a) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == type && (a < 0 || g_rec[i].a == a)) n++; return n; }
static const Rec* findText(const char* s) { for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && !strcmp(txt(&g_rec[i]), s)) return &g_rec[i]; return NULL; }
static int countText(const char* s) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && !strcmp(txt(&g_rec[i]), s)) n++; return n; }
static int headings(const char* t) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && (g_rec[i].v1 & CT_UI_T_CAPS) && (!t || !strcmp(txt(&g_rec[i]), t))) n++; return n; }
static const Rec* selBar(void) { for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_SELECT) return &g_rec[i]; return NULL; }
static int stripPanels(void) { int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].h == 48) n++; return n; }
// The list: the menu panel(s) of width w (one, in the Abalone's look); their box.
static int listBox(int w, int* x0, int* y0, int* x1, int* y1) {
  int n = 0; *x0 = *y0 = 9999; *x1 = *y1 = -9999;
  for (int i = 0; i < g_nrec; i++) {
    const Rec* r = &g_rec[i];
    if (r->type != 1 || r->a != CT_UI_P_MENU || r->w != w) continue;
    n++;
    if (r->x < *x0) *x0 = r->x;
    if (r->y < *y0) *y0 = r->y;
    if (r->x + r->w > *x1) *x1 = r->x + r->w;
    if (r->y + r->h > *y1) *y1 = r->y + r->h;
  }
  return n;
}
static void publish(const CtUiBattleHud* h) { CtUiFrameBegin(); CtUiSetSpace(256, 224); CtUiBattleHudPublish(h); }

static void classico(void) {
  fight(); openWindow(0, 0);
  CtUiBattleHud h = hud(0x0CC0, 120, 150); publish(&h);
  ck(CtUiCount() > 0, "clássico: há registros");
  ck(stripPanels() >= 2, "clássico: a faixa de 48 linhas continua (grupo + comandos)");
  ck(count(1, CT_UI_P_BANNER) == 0 && headings(NULL) == 0, "clássico: nenhum título de lista (a lista compacta não aparece)");
  CtUiFrameBegin(); CtUiBattleMessage(8, 24, 256, 220, "Debugger");
  ck(g_nrec >= 1 && g_rec[0].type == 1 && g_rec[0].w == 240, "clássico: janela de mensagem com a largura toda (240)");
}

static void compacto(void) {
  int x0, y0, x1, y1, cx, cb = CtUiBattleCardsBottom(256, &cx);
  // 1. the command level, Crono choosing, the hand on Attack, standing mid-screen
  fight(); openWindow(0, 0);
  CtUiBattleHud h = hud(0x0CC0, 120, 150); publish(&h);
  ck(CtUiCount() > 0, "compacto: há registros");
  ck(stripPanels() == 0, "compacto: nenhuma faixa de 48 linhas embaixo");
  int cards = 0, cardsOk = 1;
  for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].w == 80) { cards++; if (g_rec[i].x != 172 || g_rec[i].y > 60) cardsOk = 0; }
  ck(cards == 3 && cardsOk, "compacto: três cartões da equipe no canto de cima, à direita (x 172)");
  ck(cx == 172 && cb == 76, "compacto: cartões ocupam x>=172, até a linha 76");
  int active = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].w == 80 && g_rec[i].a == CT_UI_P_COMMAND && g_rec[i].y == 4) active++;
  ck(active == 1, "compacto: o cartão de quem escolhe (Crono, o primeiro) fica destacado");
  ck(countText("Crono") == 2, "compacto: o nome de quem age aparece no cartão e no título da lista");
  ck(findText("READY") != NULL, "compacto: PRONTO no cartão de quem tem a barra cheia");
  ck(findText("400") && findText("450") && findText("500"), "compacto: HP dos três nos cartões");
  ck(listBox(54, &x0, &y0, &x1, &y1) == 1 && y1 - y0 == CL_HEAD + 3 * CL_ROW + CL_PAD, "compacto: lista num painel só, título e três linhas (Ataque, Técnica, Item)");
  { int pa = -1; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_MENU && g_rec[i].w == 54) pa = g_rec[i].b;
    ck(pa >= CL_ALPHA && h.alpha < CL_ALPHA, "compacto: painel quase sólido como os menus do Abalone (opacidade >= 224 com janelas 220)"); }
  ck(x1 <= 120 - 14 && x1 >= 120 - 30, "compacto: a lista fica colada à esquerda do personagem");
  ck(y0 <= 150 - 16 && y1 >= 150 - 30, "compacto: a lista fica na altura do corpo");
  { const Rec* hd = NULL; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && (g_rec[i].v1 & CT_UI_T_CAPS)) hd = &g_rec[i];
    ck(count(1, CT_UI_P_BANNER) == 0 && headings("Crono") == 1 && hd && hd->x > x0 && hd->y >= y0 && hd->y < y0 + CL_HEAD,
       "compacto: o nome em versalete no alto do painel (como MENU PRINCIPAL), sem etiqueta à parte"); }
  ck(count(1, CT_UI_P_SELECT) == 1, "compacto: uma barra de seleção (a linha da mão)");
  { const Rec* sb = selBar(); ck(sb && sb->x > x0 && sb->x + sb->w < x1 && sb->y == y0 + CL_HEAD, "compacto: a barra de seleção fica dentro do painel, na primeira linha"); }
  int handOk = 0, arrowOk = 0;
  for (int i = 0; i < g_nrec; i++) {
    if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_HAND && g_rec[i].x >= x0 && g_rec[i].x < x0 + 10 && g_rec[i].y >= y0 + CL_HEAD && g_rec[i].y < y0 + CL_HEAD + CL_ROW) handOk = 1;
    if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_ARROW && g_rec[i].x >= x1 && g_rec[i].x + 6 <= 120 - 12) arrowOk = 1;
  }
  ck(handOk, "compacto: a mão na primeira linha (Ataque)");
  ck(arrowOk && count(3, CT_UI_K_ARROW) == 1, "compacto: uma seta só, da linha escolhida para o personagem");
  ck(findText("Golp") && findText("Tecn") && findText("Bols"), "compacto: as três palavras (sem tabela PT: as da janela do jogo)");
  ck(findText("Strike with the equipped weapon") != NULL, "compacto: dica de uma linha do comando escolhido");
  // 2. the hand on Item: the bar and the hint follow
  fight(); openWindow(0, 2); h = hud(0x0CC0, 120, 150); publish(&h);
  int selY = -1; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_SELECT) selY = g_rec[i].y;
  listBox(54, &x0, &y0, &x1, &y1);
  ck(selY == y0 + CL_HEAD + 2 * (CL_ROW + CL_GAP), "compacto: mão em Item = barra na terceira linha");
  ck(findText("Use an item") != NULL && findText("Strike with the equipped weapon") == NULL, "compacto: a dica muda com a linha");
  // 2b. an enemy where the list would open (on Crono's left): the list goes to the other side, off the enemy
  fight(); openWindow(0, 0); mem[0x96F5 + 3] = 1; h = hud(0x0CC0, 120, 150); h.footX[3] = 80; h.footY[3] = 140; publish(&h);
  listBox(54, &x0, &y0, &x1, &y1);
  ck(x0 >= 120 + 14, "compacto: inimigo à esquerda = a lista abre à direita");
  ck(count(3, CT_UI_K_ARROW) == 0, "compacto: à direita, sem a seta (ela só aponta para a direita)");
  ck(x1 <= 80 - 14 || x0 >= 80 + 14 || y1 <= 140 - 32 || y0 >= 140 + 4, "compacto: a lista não cobre o inimigo");
  mem[0x9FF7 + 3] = 0x80; h = hud(0x0CC0, 120, 150); h.footX[3] = 80; h.footY[3] = 140; publish(&h);
  listBox(54, &x0, &y0, &x1, &y1);
  ck(x1 <= 120 - 14, "compacto: inimigo fora da luta ($9FF7 bit 7) não conta (controle: volta à esquerda)");
  // 2c. an ally standing where the list would open: never covered either
  fight(); openWindow(0, 0); h = hud(0x0CC0, 120, 150); h.footX[1] = 85; h.footY[1] = 150; publish(&h);
  listBox(54, &x0, &y0, &x1, &y1);
  ck(x1 <= 85 - 14 || x0 >= 85 + 14 || y1 <= 150 - 32 || y0 >= 150 + 4, "compacto: a lista não cobre a Marle ao lado");
  // 3. near the left edge: the list opens on the right
  fight(); openWindow(0, 0); h = hud(0x0CC0, 30, 150); publish(&h);
  listBox(54, &x0, &y0, &x1, &y1);
  ck(x0 >= 30 + 14, "compacto: sem espaço à esquerda, a lista abre à direita");
  // 4. under the cards: pushed below them
  fight(); openWindow(0, 0); h = hud(0x0CC0, 250, 60); publish(&h);
  listBox(54, &x0, &y0, &x1, &y1);
  ck(y0 >= cb + 2, "compacto: a lista nunca cobre os cartões da equipe");
  ck(x0 >= 4 && x1 <= 252 && y1 <= 222, "compacto: a lista fica dentro da tela");
  // 5. Target selection: confirmed command only, never the three-row list.
  fight(); openWindow(0, -1); mem[0x9609] = 1; h = hud(0x0CC0, 120, 150); publish(&h);
  int hand = count(3, CT_UI_K_HAND);
  ck(findText("Attack") && !findText("Tecn") && !findText("Bols"), "target: only confirmed Attack label");
  ck(count(1, -1) == 4 && count(1, CT_UI_P_SELECT) == 0 && hand == 0 && count(3, -1) == 0 && headings(NULL) == 0, "target: party cards + one frame, no list controls");
  CtUiCursor(80, 80, CT_UI_K_TARGET);
  ck(count(3, CT_UI_K_TARGET) == 1, "target: independent target cursor record can coexist");
  mem[0x9609] = 0; publish(&h);
  ck(listBox(54, &x0, &y0, &x1, &y1) == 1 && count(3, CT_UI_K_HAND) == 1 && !findText("Attack"), "cancel: original command menu returns");
  // Confirmed IDs are authoritative even if the NMI strip is still the command list.
  fight(); openWindow(0, 1); mem[0x95DB] = 1; mem[0x9609] = 1; mem[0x9EE3] = 2;
  g_rom[0x0C15C4 + 2 * 11] = 0xB3; g_rom[0x0C15C4 + 2 * 11 + 1] = 0xA4;
  h = hud(0x0CC0, 120, 150); publish(&h);
  ck(findText("TE") && count(1, -1) == 4 && !findText("Bols"), "target: exact confirmed tech, stale strip ignored");
  g_localized = 1; publish(&h);
  ck(findText("Localized action") && !findText("TE"), "target: translated confirmed ID");
  g_localized = 0;
  mem[0x9EE3] = 0x39; g_rom[0x0C15C4 + 0x39 * 11] = 0xA3; g_rom[0x0C15C4 + 0x39 * 11 + 1] = 0xB4;
  publish(&h); ck(findText("DU") && !findText("TE") && count(3, -1) == 0, "target: double tech name replaces previous label");
  mem[0x9EE3] = 0x66; g_rom[0x0C15C4 + 0x66 * 11] = 0xB3; g_rom[0x0C15C4 + 0x66 * 11 + 1] = 0xB1;
  publish(&h); ck(findText("TR") && !findText("DU"), "target: triple tech name");
  mem[0x95DB] = 2; mem[0x9F35] = 5;
  g_rom[0x0C0B5E + 5 * 11 + 1] = 0xA8; g_rom[0x0C0B5E + 5 * 11 + 2] = 0xB3;
  h.src = 0x0E80; publish(&h);
  ck(findText("IT") && !findText("TR") && count(1, -1) == 4 && count(3, -1) == 0, "target: confirmed item, no inventory or scroll arrows");
  mem[0x9609] = 0; publish(&h);
  ck(listBox(108, &x0, &y0, &x1, &y1) == 1 && !findText("IT"), "cancel: item list returns");
  mem[0x95D5] = 0xFF; mem[0x95DB] = 0; publish(&h);
  ck(count(1, -1) == 3 && !findText("IT"), "confirm: label disappears when no actor is choosing");
  // 5b. the producer's report (13/12, Lavos): the strip's picture without the window (not recognised, no hand drawn)
  //     while Crono is choosing ($95D5 = 0, row $95DC = 2): the list and its hand are there all the same
  fight(); mem[0x95D5] = 0; mem[0x95DC] = 2; h = hud(0x0CC0, 120, 150); publish(&h);
  hand = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 3 && g_rec[i].a == CT_UI_K_HAND) hand++;
  selY = -1; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_SELECT) selY = g_rec[i].y;
  int nl = listBox(54, &x0, &y0, &x1, &y1);
  ck(nl == 1 && hand == 1 && selY == y0 + CL_HEAD + 2 * (CL_ROW + CL_GAP), "compacto: sem a janela na imagem, a lista e a mão aparecem na linha do jogo ($95DC)");
  ck(nl == 1 && findText("Att.") && findText("Item") && !findText("Golp"), "compacto: sem a janela reconhecida, palavras da tabela (nada lido da imagem)");
  // 5c. the Tech list opening ($95DB = 1) before its picture: the commands with the hand on Tech
  fight(); openWindow(0, 0); mem[0x95DB] = 1; h = hud(0x0CC0, 120, 150); publish(&h);
  selY = -1; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_SELECT) selY = g_rec[i].y;
  listBox(54, &x0, &y0, &x1, &y1);
  ck(selY == y0 + CL_HEAD + (CL_ROW + CL_GAP), "compacto: lista de técnicas abrindo = mão em Técnica, sem piscar");
  // 6. no one choosing: only the cards (no enemy list, no command list)
  fight(); h = hud(0x0CC0, 120, 150); publish(&h);
  ck(headings(NULL) == 0 && listBox(54, &x0, &y0, &x1, &y1) == 0, "compacto: ninguém escolhendo = só os cartões");
  ck(count(1, -1) == 3, "compacto: ninguém escolhendo = três painéis (os cartões)");
  // 7. a seat out of the party: two cards
  fight(); mem[0x96F5 + 2] = 0; h = hud(0x0CC0, 120, 150); publish(&h);
  ck(count(1, -1) == 2, "compacto: grupo de dois = dois cartões");
  // 8. the Tech list of Marle (seat 1): beside her, MP cost on the cards
  fight(); mem[0x95D5] = 1; mem[0x95DB] = 1;
  cell(1, 0, 0x60, 2); cell(1, 1, 0x61, 2);                       // the hand on the first entry
  static const uint8_t tech[5] = { 0xA2, 0xD4 + 1, 0xC5, 0xC5, 0xFF };
  for (int i = 0; i < 5; i++) cell(2, 6 + i, tech[i], 2);         // its name at row 2, column 6
  cell(4, 29, 0xD4 + 2, 2);                                       // Marle's cost "2" (row 2 + 2*seat, column 29)
  h = hud(0xA6E1, 120, 150); publish(&h);
  ck(listBox(100, &x0, &y0, &x1, &y1) == 1 && x0 >= 50 + 14 && x0 <= 50 + 24, "compacto: lista de técnicas ao lado da Marle (à direita: não cabe à esquerda)");
  ck(y0 >= 36, "compacto: a lista de técnicas não cobre a descrição em cima");
  h = hud(0xA6E1, 120, 150); h.y0 = h.bandTop = 8; h.footY[1] = 200; publish(&h);         // the strip at the top: the description at the foot
  ck(listBox(100, &x0, &y0, &x1, &y1) == 1 && y1 <= 181, "compacto: a lista de técnicas não cobre a descrição embaixo");
  h = hud(0xA6E1, 120, 150); publish(&h);
  ck(countText("Marle") == 2 && headings("Marle") == 1, "compacto: título da lista de técnicas com o nome dela");
  int cost = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 2 && strstr(txt(&g_rec[i]), "\xE2\x88\x92" "2 MP")) cost++;
  ck(cost == 1, "compacto: custo de MP (−2 MP) no cartão de quem paga");
  // 8b. a frame of the Tech list without its hand (the picture being redrawn): the bar stays on the last row
  memset(vram + 1 * 0x40, 0, 4); h = hud(0xA6E1, 120, 150); publish(&h);
  ck(count(1, CT_UI_P_SELECT) == 1, "compacto: um quadro sem a mão na lista = a barra fica (não pisca)");
  for (int f = 0; f < 9; f++) publish(&h);
  ck(count(1, CT_UI_P_SELECT) == 0, "compacto: sem a mão por mais de 8 quadros = sem barra (controle)");
  // 9. the band: hidden = nothing; opening (part of it) = the menu as usual, no blink
  fight(); openWindow(0, 0); h = hud(0x0CC0, 120, 150); h.bandTop = 180; h.bandLines = 0; publish(&h);
  ck(CtUiCount() == 0, "compacto: faixa fechada (o jogo esconde o menu) = nada");
  h.bandLines = 10; publish(&h);
  ck(headings(NULL) == 1 && count(3, CT_UI_K_HAND) == 1, "compacto: faixa abrindo = cartões, lista e mão (sem buraco)");
  // 10. the message window keeps clear of the cards
  CtUiFrameBegin(); CtUiBattleMessage(8, 24, 256, 220, "Debugger");
  ck(g_nrec >= 1 && g_rec[0].type == 1 && g_rec[0].x + g_rec[0].w <= cx - 4, "compacto: janela de mensagem ao lado dos cartões");
  CtUiFrameBegin(); CtUiBattleMessage(190, 24, 256, 220, "Debugger");
  ck(g_nrec >= 1 && g_rec[0].w == 240, "compacto: mensagem embaixo continua com a largura toda");
}

// The Rebirth arrangement: TRS_UI_THEME=rebirth over the compact menu.
static void rebirth(void) {
  int cx, cb = CtUiBattleCardsBottom(256, &cx);
  ck(cx == 256 && cb == 0, "rebirth: nada no canto de cima");
  for (int foot = 0; foot < 2; foot++) {
    fight(); openWindow(0, 0);
    CtUiBattleHud h = hud(0x0CC0, foot ? 40 : 200, 150); publish(&h);
    int cards = 0, out = 0; const Rec* sb = selBar();
    for (int i = 0; i < g_nrec; i++) {
      const Rec* r = &g_rec[i];
      if (r->type == 1 && r->w == RB_W && r->h == RB_H) { cards++; if (r->a == CT_UI_P_COMMAND && r->x != 256 - RB_EDGE - RB_W - RB_OUT) out++; }
      if (r->x < 0 || r->y < 0 || (r->type != 2 && (r->x + r->w > 256 || r->y + r->h > 221))) out++;
    }
    ck(cards == 3 && !out, "rebirth: três cartões embaixo à direita, o de quem age saltado; tudo na tela");
    ck(sb && sb->x == RB_EDGE && sb->y == RB_Y + CL_HEAD, "rebirth: a lista fica no canto, onde quer que o personagem esteja");
  }
  ck(findText("400") && findText("450") && findText("500") && findText("READY"), "rebirth: HP e PRONTO");
  ck(countText("Crono") == 2 && findText("Golp") && findText("Tecn") && findText("Bols"), "rebirth: nome e comandos");
  ck(count(3, CT_UI_K_HAND) == 1 && count(3, CT_UI_K_ARROW) == 0, "rebirth: uma marca na linha, nenhuma seta");
  { int overlap = 0;                                         // the list never reaches the active card
    for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].x < 100 && g_rec[i].x + g_rec[i].w > 256 - RB_EDGE - RB_W - RB_OUT) overlap++;
    ck(!overlap, "rebirth: lista e equipe não se cobrem"); }
  mem[0x9609] = 1; CtUiBattleHud h = hud(0x0CC0, 120, 150); publish(&h);
  ck(count(1, CT_UI_P_SELECT) == 1 && findText("Attack") && !count(3, CT_UI_K_HAND), "rebirth: na mira, só o comando aceso");
  mem[0xA86B] = 3; publish(&h);                              // the item list stashed while its target is chosen
  ck(findText("Item") && !findText("Attack"), "rebirth: mira de um item não diz Ataque");
  fight(); openWindow(0, 0); h = hud(0x0CC0, 120, 40); h.y0 = 8; h.bandTop = 8; publish(&h);
  { const Rec* sb = selBar(); ck(sb && sb->y < 40, "rebirth: faixa do jogo em cima = tudo em cima"); }
  mem[0x96F5 + 1] = 0; mem[0x96F5 + 2] = 0; h = hud(0x0CC0, 120, 150); publish(&h);
  { int c = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].h == RB_H) c++; ck(c == 1, "rebirth: equipe de um só"); }
  h.bandLines = 0; publish(&h); ck(CtUiCount() == 0, "rebirth: menu escondido = nada");
  // the Tech list: one tall panel, a dark row only per entry, the row taken sticking out, MP on the heading and the row
  fight(); mem[0x95D5] = 0; mem[0x95DB] = 1; cell(1, 0, 0x60, 2); cell(1, 1, 0x61, 2);
  for (int i = 0; i < 4; i++) { cell(2, 6 + i, 0xA2 + i, 2); cell(4, 6 + i, 0xA8 + i, 2); }
  cell(2, 29, 0xD4 + 2, 2);
  memset(g_rom + 0x0CFB4B, 0x7E, 2 * 0x12);                  // (the "[Double ...]" codes: not the blank cells' 0)
  mem[0xA02A] = 2; mem[0x94D0] = 2; mem[0x94D1] = 9;
  h = hud(0xA6E1, 120, 150); publish(&h);
  { int tall = 0, dark = 0; const Rec* sb = selBar();
    for (int i = 0; i < g_nrec; i++) {
      const Rec* r = &g_rec[i];
      if (r->type == 1 && r->a == CT_UI_P_BANNER && r->h == CL_HEAD + 3 * CL_ROW + 4) tall++;
      if (r->type == 1 && r->a == CT_UI_P_MENU && r->w == RB_LIST - 2) dark++;
    }
    ck(tall == 1 && dark == 1 && sb && sb->x + sb->w > RB_EDGE + RB_LIST, "rebirth: submenu num painel só, linha escura só onde há técnica, a escolhida salta");
    ck(findText("Tech") && findText("MP 30 / 60") && findText("MP 2"), "rebirth: submenu com título, MP e custo"); }
  for (int top = 0; top < 2; top++) {                        // the party's own panel while the list is open
    h.y0 = h.bandTop = top ? 8 : 160; publish(&h);
    const Rec* p = NULL; int in = 0;
    for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_MEMBERS) p = &g_rec[i];
    for (int i = 0; p && i < g_nrec; i++) {
      const Rec* r = &g_rec[i];
      if (r->type == 1 && r->h == RB_H && r->w == RB_W && r > p && r->x == p->x - RB_OUT && p->x + p->w - (r->x + r->w) == RB_RIM && p->x + p->w == 256 - RB_EDGE && r->y >= p->y + RB_HEAD && r->y + r->h <= p->y + p->h) in++;
    }
    ck(p && in == 3 && p->y >= 0 && count(1, CT_UI_P_MEMBERS) == 1, top ? "rebirth: painel da equipe em cima" : "rebirth: painel da equipe embaixo");
  }
  g_idioma = CT_IDIOMA_PT; publish(&h); ck(findText("Membros") && !findText("Members"), "rebirth: Membros em português");
  g_idioma = CT_IDIOMA_EN; publish(&h); ck(findText("Members") != NULL, "rebirth: Members em inglês");
  { const Rec *list = NULL, *note = NULL;
    for (int top = 0; top < 2; top++) {                      // the menu at the bottom, then at the top
      h.y0 = h.bandTop = top ? 8 : 160; publish(&h); list = note = NULL;
      for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 1) { if (g_rec[i].a == CT_UI_P_BANNER && g_rec[i].x < 100) list = &g_rec[i]; if (g_rec[i].a == CT_UI_P_NOTE) note = &g_rec[i]; }
      ck(list && note && note->y >= list->y + list->h && note->y + note->h <= 222 && findText("Tech 2"), top ? "rebirth: descrição sob a lista em cima" : "rebirth: descrição sob a lista embaixo");
    }
    mem[0x95DF] = 1; publish(&h);
    ck(findText("Tech nine whose words need a") && findText("second line"), "rebirth: descrição longa em duas linhas");
    mem[0x95DF] = 0; }
  // the strip over the list: only with faces, over the commands only: not over the lists, nor while aiming
  mem[0x2980] = 0; mem[0x2981] = 1; mem[0x2982] = 2;
  for (int s = 0; s < 3; s++) mem[0xA6D9 + s] = s == 2 ? 0xFF : (uint8_t)s;
  setenv("TRS_UI_PERSONAGENS", "012", 1);
  for (int top = 0; top < 2; top++) for (int sub = 0; sub < 2; sub++) {
    if (sub) { mem[0x95DB] = 1; h = hud(0xA6E1, 120, 150); } else { mem[0x95DB] = 0; openWindow(0, 0); h = hud(0x0CC0, 120, 150); }
    h.y0 = h.bandTop = top ? 8 : 160; publish(&h);
    const Rec *t = NULL, *list = NULL;
    for (int i = 0; i < g_nrec; i++) {
      if (g_rec[i].type == 5 && (g_rec[i].v1 & 0xF000) == 0xD000) t = &g_rec[i];
      if (g_rec[i].type == 1 && g_rec[i].a == CT_UI_P_BANNER && g_rec[i].x < 100) list = &g_rec[i];
    }
    if (sub) { ck(!t && list && (!top || list->y == 10 - RB_FACE_UP), "rebirth: nas listas, sem troca e no lugar de sempre"); continue; }
    ck(t && list && t->y >= 0 && t->y + RB_SWITCH_H < list->y + 1 && t->w == list->w, "rebirth: troca em cima da lista, na tela");
    ck(t && t->v1 == (0xD000 | 2 | 1 << 3 | 0x80 | 0 << 8 | 3 << 10), "rebirth: vizinhos, quem está pronto e o lugar");
    ck(findText("Commands") != NULL, "rebirth: a faixa diz Comandos, o nome fica na troca");
  }
  mem[0x95DB] = 0; mem[0x9609] = 1; publish(&h);
  { int t = 0; for (int i = 0; i < g_nrec; i++) t += g_rec[i].type == 5 && (g_rec[i].v1 & 0xF000) == 0xD000; ck(!t && !findText("Commands"), "rebirth: na mira, sem troca"); }
  mem[0x9609] = 0; unsetenv("TRS_UI_PERSONAGENS");
  mem[0x95DB] = 0; openWindow(0, 0); h = hud(0x0CC0, 120, 150); publish(&h);
  ck(!count(1, CT_UI_P_MEMBERS) && !findText("Members"), "rebirth: nos comandos, sem o painel da equipe");
  ck(!count(1, CT_UI_P_NOTE), "rebirth: nos comandos, sem descrição de técnica");
  ck(!findText("MP 30 / 60") && countText("Crono") == 2, "rebirth: de volta aos comandos, a faixa com o nome");
}

// The enemies' HP bars (TRS_BARRA_INIMIGO=1): one per enemy the target hand can reach, under its feet, below the panels.
static void inimigos(void) {
  fight(); openWindow(0, 0);
  for (int k = 0; k < 6; k++) { mem[0x96F8 + k] = 1; put16(0x5FB0 + k * 0x80, 100 - 10 * k); put16(0x5FB2 + k * 0x80, 100); }
  mem[0x9FFA + 1] = 0x80; mem[0xA0AB + 2] = 1; put16(0x5FB0 + 3 * 0x80, 0); put16(0x5FB0 + 4 * 0x80, 250);   // hidden, leaving, beaten, over the top
  CtUiBattleHud h = hud(0x0CC0, 120, 150);
  for (int k = 0; k < 8; k++) { h.foeX[k] = 40 + 20 * k; h.foeY[k] = 90; }
  h.foeY[5] = 223; mem[0x5FAD] = 7;
  publish(&h);
  ck(count(4, CT_UI_G_FOE) == 3, "inimigos: barra só em quem está em campo e com vida");
  ck(g_rec[0].type == 4 && g_rec[0].a == CT_UI_G_FOE && g_rec[0].x + g_rec[0].w / 2 == 40 && g_rec[0].y > 90, "inimigos: centrada sob os pés, antes dos painéis");
  ck(g_rec[0].v1 == 100 && g_rec[0].v2 == 100 && g_rec[1].v1 == 100 && g_rec[2].v1 == 50, "inimigos: vida e máximo, sem passar do cheio");
  ck(g_rec[2].y + g_rec[2].h < 224, "inimigos: não sai da tela embaixo");
  ck(!g_rec[0].len && g_rec[0].b == 255, "inimigos: sem mira, sem nome; nada perdido ainda");
  h.foeHand = 0x101; publish(&h);
  ck(g_rec[0].len == 4 && !strncmp(g_pool + g_rec[0].text, "Foe7", 4) && !g_rec[1].len && g_rec[0].y == g_rec[1].y + FB_NAME, "inimigos: o nome só em quem está na mira, numa linha acima da barra");
  h.foeHand = 0x1010; publish(&h);
  ck(!g_rec[0].len && g_rec[1].len, "inimigos: a mira muda, o nome muda na hora");
  h.foeHand = 0x111; publish(&h); h.foeHand = 0x101; mem[0x5FAD + 4 * 0x80] = 9;
  { int firme = 1; for (int f = 0; f < 12; f++) { publish(&h); if (!g_rec[0].len) firme = 0; } ck(firme, "inimigos: com vários alvos o nome não pisca com a mão"); }
  mem[0x9F34] = 1; mem[0x9F29 + 3] = 1; publish(&h);
  ck(g_rec[0].len == 13 && !strncmp(g_pool + g_rec[0].text, "Foe7  100/100", 13), "inimigos: com o item que lê a vida, os números vão com o nome");
  h.foeHand = 0; publish(&h);
  ck(!g_rec[0].len && !g_rec[1].len, "inimigos: sem a mão, os nomes somem");
  mem[0xB15B] = 80; mem[0xAFAE] = 20; put16(0x5FB0, 40); publish(&h);
  ck(g_rec[0].v1 == 40 && g_rec[0].b == 255 && g_rec[0].c == 191, "inimigos: o golpe deixa o trecho perdido; a vez em três quartos");
  for (int f = 0; f < 120; f++) publish(&h);
  ck(g_rec[0].b == 102, "inimigos: o trecho perdido se esvazia até a vida");
  put16(0x5FB0, 0); publish(&h);
  ck(g_rec[0].type == 4 && g_rec[0].v1 == 0 && g_rec[0].b == 102, "inimigos: o último golpe ainda se esvazia");
  for (int f = 0; f < 60; f++) publish(&h);
  ck(count(4, CT_UI_G_FOE) == 2, "inimigos: derrotado, a barra sai");
  h.bandLines = 0; publish(&h);
  ck(CtUiCount() == 0, "inimigos: sem a faixa da luta, nada");
}

// Mode 2: a "?" (max 0) for the HP of the enemies never beaten. The first of a kind falls without showing it.
static void derrotados(void) {
  fight(); openWindow(0, 0);
  for (int k = 0; k < 3; k++) { mem[0x96F8 + k] = 1; mem[0x5FAD + k * 0x80] = k == 2 ? 9 : 7; put16(0x5FB0 + k * 0x80, 60); put16(0x5FB2 + k * 0x80, 100); }
  CtUiBattleHud h = hud(0x0CC0, 120, 150);
  for (int k = 0; k < 8; k++) { h.foeX[k] = 40 + 20 * k; h.foeY[k] = 90; }
  h.foeHand = 0x101; publish(&h);
  ck(count(4, CT_UI_G_FOE) == 3 && !g_rec[0].v2 && !g_rec[1].v2 && !g_rec[2].v2 && !g_rec[0].v1 && !g_rec[0].b, "derrotados: inimigo novo com a vida desconhecida, sem pista dela");
  ck(g_rec[0].len == 4 && !strncmp(g_pool + g_rec[0].text, "Foe7", 4), "derrotados: o nome aparece na mira");
  put16(0x5FB0, 0); publish(&h); g_known = 7; publish(&h);
  ck(count(4, CT_UI_G_FOE) == 2 && g_rec[0].v1 == 60 && g_rec[0].v2 == 100 && !g_rec[1].v2, "derrotados: vencido o primeiro, o outro da espécie mostra a vida");
  mem[0x9F34] = 1; mem[0x9F29 + 5] = 1; publish(&h);
  ck(g_rec[1].v2 == 100, "derrotados: o item que lê a vida mostra a de um desconhecido");
  mem[0x9F34] = 0; put16(0x5FB0 + 0x80, 0); publish(&h);
  ck(count(4, CT_UI_G_FOE) == 2 && !g_rec[0].v1 && g_rec[0].b, "derrotados: o conhecido, ao cair, esvazia a barra");
}

// The party standing still outside a fight (record 8): the seated members only, from their sheets.
static const char* nomeDe(int id) { return id == 1 ? "Mar\x7Fle" : id == 6 ? "Magus" : "Crono"; }
static void equipe(void) {
  memset(mem, 0, sizeof mem);
  mem[0x2980] = 6; mem[0x2981] = 0x80; mem[0x2982] = 1;
  put16(0x2600 + 6 * 0x50 + 3, 914); put16(0x2600 + 6 * 0x50 + 0x3F, 999); put16(0x2600 + 6 * 0x50 + 7, 31); put16(0x2600 + 6 * 0x50 + 9, 99);
  put16(0x2600 + 0x50 + 3, 0); put16(0x2600 + 0x50 + 0x3F, 70);
  CtUiFrameBegin();
  CtUiEquipe(NULL, nomeDe); CtUiEquipe(mem, NULL);
  ck(g_nrec == 0, "equipe: no memory or no names, no record");
  CtUiEquipe(mem, nomeDe);
  ck(g_nrec == 2 && g_rec[0].type == 8 && g_rec[1].type == 8, "equipe: one record per seated member");
  ck(g_rec[0].a == 0 && g_rec[0].b == 6 && g_rec[1].a == 2 && g_rec[1].b == 1, "equipe: seat and character");
  ck(g_rec[0].v1 == 914 && g_rec[0].v2 == 999 && g_rec[0].x == 31 && g_rec[0].y == 99, "equipe: HP and MP, now and at most");
  ck(g_rec[1].v1 == 0 && g_rec[1].v2 == 70, "equipe: a fallen member still has a record");
  ck(g_rec[0].len == 5 && !memcmp(g_pool + g_rec[0].text, "Magus", 5), "equipe: the name");
  ck(g_rec[1].len == 5 && !memcmp(g_pool + g_rec[1].text, "Marle", 5), "equipe: an unknown letter is left out");
}

// The technique's name over who uses it (CtUiBattleSkill), in the Rebirth theme; every other one refuses it.
static const Rec* skill(int foe, int nth) {
  for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 4 && g_rec[i].a == (foe ? CT_UI_G_SKILL_FOE : CT_UI_G_SKILL) && nth-- == 0) return &g_rec[i];
  return NULL;
}
static void tecnicas(int rebirthOn) {
  fight(); openWindow(0, 0);
  CtUiBattleHud h = hud(0x0CC0, 120, 150);
  for (int c = 0; c < 11; c++) { h.liveX[c] = 40 + 18 * c; h.liveY[c] = 150; h.headY[c] = 110; mem[0x96F5 + c] = 1; }
  mem[0x2980] = 0; mem[0x2981] = 1; mem[0x2982] = 2;
  h.liveX[0] = 40; h.liveX[1] = 200; h.liveX[2] = 120;
  if (!rebirthOn) {
    CtUiBattlePartySkill(mem, 0, 2);
    ck(!CtUiBattleSkill(1 << 3, "Beijo"), "técnica: outro tema recusa o nome, a faixa do jogo fica com ele");
    publish(&h); ck(!skill(0, 0) && !skill(1, 0), "técnica: outro tema não publica nada"); return;
  }
  g_localized = 1; g_members = 0x80 | 0x40;
  CtUiBattlePartySkill(mem, 0, 2); publish(&h);
  const Rec *a = skill(0, 0), *b = skill(0, 1);
  ck(a && b && !skill(0, 2) && !skill(1, 0) && !strcmp(txt(a), "Localized action") && !strcmp(txt(b), txt(a)), "técnica dupla: o nome traduzido sobre os dois");
  ck(a && b && a->x == 40 && b->x == 200 && a->y == 110 - SK_GAP && a->v1 > 0 && a->v1 < 255, "técnica: logo acima da figura, surgindo aos poucos");
  h.headY[0] = 100; h.liveX[0] = 60; publish(&h); a = skill(0, 0);
  ck(a && a->x == 60 && a->y == 110 - SK_GAP, "técnica: segue quem usa e não pula com o golpe");
  h.headY[0] = 70; for (int i = 0; i < 12; i++) publish(&h);
  a = skill(0, 0); ck(a && a->y == 70 - SK_GAP, "técnica: num salto, o nome sobe junto");
  h.headY[0] = 110; for (int i = 0; i < 12; i++) publish(&h);
  a = skill(0, 0); ck(a && a->y == 110 - SK_GAP, "técnica: e desce com a figura");
  h.bandLines = 0; publish(&h); ck(skill(0, 0) != NULL, "técnica: aparece mesmo com a faixa da luta fechada"); h.bandLines = 48;
  for (int i = 0; i < SK_LIFE; i++) publish(&h);
  ck(!skill(0, 0), "técnica: some sozinha");
  g_members = 0; g_localized = 0;
  ck(CtUiBattleSkill(1 << 5, "  Beijo"), "técnica do inimigo aceita"); publish(&h); a = skill(1, 0);
  ck(a && !skill(0, 0) && !strcmp(txt(a), "Beijo") && a->x == h.liveX[5], "técnica do inimigo: registro próprio, sobre ele");
  mem[0x96F5 + 5] = 0; publish(&h); ck(!skill(1, 0), "técnica: quem saiu de campo não a mostra"); mem[0x96F5 + 5] = 1;
  CtUiBattleSkill(0, NULL); publish(&h); ck(!skill(1, 0), "técnica: luta nova começa sem nomes");
  ck(!CtUiBattleSkill(1 << 3, "") && !CtUiBattleSkill(1 << 3, "Uma\nfala") && !CtUiBattleSkill(1 << 3, "Uma fala comprida demais para uma etiqueta"), "técnica: vazio, duas linhas ou fala longa ficam na faixa");
  for (int c = 0; c < 11; c++) { h.liveX[c] = 100; h.liveY[c] = 40; h.headY[c] = 10; }
  CtUiBattleSkill(0x7FF, "Mesmo nome"); publish(&h);
  ck(skill(0, 0) && skill(0, 1) && skill(0, 0)->y >= SK_TOP && abs(skill(0, 0)->y - skill(0, 1)->y) >= SK_LINE, "técnica: dois no mesmo lugar, um nome acima do outro, na tela");
  CtUiBattleSkill(0, NULL);
  for (int top = 0; top < 2; top++) {
    h.y0 = top ? 8 : 160; h.liveX[4] = 240; h.liveY[4] = top ? 60 : 215; h.headY[4] = top ? 30 : 190;
    CtUiBattleSkill(1 << 4, "Nome grande"); publish(&h); a = skill(1, 0);
    ck(a && a->x + 2 * 11 <= 256 - RB_EDGE - (RB_W + RB_OUT) * 3 / 4, "técnica: o nome desvia dos cartões da equipe");
    CtUiBattleSkill(0, NULL);
  }
}

// The Abalone's and the Time Egg's arrangements (docs/INTERFACES_ABALONE_TIME_EGG.md): places of their own on every width.
static void fixo(int tema) {
  const int egg = tema == 'E';
  for (int W = 256; W <= 398; W += 142) for (int alto = 0; alto < 2; alto++) for (int foot = 0; foot < 2; foot++) {
    int cx, cb = CtUiBattleCardsBottom(W, &cx);
    if (egg) ck(cx == W && cb == 0, "fixo: nada reservado no canto de cima");
    else ck(cx == W - AB_CARD_TOP - AB_CARD_W && cb == AB_CARD_TOP + 3 * (AB_CARD_H + AB_CARD_GAP), "Abalone: o canto de cima à direita é da equipe");
    const int cardH = egg ? EG_H : AB_CARD_H;
    fight(); openWindow(0, 0);
    CtUiBattleHud h = hud(0x0CC0, foot ? 40 : 200, 150); h.spaceW = W; if (alto) { h.y0 = 8; h.bandTop = 8; }
    publish(&h);
    const Rec* sb = NULL; const Rec* lista = NULL; int fora = 0, cobre = 0, cards = 0;
    for (int i = 0; i < g_nrec; i++) {
      const Rec* r = &g_rec[i];
      if (r->type == 1 && r->a == CT_UI_P_MENU && (egg || r->h != cardH)) lista = r;
      if (r->type == 1 && r->a == CT_UI_P_SELECT && (egg || r->x < W / 2)) sb = r;
      if (r->type == 1 && r->h == cardH) cards++;
      if (r->x < 0 || r->y < 0 || (r->type != 2 && (r->x + r->w > W || r->y + r->h > 224))) fora++;
    }
    for (int i = 0; lista && i < g_nrec; i++) {
      const Rec* r = &g_rec[i];
      if (r->type == 1 && r->h == cardH && r != lista && r->x < lista->x + lista->w && lista->x < r->x + r->w && r->y < lista->y + lista->h && lista->y < r->y + r->h) cobre++;
    }
    ck(cards == 3 && !fora, "fixo: a equipe inteira na tela");
    ck(lista && sb && !cobre, "fixo: a lista não cobre a equipe");
    if (egg) ck(lista && lista->x == eggLeft(W, 0) && (alto ? lista->y < 60 : lista->y > 100), "Time Egg: a lista sai do cartão de quem age");
    else ck(lista && lista->x == AB_EDGE && lista->y == AB_Y, "Abalone: comandos embaixo à esquerda, sempre");
    ck(findText("400") && findText("450") && findText("500"), "fixo: HP dos três");
    ck(findText("Golp") && findText("Tecn") && findText("Bols"), "fixo: os três comandos");
    ck(count(3, CT_UI_K_HAND) == 1 && count(3, CT_UI_K_ARROW) == 0, "fixo: uma marca na linha, nenhuma seta");
  }
  if (!egg) for (int W = 256; W <= 398; W += 142) for (int cur = 0; cur < 8; cur++) {   // the Tech list, over the commands
    fight(); openWindow(0, 0); CtUiBattleHud h = hud(0xA6E1, 120, 150); h.spaceW = W;
    mem[0x95DB] = 1; mem[0xA02A] = 8; mem[0x95EB] = 0; mem[0x95DF] = (uint8_t)cur; for (int i = 0; i < 8; i++) mem[0x94D0 + i] = (uint8_t)(1 + i);
    publish(&h); const Rec* lista = NULL; const Rec* nota = NULL; const Rec* sel = NULL; int fora = 0;
    for (int i = 0; i < g_nrec; i++) { const Rec* r = &g_rec[i];
      if (r->type == 1 && r->a == CT_UI_P_MENU && r->x == AB_EDGE + AB_OVER) lista = r;
      if (r->type == 1 && r->a == CT_UI_P_MESSAGE) nota = r;
      if (r->type == 1 && r->a == CT_UI_P_SELECT) sel = r;
      if (r->type == 1 && (r->x < 0 || r->y < 0 || r->x + r->w > W || r->y + r->h > 224)) fora++; }
    ck(lista && lista->y > AB_Y && !fora, "Abalone: a lista de técnicas abre sobre os comandos, deslocada, inteira na tela");
    ck((findText("Golp") || findText("Att.")) && !findText("Bols") && !findText("Item"), "Abalone: atrás da lista só o comando que ela não cobre");
    ck(sel && nota && (nota->y >= sel->y + sel->h || nota->y + nota->h <= sel->y), "Abalone: a descrição fica junto da técnica marcada, sem cobri-la");
  }
  fight(); openWindow(0, 0);
  mem[0x96F5 + 1] = 0; mem[0x96F5 + 2] = 0; CtUiBattleHud h = hud(0x0CC0, 120, 150); publish(&h);
  ck(!findText("450") && findText("400"), "fixo: equipe de um só");
  h.bandLines = 0; publish(&h); ck(CtUiCount() == 0, "fixo: menu escondido = nada");
}

// The rewards piled on the right (CtUiBattleReward), in the Rebirth theme.
static const Rec* row(int nth) { for (int i = 0; i < g_nrec; i++) if (g_rec[i].type == 4 && g_rec[i].a == CT_UI_G_REWARD && nth-- == 0) return &g_rec[i]; return NULL; }
static void ganhos(int rebirthOn) {
  fight(); openWindow(0, 0);
  CtUiBattleHud h = hud(0x0CC0, 120, 150);
  if (!rebirthOn) { ck(!CtUiBattleReward(0, "9 EXP"), "ganhos: outro tema recusa, a faixa fica com a linha"); publish(&h); ck(!row(0), "ganhos: outro tema não publica nada"); return; }
  ck(!CtUiBattleReward(0, " \n "), "ganhos: linha vazia recusada");
  ck(CtUiBattleReward(0, "Got  9\nEXP!") && CtUiBattleReward(3, "Got 1x Tonic!"), "ganhos: linhas aceitas"); h.bandLines = 0; publish(&h);
  const Rec *a = row(0), *b = row(1);
  ck(a && b && !row(2) && !strcmp(txt(a), "Got 9 EXP!") && a->v2 == 0 && b->v2 == 3, "ganhos: as duas juntas, uma linha cada, com o tipo do ícone");
  ck(a && b && b->y == a->y + RW_STEP && a->x == b->x && a->x > 100 && a->x + a->w <= 256 && a->v1 < 255, "ganhos: empilhadas à direita, surgindo aos poucos");
  h.y0 = 8; publish(&h); a = row(0); ck(a && a->y >= 67, "ganhos: abaixo dos cartões, quando a equipe está em cima");
  h.y0 = 160; for (int i = 0; i < 20; i++) CtUiBattleReward(4, "Level up!");
  publish(&h); a = row(RW_ROWS - 1);
  ck(a && !row(RW_ROWS) && a->y + a->h <= 148, "ganhos: muitas linhas, só as últimas, sem chegar à equipe embaixo");
  int n = 0; for (; n < 400; n++) { CtUiFrameBegin(); CtUiBattleRewardsField(256, 0); if (!row(0)) break; }
  ck(n == RW_STAY + RW_READ * RW_ROWS - 1, "ganhos: de volta à exploração, ficam o tempo que resta e somem");
  for (int i = 0; i < 3; i++) CtUiBattleReward(0, "x");
  for (n = 0; n < 400; n++) { CtUiFrameBegin(); CtUiBattleRewardsField(256, 0); if (!row(0)) break; }
  ck(n == 120, "ganhos: três linhas somem em dois segundos");
  CtUiBattleReward(0, "x"); for (n = 0; n < 400; n++) { publish(&h); if (!row(0)) break; }
  ck(n == 100, "ganhos: o tempo corre também antes de sair da luta");
  CtUiBattleReward(0, "x"); CtUiFrameBegin(); CtUiBattleRewardsField(256, 1); ck(!row(0), "ganhos: uma fala os encerra");
  CtUiBattleReward(0, "x"); CtUiBattleReward(-1, NULL); publish(&h); ck(!row(0), "ganhos: luta nova começa sem eles");
}

int main(int argc, char** argv) {
  const char* modo = argc > 1 ? argv[1] : "";
  setenv("TRS_UI_RETRATOS", "1", 1);   // the faces asked for below are the host's own
  ck(CtUiOn(), "TUI1 ligado (TRS_EMBEDDED=1, TRS_UI_ABALONE=1)");
  if (!strcmp(modo, "compacto")) { ck(CtUiBattleCompact() == 1 && !CtUiBattleFixo(), "TRS_UI_BATALHA=compacto e TRS_UI_THEME=madreperola: o menu compacto ao lado de quem age"); compacto(); tecnicas(0); ganhos(0); }
  else if (!strcmp(modo, "rebirth")) { ck(CtUiBattleRebirth() == 1, "TRS_UI_THEME=rebirth liga o arranjo Rebirth"); rebirth(); tecnicas(1); ganhos(1); }
  else if (!strcmp(modo, "abalone") || !strcmp(modo, "timeegg")) { ck(CtUiBattleFixo() == 1, "tema com lugar próprio na luta"); fixo(*modo == 'a' ? 'A' : 'E'); }
  else if (!strcmp(modo, "classico")) { ck(CtUiBattleCompact() == 0, "sem TRS_UI_BATALHA: menu clássico"); classico(); }
  else if (!strcmp(modo, "inimigos")) inimigos();
  else if (!strcmp(modo, "derrotados")) derrotados();
  else if (!strcmp(modo, "equipe")) equipe();
  else { fprintf(stderr, "uso: %s classico|compacto|rebirth|abalone|timeegg|inimigos|derrotados|equipe\n", argv[0]); return 2; }
  printf("menu_batalha %s: %d ok, %d falhas\n", modo, g_ok, g_falhas);
  return g_falhas ? 1 : 0;
}
