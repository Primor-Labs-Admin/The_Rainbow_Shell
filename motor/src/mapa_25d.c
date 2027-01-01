// mapa_25d.c -- see mapa_25d.h.
#include "mapa_25d.h"
#include "cenario_gpu.h"
#include "sprite_png.h"
#include "vis25d.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <SDL.h>
enum { MAXR = 64, MAXP = 16, SH = 224, BAND = 56, CH = 32, WW = 1536, WH = 1024 };
typedef struct { int loc, x, y, w, h, e; uint8_t *ter, *obj, *agua; uint32_t* mark; uint8_t* ok; int hmax; uint8_t *tr, *or_;
  int bw, bh, dist, mini; SDL_atomic_t st; char file[3][512]; void *mt, *mo; int over, whole; } Reg;   // (tr, or_: ranges(); bw, bh: its blocks; st: FORA...; obj NULL: nothing stands there)
enum { FORA, PEDIDA, LENDO, LIDA, NA_TELA, RUIM };   // a region's art: out, asked for, being read, read, in use, refused
typedef struct { int loc, x, y, w, h; uint8_t* art; uint32_t* mark; } Plano;
static Plano g_p[MAXP]; static int g_np;
static Reg g_r[MAXR]; static int g_n, g_on = -1; static double g_dist = 520; static uint8_t g_cor[256][3], g_corOn[256];

