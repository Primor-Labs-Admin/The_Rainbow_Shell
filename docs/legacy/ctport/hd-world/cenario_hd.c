// cenario_hd.c -- see cenario_hd.h.
#include "cenario_hd.h"
#include "sprite_png.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { MAXA = CT_CEN_AREAS, BLK = 8, MAXS = 256, MAXP = 24, MAPW = 1024, MAPH = 1024 };
typedef struct { int scene, x, y, w, h, e, aw, bw, bh; uint64_t* mark; uint8_t* art; uint8_t* ok; } Area;
typedef struct { int scene, n; int x[MAXP], y[MAXP]; } Wall;
static Wall g_wall[MAXS]; static int g_walls;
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
static int plain(const char* s) { return s[0] && !strstr(s, "..") && !strpbrk(s, "/\\:"); }
static int wall(const char* s) {
  if (g_walls >= MAXS) return 0;
  Wall* w = &g_wall[g_walls]; int n = 0, at = 0; memset(w, 0, sizeof *w);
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
    if (!strncmp(ln, "solido ", 7)) { bad = !wall(ln + 7); continue; }
    if (g_n >= MAXA) { bad = 1; break; }
    Area* q = &g_a[g_n]; int aw = 0, ah = 0;
    bad = sscanf(ln, "area %d %d %d %159s %159s", &q->scene, &q->x, &q->y, r, a) != 5 || !plain(r) || !plain(a);
    if (bad) break;
    snprintf(p, sizeof p, "%s/%s", dir, r); bad = !marks(p, q);
    if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &aw, &ah, &q->art); }
    if (!bad) { q->e = aw / q->w; q->aw = aw; bad = (q->e != 1 && q->e != 2 && q->e != 4) || aw != q->w * q->e || ah != q->h * q->e; }
    if (!bad) { bad = !(q->ok = (uint8_t*)calloc((size_t)q->bw * q->bh, 1)); g_n++; } }
  fclose(f);
  if (bad || !g_n) { fprintf(stderr, "[cenario-hd] RECUSADO: %s, linha %d\n", dir, no); g_n = g_walls = 0; return 0; }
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
  for (int i = 0; i < g_walls; i++) { const Wall* w = &g_wall[i];
    if (w->scene != scene || !inWall(w, x, y)) continue;
    int held = 0;                                                    // (the feet's box: 7 pixels to each side, 7 up)
    for (int b = -7; !held && b <= 0; b++) for (int a = -7; a <= 7; a++) if (inWall(w, px + a, py + b)) { held = 1; break; }
    if (!held) return 1; }
  return 0;
}
int CtCenHdOn(void) { if (g_on < 0) { const char* d = getenv("CT_CENARIO_HD"); g_on = d && *d ? load(d) : 0; } return g_on; }
// the map's own colour: the topmost of BG1 / BG2 on the main screen
static const uint8_t* top(const CtSceneLayers* L, int x, int y) {
  for (int i = 4; i >= 1; i--) { const int bit = (i & 1) ? 2 : 1;      // (layers 1, 3: BG2; 2, 4: BG1)
    if (!(L->mainT & bit) || !L->cov[i]) continue;
    const size_t p = (size_t)(y % L->h[i]) * L->w[i] + x % L->w[i];
    if (L->cov[i][p]) return L->rgb[i] + p * 3; }
  return L->backdrop;
}
// The frame's art, the area of each map pixel (0: the game's own pixel). The comparison runs again only when the room's
// layers changed (their bytes are summed over the areas); a still room costs one pass over them.
static uint8_t g_who[MAPH][MAPW], g_row[MAPH];   // (g_row: the row has art)
static uint64_t g_sum; static int g_scene = -1, g_any;
static uint64_t sum(int scene, const CtSceneLayers* L) {
  uint64_t h = 1469598103934665603ull ^ (uint64_t)scene ^ ((uint64_t)L->mainT << 32);
  for (int n = 0; n < g_n; n++) { const Area* a = &g_a[n]; if (a->scene != scene) continue; int rep = 0;
    for (int m = 0; m < n; m++) rep |= g_a[m].scene == scene && g_a[m].x == a->x && g_a[m].y == a->y && g_a[m].w >= a->w && g_a[m].h >= a->h;
    if (rep) continue;
    for (int i = 1; i <= 4; i++) { if (!L->cov[i] || a->x + a->w > L->w[i]) continue;
      for (int y = 0; y < a->h; y++) { const size_t p = (size_t)((a->y + y) % L->h[i]) * L->w[i] + a->x; const uint8_t* b = L->rgb[i] + p * 3; const uint8_t* c = L->cov[i] + p; uint64_t v; int k = 0;
        for (; k + 8 <= a->w * 3; k += 8) { memcpy(&v, b + k, 8); h = (h ^ v) * 1099511628211ull; h ^= h >> 29; }
        for (; k < a->w * 3; k++) h = (h ^ b[k]) * 1099511628211ull;
        for (k = 0; k + 8 <= a->w; k += 8) { memcpy(&v, c + k, 8); h = (h ^ v) * 1099511628211ull; h ^= h >> 29; }
        for (; k < a->w; k++) h = (h ^ c[k]) * 1099511628211ull; } } }
  return h;
}
int CtCenHdFrame(int scene, const CtSceneLayers* L) {
  if (!CtCenHdOn()) return 0;
  int here = 0; for (int n = 0; n < g_n; n++) here |= g_a[n].scene == scene;
  if (!here) return 0;
  const uint64_t h = sum(scene, L); if (scene == g_scene && h == g_sum) return g_any;
  g_scene = scene; g_sum = h; g_any = 0; g_nu = 0; static int cnt[MAXA];
  for (int n = 0; n < g_n; n++) { Area* a = &g_a[n]; if (a->scene != scene) continue; int c = 0;
    for (int by = 0; by < a->bh; by++) for (int bx = 0; bx < a->bw; bx++) { uint64_t m = FNV0;
      for (int y = by * BLK; y < (by + 1) * BLK && y < a->h; y++) for (int x = bx * BLK; x < (bx + 1) * BLK && x < a->w; x++)
        if (covered(a, x, y)) m = fnv(m, top(L, a->x + x, a->y + y));
      const int ok = m == a->mark[by * a->bw + bx];
      a->ok[by * a->bw + bx] = (uint8_t)ok; c += ok; }
    // (the area with more blocks of its picture goes first: the blocks the two pictures share take that one's art)
    int k = g_nu++; g_use[k] = n; cnt[n] = c;
    while (k > 0 && cnt[g_use[k]] > cnt[g_use[k - 1]]) { int t = g_use[k]; g_use[k] = g_use[k - 1]; g_use[k - 1] = t; k--; }
    if (getenv("CT_CENARIO_HD_LOG")) fprintf(stderr, "[cenario-hd] cena %d area %d: %d de %d blocos\n", scene, n, c, a->bw * a->bh); }
  memset(g_who, 0, sizeof g_who); memset(g_row, 0, sizeof g_row);
  for (int i = g_nu - 1; i >= 0; i--) { const Area* a = &g_a[g_use[i]];
    for (int y = 0; y < a->h; y++) for (int x = 0; x < a->w; x++) { const int X = a->x + x, Y = a->y + y;
      if (!a->ok[(y / BLK) * a->bw + x / BLK] || (unsigned)X >= MAPW || (unsigned)Y >= MAPH) continue;
      g_who[Y][X] = (uint8_t)(g_use[i] + 1); g_row[Y] = 1; g_any = 1; } }
  return g_any;
}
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
