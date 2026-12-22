// ct_ui_m.c -- DEV09 interface Abalone, frente M: the menus' records, collected, edited and published (ct_ui_m.h).
// Code written for this project.
#include "ct_ui_m.h"
#include "ct_ui.h"
#include <stdlib.h>
#include <string.h>

#define UIM_MAX 3072
#define UIM_POOL (96 * 1024)
#define UIM_LAYERS 4

enum { R_PANEL = 1, R_TEXT = 2, R_CURSOR = 3, R_GAUGE = 4, R_ICON = 5, R_GLYPH = 6, R_ARTE = 7 };
typedef struct {
  uint8_t type, layer, a, b, c;
  int16_t x, y, w, h;
  uint16_t v1, v2;
  uint32_t grp, order;
  uint32_t text; uint16_t len;
} URec;

static URec g_r[UIM_MAX]; static int g_n;
static char g_pool[UIM_POOL]; static uint32_t g_npool;
static URec g_saved[UIM_MAX]; static int g_nsaved;
static char g_savedPool[UIM_POOL]; static uint32_t g_nsavedPool;
static int g_cap, g_layer;
static uint32_t g_grp = 1, g_auto = 1, g_order;
static const void* g_bound[UIM_LAYERS];

int CtUiMOn(void) { return g_cap && CtUiOn(); }
void CtUiMBegin(void) {
  if (!CtUiOn()) return;
  static char tmp[UIM_POOL]; uint32_t np = 0;
  int k = 0;                                           // the strips' records stay (their buffers do)
  for (int i = 0; i < g_n; i++) {
    if (!g_r[i].layer) continue;
    URec r = g_r[i];
    if (r.len) { memcpy(tmp + np, g_pool + r.text, r.len); r.text = np; np += r.len; }
    g_r[k++] = r;
  }
  memcpy(g_pool, tmp, np); g_npool = np;
  g_n = k; g_cap = 1; g_layer = 0; CtUiMBreak();
}
void CtUiMEnd(void) { g_cap = 0; g_layer = 0; }
void CtUiMLayerBind(int layer, const void* buffer) { if (layer > 0 && layer < UIM_LAYERS) g_bound[layer] = buffer; }
void CtUiMTarget(const void* buffer) {
  g_layer = 0;
  for (int l = 1; l < UIM_LAYERS; l++) if (buffer && g_bound[l] == buffer) g_layer = l;
}
static void compactWhere(int (*drop)(const URec*, const void*), const void* ctx) {
  int k = 0;
  for (int i = 0; i < g_n; i++) if (!drop(&g_r[i], ctx)) g_r[k++] = g_r[i];
  g_n = k;
}
static int dropLayer(const URec* r, const void* ctx) { return r->layer == *(const int*)ctx; }
void CtUiMLayerClear(int layer) { if (layer > 0 && layer < UIM_LAYERS) compactWhere(dropLayer, &layer); }

