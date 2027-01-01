// cenario_25d.c -- see cenario_25d.h.
#include "cenario_25d.h"
#include "cenario_hd.h"
#include "cenario_gpu.h"
#include "sprite_png.h"
#include "viagem_3d.h"
#include "vis25d.h"
#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
enum { SETS = 128, KEEP = 6, QUADS = 200000, STANDS = 16, CONDS = 96, HANGS = 4, EXITS = 4 };
typedef struct { double x, d, h, u, v; } Vert;
typedef struct { const uint8_t* px; int w, h, stride; const int* gain; const int8_t* row; int row0, rowE, sat; const uint8_t* flat; } Tex;   // (row: a sprite's hidden lines)
typedef struct { Vert v[4]; int lum, cond; } Quad;               // (cond: from 1, the line `quando` it stands under)
typedef struct { const int16_t* px; int w, h; } Light;
static struct { Quad* q; int n, cap, w, h, ns, nc, dark; double st[STANDS][9], hang[HANGS][2], exit[EXITS][2]; int nh, ne; struct { int x, y; char art[64]; } c[CONDS]; uint8_t* px; uint8_t* sol; int solW, solH; float solPos[3]; uint8_t* vol; int volW, volH, volN; float volP[7]; float* iz; int imK, imX, imY; double imT, imD, top, dist; struct { int16_t cond, x, y, w, h, sx, sy; } cut[CONDS]; int ncut, cutW, cutH; uint8_t* cutPx; float* cutIz; } g_set[SETS];   // (iz..: `imagem`)
static int g_sets, g_on = -1;
static double g_dist = 520, g_dist0 = 520, g_turn = 9, g_yaw; static int g_yawScene = -1; static uint32_t g_yawTick;

int CtCen25On(void) {
  if (g_on < 0) { const char* e = getenv("CT_CENARIO_25D"); g_on = e && *e && strcmp(e, "0"); double a, b;
    if (g_on && sscanf(e, "%lf,%lf", &a, &b) == 2 && a >= 300 && a <= 5000 && b >= 0 && b <= 20) { g_dist = g_dist0 = a; g_turn = b; }
    const char* t = getenv("CT_GIRO"); if (t && *t) { const double v = atof(t); if (v >= 0 && v <= 20) g_turn = v; } }   // (CT_GIRO: graus do giro; 0 desliga)
  return g_on;
}
// A room's pieces and pictures (some 80 MB) come only when the game goes to its scene, on a thread of their own, and the
// ones used longest ago leave. g_st: 0 = not here, 1 = on its way, 2 = here, -1 = refused.
static SDL_atomic_t g_st[SETS]; static uint32_t g_used[SETS], g_tick; static uint8_t g_dark[SETS]; static char* g_path[SETS], *g_dirOf[SETS];
int CtCen25Dark(int set) { return set > 0 && set <= g_sets && g_dark[set - 1]; }
static void drop(int s) {
  free(g_set[s].q); free(g_set[s].px); free(g_set[s].sol); free(g_set[s].vol); free(g_set[s].iz); free(g_set[s].cutPx); free(g_set[s].cutIz); g_set[s].iz = g_set[s].cutIz = NULL; g_set[s].cutPx = NULL;
  g_set[s].q = NULL; g_set[s].px = g_set[s].sol = g_set[s].vol = NULL; g_set[s].n = g_set[s].cap = 0;
}
// A drawn room's distances, from each line's changes of step; and its colours, three bytes a point from here on.
static float* depths(const uint8_t* z, int w, int h, double top) {
  float* o = (float*)malloc((size_t)w * h * sizeof *o); if (!o) return NULL;
  for (int y = 0; y < h; y++) { uint16_t v = 0, step = 0;
    for (int x = 0; x < w; x++) { const size_t i = (size_t)y * w + x; step = (uint16_t)(step + (z[i * 4] << 8 | z[i * 4 + 1]) - 32768); v = (uint16_t)(v + step); o[i] = (float)(v * top / 65535); } }
  return o;
}
static uint8_t* three(uint8_t* px, size_t n) {
  for (size_t i = 1; i < n; i++) { px[i * 3] = px[i * 4]; px[i * 3 + 1] = px[i * 4 + 1]; px[i * 3 + 2] = px[i * 4 + 2]; }
  uint8_t* q = (uint8_t*)realloc(px, n * 3); return q ? q : px;
}
static int parse(int s, const char* path, const char* dir) {
  FILE* f = fopen(path, "r"); if (!f) return 0;
  char ln[1024], a[160], p[4096]; int bad = 0, cond = 0; g_set[s].n = g_set[s].ns = g_set[s].nh = g_set[s].ne = g_set[s].nc = g_set[s].dark = 0; g_set[s].px = NULL; g_set[s].sol = NULL; g_set[s].vol = NULL; g_set[s].iz = g_set[s].cutIz = NULL; g_set[s].cutPx = NULL; g_set[s].ncut = 0;
  while (!bad && fgets(ln, sizeof ln, f)) {
    if (ln[0] == '#' || !ln[strspn(ln, " \t\r\n")]) continue;
    if (sscanf(ln, "atlas %159s", a) == 1) { bad = g_set[s].px || strpbrk(a, "/\\:") || strstr(a, "..");
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &g_set[s].w, &g_set[s].h, &g_set[s].px); }
      continue; }
    if (!strncmp(ln, "sol ", 4)) { float* o = g_set[s].solPos;   // (sol ART X0 Y0 E: the sun's shade on the flat picture, 128 = none; its pixel (x-X0)*E, (d-h-Y0)*E)
      bad = g_set[s].sol || sscanf(ln + 4, "%159s %f %f %f", a, o, o + 1, o + 2) != 4 || strpbrk(a, "/\\:") || strstr(a, "..") || !(o[2] > 0);
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &g_set[s].solW, &g_set[s].solH, &g_set[s].sol); }
      continue; }
    if (!strncmp(ln, "luzvol ", 7)) { float* o = g_set[s].volP; int* n = &g_set[s].volN;   // (cenario_25d.h: where the window's sun passes, at every height)
      bad = g_set[s].vol || sscanf(ln + 7, "%159s %f %f %f %f %d %f %f %f", a, o, o + 1, o + 2, o + 3, n, o + 4, o + 5, o + 6) != 9 || strpbrk(a, "/\\:") || strstr(a, "..") || !(o[2] > 0) || !(o[3] > 0) || *n < 2 || *n > 64;
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &g_set[s].volW, &g_set[s].volH, &g_set[s].vol) || g_set[s].volH % *n; }
      continue; }
    if (!strncmp(ln, "imagem ", 7)) { double top, dist; int w, h; uint8_t* z = NULL;   // (the room already drawn, `atlas` its colours: cenario_25d.h)
      bad = g_set[s].iz || !g_set[s].px || sscanf(ln + 7, "%159s %d %d %d %lf %lf %lf %lf", a, &g_set[s].imK, &g_set[s].imX, &g_set[s].imY, &g_set[s].imT, &g_set[s].imD, &dist, &top) != 8 || strpbrk(a, "/\\:") || strstr(a, "..") || g_set[s].imK < 1 || !(dist >= 300 && dist <= 5000) || !(top > 0 && top < 1); g_set[s].dist = dist;
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &w, &h, &z) || w != g_set[s].w || h != g_set[s].h; }
      if (!bad) { g_set[s].top = top; g_set[s].iz = depths(z, w, h, top); bad = !g_set[s].iz; if (!bad) g_set[s].px = three(g_set[s].px, (size_t)w * h); }
      free(z); continue; }
    if (!strncmp(ln, "recortes ", 9)) { char b[160]; int w, h; uint8_t* z = NULL;     // (what comes and goes with the `quando`s, cut out on one sheet)
      bad = !g_set[s].iz || g_set[s].cutPx || sscanf(ln + 9, "%159s %159s", a, b) != 2 || strpbrk(a, "/\\:") || strstr(a, "..") || strpbrk(b, "/\\:") || strstr(b, "..");
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, a); bad = !CtPngReadRgba(p, &g_set[s].cutW, &g_set[s].cutH, &g_set[s].cutPx); }
      if (!bad) { snprintf(p, sizeof p, "%s/%s", dir, b); bad = !CtPngReadRgba(p, &w, &h, &z) || w != g_set[s].cutW || h != g_set[s].cutH; }
      if (!bad) { g_set[s].cutIz = depths(z, w, h, g_set[s].top); bad = !g_set[s].cutIz; if (!bad) g_set[s].cutPx = three(g_set[s].cutPx, (size_t)w * h); }
      free(z); continue; }
    if (!strncmp(ln, "recorte ", 8)) { int v[6]; bad = !g_set[s].cutIz || g_set[s].ncut >= CONDS || !cond || sscanf(ln + 8, "%d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, v + 5) != 6;
      for (int i = 0; i < 6 && !bad; i++) bad = v[i] < 0 || v[i] > 16000;
      bad = bad || v[0] + v[2] > g_set[s].w || v[1] + v[3] > g_set[s].h || v[4] + v[2] > g_set[s].cutW || v[5] + v[3] > g_set[s].cutH;
      if (!bad) { const int i = g_set[s].ncut++; g_set[s].cut[i].cond = (int16_t)cond; g_set[s].cut[i].x = (int16_t)v[0]; g_set[s].cut[i].y = (int16_t)v[1]; g_set[s].cut[i].w = (int16_t)v[2]; g_set[s].cut[i].h = (int16_t)v[3]; g_set[s].cut[i].sx = (int16_t)v[4]; g_set[s].cut[i].sy = (int16_t)v[5]; }
      continue; }
    if (!strncmp(ln, "semluz", 6)) { g_set[s].dark = 1; continue; }
    if (!strncmp(ln, "sempre", 6)) { cond = 0; continue; }
    if (!strncmp(ln, "deitado", 7)) { if (g_set[s].nc >= CONDS) { bad = 1; break; }
      const int i = g_set[s].nc++; g_set[s].c[i].x = g_set[s].c[i].y = 0; strcpy(g_set[s].c[i].art, "@deitado"); cond = i + 1; continue; }
    if (!strncmp(ln, "quando ", 7)) { int x, y; if (g_set[s].nc >= CONDS || sscanf(ln + 7, "%d %d %63s", &x, &y, a) != 3) { bad = 1; break; }
      const int i = g_set[s].nc++; g_set[s].c[i].x = x; g_set[s].c[i].y = y; snprintf(g_set[s].c[i].art, sizeof g_set[s].c[i].art, "%.63s", a); cond = i + 1; continue; }
    if (!strncmp(ln, "saida ", 6)) { const int e = g_set[s].ne; double* t = g_set[s].exit[e < EXITS ? e : 0];   // (a way out at the room's near edge: an arrow on the floor)
      bad = e >= EXITS || sscanf(ln + 6, "%lf %lf", t, t + 1) != 2; g_set[s].ne++; continue; }
    if (!strncmp(ln, "pendura ", 8)) { const int e = g_set[s].nh; double* t = g_set[s].hang[e < HANGS ? e : 0];   // (an object of the game that hangs from a piece: a bell)
      bad = e >= HANGS || sscanf(ln + 8, "%lf %lf", t, t + 1) != 2; g_set[s].nh++; continue; }
    const int cob = !strncmp(ln, "coberta ", 8);
    if (cob || !strncmp(ln, "apoio ", 6) || !strncmp(ln, "rampa ", 6)) { double* t = g_set[s].st[g_set[s].ns < STANDS ? g_set[s].ns : 0]; t[6] = ln[0] == 'r'; t[7] = cob; t[8] = 0;
      bad = g_set[s].ns >= STANDS || sscanf(ln + (cob ? 8 : 6), "%lf %lf %lf %lf %lf %lf %lf", t, t + 1, t + 2, t + 3, t + 4, t + 5, cob ? t + 8 : &(double){ 0 }) < 6 + cob || t[2] <= t[0] || (t[6] && t[3] <= t[1]); g_set[s].ns++; continue; }
    if (!bad && g_set[s].n == g_set[s].cap) { const int cap = g_set[s].cap ? g_set[s].cap * 2 : 1024; Quad* q = (Quad*)realloc(g_set[s].q, cap * sizeof *q); if (!q) { bad = 1; break; } g_set[s].q = q; g_set[s].cap = cap; }
    if (strncmp(ln, "quadro ", 7) || g_set[s].n >= QUADS) { bad = 1; break; }
    Quad* q = &g_set[s].q[g_set[s].n++]; const char* c = ln + 7; double lum = 1; q->cond = cond;
    for (int i = 0; i < 4 && !bad; i++) { int n = 0; Vert* v = &q->v[i];
      bad = sscanf(c, "%lf %lf %lf %lf %lf%n", &v->x, &v->d, &v->h, &v->u, &v->v, &n) != 5 || !(fabs(v->x) + fabs(v->d) + fabs(v->h) < 4096); c += n; }
    if (!bad && sscanf(c, "%lf", &lum) == 1 && !(lum >= 0 && lum <= 2)) bad = 1;
    q->lum = (int)(lum * 256 + .5); }
  fclose(f);
  if (bad || !g_set[s].px || !(g_set[s].iz ? !g_set[s].n && g_set[s].dark : g_set[s].n)) { drop(s); return 0; }
  return 1;
}
// One reader, one room at a time, the last one asked for first, behind the game in the processor's queue: three rooms read
// at once took the cores the picture and the sound were using.
static SDL_mutex* g_readLock; static int g_reading;
static int SDLCALL bring(void* v) { (void)v;
  SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
  for (;;) { int s = -1;
    SDL_LockMutex(g_readLock); for (int i = 0; i < g_sets; i++) if (SDL_AtomicGet(&g_st[i]) == 1 && (s < 0 || g_used[i] > g_used[s])) s = i;
    if (s < 0) g_reading = 0; SDL_UnlockMutex(g_readLock); if (s < 0) return 0;
    const int ok = parse(s, g_path[s], g_dirOf[s]); if (!ok) fprintf(stderr, "[cenario-25d] RECUSADO: %s\n", g_path[s]); SDL_AtomicSet(&g_st[s], ok ? 2 : -1); }
}
void CtCen25Want(int set) {
  const int s = set - 1; if (s < 0 || s >= g_sets) return;
  if (!g_readLock) { g_readLock = SDL_CreateMutex(); if (!g_readLock) return; }
  SDL_LockMutex(g_readLock); g_used[s] = ++g_tick; const int st = SDL_AtomicGet(&g_st[s]); SDL_UnlockMutex(g_readLock); if (st) return;
  for (;;) { int n = 0, old = -1;                              // (the room drawn last is never the oldest: the card may still be reading it)
    for (int i = 0; i < g_sets; i++) if (SDL_AtomicGet(&g_st[i]) == 2) { n++; if (old < 0 || g_used[i] < g_used[old]) old = i; }
    if (n < KEEP) break; drop(old); SDL_AtomicSet(&g_st[old], 0); }
  SDL_LockMutex(g_readLock); SDL_AtomicSet(&g_st[s], 1); const int start = !g_reading; g_reading = 1; SDL_UnlockMutex(g_readLock);
  if (start) { SDL_Thread* t = SDL_CreateThread(bring, "sala", NULL); if (t) SDL_DetachThread(t); else bring(NULL); }
}
int CtCen25Ready(int set) { CtCen25Want(set); return set > 0 && set <= g_sets && SDL_AtomicGet(&g_st[set - 1]) == 2; }
// At the start only the head of the file is read; CT_CEN_CONFERE=1 (a check of the mod) reads every room whole.
int CtCen25Load(const char* path, const char* dir) {
  if (g_sets >= SETS) return 0;
  const int s = g_sets; char ln[1024], a[160], p[4096]; int atlas = 0, piece = 0; g_dark[s] = 0;
  FILE* f = fopen(path, "r"); if (!f) return 0;
  while (!piece && fgets(ln, sizeof ln, f)) {
    if (!strncmp(ln, "semluz", 6)) g_dark[s] = 1;
    else if (sscanf(ln, "atlas %159s", a) == 1 && !strpbrk(a, "/\\:") && !strstr(a, "..")) { snprintf(p, sizeof p, "%s/%s", dir, a); atlas |= CtArteTem(p); }
    else piece = !strncmp(ln, "quadro ", 7) || !strncmp(ln, "imagem ", 7); }
  fclose(f); if (!atlas || !piece) return 0;
  const char* e = getenv("CT_CEN_CONFERE"); if (e && *e == '1') { const int ok = parse(s, path, dir); drop(s); if (!ok) return 0; }
  g_path[s] = SDL_strdup(path); g_dirOf[s] = SDL_strdup(dir); if (!g_path[s] || !g_dirOf[s]) return 0;
  return ++g_sets;
}

