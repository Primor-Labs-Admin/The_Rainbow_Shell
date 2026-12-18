/* R05 (1.0.9): where a diorama frame's time goes, on synthetic rooms (no game
 * data). One frame is CtDioFramePrep + its bands + CtDioFrameFinish, as the
 * host runs it (field.c fieldVoxelRun); the bands are drawn here one after the
 * other on one thread, so "bands" is the CPU time the host spreads over its
 * workers. Prints, for each room, width and scale: the mean of each stage and
 * the p50 / p95 / p99 / worst of the whole frame, and how many frames went
 * over 16.67 / 33.3 / 50 ms. Not a pass/fail on speed (machines differ): it
 * fails only if a frame is refused or draws nothing.
 *
 * Rooms: "bosque" 64 x 64 outdoors (the ring, the haze and the sky; trunks,
 * crowns that float, eight figures), "sala" 16 x 14 indoors (a back wall on
 * the backdrop, furniture, four figures), "arena" the same room as a fight.
 *
 * Build: cc -std=c11 -O2 -Wall -Wextra -Werror -Imotor/src tests/rainbow/test_voxel_raster_profile.c -lm
 * Run:   ./a.out [frames (default 120)] [bands (default 8)] */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include <stdio.h>
#include <time.h>
#define MAXC 64
#define MAXW CT_DIO_W
#define H CT_DIO_H
#define S3 CT_DIO_SCALE_MAX
static uint8_t tex[MAXC * 16 * MAXC * 16 * 3], prio[MAXC * 16 * MAXC * 16], shape[MAXC * MAXC];
static uint8_t shown[MAXW * H * 3], pic[MAXW * H * 3];
static uint8_t big[MAXW * S3 * H * S3 * 3], tmp[sizeof big], over[MAXW * S3 * H * S3], small[MAXW * H * 3];
static float depth[MAXW * S3 * H * S3];
static uint8_t keep[CT_DIO_CELLS * CT_DIO_CELLS], figRgb[96 * 1024 * 3], figA[96 * 1024], arenaOver[CT_DIO_W * CT_DIO_H];
static CtDioScene scene;
static uint8_t xrgb[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16 * 3], xprio[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16], xshape[CT_DIO_CELLS * CT_DIO_CELLS];
static CtDioSun sun;
static CtDioSceneCache cache;
static CtMotFrame M;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static unsigned rnd(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }

