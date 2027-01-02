// ct_ui.c -- DEV09 interface Abalone: record the game's windows and letters for the host instead of drawing them.
// Protocol TUI1 (docs/TUI1.md). Code written for this project.
#include "ct_ui.h"
#include "ct_abalone_embed.h"
#include "ct_quadro_fixo.h"
#include "texto_jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UI_MAX_REC 1024
#define UI_MAX_GLYPH 4096
#define UI_POOL (64 * 1024)

typedef struct { uint8_t type, a, b, c; int16_t x, y, w, h; uint16_t v1, v2; uint32_t text; uint16_t len; uint8_t orig; } Rec;
typedef struct { int16_t x, y; uint8_t code, color; uint16_t order; int8_t pref; } Glyph;

static int g_on = -1;
static Rec g_rec[UI_MAX_REC]; static int g_nrec;
static Glyph g_gl[UI_MAX_GLYPH]; static int g_ngl;
static char g_pool[UI_POOL]; static uint32_t g_npool;
static int g_spaceW = 256, g_spaceH = 224, g_screen = CT_UI_FIELD, g_brilho = 15;
static int g_pref = -1;                              // CtUiPreferir: the category a front says it is drawing

int CtUiOn(void) {
  if (g_on < 0) {
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
    const char* v = getenv("TRS_UI_ABALONE");
    const char* gv = getenv("CT_GRAVA_UI");              // (gravação de vídeo: os registros vão para um arquivo, sem o Abalone)
    g_on = (CtEmbedEnabled() || (gv && *gv)) && v && !strcmp(v, "1");
#else
    g_on = 0;
#endif
  }
  return g_on;
}
static int pedido(const char* nome, int* cache) {
  if (*cache < 0) {
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
    const char* v = getenv(nome);
    *cache = v && !strcmp(v, "1");
#else
    *cache = 0;
#endif
  }
  return *cache && CtUiOn();
}
int CtUiIconesNovos(void) { static int c = -1; return pedido("TRS_UI_ICONES", &c); }
int CtUiRetratosNovos(void) { static int c = -1; return pedido("TRS_UI_RETRATOS", &c); }
// The host has faces of its own only with the new portraits on; TRS_UI_PERSONAGENS alone means just the Rebirth theme's
// standing figures, which need no portraits.
static const char* rostosDoApp(void) {
  const char* v = getenv("TRS_UI_PERSONAGENS");
  return v && *v && CtUiRetratosNovos() ? v : NULL;
}
static int g_rostosJogo;                          // "rostos" was written: the host has the game's seven portraits
void CtUiRostosPublicar(const uint8_t* const* p) {
  static uint8_t b[4 + 7 * 48 * 48 * 3] = { 'T', 'R', 'F', '1' };
  if (!CtUiOn() || rostosDoApp()) return;
  for (int c = 0; c < 7; c++) {
    if (!p[c] || p[c][0] != 48 || p[c][1] != 48) return;
    memcpy(b + 4 + (size_t)c * 48 * 48 * 3, p[c] + 2, 48 * 48 * 3);
  }
  g_rostosJogo = CtEmbedWrite("rostos", "rostos.tmp", b, sizeof b, NULL, 0);
}
int CtUiRosto(int charId) {
  const char* v = rostosDoApp();
  if (charId < 0 || charId > 6) return 0;
  return v ? strchr(v, '0' + charId) != NULL : g_rostosJogo;
}
void CtUiFrameBegin(void) { g_nrec = 0; g_ngl = 0; g_npool = 0; g_screen = CT_UI_FIELD; g_pref = -1; g_brilho = 15; }
void CtUiSetBrilho(int b) { g_brilho = b < 0 ? 0 : b > 15 ? 15 : b; }
void CtUiPreferir(int cat) { g_pref = (cat >= 0 && cat < CT_TXT_N) ? cat : -1; }
void CtUiSetSpace(int w, int h) { if (w > 0 && h > 0) { g_spaceW = w; g_spaceH = h; } }
void CtUiSetScreen(int kind) { g_screen = kind; }
int CtUiCount(void) { return g_nrec + g_ngl; }