static URec* add(int type) {
  if (!CtUiMOn() || g_n >= UIM_MAX) return NULL;
  URec* r = &g_r[g_n++]; memset(r, 0, sizeof *r);
  r->type = (uint8_t)type; r->layer = (uint8_t)g_layer; r->grp = g_grp; r->order = ++g_order;
  return r;
}
static uint32_t pooled(const char* s, uint16_t* len) {
  size_t n = s ? strlen(s) : 0;
  if (n > 1000) n = 1000;
  if (g_npool + n > UIM_POOL) { *len = 0; return 0; }
  memcpy(g_pool + g_npool, s, n); uint32_t at = g_npool; g_npool += (uint32_t)n; *len = (uint16_t)n; return at;
}
void CtUiMBreak(void) { g_grp = ++g_auto & 0x7FFFFFFFu; }
static int g_mpref = -1;
void CtUiMPreferir(int cat) { g_mpref = cat; }
void CtUiMGroup(unsigned id) { g_grp = 0x80000000u | id; }
void CtUiMGlyph(int x, int y, int code, int color) {
  URec* r = add(R_GLYPH); if (!r) return;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = 8; r->h = 8; r->v1 = (uint16_t)(code & 0xFF); r->b = (uint8_t)color;
  r->v2 = (uint16_t)(g_mpref + 1);   // the category a front said it draws (a tech list: "Heal" the tech, not the item)
}
void CtUiMText(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  if (!utf8 || !*utf8) return;
  URec* r = add(R_TEXT); if (!r) return;
  r->a = (uint8_t)size; r->b = (uint8_t)color; r->c = (uint8_t)align;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)(cells * 8); r->h = (int16_t)size;
  r->text = pooled(utf8, &r->len);
  CtUiMBreak();
}
// The same, published as it is: never looked up in the game-text table (a part of a line being typed).
void CtUiMTextLiteral(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  int n0 = g_n;
  CtUiMText(x, y, cells, size, color, align, utf8);
  if (g_n > n0) g_r[g_n - 1].v1 = 1;
}
// c = 1: the panel's top is a cut (a band of a window, not its top edge); 2: its bottom is.
static void panelCut(int x, int y, int w, int h, int kind, int cut) {
  if (w <= 0 || h <= 0) return;
  for (int i = 0; i < g_n; i++) {                      // the same window painted again: once
    const URec* q = &g_r[i];
    if (q->type == R_PANEL && q->layer == g_layer && q->x == x && q->y == y && q->w == w && q->h == h && q->a == kind) return;
  }
  URec* r = add(R_PANEL); if (!r) return;
  r->a = (uint8_t)kind; r->b = 255; r->c = (uint8_t)cut; r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h;
}
void CtUiMPanel(int x, int y, int w, int h, int kind) { panelCut(x, y, w, h, kind, 0); }
// The bands of one window, drawn apart (a slide's cuts), become one panel again.
static void mergeBands(void) {
  for (int again = 1; again; ) {
    again = 0;
    for (int i = 0; i < g_n && !again; i++) {
      URec* a = &g_r[i];
      if (a->layer || a->type != R_PANEL) continue;
      for (int j = 0; j < g_n; j++) {
        URec* b = &g_r[j];
        if (j == i || b->layer || b->type != R_PANEL || b->x != a->x || b->w != a->w || b->a != a->a) continue;
        if (a->y + a->h != b->y || !(a->c & 2) || !(b->c & 1)) continue;
        a->h = (int16_t)(a->h + b->h); a->c = (uint8_t)((a->c & 1) | (b->c & 2));
        b->type = 0; again = 1; break;
      }
    }
  }
}
void CtUiMCursor(int x, int y, int kind) {
  URec* r = add(R_CURSOR); if (!r) return;
  r->a = (uint8_t)kind; r->x = (int16_t)x; r->y = (int16_t)y; r->w = 8; r->h = 8;
}
void CtUiMGauge(int x, int y, int w, int h, int value, int max, int kind) {
  URec* r = add(R_GAUGE); if (!r) return;
  r->a = (uint8_t)kind; r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h;
  r->v1 = (uint16_t)(value < 0 ? 0 : value > 65535 ? 65535 : value);
  r->v2 = (uint16_t)(max < 0 ? 0 : max > 65535 ? 65535 : max);
}
void CtUiMIcon(int x, int y, int code) {
  URec* r = add(R_ICON); if (!r) return;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = 8; r->h = 8; r->v1 = (uint16_t)code;
  if (code >= CT_UI_I_FITA) { r->w = 16; r->h = (int16_t)(code >= CT_UI_I_VELOZ ? 8 : 16); }   // the new interfaces' icons
}
void CtUiMArte(int x, int y, int w, int h, int kind, int charId, int flags) {
  if (w <= 0 || h <= 0) return;
  URec* r = add(R_ARTE); if (!r) return;
  r->a = (uint8_t)kind; r->b = (uint8_t)flags; r->v1 = (uint16_t)charId;
  r->x = (int16_t)x; r->y = (int16_t)y; r->w = (int16_t)w; r->h = (int16_t)h;
}

