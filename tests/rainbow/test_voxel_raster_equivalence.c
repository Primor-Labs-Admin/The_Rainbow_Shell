/* R05 (1.0.9): the diorama's rasteriser against the code it replaces, byte for byte, on synthetic rooms (no game
 * data). The reference is the header of the R04 checkpoint itself (44a6c75), taken from Git and renamed so that both
 * fit one program:
 *
 *   git show 44a6c75d785e9ca96a17778c1588ed579054d4f4:motor/src/ct_voxel_diorama.h |
 *     sed 's/CtDio/R4Dio/g; s/CT_DIO_/R4_DIO_/g; s/CT_VOXEL_DIORAMA_H/R4_VOXEL_DIORAMA_H/g' > DIR/ct_voxel_diorama_r04.h
 *   cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
 *      -Imotor/src -IDIR tests/rainbow/test_voxel_raster_equivalence.c -lm
 *
 * Every case is one frame drawn twice from the same inputs: by the reference (no caches, one pass) and by the
 * candidate as the host runs it (scene and sun caches, visibility groups, the shade memo, the frame cut in bands).
 * The big picture, its depth buffer, its overhang mask and the game-size picture must be the same bytes; a frame
 * one side refuses the other must refuse for the same reason. Rooms: a 64 x 64 wood and a 20 x 18 clearing outdoors
 * (the ring, the haze, the sky, wide crowns), a 16 x 14 room indoors (a back wall on its backdrop) and the same
 * room as a fight's arena; the three V6 cameras, V5's "Maquete" and V5's "Miniatura" (the tilt-shift); the eight
 * widths; scales 1, 2 and 3; one band and several; cameras at the middle, the edges and the corners (the south
 * of a large room crosses the near plane); a door's fade, the blank bottom lines, a text box, a spell on the arena
 * (and one over the whole arena, which both sides must refuse).
 * Prints how many comparisons were made and each side's time over the same frames (a ratio, not an FPS). */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include "ct_voxel_diorama_r04.h"
#include <stdio.h>
#include <time.h>
#define MAXC 64
#define MAXW CT_DIO_W
#define H CT_DIO_H
#define S3 CT_DIO_SCALE_MAX
#define BIG ((size_t)MAXW * S3 * H * S3)
static uint8_t tex[MAXC * 16 * MAXC * 16 * 3], prio[MAXC * 16 * MAXC * 16], shape[MAXC * MAXC];
static uint8_t shown[MAXW * H * 3], pic[MAXW * H * 3];
static uint8_t tmp[BIG * 3], keep[CT_DIO_CELLS * CT_DIO_CELLS], figRgb[96 * 1024 * 3], figA[96 * 1024], arenaOver[CT_DIO_W * CT_DIO_H];
static uint8_t xrgb[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16 * 3], xprio[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16], xshape[CT_DIO_CELLS * CT_DIO_CELLS];
typedef struct { uint8_t big[BIG * 3], over[BIG], small[MAXW * H * 3]; float depth[BIG]; int w, h, ok; const char *why; } Out;
static Out outNew, outRef;
static CtDioScene sceneNew; static CtDioSun sunNew; static CtDioSceneCache cacheNew;
static R4DioScene sceneRef; static R4DioSun sunRef;
static CtMotFrame M;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static unsigned rnd(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }

typedef struct { int room, style, w, scale, bands, cam, bright, blank, box, battle, nfig, flood; } Case;
static int RC, RR;                     /* the room's cells */