/* a cell's art: a base colour with grain, and (crown) priority texels in a round blob */
static void cell(int C, int cx, int cy, int r, int g, int b, int crown, unsigned *seed) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      size_t i = (size_t)(cy * 16 + y) * C * 16 + cx * 16 + x;
      int n = (int)(rnd(seed) % 23);
      tex[i * 3] = (uint8_t)(r + n); tex[i * 3 + 1] = (uint8_t)(g + n); tex[i * 3 + 2] = (uint8_t)(b + n / 2);
      prio[i] = (uint8_t)(crown && (x - 8) * (x - 8) + (y - 8) * (y - 8) < 90);
    }
}
static void bosque(int C, int R) {
  unsigned seed = 7;
  memset(prio, 0, sizeof prio); memset(shape, 0, sizeof shape);
  for (int y = 0; y < R; y++)
    for (int x = 0; x < C; x++) {
      int trunk = (x * 7 + y * 13) % 11 == 0, crown = !trunk && ((x / 3 + y / 2) % 5 == 0);
      int path = !trunk && !crown && (x % 9 == 4 || y % 8 == 3);
      if (trunk) { cell(C, x, y, 96, 70, 44, 0, &seed); shape[y * C + x] = 1; }
      else if (crown) cell(C, x, y, 30, 110, 40, 1, &seed);
      else if (path) cell(C, x, y, 170, 150, 110, 0, &seed);
      else cell(C, x, y, 50, 120 + ((x + y) & 1) * 10, 56, 0, &seed);
    }
}
static void sala(int C, int R) {
  unsigned seed = 11;
  memset(prio, 0, sizeof prio); memset(shape, 0, sizeof shape);
  for (int y = 0; y < R; y++)
    for (int x = 0; x < C; x++) {
      int edge = y == 0 || x == 0 || x == C - 1, wall = !edge && y <= 3, table = (x >= 5 && x <= 7 && y >= 8 && y <= 9);
      if (edge) {      /* the backdrop: one very dark colour */
        for (int j = 0; j < 16; j++) for (int k = 0; k < 16; k++) {
          size_t i = (size_t)(y * 16 + j) * C * 16 + x * 16 + k; tex[i * 3] = 12; tex[i * 3 + 1] = 8; tex[i * 3 + 2] = 8;
        }
        shape[y * C + x] = 1;
      }
      else if (wall) { cell(C, x, y, 130, 110, 90, 0, &seed); shape[y * C + x] = 1; }
      else if (table) { cell(C, x, y, 60, 70, 180, 0, &seed); shape[y * C + x] = 1; }
      else cell(C, x, y, 140, 132, 120, 0, &seed);
    }
}
/* the frame the game would show: the room at one texel a pixel from (camX, camY), n figures round the centre */
static void frame(int C, int R, int w, int camX, int camY, int n, int battle, int step) {
  memset(M.own, 0, sizeof M.own); memset(M.world, 0, sizeof M.world);
  M.valid = 1; M.w = w; M.scene = battle ? 0x20000 : 1; M.camX = camX; M.camY = camY; M.nspr = 0; M.nspx = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x; int rx = x + camX, ry = y + camY;
      if (rx >= 0 && ry >= 0 && rx < C * 16 && ry < R * 16) {
        memcpy(shown + i * 3, tex + ((size_t)ry * C * 16 + rx) * 3, 3); M.own[i] = CT_MOT_BG1;
      } else { shown[i * 3] = shown[i * 3 + 1] = shown[i * 3 + 2] = 0; M.own[i] = CT_MOT_FIXED; }
    }
  memcpy(pic, shown, (size_t)w * H * 3);
  for (int s = 0; s < n; s++) {
    int wx = camX + w / 2 + (s - n / 2) * 22 + (step % 5), wy = camY + H / 2 + (s % 3) * 14 + 10;
    M.sprKey[M.nspr] = battle ? 0x30000 + s : s; M.sprX[M.nspr] = wx; M.sprY[M.nspr] = wy; M.nspr++;
    for (int dy = -30; dy < 0; dy++)
      for (int dx = -7; dx < 7; dx++) {
        if (dy < -20 && (dx < -5 || dx > 4)) continue;
        int e = dx == -7 || dx == 6 || dy == -30, x = wx - camX + dx, y = wy - camY + dy;
        CtMotSpritePixel(&M, x, y, e ? 30 : 60 + s * 20, e ? 20 : 90, e ? 40 : 220 - s * 20, CT_MOT_SPR + s);
        if (x >= 0 && x < w && y >= 0 && y < H) {
          size_t i = (size_t)y * w + x; M.own[i] = (uint8_t)(CT_MOT_SPR + s);
          shown[i * 3] = M.spx[M.nspx - 1].r; shown[i * 3 + 1] = M.spx[M.nspx - 1].g; shown[i * 3 + 2] = M.spx[M.nspx - 1].b;
        }
      }
  }
}
static int cmpd(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
static int run(const char *name, int C, int R, int w, int scale, int style, int nfig, int battle, int frames, int bands) {
  static double tot[4096];
  CtDioWork wk; memset(&wk, 0, sizeof wk);
  wk.scale = scale; wk.rgb = big; wk.depth = depth; wk.over = over; wk.tmp = tmp; wk.pixels = sizeof over;
  wk.small = small; wk.scene = &scene; wk.sun = &sun; wk.keep = keep; wk.figRgb = figRgb; wk.figA = figA;
  wk.figN = sizeof figA; wk.arenaOver = arenaOver; wk.xrgb = xrgb; wk.xprio = xprio; wk.xshape = xshape;
  wk.xTexels = sizeof xprio; wk.sceneCache = &cache; memset(&cache, 0, sizeof cache);
  CtDioStyle st = CtDioStylePreset(style);
  double prep = 0, draw = 0, fin = 0; int o16 = 0, o33 = 0, o50 = 0;
  if (frames > 4096) frames = 4096;
  for (int f = 0; f < frames; f++) {
    int camX = battle ? 0 : (C * 16 - w) / 2 + (f % 60) - 30, camY = battle ? 0 : (R * 16 - H) / 2 + (f % 40) - 20;
    frame(C, R, w, camX, camY, nfig, battle, f);
    CtDioFrameIn in; memset(&in, 0, sizeof in);
    in.rgb = tex; in.prio = prio; in.shape = shape; in.cols = C; in.rows = R; in.w = w; in.camX = (float)camX;
    in.camY = (float)camY; in.leadX = camX + w * 0.5f; in.leadY = camY + H * 0.5f + 10; in.bright = 15; in.battle = battle;
    in.m = &M; in.shown = shown; in.pic = pic;
    const char *why = NULL;
    double t0 = now();
    if (!CtDioFramePrep(&in, &st, &wk, &why)) { printf("FALHOU: %s quadro %d recusado (%s)\n", name, f, why ? why : "?"); return 0; }
    double t1 = now();
    for (int b = 0; b < bands; b++)
      if (!CtDioFrameBand(&wk, wk.outH * b / bands, wk.outH * (b + 1) / bands)) { printf("FALHOU: %s banda\n", name); return 0; }
    double t2 = now();
    const uint8_t *out = CtDioFrameFinish(&wk);
    double t3 = now();
    size_t drawn = 0, n = (size_t)wk.outW * wk.outH;
    for (size_t i = 0; i < n; i += 97) drawn += depth[i] > 0;
    if (!out || !drawn) { printf("FALHOU: %s quadro %d vazio\n", name, f); return 0; }
    prep += t1 - t0; draw += t2 - t1; fin += t3 - t2; tot[f] = t3 - t0;
    o16 += tot[f] > 16.667; o33 += tot[f] > 33.3; o50 += tot[f] > 50.0;
  }
  qsort(tot, (size_t)frames, sizeof tot[0], cmpd);
  printf("%-6s %2dx%-2d w=%3d s=%d estilo=%d bandas=%d | prep %.3f bandas %.3f final %.3f | quadro p50 %.3f p95 %.3f p99 %.3f pior %.3f ms"
         " | >16.67: %d >33.3: %d >50: %d de %d | cache %u/%u\n", name, C, R, w, scale, style, bands, prep / frames, draw / frames,
         fin / frames, tot[frames / 2], tot[(frames * 95) / 100], tot[(frames * 99) / 100], tot[frames - 1], o16, o33, o50, frames,
         cache.hits, cache.misses);
  return 1;
}
int main(int argc, char **argv) {
  int frames = argc > 1 ? atoi(argv[1]) : 120, bands = argc > 2 ? atoi(argv[2]) : 8, ok = 1;
  if (frames < 10) frames = 10;
  if (bands < 1) bands = 1;
  static const int widths[] = { 256, 398, 544 };
  bosque(64, 64);
  for (int wi = 0; wi < 3; wi++)
    for (int s = 1; s <= 3; s++) ok &= run("bosque", 64, 64, widths[wi], s, 0, 8, 0, frames, bands);
  ok &= run("bosque", 64, 64, 398, 2, 2, 8, 0, frames, bands);      /* the low camera: more of the world ahead */
  ok &= run("bosque", 64, 64, 398, 2, 3, 8, 0, frames, bands);      /* V5's "Maquete": blocks for figures, the base */
  ok &= run("bosque", 64, 64, 398, 2, 0, 8, 0, frames, 1);          /* one band */
  sala(16, 14);
  for (int s = 1; s <= 3; s++) ok &= run("sala", 16, 14, 256, s, 0, 4, 0, frames, bands);
  ok &= run("sala", 16, 14, 398, 2, 0, 4, 0, frames, bands);
  ok &= run("arena", 16, 14, 256, 2, 0, 6, 1, frames, bands);
  ok &= run("arena", 16, 14, 398, 2, 0, 6, 1, frames, bands);
  if (!ok) return 1;
  printf("VOXEL RASTER PROFILE: concluido (%d quadros por linha)\n", frames);
  return 0;
}