// each run of CH points: the least and the most of its alphas and of those around it, so a band skips what cannot reach it
static uint8_t* ranges(const uint8_t* c, int w, int h) {
  const int n = (w + CH - 1) / CH; uint8_t* o = malloc((size_t)n * h * 2); if (!o) return NULL;
  for (int j = 0; j < h; j++) for (int i = 0; i < n; i++) { int lo = 255, hi = 0;
    for (int b = j ? j - 1 : 0; b <= j + 1 && b < h; b++) for (int a = i ? i * CH - 1 : 0; a <= i * CH + CH && a < w; a++) { const int v = c[((size_t)b * w + a) * 4 + 3]; if (v < lo) lo = v; if (v > hi) hi = v; }
    o[((size_t)j * n + i) * 2] = (uint8_t)lo; o[((size_t)j * n + i) * 2 + 1] = (uint8_t)hi; }
  return o;
}
static int plain(const char* s) { return s[0] && !strstr(s, "..") && !strpbrk(s, "/\\:"); }
static struct { uint8_t* px; int w, h; } g_mini[4], g_nuv; static int g_nMini; static uint32_t g_nuvDe;   // the world at a quarter of its size; the clouds
static inline int st_(const Reg* r) { return SDL_AtomicGet((SDL_atomic_t*)&r->st); }
static int exists(const char* p) {                    // (X.png may come as X.webp: sprite_png.c)
  FILE* f = fopen(p, "rb"); char o[4096]; const size_t n = strlen(p); if (!f && n > 4 && n < sizeof o - 2) { memcpy(o, p, n - 4); strcpy(o + n - 4, ".webp"); f = fopen(o, "rb"); }
  if (f) fclose(f); return f != NULL;
}
// ---- the art comes as one walks: only the regions round the camera are in memory ----
static void let(Reg* r) { free(r->ter); free(r->obj); free(r->agua); free(r->tr); free(r->or_); r->ter = r->obj = r->agua = r->tr = r->or_ = NULL; CtGpuMapForget(r->mt); CtGpuMapForget(r->mo); r->mt = r->mo = NULL; }
static int fetch(Reg* r) {
  int w2 = 0, h2 = 0, bad = !CtPngReadRgba(r->file[0], &r->w, &r->h, &r->ter);
  if (!bad) { r->e = r->w / (16 * r->bw); bad = (r->e != 2 && r->e != 4) || r->w != 16 * r->bw * r->e || r->h != 16 * r->bh * r->e; }   // (the art's points a map pixel)
  if (!bad) bad = !CtPngReadRgba(r->file[1], &w2, &h2, &r->obj) || w2 != r->w || h2 != r->h;
  if (!bad && r->file[2][0]) { bad = !CtPngReadRgba(r->file[2], &w2, &h2, &r->agua) || w2 != r->w || h2 != r->h;
    if (!bad) { const size_t n = (size_t)w2 * h2; for (size_t i = 0; i < n; i++) r->agua[i] = r->agua[i * 4]; uint8_t* m = realloc(r->agua, n); if (m) r->agua = m; } }   // (a byte a point)
  if (bad) return 0;
  const size_t n = (size_t)r->w * r->h; int any = 0; r->hmax = 0;
  for (size_t i = 0; i < n; i++) { const int a = r->ter[i * 4 + 3], b = r->obj[i * 4 + 3]; if (a > r->hmax) r->hmax = a; if (b > r->hmax) r->hmax = b; any |= b; }
  if (!any) { free(r->obj); r->obj = NULL; }
  r->tr = ranges(r->ter, r->w, r->h); if (any) r->or_ = ranges(r->obj, r->w, r->h); if (!r->tr || (any && !r->or_)) return 0;
  CtGpuSheet t = { .c = r->ter, .w = r->w, .h = r->h, .e = r->e, .hmax = r->hmax }; r->mt = CtGpuMapBuild(&t); if (any) { t.c = r->obj; t.sub = 1; r->mo = CtGpuMapBuild(&t); }
  return 1;
}
static SDL_sem* g_ask;
static int SDLCALL reader(void* v) { (void)v;
  for (;;) { SDL_SemWait(g_ask); Reg* b = NULL;
    for (int i = 0; i < g_n; i++) if (SDL_AtomicGet(&g_r[i].st) == PEDIDA && (!b || g_r[i].dist < b->dist)) b = &g_r[i];   // (the nearest first)
    if (!b) continue; if (!SDL_AtomicCAS(&b->st, PEDIDA, LENDO)) { SDL_SemPost(g_ask); continue; }
    const int ok = fetch(b); if (!ok) { let(b); fprintf(stderr, "[mapa-25d] RECUSADO: %s\n", b->file[0]); } SDL_AtomicSet(&b->st, ok ? LIDA : RUIM); }
  return 0;
}
// Called between two pictures. How far each region is from what the picture shows decides: near, it is read ahead; far, it goes.
static void around(int loc, double cx, double cy, int w) {
  enum { ANTES = 72, LONGE = 176 }; static int threads, wait = -1; if (wait < 0) wait = getenv("CT_MAPA_ESPERA") != NULL;
  if (!threads) { threads = 1; g_ask = SDL_CreateSemaphore(0); for (int i = 0; g_ask && i < 2; i++) { SDL_Thread* t = SDL_CreateThread(reader, "mapa", NULL); if (t) { SDL_DetachThread(t); threads = 2; } } }
  for (int pass = 0; pass < 2; pass++) { int late = 0;
    for (int i = 0; i < g_n; i++) { Reg* r = &g_r[i]; const double hw = r->bw * 8, hh = r->bh * 8; double x = r->x + hw - cx, y = r->y + hh - cy; x -= WW * floor(x / WW + .5); y -= WH * floor(y / WH + .5);
      const double dx = fabs(x) - hw - w * .62, dy = fabs(y) - hh - SH * .62; const int d = r->loc != loc ? 1 << 20 : (int)fmax(0, fmax(dx, dy)); int st = SDL_AtomicGet(&r->st); r->dist = d;
      if (st == LIDA) { CtGpuMapAdd(r->mt); CtGpuMapAdd(r->mo); r->mt = r->mo = NULL; memset(r->ok, 0, (size_t)r->bw * r->bh); SDL_AtomicSet(&r->st, st = NA_TELA); }
      if (st == NA_TELA && d > LONGE) { CtGpuMapDrop(r->ter); if (r->obj) CtGpuMapDrop(r->obj); let(r); SDL_AtomicSet(&r->st, FORA); }
      else if (st == PEDIDA && d > ANTES) SDL_AtomicCAS(&r->st, PEDIDA, FORA);
      else if (st == FORA && d <= ANTES) { if (threads < 2) SDL_AtomicSet(&r->st, fetch(r) ? LIDA : (let(r), RUIM)); else { SDL_AtomicSet(&r->st, PEDIDA); SDL_SemPost(g_ask); } late = 1; }
      else if (st == PEDIDA || st == LENDO) late = 1; }
    if (!wait || !late) break; for (int i = 0; i < g_n; i++) while (SDL_AtomicGet(&g_r[i].st) == PEDIDA || SDL_AtomicGet(&g_r[i].st) == LENDO) SDL_Delay(1); }
}
static int load(const char* dir) {
  char p[4096], ln[1024], a[160], b[160], m[160], c[160]; int bad = 0, no = 0;
  snprintf(p, sizeof p, "%s/mapa.txt", dir); FILE* f = fopen(p, "r"); if (!f) { fprintf(stderr, "[mapa-25d] RECUSADO: %s\n", p); return 0; }
  while (!bad && fgets(ln, sizeof ln, f)) { no++; if (ln[0] == '#' || !ln[strspn(ln, " \t\r\n")]) continue;
    if (!strncmp(ln, "mini ", 5)) { bad = g_nMini >= 4 || sscanf(ln, "mini %159s", a) != 1 || !plain(a) || snprintf(p, sizeof p, "%s/%s", dir, a) >= (int)sizeof p || !CtPngReadRgba(p, &g_mini[g_nMini].w, &g_mini[g_nMini].h, &g_mini[g_nMini].px) || g_mini[g_nMini].w != WW / 4 || g_mini[g_nMini].h != WH / 4; if (bad) break; g_nMini++; continue; }
    if (!strncmp(ln, "nuvens ", 7)) { bad = g_nuv.px || sscanf(ln, "nuvens %159s %x", a, &g_nuvDe) != 2 || !plain(a) || snprintf(p, sizeof p, "%s/%s", dir, a) >= (int)sizeof p || !CtPngReadRgba(p, &g_nuv.w, &g_nuv.h, &g_nuv.px) || g_nuv.w % 1024 || g_nuv.h != 1024; if (bad) break; continue; }
    if (!strncmp(ln, "cor ", 4)) { int i, u, v, w; bad = sscanf(ln, "cor %d %d %d %d", &i, &u, &v, &w) != 4 || i < 1 || i > 255 || (unsigned)u > 255 || (unsigned)v > 255 || (unsigned)w > 255;
      if (!bad) { g_cor[i][0] = u; g_cor[i][1] = v; g_cor[i][2] = w; g_corOn[i] = 1; } continue; }
    if (!strncmp(ln, "plano ", 6)) { Plano* r = &g_p[g_np < MAXP ? g_np : 0]; int mw = 0, mh = 0; enum { B = 16 * CT_MAPA_PLANO };
      bad = g_np >= MAXP || sscanf(ln, "plano %x %d %d %159s %159s", &r->loc, &r->x, &r->y, a, m) != 5 || !plain(a) || !plain(m) || r->x < 0 || r->y < 0 || r->x % 16 || r->y % 16; if (bad) break;
      snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &r->w, &r->h, &r->art) || r->w % B || r->h % B || r->x + r->w / CT_MAPA_PLANO > WW || r->y + r->h / CT_MAPA_PLANO > WH; if (bad) break;
      snprintf(p, sizeof p, "%s/%s", dir, m); FILE* q = fopen(p, "r"); const int n = (r->w / B) * (r->h / B); r->mark = malloc(n * sizeof *r->mark);
      bad = !q || !r->mark || fscanf(q, "marcas %d %d", &mw, &mh) != 2 || mw != r->w / B || mh != r->h / B;
      for (int i = 0; !bad && i < n; i++) { unsigned v; bad = fscanf(q, "%x", &v) != 1; if (!bad) r->mark[i] = v; }
      if (q) fclose(q); if (bad) break; g_np++; continue; }
    if (g_n >= MAXR) { bad = 1; break; }
    Reg* r = &g_r[g_n]; int mw = 0, mh = 0;
    c[0] = 0; const int got = sscanf(ln, "regiao %x %d %d %159s %159s %159s %159s", &r->loc, &r->x, &r->y, a, b, m, c);
    bad = got < 6 || (got == 7 && !plain(c)) || !plain(a) || !plain(b) || !plain(m) || r->x < 0 || r->y < 0 || r->x % 16 || r->y % 16;
    if (bad) break;
    const char* name[3] = { a, b, c }; for (int i = 0; i < 3 && !bad; i++) if (name[i][0]) bad = snprintf(r->file[i], sizeof r->file[i], "%s/%s", dir, name[i]) >= (int)sizeof r->file[i] || !exists(r->file[i]);
    if (bad) break;
    snprintf(p, sizeof p, "%s/%s", dir, m); FILE* q = fopen(p, "r");
    bad = !q || fscanf(q, "marcas %d %d", &mw, &mh) != 2 || mw < 1 || mh < 1 || mw > WW / 16 || mh > WH / 16 || r->x + mw * 16 > WW || r->y + mh * 16 > WH;
    r->bw = mw; r->bh = mh; r->mini = g_nMini - 1; const int n = bad ? 0 : mw * mh; if (n) { r->mark = malloc(n * sizeof *r->mark); r->ok = calloc(n, 1); bad = !r->mark || !r->ok; }
    for (int i = 0; !bad && i < n; i++) { unsigned v; bad = fscanf(q, "%x", &v) != 1; if (!bad) r->mark[i] = v; }
    if (q) fclose(q);
    for (int i = 0; i < g_n; i++) { const Reg* q = &g_r[i]; r->over |= q->loc == r->loc && r->x < q->x + q->bw * 16 && q->x < r->x + mw * 16 && r->y < q->y + q->bh * 16 && q->y < r->y + mh * 16; }
    g_n++; }
  fclose(f);
  if (bad || (!g_n && !g_np)) { fprintf(stderr, "[mapa-25d] RECUSADO: %s, linha %d\n", dir, no); g_n = g_np = 0; return 0; }
  fprintf(stderr, "[mapa-25d] %d regioes e %d planas de %s\n", g_n, g_np, dir); return 1;
}
int CtMapa25On(void) { if (g_on < 0) { const char* d = getenv("CT_MAPA_25D"); g_on = d && *d ? load(d) : 0; } return g_on; }
int CtMapa25Has(int loc) { if (CtMapa25On()) for (int i = 0; i < g_n; i++) if (g_r[i].loc == loc) return 1; return 0; }
void CtMapa25Near(int loc, double camX, double camY, int w) { for (int i = 0; i < g_n; i++) g_r[i].whole = -1; around(loc, camX + w / 2.0, camY + SH / 2.0, w); }
static uint32_t mark(CtMapaChip chip, const void* ctx, int bx, int by) {
  uint32_t v = 2166136261u; for (int bg = 0; bg < 2; bg++) for (int j = 0; j < 4; j++) v = (v ^ chip(ctx, bg, bx * 2 + (j & 1), by * 2 + (j >> 1))) * 16777619u; return v; }