static void cell(int cx, int cy, int r, int g, int b, int crown, unsigned *seed) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      size_t i = (size_t)(cy * 16 + y) * RC * 16 + cx * 16 + x;
      int n = (int)(rnd(seed) % 23);
      tex[i * 3] = (uint8_t)(r + n); tex[i * 3 + 1] = (uint8_t)(g + n); tex[i * 3 + 2] = (uint8_t)(b + n / 2);
      prio[i] = (uint8_t)(crown == 2 || (crown == 1 && (x - 8) * (x - 8) + (y - 8) * (y - 8) < 90));
    }
}
static void dark(int cx, int cy) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      size_t i = (size_t)(cy * 16 + y) * RC * 16 + cx * 16 + x; tex[i * 3] = 12; tex[i * 3 + 1] = 8; tex[i * 3 + 2] = 8; prio[i] = 0;
    }
}
static void build(int room) {
  unsigned seed = 7 + (unsigned)room;
  memset(prio, 0, sizeof prio); memset(shape, 0, sizeof shape);
  if (room == 0) {                      /* the wood: trunks, round crowns, paths */
    RC = 64; RR = 64;
    for (int y = 0; y < RR; y++)
      for (int x = 0; x < RC; x++) {
        int trunk = (x * 7 + y * 13) % 11 == 0 || (x == 30 && y > 8 && y < 40), crown = !trunk && ((x / 3 + y / 2) % 5 == 0);
        if (trunk) { cell(x, y, 96, 70, 44, 0, &seed); shape[y * RC + x] = 1; }
        else if (crown) cell(x, y, 30, 110, 40, 1, &seed);
        else cell(x, y, 50, 120 + ((x + y) & 1) * 10, 56, 0, &seed);
      }
  } else if (room == 1) {               /* the clearing: wide crowns (whole cells), a wall from the north edge, a chasm */
    RC = 20; RR = 18;
    for (int y = 0; y < RR; y++)
      for (int x = 0; x < RC; x++) {
        int wide = x >= 3 && x <= 7 && y >= 4 && y <= 7, blob = !wide && (x * 5 + y * 3) % 17 == 0;
        int wall = (x == 12 && y < 6) || (y == RR - 1 && x > 14) || (x == 0 && y % 4 == 1), chasm = x == 16 && y == 9;
        if (chasm) { dark(x, y); shape[y * RC + x] = 1; }
        else if (wall) { cell(x, y, 120, 96, 80, 0, &seed); shape[y * RC + x] = 1; }
        else cell(x, y, 60 + 8 * (x & 1), 130, 70, wide ? 2 : blob ? 1 : 0, &seed);
      }
  } else {                              /* the room: a backdrop round it, a back wall, furniture, a balcony's rail */
    RC = 16; RR = 14;
    for (int y = 0; y < RR; y++)
      for (int x = 0; x < RC; x++) {
        int edge = y == 0 || x == 0 || x == RC - 1, wall = !edge && y <= 3;
        int table = (x >= 5 && x <= 7 && y >= 8 && y <= 9) || (x == 11 && y >= 6 && y <= 11), lamp = x == 9 && y == 6;
        if (edge) { dark(x, y); shape[y * RC + x] = 1; }
        else if (wall || table) { cell(x, y, wall ? 130 : 60, wall ? 110 : 70, wall ? 90 : 180, 0, &seed); shape[y * RC + x] = 1; }
        else cell(x, y, 140, 132, 120, lamp ? 2 : 0, &seed);
      }
  }
}
/* the frame the game would show, from (camX, camY): the room at one texel a pixel, figures, overlays, the fade */
static void frame(const Case *c, int camX, int camY) {
  const int w = c->w;
  memset(M.own, 0, sizeof M.own); memset(M.world, 0, sizeof M.world);
  M.valid = 1; M.w = w; M.scene = c->battle ? 0x20000 : 1; M.camX = camX; M.camY = camY; M.nspr = 0; M.nspx = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x; int rx = x + camX, ry = y + camY;
      if (rx >= 0 && ry >= 0 && rx < RC * 16 && ry < RR * 16) {
        memcpy(pic + i * 3, tex + ((size_t)ry * RC * 16 + rx) * 3, 3);
        M.own[i] = prio[(size_t)ry * RC * 16 + rx] ? CT_MOT_BG1F : CT_MOT_BG1;
      } else { pic[i * 3] = pic[i * 3 + 1] = pic[i * 3 + 2] = 0; M.own[i] = CT_MOT_FIXED; M.world[i] = 1; }
    }
  for (int s = 0; s < c->nfig && M.nspr < CT_MOT_MAXSPR; s++) {
    int kind = s % 4, tall = kind == 1 ? 12 : kind == 2 ? 6 : 30, half = kind == 2 ? 3 : 7;
    int wx = camX + w / 2 + (s - c->nfig / 2) * 26 + (c->cam * 3) % 7, wy = camY + H / 2 + (s % 3) * 18 + 8;
    if (kind == 3) wx = camX + 3 + s;                               /* half out of the picture */
    int key = c->battle ? (kind == 2 ? 0x40000 + s : 0x30000 + s) : (kind == 2 ? 0x10000 + s : s);
    int own = CT_MOT_SPR + M.nspr;
    M.sprKey[M.nspr] = key; M.sprX[M.nspr] = wx; M.sprY[M.nspr] = wy; M.nspr++;
    for (int dy = -tall; dy < 0; dy++)
      for (int dx = -half; dx < half; dx++) {
        if (tall == 30 && dy < -20 && (dx < -5 || dx > 4)) continue;
        int e = dx == -half || dx == half - 1 || dy == -tall, x = wx - camX + dx, y = wy - camY + dy;
        if (kind == 0 && dy == -10 && dx == 0) { CtMotSpriteHole(&M, x, y, own); continue; }
        CtMotSpritePixel(&M, x, y, e ? 30 : 60 + s * 20, e ? 20 : 90 + kind * 30, e ? 40 : 220 - s * 20, own);
        if (x >= 0 && x < w && y >= 0 && y < H) {
          size_t i = (size_t)y * w + x;
          M.own[i] = (uint8_t)(own | ((s & 1) && M.own[i] == CT_MOT_BG1F ? CT_MOT_FRONT : 0));
          pic[i * 3] = M.spx[M.nspx - 1].r; pic[i * 3 + 1] = M.spx[M.nspx - 1].g; pic[i * 3 + 2] = M.spx[M.nspx - 1].b;
        }
      }
  }
  /* a spell over part of the arena: the picture is not the room's texel there (stays the game's own pixels) */
  if (c->battle)
    for (int y = c->flood ? 0 : 40; y < (c->flood ? H : 90); y++)
      for (int x = c->flood ? 0 : 60; x < (c->flood ? w : 150) && x < w; x++) {
        size_t i = (size_t)y * w + x;
        if ((M.own[i] & 0x7f) < CT_MOT_SPR && M.own[i] != CT_MOT_FIXED) { pic[i * 3] = 250; pic[i * 3 + 1] = 240; pic[i * 3 + 2] = (uint8_t)(x + y); }
      }
  for (size_t i = 0; i < (size_t)w * H * 3; i++) shown[i] = c->bright >= 15 ? pic[i] : c->bright <= 0 ? 0 : (uint8_t)(pic[i] * c->bright / 15);
  if (c->box)                           /* a text box: screen-fixed, drawn over the picture */
    for (int y = 150; y < 204; y++)
      for (int x = 16; x < w - 16; x++) {
        size_t i = (size_t)y * w + x; M.own[i] = CT_MOT_FIXED; M.world[i] = 0;
        shown[i * 3] = 16; shown[i * 3 + 1] = 24; shown[i * 3 + 2] = (uint8_t)(96 + (x & 31));
      }
  if (c->blank) for (int y = 211; y < H; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; shown[i * 3] = shown[i * 3 + 1] = shown[i * 3 + 2] = 0; }
}
static void camera(const Case *c, int *camX, int *camY) {
  const int mx = RC * 16 - c->w, my = RR * 16 - H;
  static const int px[6] = { 50, 0, 100, 50, 0, 100 }, py[6] = { 50, 0, 100, 0, 100, 50 };   /* percent of the travel */
  if (c->battle) { *camX = c->w > 256 ? -(c->w - 256) / 2 : 0; *camY = 0; return; }
  *camX = mx * px[c->cam % 6] / 100 + (c->cam / 6) * 5; *camY = my * py[c->cam % 6] / 100 + (c->cam / 6) * 3;
}
/* V7 (21/12/2026) stands some floating cells up: a picture R04 never drew. The rasteriser is compared with that
 * pass off; tests/rainbow/test_voxel_diorama_v7.c covers what stands and checks stand=0 is V6's picture. */