typedef struct { int layer, x0, y0, x1, y1; } Area;
static int dropErase(const URec* r, const void* ctx) {
  const Area* a = (const Area*)ctx;
  if (r->layer != a->layer) return 0;
  if (r->type == R_PANEL) return r->x >= a->x0 && r->y >= a->y0 && r->x + r->w <= a->x1 && r->y + r->h <= a->y1;
  int cx = r->x + (r->type == R_TEXT ? 4 : r->w / 2), cy = r->y + (r->type == R_GAUGE || r->type == R_ARTE ? r->h / 2 : 4);
  return cx >= a->x0 && cx < a->x1 && cy >= a->y0 && cy < a->y1;
}
void CtUiMErase(int x, int y, int w, int h) {
  if (!CtUiMOn() || w <= 0 || h <= 0) return;
  Area a = { g_layer, x, y, x + w, y + h };
  compactWhere(dropErase, &a);
}
int CtUiMMark(void) { return g_n; }
void CtUiMDrop(int from, int to) {
  if (from < 0) from = 0; if (to > g_n) to = g_n;
  if (from >= to) return;
  int k = from;
  for (int i = from; i < to; i++) if (g_r[i].layer) g_r[k++] = g_r[i];   // (a strip's records are not the picture's)
  for (int i = to; i < g_n; i++) g_r[k++] = g_r[i];
  g_n = k;
}
void CtUiMLayerBlit(int layer, int dx, int dy, int x0, int y0, int x1, int y1) {
  if (!CtUiMOn() || layer <= 0 || layer >= UIM_LAYERS) return;
  int n = g_n;
  for (int i = 0; i < n && g_n < UIM_MAX; i++) {
    if (g_r[i].layer != layer) continue;
    URec r = g_r[i];
    r.x = (int16_t)(r.x + dx); r.y = (int16_t)(r.y + dy);
    int box = r.type == R_PANEL || r.type == R_ARTE;
    int cx = r.x + (box ? r.w / 2 : 4), cy = r.y + (box ? r.h / 2 : 4);
    if (cx < x0 || cx >= x1 || cy < y0 || cy >= y1) continue;
    r.layer = 0; r.order = ++g_order;
    g_r[g_n++] = r;
  }
}
void CtUiMSave(void) {
  if (!CtUiOn()) return;
  memcpy(g_saved, g_r, sizeof(URec) * (size_t)g_n); g_nsaved = g_n;
  memcpy(g_savedPool, g_pool, g_npool); g_nsavedPool = g_npool;
}
void CtUiMRestore(void) {
  if (!CtUiOn()) return;
  memcpy(g_r, g_saved, sizeof(URec) * (size_t)g_nsaved); g_n = g_nsaved;
  memcpy(g_pool, g_savedPool, g_nsavedPool); g_npool = g_nsavedPool;
}
int CtUiMCount(void) {
  int n = 0;
  for (int i = 0; i < g_n; i++) if (!g_r[i].layer) n++;
  return n;
}

// ---- publishing
static int glyphCmpCell(const void* pa, const void* pb) {
  const URec* a = *(const URec* const*)pa; const URec* b = *(const URec* const*)pb;
  if (a->y != b->y) return a->y - b->y;
  if (a->x != b->x) return a->x - b->x;
  return a->order < b->order ? -1 : a->order > b->order;
}
static int glyphCmpRun(const void* pa, const void* pb) {
  const URec* a = *(const URec* const*)pa; const URec* b = *(const URec* const*)pb;
  if (a->grp != b->grp) return a->grp < b->grp ? -1 : 1;
  if (a->y != b->y) return a->y - b->y;
  if (a->x != b->x) return a->x - b->x;
  return a->order < b->order ? -1 : a->order > b->order;
}
static int decodeGlyph(int code, char out[8]) {
  if (code == 0x2D) { out[0] = ':'; out[1] = 0; return 1; }   // the menu font's colon (": count", "by:", HH:MM)
  if (code == 0xEE) { out[0] = '#'; out[1] = 0; return 1; }   // the 8x8 menu font's EE is the '#' ("Save #", "# Owned")
  return CtUiDecodeMenuCode(code, out);
}
static void flushGlyphs(int dx, int dy) {
  static const URec* list[UIM_MAX];
  int n = 0;
  for (int i = 0; i < g_n; i++) if (!g_r[i].layer && g_r[i].type == R_GLYPH) list[n++] = &g_r[i];
  if (!n) return;
  qsort(list, (size_t)n, sizeof *list, glyphCmpCell);
  int m = 0;                                           // one letter a cell: the last drawn
  for (int i = 0; i < n; i++) {
    if (m && list[m - 1]->x == list[i]->x && list[m - 1]->y == list[i]->y) list[m - 1] = list[i];
    else list[m++] = list[i];
  }
  qsort(list, (size_t)m, sizeof *list, glyphCmpRun);
  char buf[512]; int w = 0, x0 = 0, y0 = 0, col = 0, lastX = 0, cells = 0, open = 0, pref = -1; uint32_t grp = 0;
  for (int i = 0; i <= m; i++) {
    const URec* g = i < m ? list[i] : NULL;
    char u[8]; int k = 0, icon = 0, code = g ? g->v1 : 0;
    if (g) { if (code >= 0x20 && code <= 0x2F && code != 0x2D) icon = 1; else k = decodeGlyph(code, u); }
    int cont = open && g && !icon && k && g->grp == grp && g->y == y0 && g->b == col && (g->x == lastX + 8 || g->x == lastX + 16);
    if (open && !cont) {
      while (w > 0 && buf[w - 1] == ' ') { w--; cells--; }
      buf[w] = 0;
      if (w) { CtUiPreferir(pref); CtUiText(x0 + dx, y0 + dy, cells, CT_UI_S_MENU, col, CT_UI_A_LEFT, buf); CtUiPreferir(-1); }
      open = 0; w = 0;
    }
    if (!g) break;
    if (icon) { CtUiIcon(g->x + dx, g->y + dy, code); continue; }
    if (!k) continue;
    if (!open) {
      if (u[0] == ' ' && u[1] == 0) continue;          // a text never starts with a blank cell
      open = 1; x0 = g->x; y0 = g->y; col = g->b; grp = g->grp; w = 0; cells = 0; lastX = g->x - 8; pref = (int)g->v2 - 1;
    }
    if (g->x == lastX + 16 && w < (int)sizeof buf - 9) { buf[w++] = ' '; cells++; }
    if (w + k < (int)sizeof buf - 1) { memcpy(buf + w, u, (size_t)k); w += k; }
    lastX = g->x; cells++;
  }
}
void CtUiMFlush(int dx, int dy) {
  if (!CtUiOn()) return;
  CtUiSetScreen(CT_UI_MENU);
  mergeBands();
  for (int i = 0; i < g_n; i++) {                      // the panels first (the host lays them under the picture)
    const URec* r = &g_r[i];
    if (!r->layer && r->type == R_PANEL) CtUiPanel(r->x + dx, r->y + dy, r->w, r->h, r->a, r->b);
  }
  for (int i = 0; i < g_n; i++) {
    const URec* r = &g_r[i];
    if (r->layer) continue;
    char t[1024];
    switch (r->type) {
      case R_TEXT:
        if (r->len >= sizeof t) break;
        memcpy(t, g_pool + r->text, r->len); t[r->len] = 0;
        if (r->v1) CtUiTextLiteral(r->x + dx, r->y + dy, r->w / 8, r->a, r->b, r->c, t);
        else CtUiText(r->x + dx, r->y + dy, r->w / 8, r->a, r->b, r->c, t);
        break;
      case R_CURSOR: CtUiCursor(r->x + dx, r->y + dy, r->a); break;
      case R_GAUGE:  CtUiGauge(r->x + dx, r->y + dy, r->w, r->h, r->v1, r->v2, r->a); break;
      case R_ICON:   CtUiIcon(r->x + dx, r->y + dy, r->v1); break;
      case R_ARTE:   CtUiArte(r->x + dx, r->y + dy, r->w, r->h, r->a, r->v1, r->b); break;
    }
  }
  flushGlyphs(dx, dy);
}