int CtMapaPlanoHas(int loc) { if (CtMapa25On()) for (int i = 0; i < g_np; i++) if (g_p[i].loc == loc) return 1; return 0; }
const uint8_t* CtMapaPlanoBlock(int loc, int bx, int by, CtMapaChip chip, const void* ctx, int* stride) {
  enum { B = 16 * CT_MAPA_PLANO };
  for (int i = 0; i < g_np; i++) { const Plano* r = &g_p[i]; const int x = bx - r->x / 16, y = by - r->y / 16, bw = r->w / B;
    if (r->loc != loc || x < 0 || y < 0 || x >= bw || y >= r->h / B) continue;
    if (mark(chip, ctx, bx, by) != r->mark[y * bw + x]) return NULL;
    *stride = r->w; return r->art + ((size_t)y * B * r->w + x * B) * 4; }
  return NULL;
}
void CtMapaCorDelta(const uint8_t (*pal)[3], int16_t d[256][3]) { for (int i = 0; i < 256; i++) for (int c = 0; c < 3; c++) d[i][c] = (int16_t)(g_corOn[i] ? pal[i][c] - g_cor[i][c] : 0);
  for (int i = 0; i < 64; i++) { const int b = 36 + i / 32 * 4, n = i % 32 / 8, f = i % 8; if (g_corOn[b] && !g_corOn[128 + i]) for (int c = 0; c < 3; c++) d[128 + i][c] = (int16_t)((d[b + n][c] * (8 - f) + d[b + (n + 1) % 4][c] * f) / 8); } }   // (between two of the sea's colours)