typedef struct { double tx, td, rx, rd, ux, ud, uh, fx, fd, fh, cx, cy, F; } Cam;
typedef struct { double x, y, iz, uz, vz, xz, yz; } Pt;       // (xz, yz: its place on the flat picture, over z)
static Pt project(const Cam* c, const Vert* v) {
  const double x = v->x - c->tx, d = (v->d - c->td) * M_SQRT2, h = v->h * M_SQRT2;
  double z = g_dist + x * c->fx + d * c->fd + h * c->fh; if (z < 32) z = 32;
  Pt p; p.iz = 1 / z; p.x = c->cx + c->F * (x * c->rx + d * c->rd) * p.iz; p.y = c->cy - c->F * (x * c->ux + d * c->ud + h * c->uh) * p.iz;
  p.uz = v->u * p.iz; p.vz = v->v * p.iz; p.xz = v->x * p.iz; p.yz = (v->d - v->h) * p.iz; return p;
}
static inline int down(double v) { const int i = (int)v; return i - (v < i); }   // (floor, without a library call per pixel)
// the texel under (u,v), its edges softened over one screen pixel only: the art's own pixels stay square at any angle
static int texel(const Tex* t, double u, double v, double su, double sv, uint8_t* c) {
  const int iu = down(u), iv = down(v); if ((unsigned)iu >= (unsigned)t->w || (unsigned)iv >= (unsigned)t->h) return 0;
  const uint8_t* n = t->px + ((size_t)iv * t->stride + iu) * 4; const int a = n[3]; if (!a) return 0;
  const double fu = u - iu - .5, fv = v - iv - .5; double wu = .5 - (.5 - fabs(fu)) / su, wv = .5 - (.5 - fabs(fv)) / sv; if (wu < 0) wu = 0; if (wv < 0) wv = 0;
  const int ju = iu + (fu < 0 ? -1 : 1), jv = iv + (fv < 0 ? -1 : 1); double s[3] = { 0, 0, 0 }, W = 0;
  if ((unsigned)ju < (unsigned)t->w && (unsigned)jv < (unsigned)t->h) {   // (the usual case, all four neighbours the same matter: the loop below, unrolled)
    const uint8_t* e = n + (ju - iu) * 4; const uint8_t* g = t->px + ((size_t)jv * t->stride + iu) * 4; const uint8_t* h = g + (ju - iu) * 4;
    if (e[3] == a && g[3] == a && h[3] == a) { const double qa = (1 - wu) * (1 - wv), qb = wu * (1 - wv), qc = (1 - wu) * wv, qd = wu * wv;
      W = qa + qb + qc + qd; for (int k = 0; k < 3; k++) s[k] = n[k] * qa + e[k] * qb + g[k] * qc + h[k] * qd; } }
  if (W <= 0)
  for (int i = 0; i < 4; i++) { const double q = (i & 1 ? wu : 1 - wu) * (i & 2 ? wv : 1 - wv); if (q <= 0) continue;
    const int x = i & 1 ? ju : iu, y = i & 2 ? jv : iv; if ((unsigned)x >= (unsigned)t->w || (unsigned)y >= (unsigned)t->h) continue;
    const uint8_t* p = t->px + ((size_t)y * t->stride + x) * 4; if (p[3] != a) continue;
    for (int k = 0; k < 3; k++) s[k] += p[k] * q;
    W += q; }
  uint8_t o[3]; for (int k = 0; k < 3; k++) o[k] = (uint8_t)(s[k] / W + .5);
  if (t->flat) { memcpy(c, t->flat, 3); return a; }        // (a hit's flash: the whole figure in one colour)
  for (int k = 0; k < 3; k++) c[k] = t->gain ? (uint8_t)CtSprHdTint(o, k, t->gain, t->sat) : o[k];
  return a;
}
static void tri(const Pt* a, const Pt* b, const Pt* c, const Tex* t, int lum, const Light* li, int W, int y0, int y1, uint8_t* pic, float* zb, float bias) {
  const int keep = bias >= 0; bias = fabsf(bias);                 // (a negative one: painted, but it hides nothing drawn after)
  const double det = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y); if (fabs(det) < 1e-9) return;
  const double ylo = fmin(a->y, fmin(b->y, c->y)), yhi = fmax(a->y, fmax(b->y, c->y)), xlo = fmin(a->x, fmin(b->x, c->x)), xhi = fmax(a->x, fmax(b->x, c->x));
  if (yhi < y0 || ylo > y1 || xhi < 0 || xlo > W) return;
  int Y0 = (int)floor(ylo), Y1 = (int)ceil(yhi), X0 = (int)floor(xlo), X1 = (int)ceil(xhi);
  if (Y0 < y0) Y0 = y0; if (Y1 > y1) Y1 = y1; if (X0 < 0) X0 = 0; if (X1 > W) X1 = W;
  #define GX(m) (((b->m - a->m) * (c->y - a->y) - (c->m - a->m) * (b->y - a->y)) / det)
  #define GY(m) (((c->m - a->m) * (b->x - a->x) - (b->m - a->m) * (c->x - a->x)) / det)
  const double zx = GX(iz), zy = GY(iz), ux = GX(uz), uy = GY(uz), vx = GX(vz), vy = GY(vz), px = GX(xz), py = GY(xz), qx = GX(yz), qy = GY(yz);
  const double bx = (c->y - a->y) / det, by = -(c->x - a->x) / det, cx = -(b->y - a->y) / det, cy = (b->x - a->x) / det;
  for (int y = Y0; y < Y1; y++) { double lo = X0, hi = X1; const double Y = y + .5 - a->y;
    // the part of the line the triangle can cover, one pixel to spare; the exact test is below
    const double e[3][2] = { { bx, Y * by }, { cx, Y * cy }, { -bx - cx, 1 - Y * (by + cy) } };
    for (int i = 0; i < 3; i++) { if (fabs(e[i][0]) < 1e-6) continue; const double r = a->x - .5 - e[i][1] / e[i][0]; if (e[i][0] > 0) { if (r - 1 > lo) lo = r - 1; } else if (r + 2 < hi) hi = r + 2; }
    for (int x = (int)lo, xe = (int)ceil(hi); x < xe; x++) {
    const double X = x + .5 - a->x, wb = X * bx + Y * by, wc = X * cx + Y * cy;
    if (wb < -1e-7 || wc < -1e-7 || wb + wc > 1 + 1e-7) continue;
    const double iz = a->iz + X * zx + Y * zy; const size_t p = (size_t)y * W + x; if ((float)iz + bias <= zb[p]) continue;
    const double z = 1 / iz, u = (a->uz + X * ux + Y * uy) * z, v = (a->vz + X * vx + Y * vy) * z;
    double su = fabs((ux - u * zx) * z) + fabs((uy - u * zy) * z), sv = fabs((vx - v * zx) * z) + fabs((vy - v * zy) * z);
    if (su < 1e-3) su = 1e-3; if (su > 1) su = 1; if (sv < 1e-3) sv = 1e-3; if (sv > 1) sv = 1;
    if (t->row) { int r = t->row0 + (int)floor(v / t->rowE); if (!t->row[r < 0 ? 0 : r >= CT_MOT_H ? CT_MOT_H - 1 : r]) continue; }
    uint8_t c3[3]; const int al = texel(t, u, v, su, sv, c3); if (!al || (al < 128 && !t->row)) continue;
    if (lum != 256) for (int i = 0; i < 3; i++) { const int o = c3[i] * lum >> 8; c3[i] = (uint8_t)(o > 255 ? 255 : o); }
    if (li) { const int lx = down((a->xz + X * px + Y * py) * z), ly = down((a->yz + X * qx + Y * qy) * z);
      if ((unsigned)lx < (unsigned)li->w && (unsigned)ly < (unsigned)li->h) { const int16_t* l = li->px + ((size_t)ly * li->w + lx) * 3; for (int i = 0; i < 3; i++) { const int o = c3[i] + l[i]; c3[i] = (uint8_t)(o < 0 ? 0 : o > 255 ? 255 : o); } } }
    uint8_t* o = pic + p * 3; for (int i = 0; i < 3; i++) o[i] = (uint8_t)((c3[i] * al + o[i] * (255 - al) + 127) / 255);
    if (keep) zb[p] = (float)iz + bias; } }
  #undef GX
  #undef GY
}
// how high a character with its feet at the flat picture's (x,y) stands: on a bed, down a stair, else the floor
static double standing(int s, double x, double y, double* cover) {
  *cover = 0;
  for (int i = 0; i < g_set[s].ns; i++) { const double* t = g_set[s].st[i]; if (x < t[0] || x >= t[2]) continue;
    if (t[6]) {                                                      // (a slope along the depth: the depth whose own height shows at line y)
      const double m = (t[5] - t[4]) / (t[3] - t[1]); if (m >= 1) continue;
      const double d = (y + t[4] - m * t[1]) / (1 - m); if (d >= t[1] && d <= t[3]) return d - y; continue; }
    const double h = t[4] + (t[5] - t[4]) * (x - t[0]) / (t[2] - t[0]); if (y + h >= t[1] && y + h <= t[3]) { *cover = t[7] ? t[8] : 0; return h; } }
  return 0;
}
// the room's light at a point: v[0] the sun (0-1), v[1] the brightness of the room (0-1)
static void volume(int s, double x, double d, double h, double* v) {
  const float* o = g_set[s].volP; const int W = g_set[s].volW, N = g_set[s].volN, D = g_set[s].volH / N; double q[3] = { (x - o[0]) / o[2], (d - o[1]) / o[2], h / o[3] }; const int m[3] = { W, D, N }; int i[3];
  for (int a = 0; a < 3; a++) { if (q[a] < 0) q[a] = 0; if (q[a] > m[a] - 1.001) q[a] = m[a] - 1.001; i[a] = (int)q[a]; q[a] -= i[a]; }
  v[0] = v[1] = 0;
  for (int c = 0; c < 8; c++) { const double w = (c & 1 ? q[0] : 1 - q[0]) * (c & 2 ? q[1] : 1 - q[1]) * (c & 4 ? q[2] : 1 - q[2]); if (w <= 0) continue;
    const uint8_t* e = g_set[s].vol + (((size_t)(i[2] + (c >> 2)) * D + i[1] + (c >> 1 & 1)) * W + i[0] + (c & 1)) * 4; v[0] += e[0] * w / 255; v[1] += e[1] * w / 255; }
}
// A figure under that light, only its colours: the room's brightness, a little of the sun over the whole and most of it on the edge that
// faces the window (above). x0: the picture's left; top: the height of its first line; e: texels per map pixel. NULL: no memory.
enum { LITS = 24, LITPX = 512 * 512 };
static const uint8_t* relit(int s, int slot, const Tex* t, double x0, double top, double d, double e, int fixed) {
  static uint8_t* buf[LITS]; if (slot >= LITS || (size_t)t->w * t->h > LITPX) return NULL;
  if (!buf[slot] && !(buf[slot] = (uint8_t*)malloc((size_t)LITPX * 4))) return NULL;
  uint8_t* out = buf[slot]; const int st = (int)(e + .5) < 1 ? 1 : (int)(e + .5), gw = t->w / st + 2; static double g[2][520][2]; int have = -1; (void)fixed;
  for (int y = 0; y < t->h; y++) { const int gy = y / st; const double fy = (double)(y % st) / st;
    if (gy != have) { for (int a = 0; a < 2; a++) for (int x = 0; x < gw && x < 520; x++) volume(s, x0 + x * st / e, d, fmax(0, top - (gy + a) * st / e), g[a][x]); have = gy; }
    for (int x = 0; x < t->w; x++) { const uint8_t* p = t->px + ((size_t)y * t->stride + x) * 4; uint8_t* o = out + ((size_t)y * t->w + x) * 4; memcpy(o, p, 4); if (!p[3]) continue;
      const int gx = x / st < 518 ? x / st : 518; const double fx = (double)(x % st) / st; double v[2];
      for (int c = 0; c < 2; c++) v[c] = (g[0][gx][c] * (1 - fx) + g[0][gx + 1][c] * fx) * (1 - fy) + (g[1][gx][c] * (1 - fx) + g[1][gx + 1][c] * fx) * fy;
      int open = 0; for (int q = 1; q <= 4; q++) { const int yy = y - q * st / 2 - (st == 1 && q > 1 ? q / 2 : 0); open += yy < 0 || !t->px[((size_t)yy * t->stride + x) * 4 + 3]; }
      const double amb = (.72 + .34 * v[1]) * g_set[s].volP[6], sun = v[0] * (.20 + .60 * open / 4); static const double warm[3] = { 1.0, .78, .42 };
      for (int c = 0; c < 3; c++) { const double k = p[c] * (amb + sun * warm[c]) + (open && v[0] > 0 ? sun * warm[c] * 16 : 0); o[c] = (uint8_t)(k > 255 ? 255 : k); } } }
  return out;
}
// The arrow on the floor before a way out (`saida`): two chevrons pointing out, in a soft light that comes and goes.
enum { ARROWW = 112, ARROWH = 80 };
static const uint8_t* arrow(uint32_t tick) {
  static uint8_t px[ARROWW * ARROWH * 4]; const double beat = tick * (2 * M_PI / 96);
  for (int y = 0; y < ARROWH; y++) for (int x = 0; x < ARROWW; x++) { const double ax = fabs(x + .5 - ARROWW / 2.0); double a = 0, rim = 0;
    for (int i = 0; i < 2; i++) { const double at = y + .5 - (20 + i * 30) + (ax - 46) * .5 + 13, d = fabs(at) - 8, e = ax - 46, o = fmax(d, e), k = .62 + .38 * sin(beat - i * 1.3);   // (how far outside the chevron; the near one lights up after)
      a = fmax(a, fmin(1, fmax(0, .5 - o / 2)) * k); rim = fmax(rim, fmin(1, fmax(0, 1 - o / 5)) * k); }
    uint8_t* q = px + ((size_t)y * ARROWW + x) * 4; const double t = rim > 0 ? a / rim : 0;     // (gold, on a dark edge: seen on a light rug too)
    q[0] = (uint8_t)(60 + 195 * t); q[1] = (uint8_t)(34 + 184 * t); q[2] = (uint8_t)(10 + 110 * t); q[3] = (uint8_t)(fmax(a * 215, rim * 120)); }
  return px;
}
// The shade that figure throws on the floor where the sun would fall: its shape, laid away from the window.
static const uint8_t* shade(int s, int slot, const Tex* t, double x0, double top, double d, double e) {
  static uint8_t* buf[LITS]; if (slot >= LITS || (size_t)t->w * t->h > LITPX) return NULL;
  if (!buf[slot] && !(buf[slot] = (uint8_t*)malloc((size_t)LITPX * 4))) return NULL;
  uint8_t* out = buf[slot]; int any = 0; const int st = (int)(e + .5) < 1 ? 1 : (int)(e + .5);
  for (int y = 0; y < t->h; y += st) { const double h = top - y / e;
    for (int x = 0; x < t->w; x += st) { double v[2] = { 0, 0 }; if (h > 0) volume(s, x0 + x / e + h * g_set[s].volP[4], d + h * g_set[s].volP[5], .5, v); const int a = (int)(v[0] * 112); any |= a > 8;
      for (int j = y; j < y + st && j < t->h; j++) for (int i = x; i < x + st && i < t->w; i++) { uint8_t* o = out + ((size_t)j * t->w + i) * 4; o[0] = 34; o[1] = 16; o[2] = 14; const uint8_t* q = t->px + ((size_t)j * t->stride + i) * 4;
        o[3] = h > 0 && q[3] > 127 && !(h < 10 && q[0] < 62 && q[1] < 56 && q[2] < 62) ? (uint8_t)a : 0; } } }
  return any ? out : NULL;
}
typedef struct { Tex t; Pt p[2][4]; double d; int used, over, under, key; } Body;
#define LAYER(o) ((o).over == 1 ? 2 : (o).over == 2 ? 1 : 0)   /* the room's, the gate's, a fight's numbers */
// (two characters on the very same line: the game puts the object of the lower number in front, and here the first drawn keeps its place)
#define AHEAD(a, z) (!(a).under && !(z).under && !(a).over && !(z).over && (a).key < (z).key)
enum { BAND = 16 };
typedef struct { int W, H, w, k, n, nb, s, same, ix, iy; const uint8_t* on; Pt (*gp)[4]; float (*gy)[2]; const int* vis; int nv; const Tex* at; const Light* lp; const Body* b; const int* ord; const CtMotFrame* m; uint8_t* room; float* roomZ; uint8_t* pic; float* zb; uint8_t* out; } Job;
static const CtCen25Tone* g_over;
void CtCen25Over(const CtCen25Tone* t) { g_over = t; }
static struct { double cx, cy, r; const uint8_t* rgb; int stride; } g_gate;
void CtCen25Gate(double cx, double cy, double r, const uint8_t* rgb, int stride) { g_gate.cx = cx; g_gate.cy = cy; g_gate.r = r; g_gate.rgb = rgb; g_gate.stride = stride; }
// a figure with art that the game shows only inside the disc (the gate closing on who went in): its art, cut by the same circle
static void gateClip(Body* o, int slot, const CtMotFrame* f, int tag, double x0, double y0, double e, double ox, double oy) {   // (ox, oy: how far the disc shows from the figure's own plane)
  static uint8_t* buf[CT_MOT_MAXSPR]; static size_t cap[CT_MOT_MAXSPR]; int any = 0; const Tex* t = &o->t; const size_t n = (size_t)t->w * t->h * 4;
  int cut = 0; double far_ = 0;                             // (cut: pixels the game itself hides; far_: how far out the shown ones go)
  for (int i = 0; i < f->nspx; i++) { const int g = (f->spx[i].own & 0x7F) - CT_MOT_SPR; if (g < 0 || g >= f->nspr || f->sprKey[g] != f->sprKey[tag]) continue; if (f->spx[i].hole) { cut++; continue; }
    const double dx = f->spx[i].x + .5 - g_gate.cx, dy = f->spx[i].y + .5 - g_gate.cy; far_ = fmax(far_, dx * dx + dy * dy); any = 1; }
  far_ = sqrt(far_) - g_gate.r;
  if (far_ > (cut ? 6 : 1.5)) return;
  if (!any || slot >= CT_MOT_MAXSPR) return;
  if (cap[slot] < n) { free(buf[slot]); buf[slot] = (uint8_t*)malloc(n); cap[slot] = buf[slot] ? n : 0; if (!buf[slot]) return; }
  for (int y = 0; y < t->h; y++) { uint8_t* q = buf[slot] + (size_t)y * t->w * 4; memcpy(q, t->px + (size_t)y * t->stride * 4, (size_t)t->w * 4);
    for (int x = 0; x < t->w; x++) { const double dx = x0 + (x + .5) / e - g_gate.cx - ox, dy = y0 + (y + .5) / e - g_gate.cy - oy; if (dx * dx + dy * dy > g_gate.r * g_gate.r) q[x * 4 + 3] = 0; } }
  static const int8_t all[CT_MOT_H] = { [0 ... CT_MOT_H - 1] = 1 };
  o->t.px = buf[slot]; o->t.stride = t->w; o->t.row = all;
}
// its picture: a smooth circle of 4 pixels a game pixel -- what the window leaves and the swirl over it (the objects marked in
// `sw`, in the order drawn), one colour a game pixel, drawn as a continuous surface
static int gateTex(Tex* t, int w, const CtMotFrame* f, const uint8_t* sw, double* reach) {
  static uint8_t* px; static float* lo; static size_t cap; const int e = 4, half = (int)ceil(g_gate.r) + 1, n = 2 * half, W = n * e, m = n + 6; if (g_gate.r < .5 || n > 512) return 0;
  if (cap < (size_t)n) { free(px); free(lo); px = (uint8_t*)malloc((size_t)W * W * 4); lo = (float*)malloc((size_t)m * m * 4 * sizeof *lo); cap = px && lo ? (size_t)n : 0; if (!cap) return 0; }
  const int ox = (int)floor(g_gate.cx) - half - 3, oy = (int)floor(g_gate.cy) - half - 3;
  for (int y = 0; y < m; y++) for (int x = 0; x < m; x++) { float* o = lo + ((size_t)y * m + x) * 4; const int X = ox + x, Y = oy + y; const double dx = X + .5 - g_gate.cx, dy = Y + .5 - g_gate.cy;
    const uint8_t* c; o[0] = o[1] = o[2] = o[3] = 0; if (X < 0 || X >= w || Y < 0 || Y >= CT_MOT_H || dx * dx + dy * dy > (g_gate.r + .7) * (g_gate.r + .7)) continue;
    c = g_gate.rgb + ((size_t)Y * g_gate.stride + X) * 3;
    o[0] = c[0]; o[1] = c[1]; o[2] = c[2]; o[3] = 1; }
  for (int i = 0; i < f->nspx; i++) { const int g = (f->spx[i].own & 0x7F) - CT_MOT_SPR, x = f->spx[i].x - ox, y = f->spx[i].y - oy; if (f->spx[i].hole || g < 0 || g >= f->nspr || !sw[g] || x < 0 || y < 0 || x >= m || y >= m) continue;
    float* o = lo + ((size_t)y * m + x) * 4; if (o[3] > 0) { o[0] = f->spx[i].r; o[1] = f->spx[i].g; o[2] = f->spx[i].b; } }
  *reach = 0;
  { static uint8_t* in; static size_t inN; int c = 0; if (inN < (size_t)m * m) { free(in); in = (uint8_t*)malloc((size_t)m * m * 3); inN = in ? (size_t)m * m : 0; }   // (the gate modelled in Blender, in the game's colours)
    if (in) for (int i = 0; i < m * m; i++) if (lo[i * 4 + 3] > 0) { for (int k = 0; k < 3; k++) in[c * 3 + k] = (uint8_t)lo[i * 4 + k]; c++; }
    const uint8_t* a = in ? CtViagemGate(in, c) : NULL; static const int8_t all[CT_MOT_H] = { [0 ... CT_MOT_H - 1] = 1 };
    if (a) { *t = (Tex){ a, 320, 320, 320, NULL, all, 0, 1 << 20, 256 }; *reach = g_gate.r * 1.25; return 1; } }
  // (a cubic B-spline over the pixels inside the disc: no steps, no ringing)
  float wt[4][4]; for (int q = 0; q < 4; q++) { const float f = (q + .5f) / 4 - .5f, u = f < 0 ? f + 1 : f; wt[q][0] = (1 - u) * (1 - u) * (1 - u) / 6; wt[q][1] = (3 * u * u * u - 6 * u * u + 4) / 6; wt[q][2] = (-3 * u * u * u + 3 * u * u + 3 * u + 1) / 6; wt[q][3] = u * u * u / 6; }
  const double fx0 = floor(g_gate.cx) - half - g_gate.cx, fy0 = floor(g_gate.cy) - half - g_gate.cy;
  for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { uint8_t* o = px + ((size_t)y * W + x) * 4; const double dx = fx0 + (x + .5) / e, dy = fy0 + (y + .5) / e; o[0] = o[1] = o[2] = o[3] = 0;
    if (dx * dx + dy * dy > g_gate.r * g_gate.r) continue;
    const int qx = x % e, qy = y % e, X = x / e + 3 - (qx < 2) - 1, Y = y / e + 3 - (qy < 2) - 1; float a[4] = { 0 };
    for (int v = 0; v < 4; v++) for (int u = 0; u < 4; u++) { const float* p = lo + ((size_t)(Y + v) * m + X + u) * 4; const float k = wt[qx][u] * wt[qy][v]; for (int c = 0; c < 4; c++) a[c] += p[c] * k; }
    if (a[3] <= 0) continue; for (int c = 0; c < 3; c++) o[c] = (uint8_t)(a[c] / a[3] + .5f); o[3] = 255; }
  *t = (Tex){ px, W, W, W, NULL, NULL, 0, 1, 256 }; return 1;
}
static void bandRows(void* v, int b0, int b1) {
  const Job* j = (const Job*)v; const int W = j->W, br = j->m->bright, k = j->k;
  for (int bi = b0; bi < b1; bi++) { const int y0 = bi * BAND, y1 = y0 + BAND < j->H ? y0 + BAND : j->H; const size_t p0 = (size_t)y0 * W, pn = (size_t)(y1 - y0) * W;
    if (!j->same) {
      for (size_t p = p0; p < p0 + pn; p++) { j->room[p * 3] = 24; j->room[p * 3 + 1] = j->room[p * 3 + 2] = 8; j->roomZ[p] = 0; }
      if (g_set[j->s].iz) { const int iw = g_set[j->s].w, a = j->ix < 0 ? 0 : j->ix, e = j->ix + iw < W ? j->ix + iw : W;   // (a room already drawn: its place on the screen)
        for (int y = y0; y < y1 && e > a; y++) { const int v = y - j->iy; if (v < 0 || v >= g_set[j->s].h) continue; const size_t to = (size_t)y * W + a, from = (size_t)v * iw + a - j->ix;
          memcpy(j->room + to * 3, g_set[j->s].px + from * 3, (size_t)(e - a) * 3); memcpy(j->roomZ + to, g_set[j->s].iz + from, (size_t)(e - a) * sizeof(float)); }
        for (int i = 0; i < g_set[j->s].ncut; i++) { if (!j->on[g_set[j->s].cut[i].cond]) continue;
          const int X = j->ix + g_set[j->s].cut[i].x, Y = j->iy + g_set[j->s].cut[i].y, cw = g_set[j->s].cut[i].w, x0 = X < 0 ? -X : 0, x1 = X + cw > W ? W - X : cw;
          for (int y = Y > y0 ? Y : y0; y < y1 && y < Y + g_set[j->s].cut[i].h; y++) { const size_t from = (size_t)(y - Y + g_set[j->s].cut[i].sy) * g_set[j->s].cutW + g_set[j->s].cut[i].sx; const float* z = g_set[j->s].cutIz + from; const uint8_t* c = g_set[j->s].cutPx + from * 3;
            for (int x = x0; x < x1; x++) { const size_t to = (size_t)y * W + X + x; if (z[x] > j->roomZ[to]) { j->roomZ[to] = z[x]; memcpy(j->room + to * 3, c + x * 3, 3); } } } } }
      for (int l = 0; l < j->nv; l++) { const int i = j->vis[l]; if (j->gy[i][1] < y0 || j->gy[i][0] > y1) continue; const Pt* g = j->gp[i]; const int lu = g_set[j->s].q[i].lum;
        tri(&g[0], &g[1], &g[2], j->at, lu, j->lp, W, y0, y1, j->room, j->roomZ, 0); tri(&g[0], &g[2], &g[3], j->at, lu, j->lp, W, y0, y1, j->room, j->roomZ, 0); } }
    if (g_over) for (int y = y0; y < y1; y++) for (int x = 0; x < W; x++) { const size_t p = ((size_t)y * W + x) * 3; const int16_t* d = g_over->dif ? g_over->dif + ((size_t)(y / k) * j->w + x / k) * 3 : NULL;
      for (int c = 0; c < 3; c++) { const int u = (j->room[p + c] * g_over->mul[c] >> 8) + g_over->add[c] + (d ? d[c] : 0); j->pic[p + c] = (uint8_t)(u < 0 ? 0 : u > 255 ? 255 : u); } }
    else memcpy(j->pic + p0 * 3, j->room + p0 * 3, pn * 3);
    memcpy(j->zb + p0, j->roomZ + p0, pn * sizeof(float));
    for (int i = 0; i < j->nb; i++) { const Body* o = &j->b[j->ord[i]]; for (int e = 1; e >= 0; e--) { const float bias = o->over == 2 ? 1e6f * (1 + i) : o->over ? 1e9f : o->under ? -1e-7f : 1e-7f;
      tri(&o->p[e][0], &o->p[e][1], &o->p[e][2], &o->t, 256, NULL, W, y0, y1, j->pic, j->zb, bias); tri(&o->p[e][0], &o->p[e][2], &o->p[e][3], &o->t, 256, NULL, W, y0, y1, j->pic, j->zb, bias); } }
    for (int y = y0; y < y1; y++) { const uint8_t* ow = j->m->own + (size_t)(y / k) * j->w; const uint8_t* wo = j->m->world + (size_t)(y / k) * j->w;
      for (int x1 = 0; x1 < j->w; x1++) { const int O = ow[x1]; if ((O == CT_MOT_FIXED && !wo[x1]) || O == CT_MOT_CAPB || O == CT_MOT_CAPF) continue;
        const size_t p = ((size_t)y * W + (size_t)x1 * k) * 3; if (br >= 15) memcpy(j->out + p, j->pic + p, (size_t)k * 3); else for (int i = 0; i < k * 3; i++) j->out[p + i] = (uint8_t)(br <= 0 ? 0 : j->pic[p + i] * br / 15); } } }
}
// where each piece falls on the screen; one that is hidden or off it gets an empty span (gy: 1..0)
enum { PLACE = 256 };
typedef struct { int s, W, H; const uint8_t* on; const Cam* c; Pt (*gp)[4]; float (*gy)[2]; } Place;
static void placeRows(void* v, int r0, int r1) {
  const Place* l = (const Place*)v; const int e1 = r1 * PLACE < g_set[l->s].n ? r1 * PLACE : g_set[l->s].n;
  for (int i = r0 * PLACE; i < e1; i++) { const Quad* e = &g_set[l->s].q[i]; Pt* g = l->gp[i]; l->gy[i][0] = 1; l->gy[i][1] = 0; if (!l->on[e->cond]) continue;
    double x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
    for (int j = 0; j < 4; j++) { g[j] = project(l->c, &e->v[j]); if (g[j].x < x0) x0 = g[j].x; if (g[j].x > x1) x1 = g[j].x; if (g[j].y < y0) y0 = g[j].y; if (g[j].y > y1) y1 = g[j].y; }
    if (y1 < 0 || y0 > l->H || x1 < 0 || x0 > l->W) continue;
    l->gy[i][0] = (float)y0; l->gy[i][1] = (float)y1; }
}
// the card's copy of the pieces, two triangles each; and its picture laid under what is not the room
static const CtGpuVert* gpuVerts(int set, int* n) {
  static CtGpuVert* v; static const int turn[6] = { 0, 1, 2, 0, 2, 3 }; const int s = set - 1; free(v); v = (CtGpuVert*)malloc((size_t)g_set[s].n * 6 * sizeof *v); if (!v) return NULL;
  for (int i = 0; i < g_set[s].n; i++) { const Quad* q = &g_set[s].q[i]; double u = 1e9, w = 1e9, x = 1e9, y = 1e9;
    for (int j = 0; j < 4; j++) { u = fmin(u, q->v[j].u); w = fmin(w, q->v[j].v); x = fmin(x, q->v[j].x); y = fmin(y, q->v[j].d - q->v[j].h); } u = floor(u); w = floor(w); x = floor(x); y = floor(y);
    for (int j = 0; j < 6; j++) { const Vert* e = &q->v[turn[j]]; v[i * 6 + j] = (CtGpuVert){ (float)e->x, (float)e->d, (float)e->h, (float)(e->u - u), (float)(e->v - w), (float)u, (float)w, (float)x, (float)y, (float)q->lum, (float)q->cond }; } }
  *n = g_set[s].n * 6; return v;
}
static const uint8_t* gpuSol(int set, int* w, int* h, float* pos) { const int s = set - 1; *w = g_set[s].solW; *h = g_set[s].solH; memcpy(pos, g_set[s].solPos, 3 * sizeof *pos); return g_set[s].sol; }
static const uint8_t* gpuAtlas(int set, int* w, int* h) { *w = g_set[set - 1].w; *h = g_set[set - 1].h; return g_set[set - 1].px; }
typedef struct { const uint8_t* pic; const CtMotFrame* m; int w, k; uint8_t* out; } Lay;
static void layRows(void* v, int r0, int r1) {
  const Lay* l = (const Lay*)v; const int w = l->w, k = l->k; const size_t line = (size_t)w * k * 3;
  for (int y = r0; y < r1; y++) { const uint8_t *ow = l->m->own + (size_t)y * w, *wo = l->m->world + (size_t)y * w;
    for (int x = 0; x < w;) { int e = x; while (e < w && !((ow[e] == CT_MOT_FIXED && !wo[e]) || ow[e] == CT_MOT_CAPB || ow[e] == CT_MOT_CAPF)) e++;
      if (e > x) for (int j = 0; j < k; j++) { const size_t p = (size_t)(y * k + j) * line + (size_t)x * k * 3; memcpy(l->out + p, l->pic + p, (size_t)(e - x) * k * 3); }
      x = e + 1; } }
}
int CtCen25Draw(int set, int areaX, int areaY, int areaW, const CtMotFrame* m, double camX, double camY, const int* sx, const int* sy,
                const CtSprHdObj* hdo, int nhd, const uint8_t* hdOf, const int16_t* light, int lw, int lh, int w, int k, uint8_t* out) {
  struct timespec t0, t1; clock_gettime(CLOCK_MONOTONIC, &t0);
  if (CtCen25Dark(set)) light = NULL;   // (its art already carries the shadows of the map)
  const Light li = { light, lw, lh }; const Light* lp = light ? &li : NULL;
  const int s = set - 1; if (s < 0 || s >= g_sets) return 0;
  const int W = w * k, H = CT_MOT_H * k; const size_t N = (size_t)W * H;
  CtCen25Want(set);
  if (SDL_AtomicGet(&g_st[s]) == 1) { if (!m->bright) { memset(out, 0, N * 3); return 1; }   // (a black screen does not wait for it)
    return 0; }                                                // (nor does a lit one: flat meanwhile, see CtCen25Ready)
  if (SDL_AtomicGet(&g_st[s]) != 2) return 0;
  static uint8_t* pic; static float* zb; static size_t cap; static uint8_t* own; static size_t ownCap;   // (own: the game's own sprites as RGBA)
static uint8_t* room; static float* roomZ; static int roomOk;
  if (cap < N) { free(pic); free(zb); free(room); free(roomZ); pic = (uint8_t*)malloc(N * 3); zb = (float*)malloc(N * sizeof *zb); room = (uint8_t*)malloc(N * 3); roomZ = (float*)malloc(N * sizeof *roomZ);
    cap = pic && zb && room && roomZ ? N : 0; roomOk = 0; if (!cap) return 0; }
  // the camera turns a little with the player's place in the room, and stands still when the player does
  double want = 0; int lead = -1;
  for (int i = 0; i < m->nspr && lead < 0; i++) if (m->sprId[i] >= 0 && m->sprId[i] < 7) lead = i;
  if (lead >= 0) { want = (m->sprX[lead] - m->camX + camX - areaX - areaW / 2.0) / (areaW / 2.0); want = (want < -1 ? -1 : want > 1 ? 1 : want) * g_turn; } else want = g_yaw;
  if (g_yawScene != set) { g_yaw = want; g_yawScene = set; g_yawTick = m->tick; }
  else if (g_yawTick != m->tick) { g_yaw = fabs(want - g_yaw) < .01 ? want : g_yaw + (want - g_yaw) * .12; g_yawTick = m->tick; }
  const int img = g_set[s].iz != NULL; if (img && k != g_set[s].imK) return 0; if (img) g_yaw = 0; g_dist = img ? g_set[s].dist : g_dist0;
  const double a = g_yaw * M_PI / 180, sa = sin(a), ca = cos(a), q = M_SQRT1_2;
  Cam c = { camX + w / 2.0 - areaX, camY + CT_MOT_H / 2.0 - areaY, ca, -sa, -sa * q, -ca * q, q, -sa * q, -ca * q, -q, W / 2.0, H / 2.0 - 9 * k, g_dist * k };   // (9 lines up: the near floor grows, the game's last lines are blank)
  if (img) { const double mx = rint((g_set[s].imT - c.tx) * k), my = rint((g_set[s].imD - c.td) * k); c.tx = g_set[s].imT; c.td = g_set[s].imD; c.cx += mx; c.cy += my; }   // (`imagem`: the camera it was taken from, and the whole picture slides)
  static Pt (*gp)[4]; static float (*gy)[2]; static int* vis; const int n = g_set[s].n; static int nv, roomCpu;   // (roomCpu: the processor's own copy of the room is the last one)
 
  if (!gp) { gp = malloc(QUADS * sizeof *gp); gy = malloc(QUADS * sizeof *gy); vis = malloc(QUADS * sizeof *vis); if (!gp || !gy || !vis) { free(gp); free(gy); free(vis); gp = NULL; gy = NULL; vis = NULL; return 0; } }
  uint8_t on[CONDS + 1] = { 1 }; uint64_t shown = 1469598103934665603ull;
  int abed = 0; for (int i = 0; i < nhd && !abed; i++) { const int t = CT_MOT_SPR + hdo[i].tag; double c0; standing(s, hdo[i].x + sx[t] / (double)k + camX - areaX, hdo[i].y + 1 + sy[t] / (double)k + camY - areaY, &c0); abed = c0 > 0; }
  for (int i = 0; i < g_set[s].nc; i++) { const int bed = g_set[s].c[i].art[0] == '@'; const char* e = bed ? NULL : CtCenHdArtAt(areaX + g_set[s].c[i].x, areaY + g_set[s].c[i].y); on[i + 1] = bed ? abed : e && !strcmp(e, g_set[s].c[i].art); shown = (shown ^ on[i + 1]) * 1099511628211ull; }
  const Tex at = { g_set[s].px, g_set[s].w, g_set[s].h, g_set[s].w, NULL, NULL, 0, 1 };
  // the characters: each object's picture, upright from its feet; what is under them (the shadow) lies on the floor
  static Body b[CT_MOT_MAXSPR]; int nb = 0, lits = 0; size_t need = 0, at0 = 0; int box[CT_MOT_MAXSPR][4], grp[CT_MOT_MAXSPR];
  for (int i = 0; i < m->nspr; i++) { box[i][0] = box[i][1] = 1 << 20; box[i][2] = box[i][3] = -(1 << 20); grp[i] = i; for (int j = 0; j < i; j++) if (m->sprKey[j] == m->sprKey[i]) { grp[i] = j; break; } }
  #define TAG(e) (((e).own & 0x7F) - CT_MOT_SPR)
  for (int i = 0; i < m->nspx; i++) { const int g = TAG(m->spx[i]); if (m->spx[i].hole || g < 0 || g >= m->nspr || (nhd && hdOf[g])) continue; int* e = box[grp[g]];
    if (m->spx[i].x < e[0]) e[0] = m->spx[i].x; if (m->spx[i].y < e[1]) e[1] = m->spx[i].y; if (m->spx[i].x >= e[2]) e[2] = m->spx[i].x + 1; if (m->spx[i].y >= e[3]) e[3] = m->spx[i].y + 1; }
  for (int i = 0; i < m->nspr; i++) if (box[i][2] > box[i][0]) need += (size_t)(box[i][2] - box[i][0]) * (box[i][3] - box[i][1]) * 4;
  if (ownCap < need) { free(own); own = (uint8_t*)malloc(need); ownCap = own ? need : 0; if (!own) return 0; }
  if (need) memset(own, 0, need);
  static uint8_t* base[CT_MOT_MAXSPR];
  for (int i = 0; i < m->nspr; i++) { base[i] = NULL; if (box[i][2] > box[i][0]) { base[i] = own + at0; at0 += (size_t)(box[i][2] - box[i][0]) * (box[i][3] - box[i][1]) * 4; } }
  for (int i = 0; i < m->nspx; i++) { const int g = TAG(m->spx[i]); if (m->spx[i].hole || g < 0 || g >= m->nspr || (nhd && hdOf[g])) continue; const int* e = box[grp[g]];
    uint8_t* p = base[grp[g]] + ((size_t)(m->spx[i].y - e[1]) * (e[2] - e[0]) + m->spx[i].x - e[0]) * 4; p[0] = m->spx[i].r; p[1] = m->spx[i].g; p[2] = m->spx[i].b; p[3] = 255; }
  #undef TAG
  // (the gate's swirl: the objects of the game's own art centred on the disc and no wider than it; they are drawn in its picture)
  int gateTag = -1; uint8_t swirl[CT_MOT_MAXSPR] = { 0 };
  if (g_gate.rgb) for (int i = 0; i < m->nspr; i++) { const int* e = box[grp[i]]; if (e[2] <= e[0] || (m->sprId[i] >= 0 && m->sprId[i] < 7)) continue;
    if (fabs((e[0] + e[2]) / 2.0 - g_gate.cx) > 3 || e[0] < g_gate.cx - g_gate.r - 4 || e[1] < g_gate.cy - g_gate.r - 4 || e[3] > g_gate.cy + g_gate.r + 4) continue;
    swirl[i] = 1; if (gateTag < 0 || m->sprY[i] > m->sprY[gateTag]) gateTag = i; }
  double gateD = 0, gateX = 0, gateY = 0;                      // (its depth, and the map place of the picture's corner as it moves)
  if (g_gate.rgb) { const int t = CT_MOT_SPR + (gateTag < 0 ? 0 : gateTag); gateX = (gateTag < 0 ? 0 : sx[t] / (double)k) + camX - areaX; gateY = (gateTag < 0 ? 0 : sy[t] / (double)k) + camY - areaY;
    double foot = g_gate.cy + g_gate.r, c0; if (gateTag >= 0) { const int* e = box[grp[gateTag]]; foot = m->sprY[gateTag] - m->camY + 1; foot = foot < e[1] ? e[1] : foot > e[3] ? e[3] : foot; }
    gateD = foot + gateY + standing(s, g_gate.cx + gateX, foot + gateY, &c0); }
  for (int i = 0; i < m->nspr + nhd; i++) { Body* o = &b[nb]; double x0, y0, x1, y1, foot, midx; int tag, orb = 0; if (nb >= CT_MOT_MAXSPR) break;
    if (i < m->nspr) { if (!base[i] || swirl[i]) continue; tag = i; const int* e = box[i];
      o->t = (Tex){ base[i], e[2] - e[0], e[3] - e[1], e[2] - e[0], NULL, NULL, 0, 1, 256 }; x0 = e[0]; y0 = e[1]; x1 = e[2]; y1 = e[3]; foot = m->sprY[i] - m->camY + 1; midx = m->sprX[i] - m->camX;
      int id = -1; for (int j = 0; j < m->nspr; j++) if (m->sprKey[j] == m->sprKey[i] && m->sprId[j] >= 0) id = m->sprId[j];
      const uint8_t* a = id == 158 ? CtViagemOrb(m->tick) : NULL;   // (the closed gate, modelled in Blender: 14 x 15 of the game's pixels over its place, a light of its own)
      if (a) { static const int8_t all[CT_MOT_H] = { [0 ... CT_MOT_H - 1] = 1 }; o->t = (Tex){ a, 128, 128, 128, NULL, all, 0, 1 << 20, 256 }; orb = 1; x0 = midx - 10.4; x1 = midx + 10.4; y0 = foot - 7.5 - 10.4; y1 = y0 + 20.8; } }
    else { const CtSprHdObj* h = &hdo[i - m->nspr]; const CtSprHdFrame* f = h->fr; tag = h->tag; x0 = h->x - f->ox; y0 = h->y - f->oy + 1; x1 = x0 + f->w; y1 = y0 + f->h; foot = h->y + 1; midx = h->x;
      o->t = (Tex){ f->rgba, f->w * CT_SPRHD_SCALE, f->h * CT_SPRHD_SCALE, f->stride, h->gain, h->row, (int)y0, CT_SPRHD_SCALE, h->sat, h->flat ? h->flatC : NULL }; }
    // (the next room is not drawn: nor is who stands in it, but for the party and a fight's own)
    if (!g_over && m->sprKey[tag] < CT_MOT_KEYCMB) { int id = -1; for (int j = 0; j < m->nspr; j++) if (m->sprKey[j] == m->sprKey[tag] && m->sprId[j] >= 0) id = m->sprId[j];
      if (id >= 7 && CtCenHdElsewhere(areaX, areaY, (int)floor(midx + camX), (int)floor(foot - 1 + camY))) continue; }
    const double sh = sx[CT_MOT_SPR + tag] / (double)k + camX - areaX, sv = sy[CT_MOT_SPR + tag] / (double)k + camY - areaY, e = o->t.w / (x1 - x0);
    // a fight's number stands where the combatant it belongs to stands, at its own height, and nothing covers it
    const int num = m->sprKey[tag] - CT_MOT_KEYNUM; o->over = num >= 0 && num < CT_MOT_NCMB;
    if (o->over) { for (int j = 0; j < m->nspr; j++) if (m->sprKey[j] == CT_MOT_KEYCMB + num) { foot = m->sprY[j] - m->camY + 1; midx = m->sprX[j] - m->camX; break; } }
    else if (foot < y0) foot = y0; else if (foot > y1) foot = y1;  // (an object wholly over or under its place: upright / lying)
    double cover; double up = standing(s, midx + sh, foot + sv, &cover);
    if (cover > 0 && o->t.row) { static int8_t seen[CT_MOT_MAXSPR][CT_MOT_H]; for (int y = 0; y < CT_MOT_H; y++) seen[nb][y] = y < foot - cover ? o->t.row[y] : 0; o->t.row = seen[nb]; } else cover = 0;
    for (int j = 0; j < g_set[s].nh; j++) if (g_set[s].hang[j][0] == m->sprKey[tag]) up = g_set[s].hang[j][1] - foot - sv;
    const double d = foot + sv + up, X0 = x0 + sh, X1 = x1 + sh;
    const double lift = up + .15; Vert v[2][4] = {
      { { X0, d, lift, 0, (foot - y0) * e }, { X1, d, lift, o->t.w, (foot - y0) * e }, { X1, d, lift + foot - y0, o->t.w, 0 }, { X0, d, lift + foot - y0, 0, 0 } },
      { { X0, d + y1 - foot, lift, 0, (y1 - y0) * e }, { X1, d + y1 - foot, lift, o->t.w, (y1 - y0) * e }, { X1, d, lift, o->t.w, (foot - y0) * e }, { X0, d, lift, 0, (foot - y0) * e } } };
    if (cover) for (int j = 0; j < 2; j++) for (int l = 0; l < 4; l++) { Vert* z = &v[j][l]; const double line = z->d - z->h, hb = up + 3; z->h = hb; z->d = line + hb; }   // (asleep: lying along the bed, over the pillow)
    for (int j = 0; j < 2; j++) for (int l = 0; l < 4; l++) o->p[j][l] = project(&c, &v[j][l]);
    if (o->over) { const Vert u[4] = { { X0, d, lift + foot - y1, 0, o->t.h }, { X1, d, lift + foot - y1, o->t.w, o->t.h }, { X1, d, lift + foot - y0, o->t.w, 0 }, { X0, d, lift + foot - y0, 0, 0 } };
      for (int l = 0; l < 4; l++) o->p[0][l] = o->p[1][l] = project(&c, &u[l]); }
    o->d = d; o->under = 0; o->key = m->sprKey[tag];
    if (g_gate.rgb && !o->over) { const double nx = fmax(x0, fmin(g_gate.cx, x1)) - g_gate.cx, ny = fmax(y0, fmin(g_gate.cy, y1)) - g_gate.cy; o->over = nx * nx + ny * ny < g_gate.r * g_gate.r ? 2 : 0;
      if (o->over && i >= m->nspr) { const Vert u[2] = { { g_gate.cx + gateX, gateD, gateD - g_gate.cy - gateY + .15, 0, 0 }, { g_gate.cx + sh, d, d - g_gate.cy - sv + .15, 0, 0 } }; const Pt a = project(&c, &u[0]), z = project(&c, &u[1]);
        gateClip(o, nb, m, tag, x0, y0, e, (a.x - z.x) / k, (a.y - z.y) / k); } }   // (2: met by the gate, over the room there)
    // (the shadow the game draws apart from a fighter with art: just before that art, and never over it)
    if (i < m->nspr && m->sprKey[i] >= CT_MOT_KEYCMB) for (int j = 0; j < nhd; j++) if (m->sprKey[hdo[j].tag] == m->sprKey[i]) { o->under = 1; if (d > hdo[j].y + 1 + sv + up) o->d = hdo[j].y + 1 + sv + up; }
    nb++;
    if (g_set[s].vol && !orb && !o->over && !o->under && foot > y0) { const double top = lift + foot - y0; const Tex t0_ = o->t; const uint8_t* sh_ = nb < CT_MOT_MAXSPR && up > -1 && !cover ? shade(s, lits, &t0_, X0, top, d, e) : NULL;
      const uint8_t* lit = relit(s, lits, &t0_, X0, top, d, e, 0); lits++; if (lit) { o->t.px = lit; o->t.stride = o->t.w; }
      if (sh_) { static const int8_t all[CT_MOT_H] = { [0 ... CT_MOT_H - 1] = 1 }; static const int one[3] = { 256, 256, 256 }; Body* z = &b[nb++]; const double tx = top * g_set[s].volP[4], td = top * g_set[s].volP[5];
        z->t = (Tex){ sh_, t0_.w, t0_.h, t0_.w, one, all, 0, 1 << 20, 256, NULL }; z->d = -1e6; z->over = 0; z->under = 1;
        const Vert u[4] = { { X0, d, up + .1, 0, (foot - y0) * e }, { X1, d, up + .1, t0_.w, (foot - y0) * e }, { X1 + tx, d + td, up + .1, t0_.w, 0 }, { X0 + tx, d + td, up + .1, 0, 0 } };
        for (int l = 0; l < 4; l++) z->p[0][l] = z->p[1][l] = project(&c, &u[l]); for (int l = 0; l < 4; l++) z->p[1][l] = z->p[0][0]; } } }
  static int marks = -1; if (marks < 0) { const char* e = getenv("CT_SAIDAS"); marks = !(e && !strcmp(e, "0")); }   // (CT_SAIDAS=0: without the arrows)
  for (int i = 0; marks && !g_over && i < g_set[s].ne && nb < CT_MOT_MAXSPR - 1; i++) { static const int8_t all[CT_MOT_H] = { [0 ... CT_MOT_H - 1] = 1 }; static const int one[3] = { 256, 256, 256 };
    const double x = g_set[s].exit[i][0], d = g_set[s].exit[i][1]; Body* o = &b[nb++]; *o = (Body){ .t = { arrow(m->tick), ARROWW, ARROWH, ARROWW, one, all, 0, 1 << 20, 256, NULL }, .d = -2e6, .under = 1, .key = -1 };
    const Vert u[4] = { { x - 14, d, .3, 0, ARROWH }, { x + 14, d, .3, ARROWW, ARROWH }, { x + 14, d - 20, .3, ARROWW, 0 }, { x - 14, d - 20, .3, 0, 0 } };
    for (int l = 0; l < 4; l++) { o->p[0][l] = project(&c, &u[l]); o->p[1][l] = project(&c, &u[0]); } }
  double reach = 0; if (g_gate.rgb && nb < CT_MOT_MAXSPR && gateTex(&b[nb].t, w, m, swirl, &reach)) { Body* o = &b[nb]; const double half = reach > 0 ? reach : o->t.w / 8.0, gcx = reach > 0 ? g_gate.cx : floor(g_gate.cx), gcy = reach > 0 ? g_gate.cy : floor(g_gate.cy), x0 = gcx - half + gateX, x1 = x0 + 2 * half, top = gateD - (gcy - half) - gateY + .15, bot = top - 2 * half;
    const Vert u[4] = { { x0, gateD, bot, 0, o->t.h }, { x1, gateD, bot, o->t.w, o->t.h }, { x1, gateD, top, o->t.w, 0 }, { x0, gateD, top, 0, 0 } };
    for (int l = 0; l < 4; l++) o->p[0][l] = o->p[1][l] = project(&c, &u[l]);
    o->d = -1e7; o->over = 2; o->under = 0; nb++; }
  g_gate.rgb = NULL;
  int ord[CT_MOT_MAXSPR]; for (int i = 0; i < nb; i++) { int j = i; for (; j > 0 && (b[ord[j - 1]].over != b[i].over ? LAYER(b[ord[j - 1]]) > LAYER(b[i]) : b[ord[j - 1]].d != b[i].d ? b[ord[j - 1]].d > b[i].d : AHEAD(b[i], b[ord[j - 1]])); j--) ord[j] = ord[j - 1]; ord[j] = i; }
  // the room is drawn again only when the camera, the light or the size changed; the characters, always
  static struct { int set, w, k, lit; Cam c; uint64_t light, shown; } was; uint64_t lh64 = 0;
  if (light) { lh64 = 1469598103934665603ull; const uint8_t* lb = (const uint8_t*)light; const size_t ln = (size_t)lw * lh * 6; for (size_t e = 0; e + 8 <= ln; e += 8) { uint64_t v; memcpy(&v, lb + e, 8); lh64 = (lh64 ^ v) * 1099511628211ull; lh64 ^= lh64 >> 29; } }
  const int same = roomOk && was.set == set && was.w == w && was.k == k && was.light == lh64 && was.shown == shown && !memcmp(&was.c, &c, sizeof c);
  was.set = set; was.w = w; was.k = k; was.light = lh64; was.shown = shown; was.c = c; roomOk = 1;
  static int gpuRoom; CtGpuBody gb[CT_MOT_MAXSPR];       // (the graphics card first: cenario_gpu.h)
  for (int i = 0; i < nb; i++) { const Body* o = &b[ord[i]]; CtGpuBody* e = &gb[i]; const Tex* t = &o->t;
    int tie = 0; if (!o->over && !o->under) for (int j = i + 1; j < nb && b[ord[j]].d == o->d; j++) tie += AHEAD(*o, b[ord[j]]);   // (a hair nearer for each one it stands before: on the card the same line is never quite the same depth)
    *e = (CtGpuBody){ .px = t->px, .w = t->w, .h = t->h, .stride = t->stride, .fixed = t->row && t->stride != t->w, .gain = t->gain, .sat = t->sat, .flat = t->flat, .row = t->row, .row0 = t->row0, .rowE = t->rowE, .rows = CT_MOT_H,
                      .over = o->over != 0, .under = o->under, .bias = o->over == 2 ? .9f + i * 1e-4f : o->over ? 1.f : 1e-7f + tie * 4e-8f };   // (over the room: its own depth, in the order drawn)
    for (int j = 0; j < 2; j++) for (int l = 0; l < 4; l++) { const Pt* v = &o->p[j][l]; e->p[j][l] = (CtGpuPt){ (float)v->x, (float)v->y, (float)v->iz, (float)(v->uz / v->iz), (float)(v->vz / v->iz) }; } }
  int flat = 0;                                          // (nothing of the flat picture shows: the card writes the picture where it goes)
  for (int y = 0; y < CT_MOT_H && !flat; y++) { const uint8_t *ow = m->own + (size_t)y * w, *wo = m->world + (size_t)y * w;
    for (int x = 0; x < w; x++) flat |= (ow[x] == CT_MOT_FIXED && !wo[x]) | (ow[x] == CT_MOT_CAPB) | (ow[x] == CT_MOT_CAPF); }
  const CtGpuFrame gf = { .out = flat ? NULL : out, .set = set, .W = W, .H = H, .k = k, .w = w, .lightKey = lh64, .verts = gpuVerts, .atlas = gpuAtlas, .sol = gpuSol,
    .cam = { (float)c.tx, (float)c.td, (float)c.rx, (float)c.rd, (float)c.ux, (float)c.ud, (float)c.uh, (float)c.fx, (float)c.fd, (float)c.fh, (float)c.cx, (float)c.cy, (float)c.F, (float)g_dist },
    .on = on, .nOn = g_set[s].nc + 1, .light = light, .lw = lw, .lh = lh, .mul = g_over ? g_over->mul : NULL, .add = g_over ? g_over->add : NULL, .dif = g_over ? g_over->dif : NULL,
    .b = gb, .nb = nb, .bright = m->bright, .same = same && gpuRoom };
  const uint8_t* drawn = img ? NULL : CtGpuDraw(&gf); gpuRoom = drawn != NULL;
  if (drawn) { Lay ly = { drawn, m, w, k, out }; if (drawn != out) Ct25dRun(layRows, &ly, CT_MOT_H); g_over = NULL; roomCpu = 0; }
  else {
  if (!same || !roomCpu) {
    Place pl = { s, W, H, on, &c, gp, gy }; Ct25dRun(placeRows, &pl, (n + PLACE - 1) / PLACE);
    nv = 0; for (int i = 0; i < n; i++) if (gy[i][0] <= gy[i][1]) vis[nv++] = i;
  }
  Job jb = { W, H, w, k, n, nb, s, same && roomCpu, (int)c.cx - g_set[s].imX, (int)c.cy - g_set[s].imY, on, gp, gy, vis, nv, &at, lp, b, ord, m, room, roomZ, pic, zb, out };
  Ct25dRun(bandRows, &jb, (H + BAND - 1) / BAND); g_over = NULL; roomCpu = 1; }
  static int log = -1, shots; static double ms; if (log < 0) log = getenv("CT_CENARIO_HD_LOG") != NULL;
  if (log) { clock_gettime(CLOCK_MONOTONIC, &t1); ms += (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
    if (++shots == 100) { fprintf(stderr, "[cenario-25d] %.2f ms por quadro (camera em %.2f, %.2f%s)\n", ms / shots, camX + w / 2.0 - areaX, camY + CT_MOT_H / 2.0 - areaY, img ? ", imagem" : ""); shots = 0; ms = 0; } }
  return 1;
}