// ---- windows from a captured chrome map
static int winTL(int t)  { return t == 0x3DC || t == 0x300; }
static int winTR(int t)  { return t == 0x3DF || t == 0x303; }
static int winBL(int t)  { return t == 0x3E4 || t == 0x308; }
static int winL(int t)   { return t == 0x3E0 || t == 0x3E2 || t == 0x304 || t == 0x306; }
static int winR(int t)   { return t == 0x3E1 || t == 0x3E3 || t == 0x305 || t == 0x307 || winTR(t); }
void CtUiMPanelsFromMap(const uint16_t* tm, int tmw, int rowLo, int rowHi, int colLo, int colHi, int yShift,
                        int clipTop, int clipBot, int which) {
  if (!CtUiMOn() || !tm) return;
  for (int ty = rowLo; ty <= rowHi; ty++)
    for (int tx = colLo; tx <= colHi; tx++) {
      int t = tm[ty * tmw + tx] & 0x3FF;
      int box = t == 0x3A4 || (t == 0x3A7 && ty == rowLo);
      int win = winTL(t) || (winL(t) && ty == rowLo);
      if (!((box && (which & 2)) || (win && (which & 1)))) continue;
      int x1 = tx, y1 = ty;                            // the top-right and the bottom-left pieces
      if (box) {
        while (x1 < colHi && (tm[ty * tmw + x1] & 0x3FF) != 0x3A6 && (tm[ty * tmw + x1] & 0x3FF) != 0x3A8) x1++;
        while (y1 < rowHi && (tm[y1 * tmw + tx] & 0x3FF) != 0x3A9) y1++;
      } else {
        while (x1 < colHi && !winR(tm[ty * tmw + x1] & 0x3FF)) x1++;
        while (y1 < rowHi && !winBL(tm[y1 * tmw + tx] & 0x3FF)) y1++;
      }
      int py0 = ty * 8 + yShift, py1 = (y1 + 1) * 8 + yShift, cut = 0;
      if (!(winTL(t) || t == 0x3A4)) cut |= 1;           // (a band starting inside the window)
      if (box ? (tm[y1 * tmw + tx] & 0x3FF) != 0x3A9 : !winBL(tm[y1 * tmw + tx] & 0x3FF)) cut |= 2;
      if (py0 < clipTop) { py0 = clipTop; cut |= 1; }
      if (py1 > clipBot) { py1 = clipBot; cut |= 2; }
      if (py1 - py0 < 4) continue;
      panelCut(tx * 8, py0, (x1 - tx + 1) * 8, py1 - py0, CT_UI_P_MENU, cut);
    }
}