const uint8_t* CtMapa25Mini(int loc, int bx, int by, CtMapaChip chip, const void* ctx) {
  if (!g_nMini || !CtMapa25On()) return NULL;
  uint32_t v = 0; int seen = 0;
  for (int i = 0; i < g_n; i++) { const Reg* r = &g_r[i]; const int x = bx - r->x / 16, y = by - r->y / 16;
    if (r->loc != loc || r->mini < 0 || x < 0 || y < 0 || x >= r->bw || y >= r->bh) continue;
    if (!seen) { seen = 1; v = mark(chip, ctx, bx, by); }
    if (v == r->mark[y * r->bw + x]) return g_mini[r->mini].px + ((size_t)by * 4 * (WW / 4) + bx * 4) * 4; }
  return NULL;
}
const uint8_t* CtMapa25Nuvens(uint32_t hash, int* w, int* h) { if (!CtMapa25On() || !g_nuv.px || hash != g_nuvDe) return NULL; *w = g_nuv.w; *h = g_nuv.h; return g_nuv.px; }
int CtMapa25Block(int loc, int bx, int by, CtMapaChip chip, const void* ctx) {
  int got = 0, seen = 0; uint32_t v = 0; static const char* out = (const char*)1; if (out == (const char*)1) out = getenv("CT_MAPA_ESTADO");
  for (int i = 0; i < g_n; i++) { Reg* r = &g_r[i]; const int x = bx - r->x / 16, y = by - r->y / 16, bw = r->bw;
    if (r->loc != loc || x < 0 || y < 0 || x >= bw || y >= r->bh) continue;
    if (!seen) { seen = 1; v = mark(chip, ctx, bx, by); }
    static int k; if (out && k++ % 50000 == 0) { FILE* f = fopen(out, "wb");      // (again and again: the story changes it after the first frame) the world as the game has it now, 192 x 128 words a layer (tools/cenarios/mapa_estado.py)
      for (int bg = 0; f && bg < 2; bg++) for (int j = 0; j < WH / 8; j++) for (int q = 0; q < WW / 8; q++) { const uint16_t c = chip(ctx, bg, q, j); fputc(c & 255, f); fputc(c >> 8, f); } if (f) fclose(f); }
    const int mine = !got && SDL_AtomicGet(&r->st) == NA_TELA && v == r->mark[y * bw + x];   // (not here yet: the game's own ground)
    r->ok[y * bw + x] = (uint8_t)mine; got |= mine; }       // regions over one another: the place before and after an event, the first that fits
  for (int i = g_n - 1; got && i > 0; i--) { Reg* r = &g_r[i]; const int x = bx - r->x / 16, y = by - r->y / 16;   // ... but one laid over others that fits
    if (!r->over || r->loc != loc || x < 0 || y < 0 || x >= r->bw || y >= r->bh || SDL_AtomicGet(&r->st) != NA_TELA) continue;   // to the last block goes
    if (r->whole < 0) { r->whole = 1; for (int k = 0; r->whole && k < r->bw * r->bh; k++) r->whole = mark(chip, ctx, r->x / 16 + k % r->bw, r->y / 16 + k / r->bw) == r->mark[k]; }   // whole,
    if (!r->whole) continue;                                                                       // with the crowns and shadows that leave the changed blocks
    for (int k = 0; k < i; k++) { Reg* q = &g_r[k]; const int a = bx - q->x / 16, b = by - q->y / 16; if (q->loc == loc && a >= 0 && b >= 0 && a < q->bw && b < q->bh) q->ok[b * q->bw + a] = 0; }
    r->ok[y * r->bw + x] = 1; break; }
  return got;
}