static void CtDioStandOff(CtDioStyle *s) { s->stand = 0; }
static void R4DioStandOff(R4DioStyle *s) { (void)s; }
#define PIPE(P, NAME, SCENE, SUN, CACHE)                                                                              \
static void NAME(const Case *c, Out *o, int bands) {                                                                 \
  P##Work wk; memset(&wk, 0, sizeof wk);                                                                             \
  wk.scale = c->scale; wk.rgb = o->big; wk.depth = o->depth; wk.over = o->over; wk.tmp = tmp; wk.pixels = BIG;       \
  wk.small = o->small; wk.scene = &SCENE; wk.sun = &SUN; wk.keep = keep; wk.figRgb = figRgb; wk.figA = figA;         \
  wk.figN = sizeof figA; wk.arenaOver = arenaOver; wk.xrgb = xrgb; wk.xprio = xprio; wk.xshape = xshape;             \
  wk.xTexels = sizeof xprio; wk.sceneCache = CACHE;                                                                  \
  P##Style st = c->style == 4 ? P##StyleV5(1) : P##StylePreset(c->style); P##StandOff(&st);                       \
  int camX, camY; camera(c, &camX, &camY);                                                                           \
  P##FrameIn in; memset(&in, 0, sizeof in);                                                                          \
  in.rgb = tex; in.prio = prio; in.shape = shape; in.cols = RC; in.rows = RR; in.w = c->w; in.camX = (float)camX;    \
  in.camY = (float)camY; in.leadX = camX + c->w * 0.5f; in.leadY = camY + H * 0.5f + 8; in.bright = c->bright;       \
  in.blank = c->blank; in.battle = c->battle; in.m = &M; in.shown = shown; in.pic = pic;                             \
  if (c->battle) { in.leadX = in.camX + c->w * 0.5f; in.leadY = in.camY + H * 0.5f; }                                \
  o->why = NULL; o->ok = 0; o->w = o->h = 0;                                                                         \
  if (!P##FramePrep(&in, &st, &wk, &o->why)) return;                                                                 \
  for (int b = 0; b < bands; b++)                                                                                    \
    if (!P##FrameBand(&wk, wk.outH * b / bands, wk.outH * (b + 1) / bands)) { o->why = "render"; return; }           \
  if (!P##FrameFinish(&wk)) { o->why = "finish"; return; }                                                           \
  o->w = wk.outW; o->h = wk.outH; o->ok = 1;                                                                         \
}
PIPE(CtDio, drawNew, sceneNew, sunNew, &cacheNew)
PIPE(R4Dio, drawRef, sceneRef, sunRef, NULL)

static unsigned frames, buffers, refused;
static double msNew, msRef;
static int one(const Case *c) {
  int camX, camY; camera(c, &camX, &camY);
  frame(c, camX, camY);
  double t0 = now(); drawRef(c, &outRef, 1);
  double t1 = now(); drawNew(c, &outNew, c->bands);
  double t2 = now();
  msRef += t1 - t0; msNew += t2 - t1;
#define BAD(what) do { fprintf(stderr, "DIFERENTE (%s): sala=%d estilo=%d largura=%d escala=%d bandas=%d camera=%d brilho=%d luta=%d\n", \
    what, c->room, c->style, c->w, c->scale, c->bands, c->cam, c->bright, c->battle); return 0; } while (0)
  if (outRef.ok != outNew.ok) BAD("aceito/recusado");
  frames++;
  if (!outRef.ok) {
    if (!outRef.why || !outNew.why || strcmp(outRef.why, outNew.why)) BAD("motivo da recusa");
    refused++; return 1;
  }
  size_t n = (size_t)outRef.w * outRef.h;
  if (outRef.w != outNew.w || outRef.h != outNew.h) BAD("tamanho");
  if (memcmp(outRef.big, outNew.big, n * 3)) BAD("RGB");
  if (memcmp(outRef.depth, outNew.depth, n * sizeof(float))) BAD("profundidade");
  if (memcmp(outRef.over, outNew.over, n)) BAD("mascara do que flutua");
  if (memcmp(outRef.small, outNew.small, (size_t)c->w * H * 3)) BAD("saida reduzida");
  buffers += 4;
  return 1;
#undef BAD
}
int main(void) {
  static const int widths[8] = { 256, 306, 340, 358, 398, 448, 522, 544 };
  static const int bandsOf[4] = { 8, 1, 3, 5 }, brightOf[5] = { 15, 15, 9, 15, 0 };
  unsigned n = 0;
  for (int room = 0; room < 4; room++) {
    build(room);
    memset(&cacheNew, 0, sizeof cacheNew);
    for (int style = 0; style < 5; style++) {
      /* every width at the default scale; scales 1 and 3 at the narrowest, the usual and the widest */
      for (int k = 0; k < 14; k++, n++) {
        Case c; memset(&c, 0, sizeof c);
        c.room = room; c.style = style; c.battle = room == 3;
        c.w = k < 8 ? widths[k] : widths[(k - 8) % 3 == 0 ? 0 : (k - 8) % 3 == 1 ? 4 : 7];
        c.scale = k < 8 ? 2 : k < 11 ? 1 : 3;
        c.bands = bandsOf[n % 4]; c.cam = (int)(n % 12); c.bright = brightOf[n % 5]; c.blank = n % 7 == 3; c.box = n % 3 == 0;
        c.nfig = 3 + (int)(n % 6);
        if (!one(&c)) return 1;
        /* the same frame again: the caches' hit path */
        if (k == 4 && !one(&c)) return 1;
        /* a spell over the whole arena: both sides keep the 2D frame, for the same reason */
        if (k == 5 && c.battle) { c.flood = 1; if (!one(&c)) return 1; }
      }
    }
  }
  if (!frames || frames == refused) { fprintf(stderr, "FALHOU: nenhum quadro comparado\n"); return 2; }
  printf("VOXEL RASTER R05 = R04: %u quadros, %u buffers iguais byte a byte (RGB, profundidade, mascara, saida reduzida), "
         "%u recusados pelos dois lados pelo mesmo motivo; cache de cena %u acertos / %u falhas\n",
         frames, buffers, refused, cacheNew.hits, cacheNew.misses);
  printf("tempo nos mesmos quadros: R04 %.1f ms, R05 %.1f ms (%.1f%% do R04; uma execucao, sem valor de FPS)\n",
         msRef, msNew, msRef > 0 ? 100.0 * msNew / msRef : 0.0);
  return 0;
}
