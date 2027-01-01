// cenario_hd.c -- see cenario_hd.h.
#include "cenario_hd.h"
#include "sprite_png.h"
#include "viagem_3d.h"
#include "cenario_25d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { MAXA = CT_CEN_AREAS, BLK = 8, MAXS = 256, MAXP = 24, MAPW = 1024, MAPH = 1024 };
typedef struct { int scene, x, y, w, h, e, aw, bw, bh, set, hit; char art_[160]; uint64_t* mark; uint8_t* art; uint8_t* ok; } Area;
typedef struct { int scene, n, open; int x[MAXP], y[MAXP]; } Wall;    // (open: `livre`, the game's own wall is taken away there)
static Wall g_wall[MAXS]; static int g_walls;
static struct { int scene, v[4]; } g_luz[MAXA]; static int g_luzes;
static struct { int scene, like; } g_same[MAXA]; static int g_sames;   // (`igual`: a scene whose map is another one's)
static Area g_a[MAXA]; static int g_n, g_on = -1; static int g_use[MAXA], g_nu;
static uint64_t fnv(uint64_t h, const uint8_t* c) { for (int i = 0; i < 3; i++) h = (h ^ c[i]) * 1099511628211ull; return h; }
#define FNV0 14695981039346656037ull
static int covered(const Area* a, int x, int y) { return a->art[((size_t)y * a->e * a->aw + x * a->e) * 4 + 3] >= 128; }
static int marks(const char* p, Area* q) {
  FILE* f = fopen(p, "r"); if (!f) return 0;
  int ok = fscanf(f, "marcas %d %d", &q->w, &q->h) == 2 && q->w > 0 && q->h > 0 && q->x >= 0 && q->y >= 0 && q->w <= MAPW - q->x && q->h <= MAPH - q->y;
  if (ok) { q->bw = (q->w + BLK - 1) / BLK; q->bh = (q->h + BLK - 1) / BLK;
    ok = (q->mark = (uint64_t*)malloc((size_t)q->bw * q->bh * sizeof *q->mark)) != NULL; }
  for (int i = 0; ok && i < q->bw * q->bh; i++) { unsigned long long v = 0; ok = fscanf(f, "%16llx", &v) == 1; q->mark[i] = v; }
  fclose(f); return ok;
}
static int same(int scene) { for (int i = 0; i < g_sames; i++) if (g_same[i].scene == scene) return g_same[i].like; return scene; }
static int plain(const char* s) { return s[0] && !strstr(s, "..") && !strpbrk(s, "/\\:"); }
static int wall(const char* s, int open) {
  if (g_walls >= MAXS) return 0;
  Wall* w = &g_wall[g_walls]; int n = 0, at = 0; memset(w, 0, sizeof *w); w->open = open;
  if (sscanf(s, " %d%n", &w->scene, &at) != 1) return 0;
  for (s += at; w->n < MAXP && sscanf(s, " %d,%d%n", &w->x[w->n], &w->y[w->n], &n) == 2; s += n) w->n++;
  if (s[strspn(s, " \t\r\n")] || w->n < 3) return 0;
  g_walls++; return 1;
}
static int load(const char* dir) {
  char p[4096], ln[1024], r[160], a[160]; int bad = 0, no = 0;
  snprintf(p, sizeof p, "%s/cenario.txt", dir); FILE* f = fopen(p, "r"); if (!f) { fprintf(stderr, "[cenario-hd] RECUSADO: %s\n", p); return 0; }
  while (!bad && fgets(ln, sizeof ln, f)) { no++;
    if (ln[0] == '#' || !ln[strspn(ln, " \t\r\n")]) continue;
    if (!strncmp(ln, "solido ", 7)) { bad = !wall(ln + 7, 0); continue; }
    if (!strncmp(ln, "livre ", 6)) { bad = CtCen25On() && !wall(ln + 6, 1); continue; }
    if (!strncmp(ln, "igual ", 6)) {                                 // igual S A B ...: the scenes A, B ... use what the file says of S
      int s = 0, t = 0, at = 0, n = 0; const char* q = ln + 6; bad = sscanf(q, " %d%n", &s, &at) != 1;
      for (q += at; !bad && sscanf(q, " %d%n", &t, &at) == 1; q += at, n++) {
        bad = g_sames >= MAXA || t == s || same(t) != t || same(s) != s;
        for (int i = 0; !bad && i < g_sames; i++) bad = g_same[i].like == t;
        if (!bad) { g_same[g_sames].scene = t; g_same[g_sames++].like = s; } }
      bad = bad || !n || q[strspn(q, " \t\r\n")]; continue; }
    if (!strncmp(ln, "luz ", 4)) {
      int s = 0, v[4], at = 0; bad = g_luzes >= MAXA || sscanf(ln, "luz %d %d %d %d %d%n", &s, &v[0], &v[1], &v[2], &v[3], &at) != 5 || ln[at + strspn(ln + at, " \t\r\n")];
      for (int i = 0; !bad && i < 4; i++) bad = v[i] < 128 || v[i] > 256;
      for (int i = 0; !bad && i < g_luzes; i++) bad = g_luz[i].scene == s;
      if (!bad) { g_luz[g_luzes].scene = s; memcpy(g_luz[g_luzes++].v, v, sizeof v); }
      continue; }
    if (!strncmp(ln, "relevo ", 7)) {
      bad = sscanf(ln, "relevo %159s %159s", a, r) != 2 || !plain(a) || !plain(r); if (bad || !CtCen25On()) continue;
      snprintf(p, sizeof p, "%s/%s", dir, r); const int set = CtCen25Load(p, dir); bad = !set;
      for (int i = 0; i < g_n; i++) if (!strcmp(g_a[i].art_, a)) g_a[i].set = set;
      continue; }
    if (g_n >= MAXA) { bad = 1; break; }
    Area* q = &g_a[g_n]; int aw = 0, ah = 0;
    bad = sscanf(ln, "area %d %d %d %159s %159s", &q->scene, &q->x, &q->y, r, a) != 5 || !plain(r) || !plain(a);
    if (bad) break;
    snprintf(q->art_, sizeof q->art_, "%s", a);
    snprintf(p, sizeof p, "%s/%s", dir, r); bad = !marks(p, q);
    if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &aw, &ah, &q->art); }
    if (!bad) { q->e = aw / q->w; q->aw = aw; bad = (q->e != 1 && q->e != 2 && q->e != 4) || aw != q->w * q->e || ah != q->h * q->e; }
    if (!bad) { bad = !(q->ok = (uint8_t*)calloc((size_t)q->bw * q->bh, 1)); g_n++; } }
  fclose(f);
  if (bad || !g_n) { fprintf(stderr, "[cenario-hd] RECUSADO: %s, linha %d\n", dir, no); g_n = g_walls = g_luzes = g_sames = 0; return 0; }
  fprintf(stderr, "[cenario-hd] %d areas e %d paredes de %s\n", g_n, g_walls, dir); return 1;
}
static int inWall(const Wall* w, int x, int y) {                     // (the pixel's centre, even-odd rule)
  int in = 0; const double X = x + .5, Y = y + .5;
  for (int i = 0, j = w->n - 1; i < w->n; j = i++)
    if ((w->y[i] > Y) != (w->y[j] > Y) && X < (double)(w->x[j] - w->x[i]) * (Y - w->y[i]) / (w->y[j] - w->y[i]) + w->x[i]) in = !in;
  return in;
}
int CtCenHdSolid(int scene, int x, int y, int px, int py) {
  if (!CtCenHdOn()) return 0;
  scene = same(scene);
  for (int i = 0; i < g_walls; i++) { const Wall* w = &g_wall[i];
    if (w->open || w->scene != scene || !inWall(w, x, y)) continue;
    int held = 0;                                                    // (the feet's box: 7 pixels to each side, 7 up)
    for (int b = -7; !held && b <= 0; b++) for (int a = -7; a <= 7; a++) if (inWall(w, px + a, py + b)) { held = 1; break; }
    if (!held) return 1; }
  return 0;
}
int CtCenHdOpen(int scene, int x, int y) {
  if (CtCenHdOn()) for (int i = (scene = same(scene), 0); i < g_walls; i++) if (g_wall[i].open && g_wall[i].scene == scene && inWall(&g_wall[i], x, y)) return 1;
  return 0;
}
const int* CtCenHdLight(int scene) {
  if (CtCenHdOn()) for (int i = (scene = same(scene), 0); i < g_luzes; i++) if (g_luz[i].scene == scene) return g_luz[i].v;
  return NULL;
}
int CtCenHdOn(void) { if (g_on < 0) { const char* d = getenv("CT_CENARIO_HD"); g_on = d && *d ? load(d) : 0; if (g_on && CtCen25On()) CtViagemLoad(d); } return g_on; }
// the map's own colour: the topmost of BG1 / BG2 on the main screen
static const uint8_t* top(const CtSceneLayers* L, int x, int y) {
  for (int i = 4; i >= 1; i--) { const int bit = (i & 1) ? 2 : 1;      // (layers 1, 3: BG2; 2, 4: BG1)
    if (!(L->mainT & bit) || !L->cov[i]) continue;
    const size_t p = (size_t)(y % L->h[i]) * L->w[i] + x % L->w[i];
    if (L->cov[i][p]) return L->rgb[i] + p * 3; }
  return L->backdrop;
}
// The frame's art, the area of each map pixel (0: the game's own pixel). The comparison runs again only where the room's
// layers changed: a copy of the last ones tells which blocks (water and flags change a few of them many times a second).
static uint8_t g_who[MAPH][MAPW], g_row[MAPH];   // (g_row: the row has art)
static int g_scene = -1, g_any;
enum { CELLX = MAPW / BLK, CELLY = MAPH / BLK };
static uint8_t g_new[CELLY + 1][CELLX + 1];      // the map's blocks whose layers changed
static struct { uint8_t *rgb, *cov; size_t n; int w, h; } g_old[5];
static int changed(const CtSceneLayers* L, int all) {
  int any = all; memset(g_new, all, sizeof g_new); static uint8_t* cell; static size_t cellN;
  for (int i = 1; i <= 4; i++) { const int w = L->w[i], h = L->h[i]; const size_t n = L->cov[i] ? (size_t)w * h : 0; int whole = all;
    if (g_old[i].w != w || g_old[i].h != h || g_old[i].n < n || (!n != !g_old[i].w)) { whole = 1;
      if (g_old[i].n < n) { free(g_old[i].rgb); free(g_old[i].cov); g_old[i].rgb = (uint8_t*)malloc(n * 3); g_old[i].cov = (uint8_t*)malloc(n); g_old[i].n = g_old[i].rgb && g_old[i].cov ? n : 0; } }
    g_old[i].w = n ? w : 0; g_old[i].h = h;
    if (!n) { if (whole && !all) { memset(g_new, 1, sizeof g_new); any = 1; } continue; }
    if (whole || !g_old[i].n || (w % BLK) || (h % BLK)) { memset(g_new, 1, sizeof g_new); any = 1; if (g_old[i].n) { memcpy(g_old[i].rgb, L->rgb[i], n * 3); memcpy(g_old[i].cov, L->cov[i], n); } else g_old[i].w = 0; continue; }
    const int cw = w / BLK, ch = h / BLK; if (cellN < (size_t)cw * ch) { free(cell); cell = (uint8_t*)malloc((size_t)cw * ch); cellN = cell ? (size_t)cw * ch : 0; if (!cell) { memset(g_new, 1, sizeof g_new); g_old[i].w = 0; any = 1; continue; } }
    memset(cell, 0, (size_t)cw * ch); int here = 0;
    for (int y = 0; y < h; y++) { const size_t p = (size_t)y * w; const uint8_t *r = L->rgb[i] + p * 3, *c = L->cov[i] + p; uint8_t *R = g_old[i].rgb + p * 3, *C = g_old[i].cov + p;
      if (!memcmp(r, R, (size_t)w * 3) && !memcmp(c, C, (size_t)w)) continue;
      here = 1; for (int x = 0; x < cw; x++) if (memcmp(r + x * BLK * 3, R + x * BLK * 3, BLK * 3) || memcmp(c + x * BLK, C + x * BLK, BLK)) cell[(size_t)(y / BLK) * cw + x] = 1;
      memcpy(R, r, (size_t)w * 3); memcpy(C, c, (size_t)w); }
    if (!here) continue;
    any = 1; for (int y = 0; y < CELLY; y++) for (int x = 0; x < CELLX; x++) g_new[y][x] |= cell[(size_t)(y % ch) * cw + x % cw]; }
  return any;
}
static int blockOk(const Area* a, const CtSceneLayers* L, int bx, int by) {
  uint64_t m = FNV0;
  for (int y = by * BLK; y < (by + 1) * BLK && y < a->h; y++) for (int x = bx * BLK; x < (bx + 1) * BLK && x < a->w; x++)
    if (covered(a, x, y)) m = fnv(m, top(L, a->x + x, a->y + y));
  return m == a->mark[by * a->bw + bx];
}
int CtCenHdFrame(int scene, const CtSceneLayers* L) {
  if (!CtCenHdOn()) return 0;
#ifdef CEN_FOTO                                 // (a build for whoever makes the rooms: the scene's flat picture and its layers, CT_CEN_FOTO=<name>, on this machine only)
  { static int shots; const char* to = getenv("CT_CEN_FOTO"); char p[4096]; int W = 0, H = 0;
    for (int i = 1; i <= 4; i++) if (L->cov[i]) { if (L->w[i] > W) W = L->w[i]; if (L->h[i] > H) H = L->h[i]; }
    for (int i = 0; to && i <= 4 && shots < 400; i++) { if (i && !L->cov[i]) continue;
      snprintf(p, sizeof p, "%s_%d.ppm", to, i); FILE* f = fopen(p, "wb"); if (!f) break; fprintf(f, "P6\n%d %d\n255\n", W, H);
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { static const uint8_t none[3] = { 255, 0, 255 }; const size_t q = i ? (size_t)(y % L->h[i]) * L->w[i] + x % L->w[i] : 0;
        fwrite(!i ? top(L, x, y) : L->cov[i][q] ? L->rgb[i] + q * 3 : none, 3, 1, f); }
      fclose(f); }
    shots++; }
#endif
  scene = same(scene);
  static uint32_t stamp; static int mainT; static uint8_t back[3];
  if (L->stamp && L->stamp == stamp && L->mainT == mainT && scene == g_scene) return g_any;   // (the same drawing of the layers: nothing to read)
  int here = 0; for (int n = 0; n < g_n; n++) here |= g_a[n].scene == scene;
  if (!here) return 0;
  const int all = scene != g_scene || L->mainT != mainT || memcmp(back, L->backdrop, 3);
  stamp = L->stamp; mainT = L->mainT; memcpy(back, L->backdrop, 3);
  if (!changed(L, all)) return g_any;
  g_scene = scene; g_any = 0; g_nu = 0; static int cnt[MAXA]; const int log = getenv("CT_CENARIO_HD_LOG") != NULL;
  for (int n = 0; n < g_n; n++) { Area* a = &g_a[n]; if (a->scene != scene) continue; int c = 0;
    for (int by = 0; by < a->bh; by++) { const int y0 = (a->y + by * BLK) / BLK, y1 = (a->y + by * BLK + BLK - 1) / BLK;
      for (int bx = 0; bx < a->bw; bx++) { const int x0 = (a->x + bx * BLK) / BLK, x1 = (a->x + bx * BLK + BLK - 1) / BLK; uint8_t* ok = &a->ok[by * a->bw + bx];
        if (g_new[y0][x0] | g_new[y0][x1] | g_new[y1][x0] | g_new[y1][x1]) *ok = (uint8_t)blockOk(a, L, bx, by);
        c += *ok; } }
    // (the area with more blocks of its picture goes first: the blocks the two pictures share take that one's art)
    int k = g_nu++; g_use[k] = n; cnt[n] = c; a->hit = c;
    while (k > 0 && cnt[g_use[k]] > cnt[g_use[k - 1]]) { int t = g_use[k]; g_use[k] = g_use[k - 1]; g_use[k - 1] = t; k--; }
    if (log) fprintf(stderr, "[cenario-hd] cena %d area %d: %d de %d blocos\n", scene, n, c, a->bw * a->bh); }
  memset(g_who, 0, sizeof g_who); memset(g_row, 0, sizeof g_row);
  for (int i = g_nu - 1; i >= 0; i--) { const Area* a = &g_a[g_use[i]];     // (loaded inside the map: marks())
    for (int by = 0; by < a->bh; by++) for (int bx = 0; bx < a->bw; bx++) { if (!a->ok[by * a->bw + bx]) continue;
      const int w = a->w - bx * BLK < BLK ? a->w - bx * BLK : BLK, h = a->h - by * BLK < BLK ? a->h - by * BLK : BLK; g_any = 1;
      for (int y = 0; y < h; y++) { const int Y = a->y + by * BLK + y; memset(&g_who[Y][a->x + bx * BLK], g_use[i] + 1, (size_t)w); g_row[Y] = 1; } } }
#ifdef CEN_CONFERE
  { static uint8_t w2[MAPH][MAPW]; static long vezes, erros; memset(w2, 0, sizeof w2); long e = 0;
    for (int i = g_nu - 1; i >= 0; i--) { const Area* a = &g_a[g_use[i]]; for (int y = 0; y < a->h; y++) for (int x = 0; x < a->w; x++) if (blockOk(a, L, x / BLK, y / BLK)) w2[a->y + y][a->x + x] = (uint8_t)(g_use[i] + 1); }
    for (int y = 0; y < MAPH; y++) e += memcmp(w2[y], g_who[y], MAPW) != 0; erros += e; vezes++; fprintf(stderr, "[confere] vez %ld erros %ld\n", vezes, erros); }
#endif
  return g_any;
}
int CtCenHdPieces(int scene, int cx, int cy, int* x, int* y, int* w) {
  if (same(scene) != g_scene) return 0;
  for (int i = 0; i < g_nu; i++) { const Area* a = &g_a[g_use[i]];
    if (cx < a->x || cy < a->y || cx >= a->x + a->w || cy >= a->y + a->h) continue;
    if (!a->set || a->hit * 10 < a->bw * a->bh * 9) return 0;
    if (!CtCen25Ready(a->set)) return 0;                             // (still being read: flat meanwhile, the game and its sound do not wait)
    *x = a->x; *y = a->y; *w = a->w; return a->set; }
  return 0;
}
int CtCenHdElsewhere(int ax, int ay, int x, int y) {
  int other = 0;
  for (int i = 0; i < g_nu; i++) { const Area* a = &g_a[g_use[i]];
    if (a->x == ax && a->y == ay) { if (x >= a->x - BLK && y >= a->y - BLK && x < a->x + a->w + BLK && y < a->y + a->h + BLK) return 0; }   // (at the edge of the room shown: in it)
    else if (a->set && a->hit * 10 >= a->bw * a->bh * 9 && x >= a->x && y >= a->y && x < a->x + a->w && y < a->y + a->h) other = 1; }
  return other;
}
const char* CtCenHdArtAt(int x, int y) { return (unsigned)x < MAPW && (unsigned)y < MAPH && g_who[y][x] ? g_a[g_who[y][x] - 1].art_ : NULL; }
int CtCenHdRowAt(CtCenHdRow* r, int w, int y, int sy, int k) {
  if ((unsigned)y >= MAPH || w > MAPW || k < 1 || k > 16 || !g_row[y]) return 0;
  r->who = g_who[y];
  for (int i = 0; i < g_nu; i++) { const int n = g_use[i]; const Area* a = &g_a[n];
    if (y < a->y || y >= a->y + a->h) continue;
    r->art[n + 1] = a->art + ((size_t)((y - a->y) * a->e + sy * a->e / k) * a->aw) * 4;
    r->x0[n + 1] = a->x; r->step[n + 1] = a->e * 4;
    for (int s = 0; s < k; s++) r->at[n + 1][s] = (uint8_t)(s * a->e / k * 4); }
  return 1;
}
static void near1(int scene) { for (int i = 0; i < g_n; i++) if (g_a[i].scene == scene && g_a[i].set) CtCen25Want(g_a[i].set); }
void CtCenHdNear(int scene) {
  if (!CtCenHdOn() || !CtCen25On()) return;
  scene = same(scene);
  if (scene == 1 || scene == 2) near1(3 - scene);                    // (Crono's house: the other floor is a few steps away)
  near1(scene);                                                      // (asked for last: read first)
}