static Rec* add(int type) {
  if (!CtUiOn() || g_nrec >= UI_MAX_REC) return NULL;
  Rec* r = &g_rec[g_nrec++]; memset(r, 0, sizeof *r); r->type = (uint8_t)type; return r;
}
static uint32_t pooled(const char* s, uint16_t* len) {
  size_t n = s ? strlen(s) : 0;
  if (n > 2000) n = 2000;
  if (g_npool + n > UI_POOL) { *len = 0; return 0; }
  memcpy(g_pool + g_npool, s, n); uint32_t at = g_npool; g_npool += (uint32_t)n; *len = (uint16_t)n; return at;
}
void CtUiPanel(int x, int y, int w, int h, int kind, int alpha) {
  Rec* r = add(1); if (!r) return;
  r->a = (uint8_t)kind; r->b = (uint8_t)(alpha < 0 ? 0 : alpha > 255 ? 255 : alpha);
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h;
}
static void textRec(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  if (!utf8 || !*utf8) return;
  Rec* r = add(2); if (!r) return;
  r->a = (uint8_t)size; r->b = (uint8_t)color; r->c = (uint8_t)align;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)(cells * 8); r->h = (int16_t)size;
  r->text = pooled(utf8, &r->len);
}
void CtUiTextLiteral(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  textRec(x, y, cells, size, color, align, utf8);
}
// One piece of text, already trimmed: with the game text table (CT_TEXTO_JOGO), a known English text becomes its PT
// (texto_jogo.h); `lead` blanks the caller kept in front stay in front.
static void piece(int x, int y, int cells, int size, int color, int align, const char* s, size_t n, size_t lead) {
  char buf[2048], out[2048];
  if (n >= sizeof buf) n = sizeof buf - 1;
  memcpy(buf, s, n); buf[n] = 0;
  const char* pt = CtTextoJogoTroca() ? CtTextoJogoTrocarCat(buf, g_pref) : NULL;
  if (!pt) {
    int antes = g_nrec;
    textRec(x, y, cells, size, color, align, lead ? s - lead : buf);
    if (g_nrec > antes && CtTextoJogoAtivo() && size == CT_UI_S_MENU) g_rec[g_nrec - 1].orig = 1;   // see juntarPedacos
    return;
  }
  if (!*pt) return;                                    // the PT of this line went to the text's first line
  if (lead >= sizeof out / 2) lead = 0;
  memset(out, ' ', lead);
  snprintf(out + lead, sizeof out - lead, "%s", pt);
  if (!strchr(buf, '\n')) for (char* q = out; *q; q++) if (*q == '\n') *q = ' ';   // the game drew one line here
  textRec(x, y, cells, size, color, align, out);
}
// Menu-grid text (8-px cells) aligned left: the pieces split by two or more blanks are separate texts, each at its own
// cell (the game lays a name and its count, or two labels, on one row), trimmed. Other text goes whole.
void CtUiText(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  if (!utf8 || !*utf8 || !CtUiOn()) return;
  if (size == CT_UI_S_MENU && align == CT_UI_A_LEFT) {
    // a label the game spaces out inside one text ("Save   #") is still one text: a row without digits (a name and
    // its count, a stat and its value keep their columns), blanks folded, goes to the table first; only when the whole
    // row is not a known text do its pieces go one by one
    if (CtTextoJogoAtivo() && strstr(utf8, "  ") && !strpbrk(utf8, "0123456789")) {
      const char* s = utf8; int lead = 0;
      while (*s == ' ') { s++; lead++; }
      size_t n = strlen(s); while (n && s[n - 1] == ' ') n--;
      if (n && memchr(s, ' ', n)) {
        char buf[512]; if (n >= sizeof buf) n = sizeof buf - 1;
        memcpy(buf, s, n); buf[n] = 0;
        if (CtTextoJogoTrocarCat(buf, g_pref)) {
          int c2 = cells ? cells - lead : 0;
          piece(x + 8 * lead, y, c2 > 0 ? c2 : 0, size, color, align, s, n, 0);
          return;
        }
      }
    }
    const char* p = utf8; int ci = 0;                  // ci = cell index (one code point per cell)
    for (;;) {
      while (*p == ' ') { p++; ci++; }
      if (!*p) break;
      const char* s = p; int sci = ci;
      while (*p && !(p[0] == ' ' && p[1] == ' ')) { do p++; while (((unsigned char)*p & 0xC0) == 0x80); ci++; }
      size_t n = (size_t)(p - s);
      while (n && s[n - 1] == ' ') n--;
      int c2 = cells ? cells - sci : 0;
      piece(x + 8 * sci, y, c2 > 0 ? c2 : 0, size, color, align, s, n, 0);
    }
    return;
  }
  if (!CtTextoJogoTroca()) { textRec(x, y, cells, size, color, align, utf8); return; }
  const char* s = utf8; while (*s == ' ' || *s == '\n') s++;
  size_t n = strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '\n')) n--;
  if (!n) return;
  // the blanks in front stay (dialogue lines centre themselves with them); without a PT the text goes as it came
  const char* pt = CtTextoJogoTrocarCat(utf8, g_pref);
  if (!pt) { textRec(x, y, cells, size, color, align, utf8); return; }
  piece(x, y, cells, size, color, align, s, n, (size_t)(s - utf8));
}
// A small heading in the look of the Abalone's menus ("MENU PRINCIPAL"): TUI1 text with v1 bit 0 = capitals, spaced
// out (docs/TUI1.md). The text goes as it came (a name: no table).
void CtUiHeading(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  int n0 = g_nrec;
  textRec(x, y, cells, size, color, align, utf8);
  if (g_nrec > n0) g_rec[g_nrec - 1].v1 = CT_UI_T_CAPS;
}
void CtUiTextFalante(int x, int y, int cells, int size, int color, int align, const char* utf8, int nomeChars) {
  int n0 = g_nrec;
  CtUiText(x, y, cells, size, color, align, utf8);
  if (nomeChars > 0 && g_nrec == n0 + 1) { g_rec[n0].v1 |= CT_UI_T_FALANTE; g_rec[n0].v2 = (uint16_t)nomeChars; }
}
void CtUiCursor(int x, int y, int kind) { Rec* r = add(3); if (!r) return; r->a = (uint8_t)kind; r->x = (int16_t)x; r->y = (int16_t)y; }
void CtUiGauge(int x, int y, int w, int h, int value, int max, int kind) {
  Rec* r = add(4); if (!r) return;
  r->a = (uint8_t)kind; r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h;
  r->v1 = (uint16_t)(value < 0 ? 0 : value > 65535 ? 65535 : value); r->v2 = (uint16_t)(max < 0 ? 0 : max > 65535 ? 65535 : max);
}
void CtUiFoeGauge(int x, int y, int w, int h, int hp, int max, int trail, int turn, const char* name, int digits) {
  int n0 = g_nrec;
  CtUiGauge(x, y, w, h, hp, max, CT_UI_G_FOE);
  if (g_nrec == n0) return;
  Rec* r = &g_rec[n0];
  r->b = (uint8_t)(trail < 0 ? 0 : trail > 255 ? 255 : trail); r->c = (uint8_t)(turn < 0 ? 0 : turn > 255 ? 255 : turn);
  if (!name || !*name) return;
  const char* pt = CtTextoJogoTroca() ? CtTextoJogoTrocarCat(name, CT_TXT_INIMIGO) : NULL;
  char t[96];
  if (digits) snprintf(t, sizeof t, "%s  %d/%d", pt && *pt ? pt : name, hp, max);
  else snprintf(t, sizeof t, "%s", pt && *pt ? pt : name);
  r->text = pooled(t, &r->len);
}
void CtUiSkillName(int x, int y, int foe, int alpha, const char* name) {
  int n0 = g_nrec;
  if (!name || !*name) return;
  CtUiGauge(x, y, 0, 0, alpha, 255, foe ? CT_UI_G_SKILL_FOE : CT_UI_G_SKILL);
  if (g_nrec == n0) return;
  const char* pt = foe && CtTextoJogoTroca() ? CtTextoJogoTrocarCat(name, CT_TXT_BATALHA) : NULL;
  Rec* r = &g_rec[n0];
  r->text = pooled(pt && *pt ? pt : name, &r->len);
}
void CtUiReward(int x, int y, int w, int h, int kind, int alpha, const char* words) {
  int n0 = g_nrec;
  CtUiGauge(x, y, w, h, alpha, kind, CT_UI_G_REWARD);
  if (g_nrec > n0) g_rec[n0].text = pooled(words, &g_rec[n0].len);
}
void CtUiArte(int x, int y, int w, int h, int kind, int charId, int flags) {
  if (w <= 0 || h <= 0 || charId < 0 || charId > 7) return;
  Rec* r = add(6); if (!r) return;
  r->a = (uint8_t)kind; r->b = (uint8_t)flags;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h; r->v1 = (uint16_t)charId;
}
void CtUiIcon(int x, int y, int icon) { Rec* r = add(5); if (!r) return; r->x = (int16_t)x; r->y = (int16_t)y; r->v1 = (uint16_t)icon; }
void CtUiMapa(const uint8_t mask[4096], unsigned px, unsigned py, int mode, int terreno) {
  if (!mask || px >= 0x600 || py >= 0x400 || mode < 1 || mode > 2) return;   // the world is 48 x 32 areas
  char t[48 * 32 / 4 + 1]; int n = 0;
  for (int y = 0; y < 32; y++) for (int x = 0; x < 48; x += 4) {
    const uint8_t* m = mask + y * 64 + x;
    t[n++] = "0123456789abcdef"[(m[0] != 0) << 3 | (m[1] != 0) << 2 | (m[2] != 0) << 1 | (m[3] != 0)];
  }
  t[n] = 0;
  Rec* r = add(7); if (!r) return;
  r->a = (uint8_t)mode; r->b = (uint8_t)terreno; r->v1 = (uint16_t)px; r->v2 = (uint16_t)py; r->text = pooled(t, &r->len);
}
void CtUiTroca(int x, int y, int w, int code) {
  Rec* r = add(5); if (!r) return;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->v1 = (uint16_t)code;
}
void CtUiEquipe(const uint8_t* mem, const char* (*nameOf)(int)) {
  if (!mem || !nameOf) return;
  for (int s = 0; s < 3; s++) {
    int id = mem[0x2980 + s];
    if (id & 0x80) continue;                             // an empty seat
    const uint8_t* sh = mem + 0x2600 + (size_t)(id & 7) * 0x50;   // the sheet's fields as CtMenuPanelData reads them
    char nm[64]; int w = 0;
    for (const char* p = nameOf(id & 7); *p && w < (int)sizeof nm - 8; p++) {
      char u[8]; int k = CtUiDecodeVwfCode((unsigned char)*p, u);
      if (!k) k = CtUiDecodeMenuCode((unsigned char)*p, u);
      memcpy(nm + w, u, (size_t)k); w += k;
    }
    nm[w] = 0;
    Rec* r = add(8); if (!r) return;
    r->a = (uint8_t)s; r->b = (uint8_t)(id & 7);
    r->v1 = (uint16_t)(sh[3] | sh[4] << 8); r->v2 = (uint16_t)(sh[0x3F] | sh[0x40] << 8);
    r->x = (int16_t)(sh[7] | sh[8] << 8); r->y = (int16_t)(sh[9] | sh[10] << 8);
    r->text = pooled(nm, &r->len);
  }
}
void CtUiGlyph(int x, int y, int code, int color) {
  if (!CtUiOn() || g_ngl >= UI_MAX_GLYPH) return;
  Glyph* g = &g_gl[g_ngl]; g->x = (int16_t)x; g->y = (int16_t)y; g->code = (uint8_t)code; g->color = (uint8_t)color;
  g->order = (uint16_t)g_ngl; g->pref = (int8_t)g_pref; g_ngl++;
}