// a sheet of points: colour and height; e points a map pixel, its corner at (x0,y0) from the camera's centre
typedef struct { const uint8_t* c; int w, h, e, sub, hmax; double x0, y0; const uint8_t* ok; int bw; const uint8_t* ag; const int16_t (*mv)[3]; const uint8_t* rg; int sh; const uint8_t* some; } Sheet;   // sub: alpha - sub = the height; -1: flat; some: which 16 x 16 blocks hold anything
typedef struct { int W, H, k, ns, nb; const Sheet* s; const CtMapaBody* b; const int* ord; const double* bh; uint8_t* pic; float* zb; } Job;
static inline double hOf(const Sheet* s, size_t p) { return s->sub < 0 ? 0 : (s->c[p * 4 + 3] - s->sub) * .125; }
static inline int there(const Sheet* s, int i, int j) {
  if (i < 0 || j < 0 || i >= s->w || j >= s->h) return 0;
  if (s->ok && !s->ok[(j >> s->sh) * s->bw + (i >> s->sh)]) return 0;
  return s->sub == 0 || s->c[((size_t)j * s->w + i) * 4 + 3] != 0;
}
// what a tall thing uncovers beside it: the far sheet goes on, mirrored from its edge -- from (i,j) stepping away by (di,dj)
static void beyond(const Job* J, const Sheet* s, int i, int j, int di, int dj, double a, double b, double from, double step, int r0, int r1, int c0, int c1, float iz) {
  const int side = di != 0; int e0 = (int)ceil(a - .5), e1 = (int)ceil(b - .5); if (side) { if (e0 > c0) c0 = e0; if (e1 < c1) c1 = e1; } else { if (e0 > r0) r0 = e0; if (e1 < r1) r1 = e1; }
  for (int r = r0; r < r1; r++) for (int c = c0; c < c1; c++) { const size_t p = (size_t)r * J->W + c; if (iz <= J->zb[p]) continue;
    int m = (int)(fabs((side ? c : r) + .5 - from) / step); if (m > 20 * s->e) m = 20 * s->e; while (m > 0 && (!there(s, i + di * m, j + dj * m) || fabs(hOf(s, (size_t)(j + dj * m) * s->w + i + di * m) - hOf(s, (size_t)j * s->w + i)) > 4)) m--;
    memcpy(J->pic + p * 3, s->c + ((size_t)(j + dj * m) * s->w + i + di * m) * 4, 3); J->zb[p] = iz; }
}
static inline int CEIL(double v) { const int i = (int)v; return i + (v > i); }   // (ceil(), for a place on the picture)
static inline void shade(uint8_t o[3], const uint8_t* c, const int16_t* d) { for (int e = 0; e < 3; e++) { const int v = c[e] + d[e]; o[e] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); } }
static void sheet(const Job* J, const Sheet* s, int ya, int yb) {
  const int W = J->W, k = J->k; const double D = g_dist, F = D * k, cx = W / 2.0, cy = J->H / 2.0, q = 1.0 / s->e, H = s->hmax * .125, lim = 20.0 * k;
  // the rows and columns that can reach this band: y on the picture is F*y/(D-y-2h), h from 0 to H
  const double a = (ya - lim - cy) / F, b = (yb + lim - cy) / F;
  double lo = fmin(a * D / (1 + a), a * (D - 2 * H) / (1 + a)), hi = fmax(b * D / (1 + b), b * (D - 2 * H) / (1 + b));
  int j0 = (int)floor((lo - s->y0) * s->e) - 1, j1 = (int)ceil((hi - s->y0) * s->e) + 1; if (j0 < 0) j0 = 0; if (j1 > s->h) j1 = s->h;
  for (int j = j0; j < j1; j++) {
    const double y = s->y0 + j * q, xm = (cx + 16) * (D - y) / F; int i0 = (int)floor((-xm - s->x0) * s->e) - 1, i1 = (int)ceil((xm - s->x0) * s->e) + 1; if (i0 < 0) i0 = 0; if (i1 > s->w) i1 = s->w;
    // what depends on the row and a height alone, worked out once a row (hS: the scale; hUp, hDn: where its top and its foot fall)
    double hS[256], hUp[256], hDn[256]; uint8_t hOn[256]; memset(hOn, 0, sizeof hOn); int was = -1, wasOut = 0;
    #define ROW_H(a) do { if (!hOn[a]) { const double g_ = s->sub < 0 ? 0 : ((a) - s->sub) * .125; hS[a] = F / (D - y - 2 * g_); hUp[a] = cy + y * F / (D - y - 2 * g_); hDn[a] = cy + (y + q) * F / (D - y - q - 2 * g_); hOn[a] = 1; } } while (0)
    for (int i = i0; i < i1; i++) {
      if (s->some && (i == i0 || i % 16 == 0) && !s->some[(j >> 4) * (s->w >> 4) + (i >> 4)]) { i |= 15; continue; }
      if (s->rg && (i == i0 || i % CH == 0)) { const uint8_t* g = s->rg + ((size_t)j * ((s->w + CH - 1) / CH) + i / CH) * 2; int out = s->sub && !g[1];   // (nothing in this run, or all of it outside this band)
        if (!out && was == (g[0] << 8 | g[1])) out = wasOut;
        else if (!out) { double t0 = 1e9, t1 = -1e9; for (int a = 0; a < 2; a++) { const double h = (g[a] > s->sub ? g[a] - s->sub : 0) * .125; for (int b = 0; b < 2; b++) for (int z = 0; z < 2; z++) { const double v = cy + (y + b * q) * F / (D - y - z * q - 2 * h); if (v < t0) t0 = v; if (v > t1) t1 = v; } }
          out = t1 < ya - 2 || t0 > yb + 2; was = g[0] << 8 | g[1]; wasOut = out; }
        if (out) { i = (i / CH + 1) * CH - 1; continue; }
        if (g[0] == g[1] && !(s->sub && !g[0]) && j > 0 && j < s->h - 1) {   // (all at one height, and nothing missing around: no sides to draw)
          int e1 = (i / CH + 1) * CH; if (e1 > i1) e1 = i1; const int a = i > 0 ? i - 1 : 0, b = e1 < s->w ? e1 : s->w - 1;
          if (there(s, a, j - 1) && there(s, b, j - 1) && there(s, a, j + 1) && there(s, b, j + 1) && there(s, a, j) && there(s, b, j)) {
            const double z = D - y - 2 * (g[0] - s->sub) * .125, S = F / z, Y0 = cy + y * S; double Y1 = cy + (y + q) * F / z; const double t = cy + (y + q) * F / (D - y - q - 2 * (g[0] - s->sub) * .125); if (t > Y1 && t < Y1 + lim) Y1 = t;
            int r0 = (int)ceil(Y0 - .5), r1 = (int)ceil(Y1 - .5); if (r0 < ya) r0 = ya; if (r1 > yb) r1 = yb; const float iz = (float)(1 / z);
            if (r0 < r1) { int c0 = CEIL(cx + (s->x0 + i * q) * S - .5); const uint8_t* c = s->c + ((size_t)j * s->w + i) * 4; uint8_t mc[3];
              for (int u = i; u < e1; u++, c += 4) { const int c1 = CEIL(cx + (s->x0 + u * q + q) * S - .5); int l = c0 < 0 ? 0 : c0; const int m = c1 > W ? W : c1; c0 = c1; if (l >= m) continue;
                const uint8_t* v = c; if (s->ag) { const int w = s->ag[(c - s->c) / 4]; if (w) { shade(mc, c, s->mv[w]); v = mc; } }
                const uint8_t R = v[0], G = v[1], B = v[2];
                for (int r = r0; r < r1; r++) { float* zr = J->zb + (size_t)r * W; uint8_t* o = J->pic + ((size_t)r * W + l) * 3; for (int e = l; e < m; e++, o += 3) if (iz > zr[e]) { zr[e] = iz; o[0] = R; o[1] = G; o[2] = B; } } } }
            i = e1 - 1; continue; } } }
      if (!there(s, i, j)) continue;
      const size_t p = (size_t)j * s->w + i; const uint8_t* c = s->c + p * 4; const int A = s->sub < 0 ? 0 : c[3]; ROW_H(A); if (hUp[A] - lim > yb + 1 || hDn[A] + lim < ya - 1 - 2 * k) continue;
      const double z = D - y - 2 * hOf(s, p), S = hS[A], x = s->x0 + i * q; const int below = there(s, i, j + 1);
      double Y0 = cy + y * S, Y1 = cy + (y + q) * F / (s->sub < 0 || !below ? z - q : z), t; if (Y1 + lim < ya || Y0 - lim > yb) continue;
      double X0 = cx + x * S, X1 = cx + (x + q) * S;
      double gl = 0, gr = 0, gu = 0, gd = 0; const double h = s->sub < 0 ? 0 : hOf(s, p);
      if (s->sub >= 0) {                            // (a side that shows between two heights: the nearer pixel reaches the next one)
        const int tall = s->sub ? 4 : 1 << 20; double g;   // (between things standing apart, what is behind goes on instead: beyond())
        if (below) { const int a = c[s->w * 4 + 3]; ROW_H(a); g = hOf(s, p + s->w); t = hDn[a]; if (fabs(g - h) <= tall) { if (t > Y1 && t < Y1 + lim) Y1 = t; } else if (g > h && t > Y1 && t < Y1 + lim) gd = t; }   // (up and down the farther row fills what opens over a near one: its back is never seen)
        if (tall == 4 && there(s, i, j - 1)) { const int a = s->c[(p - s->w) * 4 + 3]; ROW_H(a); g = hOf(s, p - s->w); t = hUp[a]; if (g - h > tall && t < Y0 && t > Y0 - lim) gu = t; }
        if ((gu ? gu : Y0) > yb + 1 || (gd ? gd : Y1) < ya - 1) continue;   // (not in this band)
        if (there(s, i + 1, j)) { g = hOf(s, p + 1); if (g != h) { t = cx + (x + q) * F / (D - y - 2 * g); if (fabs(g - h) <= tall) { if (t > X1 && t < X1 + lim) X1 = t; } else if (g > h && t > X1 && t < X1 + lim) gr = t; } }
        if (there(s, i - 1, j)) { g = hOf(s, p - 1); if (g != h) { t = cx + x * F / (D - y - 2 * g); if (fabs(g - h) <= tall) { if (t < X0 && t > X0 - lim) X0 = t; } else if (g > h && t < X0 && t > X0 - lim) gl = t; } } }
      int r0 = CEIL(Y0 - .5), r1 = CEIL(Y1 - .5), c0 = CEIL(X0 - .5), c1 = CEIL(X1 - .5);
      if (r0 < ya) r0 = ya; if (r1 > yb) r1 = yb; if (c0 < 0) c0 = 0; if (c1 > W) c1 = W;
      const float iz = (float)(1 / z); uint8_t mc[3];
      if (gr) beyond(J, s, i, j, -1, 0, X1, gr, X1, q * S, r0, r1, 0, W, iz);
      if (gl) beyond(J, s, i, j, 1, 0, gl, X0, X0, q * S, r0, r1, 0, W, iz);
      if (gd) beyond(J, s, i, j, 0, -1, Y1, gd, Y1, q * S, ya, yb, c0, c1, iz);
      if (gu) beyond(J, s, i, j, 0, 1, gu, Y0, Y0, q * S, ya, yb, c0, c1, iz);
      if (s->ag && s->ag[p]) { const int16_t* d = s->mv[s->ag[p]]; for (int e = 0; e < 3; e++) { const int v = c[e] + d[e]; mc[e] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); } c = mc; }
      for (int r = r0; r < r1; r++) { float* zr = J->zb + (size_t)r * W; uint8_t* o = J->pic + ((size_t)r * W + c0) * 3;
        for (int e = c0; e < c1; e++, o += 3) if (iz > zr[e]) { zr[e] = iz; o[0] = c[0]; o[1] = c[1]; o[2] = c[2]; } } }
    #undef ROW_H
  }
}
// What is drawn below its place: how much nearer the figure stands for its lowest row to lie on the ground (the 4 kept before it cover 2).
static double nearer(const CtMapaBody* b) { const double e = b->low - b->foot - 2; return e > 0 ? 2 * e : 0; }
static void body(const Job* J, const CtMapaBody* b, double h, int ya, int yb) {
  const double D = g_dist, k = J->k, F = D * k, cx = J->W / 2.0, cy = J->H / 2.0, w1 = J->W / k, yf = b->foot - SH / 2.0, S = b->over > 1 ? k : F / (D - yf - 2 * h);
  const double X0 = cx + (b->x - w1 / 2) * S, Y0 = cy + (b->y - SH / 2.0) * S, q = S / b->scale;
  int r0 = (int)ceil(Y0 - .5), r1 = (int)ceil(Y0 + b->h * q - .5), c0 = (int)ceil(X0 - .5), c1 = (int)ceil(X0 + b->w * q - .5);
  if (r0 < ya) r0 = ya; if (r1 > yb) r1 = yb; if (c0 < 0) c0 = 0; if (c1 > J->W) c1 = J->W;
  for (int r = r0; r < r1; r++) { int v = (int)((r + .5 - Y0) / q); if (v < 0 || v >= b->h) continue;
    const double t = b->foot - (b->y + (double)v / b->scale); const float iz = b->over ? 1.f : (float)(1 / (D - yf - 2 * h - t - 4 - nearer(b)));
    for (int c = c0; c < c1; c++) { const int u = (int)((c + .5 - X0) / q); if (u < 0 || u >= b->w) continue;
      const uint8_t* s = b->rgba + ((size_t)v * b->stride + u) * 4; if (!s[3]) continue;
      const size_t p = (size_t)r * J->W + c; if (iz <= J->zb[p]) continue;
      for (int i = 0; i < 3; i++) J->pic[p * 3 + i] = (uint8_t)((s[i] * s[3] + J->pic[p * 3 + i] * (255 - s[3]) + 127) / 255);
      if (s[3] > 127) J->zb[p] = iz; } }
}
static void bands(void* v, int b0, int b1) {
  const Job* J = (const Job*)v;
  for (int i = b0; i < b1; i++) { const int ya = i * BAND, yb = ya + BAND < J->H ? ya + BAND : J->H;
    memset(J->pic + (size_t)ya * J->W * 3, 0, (size_t)(yb - ya) * J->W * 3); memset(J->zb + (size_t)ya * J->W, 0, (size_t)(yb - ya) * J->W * sizeof *J->zb);
    for (int n = 0; n < J->ns; n++) sheet(J, &J->s[n], ya, yb);
    for (size_t p = (size_t)ya * J->W, e = (size_t)yb * J->W; p < e; p++) if (!J->zb[p] && p % J->W) { memcpy(J->pic + p * 3, J->pic + p * 3 - 3, 3); J->zb[p] = J->zb[p - 1]; }   // (a pinhole between four heights)
    for (int r = ya; r < yb; r++) for (int c = 1; c < J->W - 1; c++) { const size_t p = (size_t)r * J->W + c; const float t = J->zb[p] + 1.1e-5f;   // (the ground seen through one dot of a roof: an art pixel is never that small)
      if (J->zb[p - 1] > t && J->zb[p + 1] > t && (r == ya || J->zb[p - J->W] > t) && (r == yb - 1 || J->zb[p + J->W] > t)) { memcpy(J->pic + p * 3, J->pic + p * 3 - 3, 3); J->zb[p] = J->zb[p - 1]; } }
    for (int n = 0; n < J->nb; n++) body(J, &J->b[J->ord[n]], J->bh[J->ord[n]], ya, yb); }
}
int CtMapa25Draw(int loc, const CtMapaChao* g, double camX, double camY, const CtMapaBody* b, int nb, const uint8_t (*pal)[3], int w, int k, uint8_t* out) {
  struct timespec t0, t1; clock_gettime(CLOCK_MONOTONIC, &t0);
  const int W = w * k, H = SH * k; static float* zb; static size_t cap; if (cap < (size_t)W * H) { free(zb); zb = malloc((size_t)W * H * sizeof *zb); cap = zb ? (size_t)W * H : 0; if (!cap) return 0; }
  const double tx = camX + w / 2.0, ty = camY + SH / 2.0 + 1;   // (a map row shows one line higher)
  Sheet s[1 + MAXR * 2]; int ns = 0; double bh[64]; int ord[64]; if (nb > 64) nb = 64;
  s[ns++] = (Sheet){ g->rgba, g->w, g->h, 1, -1, 0, g->x - tx, g->y - ty, NULL, 0, NULL, NULL, NULL, 4, g->some };
  static int16_t mv[256][3]; CtMapaCorDelta(pal, mv);
  for (int i = 0; i < nb; i++) { bh[i] = 0; int j = i; for (; j > 0 && b[ord[j - 1]].foot + b[ord[j - 1]].over * 999 > b[i].foot + b[i].over * 999; j--) ord[j] = ord[j - 1]; ord[j] = i; }
  for (int i = 0; i < g_n; i++) { const Reg* r = &g_r[i]; if (r->loc != loc || st_(r) != NA_TELA) continue;
    const int E = r->e; double x0 = r->x + r->w / (2.0 * E) - tx, y0 = r->y + r->h / (2.0 * E) - ty; x0 -= WW * floor(x0 / WW + .5); y0 -= WH * floor(y0 / WH + .5); x0 -= r->w / (2.0 * E); y0 -= r->h / (2.0 * E);   // (the world goes round)
    const Sheet t = { r->ter, r->w, r->h, E, 0, r->hmax, x0, y0, r->ok, r->w / (16 * E), r->agua, (const int16_t (*)[3])mv, r->tr, E == 4 ? 6 : 5 }; s[ns++] = t; if (r->obj) { s[ns] = t; s[ns].c = r->obj; s[ns].ag = NULL; s[ns].rg = r->or_; s[ns++].sub = 1; }
    for (int n = 0; n < nb; n++) { const int u = (int)floor((b[n].midx - w / 2.0 - x0) * E), v = (int)floor((b[n].foot - SH / 2.0 - y0) * E); if (!b[n].over && there(&t, u, v)) bh[n] = hOf(&t, (size_t)v * r->w + u); } }
  // the card draws it (cenario_gpu.h); without one, or if it fails, the bands below do
  static int g_card = 1, seen; static double took[2]; CtGpuSheet gs[1 + MAXR * 2]; CtGpuFig gb[64]; int any = !g->some; for (int i = 0; g->some && !any && i < (g->w >> 4) * (g->h >> 4); i++) any = g->some[i];
  for (int i = 0; i < ns; i++) gs[i] = (CtGpuSheet){ i || any ? s[i].c : NULL, s[i].w, s[i].h, s[i].e, s[i].sub, s[i].hmax, s[i].x0, s[i].y0, s[i].ok, s[i].bw, s[i].ag };
  for (int i = 0; i < nb; i++) { const CtMapaBody* q = &b[ord[i]]; const double D = g_dist, yf = q->foot - SH / 2.0, z = D - yf - 2 * bh[ord[i]], S = q->over > 1 ? k : D * k / z;
    gb[i] = (CtGpuFig){ q->rgba, q->w, q->h, q->stride, q->scale, q->over, W / 2.0 + (q->x - W / (double)k / 2) * S, H / 2.0 + (q->y - SH / 2.0) * S, S / q->scale, z - 4 - nearer(q), q->foot - q->y }; }
  const CtGpuMap gm = { W, H, k, g_dist, gs, ns, (const int16_t (*)[3])mv, gb, nb, out }; const int by = g_card && !(seen >= 40 && seen < 44); struct timespec c0, c1; if (seen < 44) clock_gettime(CLOCK_MONOTONIC, &c0);
  const int done = by && CtGpuMapDraw(&gm); if (by && !done) g_card = 0;
  if (!done) { Job J = { W, H, k, ns, nb, s, b, ord, bh, out, zb }; Ct25dRun(bands, &J, (H + BAND - 1) / BAND); }
  if (g_card && seen < 44) { clock_gettime(CLOCK_MONOTONIC, &c1); const double m = (c1.tv_sec - c0.tv_sec) * 1e3 + (c1.tv_nsec - c0.tv_nsec) / 1e6; if (seen >= 8) took[seen >= 40] += seen >= 40 ? m / 4 : m / 32;   // (a slow card: both ways are timed once, and the quicker one stays)
    if (++seen == 40 && took[0] < 7) seen = 44; else if (seen == 44 && took[1] < took[0]) { g_card = 0; fprintf(stderr, "[mapa-25d] placa %.1f ms, processador %.1f: fica o processador\n", took[0], took[1]); } }
  static int log = -1, shots; static double ms; if (log < 0) log = getenv("CT_CENARIO_HD_LOG") != NULL;
  if (log) { clock_gettime(CLOCK_MONOTONIC, &t1); ms += (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6; if (++shots == 100) { fprintf(stderr, "[mapa-25d] %.2f ms por quadro\n", ms / shots); shots = 0; ms = 0; } }
  return 1;
}