static int put(char out[8], unsigned cp) {          // UTF-8 encoder
  if (cp < 0x80) { out[0] = (char)cp; out[1] = 0; return 1; }
  if (cp < 0x800) { out[0] = (char)(0xC0 | cp >> 6); out[1] = (char)(0x80 | (cp & 0x3F)); out[2] = 0; return 2; }
  out[0] = (char)(0xE0 | cp >> 12); out[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[2] = (char)(0x80 | (cp & 0x3F)); out[3] = 0; return 3;
}
// The 24 accented letters the PT-BR mods draw in menu-font codes 80-97 (tools/menufont.py ORDEM).
static const unsigned kAcc80[24] = { 0xE3,0xED,0xE7,0xE1,0xC1,0xE9,0xE2,0xCD,0xFA,0xF3,0xC9,0xF4,0xE0,0xEA,0xF5,0xC0,0xC2,0xC3,0xCA,0xD3,0xD4,0xD5,0xDA,0xC7 };
// The dialogue font's F4-FE (fonte mod / texto_nativo): á à â ã é ê í ó ô õ ç.
static const unsigned kAccF4[11] = { 0xE1,0xE0,0xE2,0xE3,0xE9,0xEA,0xED,0xF3,0xF4,0xF5,0xE7 };
static unsigned punct(int v) {
  switch (v) {
    case 0xDE: return '!'; case 0xDF: return '?'; case 0xE0: return '/'; case 0xE1: return 0x201C; case 0xE2: return 0x201D;
    case 0xE3: return ':'; case 0xE4: return '&'; case 0xE5: return '('; case 0xE6: return ')'; case 0xE7: return '\'';
    case 0xE8: return '.'; case 0xE9: return ','; case 0xEA: return '='; case 0xEB: return '-'; case 0xEC: return '+';
    case 0xED: return '%'; case 0xEE: return 0x266B; case 0xEF: return ' '; case 0xF0: return 0x2665; case 0xF1: return 0x2026;
    case 0xF2: return 0x221E; case 0xF3: return '#';
  }
  return 0;
}
int CtUiDecodeMenuCode(int v, char out[8]) {
  out[0] = 0;
  if (v >= 0xA0 && v <= 0xB9) return put(out, 'A' + (v - 0xA0));
  if (v >= 0xBA && v <= 0xD3) return put(out, 'a' + (v - 0xBA));
  if (v >= 0xD4 && v <= 0xDD) return put(out, '0' + (v - 0xD4));
  if (v >= 0x73 && v <= 0x7C) return put(out, '0' + (v - 0x73));   // the battle / small digits
  if (v >= 0x80 && v <= 0x97) return put(out, kAcc80[v - 0x80]);
  if (v == 0xFF) return put(out, ' ');
  if (v == 0x5D) return put(out, '(');
  if (v == 0x5E) return put(out, ')');
  if (v == 0x5F) return put(out, ':');
  if (v == 0x72) return put(out, 0xB0);
  if (v == 0xEE) return put(out, '#');                // the 8x8 menu font's EE is '#' ("Save #", "# Owned")
  unsigned p = punct(v);
  return p ? put(out, p) : 0;
}
int CtUiDecodeVwfCode(int v, char out[8]) {
  out[0] = 0;
  if (v >= 0xF4 && v <= 0xFE) return put(out, kAccF4[v - 0xF4]);
  if (v == 0xEE) return put(out, 0x266B);             // the dialogue font's EE is the note
  if (v >= 0xA0 && v <= 0xF3) return CtUiDecodeMenuCode(v, out);
  if (v >= 0x20 && v < 0x7F) return put(out, (unsigned)v);
  return 0;
}
// 1.1.0 -- a description the game types letter by letter (the menus' item, tech, equip, settings and shop texts):
// the translation table only knows whole lines, so the whole line is looked up and the same share of the translation
// shows. Never the English start of a line that has a translation. 2 = typing done (draw the whole line as usual),
// 1 = `out` holds the visible part (UTF-8, trimmed), 0 = nothing to draw.
static int descDecode(const char* s, int n, char* out, int cap) {   // the first n characters (n < 0: all), trimmed
  int w = 0;
  for (int i = 0; s[i] && (n < 0 || i < n) && w < cap - 8; i++) {
    char u[8]; int k = CtUiDecodeVwfCode((unsigned char)s[i], u);
    if (!k) k = CtUiDecodeMenuCode((unsigned char)s[i], u);   // (80-97: the accents a translation mod draws in the menu font)
    if (k) { memcpy(out + w, u, (size_t)k); w += k; }
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
  int s0 = 0; while (out[s0] == ' ') s0++;
  if (s0) memmove(out, out + s0, (size_t)(w - s0 + 1));
  return w - s0;
}
int CtUiDescLine(const char* full, int n, char* out, int cap) {
  if (!out || cap < 16) return 0;
  out[0] = 0;
  if (!full || !*full || !n) return 0;
  int total = (int)strlen(full);
  if (n < 0 || n > total) n = total;
  char en[512]; descDecode(full, -1, en, (int)sizeof en);
  const char* pt = CtTextoJogoAtivo() ? CtTextoJogoTrocarCat(en, -1) : NULL;
  if (!pt) return descDecode(full, n, out, cap) > 0;
  if (!*pt) return 0;                                    // (this line's translation went to the text's first line)
  int cp = 0; for (const char* q = pt; *q; q++) if (((unsigned char)*q & 0xC0) != 0x80) cp++;
  int show = (int)(((long)n * cp + total - 1) / total), w = 0;
  if (show < 1) show = 1;
  for (const char* q = pt; *q; ) {                       // whole characters only: never half of a UTF-8 letter
    int k = 1; while (((unsigned char)q[k] & 0xC0) == 0x80) k++;
    if (show-- <= 0 || w + k > cap - 1) break;
    if (*q == '\n') out[w++] = ' '; else { memcpy(out + w, q, (size_t)k); w += k; }
    q += k;
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
  int s = 0; while (out[s] == ' ') s++;
  if (s) memmove(out, out + s, (size_t)(w - s + 1));
  return out[0] != 0;
}
int CtUiTypedLine(const char* full, int n, char* out, int cap) {
  if (!out || cap < 16) return 0;
  out[0] = 0;
  if (!full || !*full || !n) return 0;
  if (n < 0 || n >= (int)strlen(full)) return 2;
  return CtUiDescLine(full, n, out, cap);
}

void CtUiTextMenuCodes(int x, int y, int cells, int size, int color, int align, const uint8_t* codes, int n) {
  if (!CtUiOn() || !codes || n <= 0) return;
  char buf[512]; int w = 0;                            // one character per cell: an icon or an unknown code = a blank
  for (int i = 0; i < n && w < (int)sizeof buf - 8; i++) {
    int c = codes[i];
    if (c >= 0x20 && c <= 0x2F) { CtUiIcon(x + 8 * i, y, c); buf[w++] = ' '; continue; }
    char u[8]; int k = CtUiDecodeMenuCode(c, u);
    if (k) { memcpy(buf + w, u, (size_t)k); w += k; } else buf[w++] = ' ';
  }
  while (w > 0 && buf[w - 1] == ' ') w--;
  int s = 0; while (s < w && buf[s] == ' ') s++;
  buf[w] = 0;
  if (w > s) CtUiText(x + 8 * s, y, cells ? cells - s : 0, size, color, align, buf + s);
}

static int glyphCmp(const void* pa, const void* pb) {
  const Glyph* a = (const Glyph*)pa; const Glyph* b = (const Glyph*)pb;
  if (a->y != b->y) return a->y - b->y;
  if (a->x != b->x) return a->x - b->x;
  return (int)a->order - (int)b->order;                // a later draw at the same cell wins (kept last)
}
// Single glyphs become runs: same row, same colour, the next cell 8 px on (one blank cell between = a space).
static void flushGlyphs(void) {
  if (!g_ngl) return;
  qsort(g_gl, (size_t)g_ngl, sizeof *g_gl, glyphCmp);
  int n = 0;                                           // keep only the last glyph drawn in a cell
  for (int i = 0; i < g_ngl; i++) {
    if (n && g_gl[n - 1].x == g_gl[i].x && g_gl[n - 1].y == g_gl[i].y) g_gl[n - 1] = g_gl[i]; else g_gl[n++] = g_gl[i];
  }
  char buf[512]; int w = 0, x0 = 0, y0 = 0, col = 0, lastX = 0, cells = 0, open = 0, pref = -1, keep = g_pref;
  for (int i = 0; i <= n; i++) {
    const Glyph* g = i < n ? &g_gl[i] : NULL;
    char u[8]; int k = 0; int icon = 0;
    if (g) { if (g->code >= 0x20 && g->code <= 0x2F) icon = 1; else k = CtUiDecodeMenuCode(g->code, u); }
    int cont = open && g && !icon && k && g->y == y0 && g->color == col && (g->x == lastX + 8 || g->x == lastX + 16);
    if (open && !cont) {
      while (w > 0 && buf[w - 1] == ' ') w--;
      buf[w] = 0;
      if (w) { g_pref = pref; CtUiText(x0, y0, cells, CT_UI_S_MENU, col, CT_UI_A_LEFT, buf); g_pref = keep; }
      open = 0; w = 0;
    }
    if (!g) break;
    if (icon) { CtUiIcon(g->x, g->y, g->code); continue; }
    if (!k) continue;
    if (!open) {
      if (u[0] == ' ' && u[1] == 0) continue;           // a run never starts with a blank cell
      open = 1; x0 = g->x; y0 = g->y; col = g->color; w = 0; cells = 0; lastX = g->x - 8; pref = g->pref;
    }
    if (g->x == lastX + 16 && w < (int)sizeof buf - 9) { buf[w++] = ' '; cells++; }
    if (w + k < (int)sizeof buf - 1) { memcpy(buf + w, u, (size_t)k); w += k; }
    lastX = g->x; cells++;
  }
  g_ngl = 0;
}

static void le16(uint8_t* p, int v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
// The serialized records of the last sealed game frame (CtUiSeal): every present of that frame -- the frames between,
// a repeated present -- publishes the same list with its own sequence number, and a skipped present replaces it.
static uint8_t* g_sealed; static size_t g_sealedSize, g_sealedCap; static int g_sealedValid, g_sealedScreen;

static int celulasPx(const Rec* r) {                 // a text's width in game pixels (8 per code point when unknown)
  if (r->w > 0) return r->w;
  int n = 0; for (uint16_t i = 0; i < r->len; i++) if (((unsigned char)g_pool[r->text + i] & 0xC0) != 0x80) n++;
  return 8 * n;
}
// The game sometimes draws one label in two calls ("Save" and, a blank cell on, "#"): each piece alone is not a known
// text, so both stayed in English. Menu-size texts that were not translated, on the same row and colour, one blank cell
// apart, are tried together (up to three pieces); a known whole becomes one PT text in the first piece's place.
static void juntarPedacos(void) {
  if (!CtTextoJogoAtivo()) return;
  int apagou = 0;
  for (int i = 0; i < g_nrec; i++) {
    Rec* r = &g_rec[i];
    if (r->type != 2 || !r->orig) continue;
    int junto[2], nj = 0; char chave[600]; int fim = r->x + celulasPx(r);
    if (r->len >= sizeof chave) continue;
    memcpy(chave, g_pool + r->text, r->len); chave[r->len] = 0;
    for (int passo = 0; passo < 2; passo++) {
      int j = -1;
      for (int k = 0; k < g_nrec && j < 0; k++) {
        const Rec* o = &g_rec[k];
        if (k != i && o->type == 2 && o->orig && o->a == r->a && o->b == r->b && o->y == r->y && o->x == fim + 8) j = k;
      }
      if (j < 0) break;
      const Rec* o = &g_rec[j]; size_t l = strlen(chave);
      if (l + 1 + o->len >= sizeof chave) break;
      chave[l] = ' '; memcpy(chave + l + 1, g_pool + o->text, o->len); chave[l + 1 + o->len] = 0;
      junto[nj++] = j; fim = o->x + celulasPx(o);
      const char* pt = CtTextoJogoTrocarCat(chave, -1);
      if (!pt || !*pt) continue;
      uint16_t len; uint32_t at = pooled(pt, &len);
      if (!len) break;
      r->text = at; r->len = len; r->w = (int16_t)(fim - r->x); r->orig = 0;
      for (int q = 0; q < nj; q++) { g_rec[junto[q]].type = 0; apagou = 1; }
      break;
    }
  }
  if (!apagou) return;
  int n = 0; for (int i = 0; i < g_nrec; i++) if (g_rec[i].type) g_rec[n++] = g_rec[i];
  g_nrec = n;
}

static uint8_t* serialize(size_t* outSize) {
  flushGlyphs();
  juntarPedacos();
  size_t size = 24;
  for (int i = 0; i < g_nrec; i++) size += 20 + g_rec[i].len;
  uint8_t* b = (uint8_t*)malloc(size);
  if (!b) return NULL;
  memset(b, 0, 24); memcpy(b, "TUI1", 4);
  b[12] = (uint8_t)g_screen; b[13] = 1; le16(b + 14, g_nrec);
  b[16] = (uint8_t)(g_brilho + 1);                    // the frame's brightness (CtUiSetBrilho), 1-16
  size_t p = 24;
  for (int i = 0; i < g_nrec; i++) {
    const Rec* r = &g_rec[i]; uint8_t* q = b + p;
    q[0] = r->type; q[1] = r->a; q[2] = r->b; q[3] = r->c;
    le16(q + 4, r->x); le16(q + 6, r->y); le16(q + 8, r->w); le16(q + 10, r->h);
    le16(q + 12, r->v1); le16(q + 14, r->v2); le16(q + 16, r->len); le16(q + 18, 0);
    if (r->len) memcpy(q + 20, g_pool + r->text, r->len);
    p += 20 + r->len;
  }
  *outSize = size;
  return b;
}

void CtUiSeal(void) {
  if (!CtUiOn()) return;
  size_t size = 0; uint8_t* b = serialize(&size);
  if (b) {
    if (size > g_sealedCap) { uint8_t* n = (uint8_t*)realloc(g_sealed, size); if (n) { g_sealed = n; g_sealedCap = size; } }
    if (g_sealedCap >= size) { memcpy(g_sealed, b, size); g_sealedSize = size; g_sealedValid = 1; g_sealedScreen = b[12]; }
    free(b);
  }
  CtUiFrameBegin();
}

// CT_GRAVA_UI=<arquivo>: os registros selados de cada quadro mostrado, um atrás do outro: u32 tamanho + os bytes.
void CtUiGrava(void) {
  static FILE* f = (FILE*)1;
  if (f == (FILE*)1) { const char* e = getenv("CT_GRAVA_UI"); f = (e && *e) ? fopen(e, "wb") : NULL; }
  if (!f) return;
  uint32_t n = g_sealedValid ? (uint32_t)g_sealedSize : 0;
  if (n) { le16(g_sealed + 8, g_spaceW); le16(g_sealed + 10, g_spaceH); }
  fwrite(&n, 4, 1, f); if (n) fwrite(g_sealed, 1, n, f);
}
int CtUiTelaAtual(void) { return g_sealedValid ? g_sealedScreen : g_screen; }

int CtUiWrite(uint32_t seq) {
  if (!CtUiOn()) return 0;
  uint8_t* b; size_t size; int own = 0;
  if (g_sealedValid) { b = g_sealed; size = g_sealedSize; }
  else { b = serialize(&size); own = 1; if (!b) { CtUiFrameBegin(); return 0; } }
  b[4] = (uint8_t)seq; b[5] = (uint8_t)(seq >> 8); b[6] = (uint8_t)(seq >> 16); b[7] = (uint8_t)(seq >> 24);
  le16(b + 8, g_spaceW); le16(b + 10, g_spaceH);
  int ok = 0;
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  static CtQuadroFixo fixo = { -1, 0, 0, 0, "textos", NULL }; static int usa = -1; if (usa < 0) { const char* v = getenv("TRS_FRAME_FIXO"); usa = v && !strcmp(v, "1"); }
  if (usa) { uint8_t h[32] = { 'T', 'U', 'F', '1' }; CtEmbedLe32(h + 4, seq); CtEmbedLe32(h + 8, (uint32_t)size); ok = CtQuadroPoe(&fixo, h, b, size); }
  if (!ok) ok = CtEmbedWrite("ui", "ui.tmp", b, size, NULL, 0);
#endif
  if (own) { free(b); CtUiFrameBegin(); }
  return ok;
}
