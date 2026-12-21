/* R05: the diorama's rasteriser against R04's on REAL frames of the player's own game.
 *
 * The motor writes a frame's inputs with CT_TE_VOXEL_DUMP=<prefix> at the frames in CT_TE_VOXEL_SHOTS_AT
 * (<prefix>_f<n>.dio, motor/src/field.c fieldVoxelProbe). Those files hold pixels of the player's game: they are local
 * test data, kept in a private directory outside Git and never published. This program holds none of them: it only
 * reads the files it is given, draws each frame with this tree's header and with R04's (extracted from Git by the
 * caller, as tests/rainbow/test_voxel_raster_equivalence.c does), compares the four outputs byte for byte at scales
 * 1, 2 and 3, and times both sides on the same frames.
 *
 *   mkdir -p DIR && git show 44a6c75d785e9ca96a17778c1588ed579054d4f4:motor/src/ct_voxel_diorama.h | \
 *     sed 's/CtDio/R4Dio/g; s/CT_DIO_/R4_DIO_/g; s/CT_VOXEL_DIORAMA_H/R4_VOXEL_DIORAMA_H/g' > DIR/ct_voxel_diorama_r04.h
 *   cc -std=c11 -O2 -Wall -Wextra -Werror -Imotor/src -IDIR tests/rainbow/voxel_dio_compare.c -lm -o DIR/dio_compare
 *   DIR/dio_compare [--reps N] [--style 0..3] FILE.dio...
 *
 * Exit 0: every frame equal (or refused by both sides for the same reason). 1: a difference. 2: no usable file.
 * The times are this machine's, one thread, for comparing the two sides only: they are not the game's frame rate. */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ct_voxel_diorama.h"
#include "ct_voxel_diorama_r04.h"

#define BIG ((size_t)CT_DIO_W * CT_DIO_SCALE_MAX * CT_DIO_H * CT_DIO_SCALE_MAX)
#define ROOM ((size_t)CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16)

typedef struct { uint8_t big[BIG * 3], over[BIG], small[CT_DIO_W * CT_DIO_H * 3]; float depth[BIG]; int w, h, ok; const char *why; } Out;
static Out outNew, outRef;
static uint8_t tmp[BIG * 3], keep[CT_DIO_CELLS * CT_DIO_CELLS], figRgb[96 * 1024 * 3], figA[96 * 1024];
static uint8_t arenaOver[CT_DIO_W * CT_DIO_H], xrgb[ROOM * 3], xprio[ROOM], xshape[CT_DIO_CELLS * CT_DIO_CELLS];
static uint8_t roomRgb[ROOM * 3], roomPrio[ROOM], roomShape[CT_DIO_CELLS * CT_DIO_CELLS];
static uint8_t shown[CT_DIO_W * CT_DIO_H * 3], pic[CT_DIO_W * CT_DIO_H * 3];
static CtMotFrame M;
static CtDioScene sceneNew; static CtDioSun sunNew; static CtDioSceneCache cacheNew;
static R4DioScene sceneRef; static R4DioSun sunRef;
static struct { int cols, rows, ox, oy, w, bright, blank, battle; float camX, camY, sprDX, sprDY, leadX, leadY; } F;

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

static int rd(FILE *f, void *p, size_t n) { return fread(p, 1, n, f) == n; }
static int load(const char *path) {
  FILE *f = fopen(path, "rb"); if (!f) return 0;
  int hdr[16]; float fh[6]; int ok = rd(f, hdr, sizeof hdr) && rd(f, fh, sizeof fh) && hdr[0] == 0x44494f35;
  if (ok) {
    F.cols = hdr[1]; F.rows = hdr[2]; F.ox = hdr[3]; F.oy = hdr[4]; F.w = hdr[5]; F.bright = hdr[6]; F.blank = hdr[7];
    F.battle = hdr[8]; F.camX = fh[0]; F.camY = fh[1]; F.sprDX = fh[2]; F.sprDY = fh[3]; F.leadX = fh[4]; F.leadY = fh[5];
    int nspr = hdr[9], nspx = hdr[10];
    ok = F.cols >= 1 && F.cols <= CT_DIO_CELLS && F.rows >= 1 && F.rows <= CT_DIO_CELLS && F.w >= 1 && F.w <= CT_DIO_W &&
         nspr >= 0 && nspr <= CT_MOT_MAXSPR && nspx >= 0 && nspx <= CT_MOT_MAXSPX;
    if (ok) {
      size_t rn = (size_t)F.cols * 16 * F.rows * 16, pn = (size_t)F.w * CT_DIO_H;
      memset(&M, 0, sizeof M); M.valid = 1; M.w = F.w; M.nspr = nspr; M.nspx = nspx;
      ok = rd(f, M.sprKey, sizeof(int) * (size_t)nspr) && rd(f, M.sprX, sizeof(int) * (size_t)nspr) &&
           rd(f, M.sprY, sizeof(int) * (size_t)nspr) && rd(f, M.spx, sizeof M.spx[0] * (size_t)nspx) &&
           rd(f, M.own, pn) && rd(f, M.world, pn) && rd(f, shown, pn * 3) && rd(f, pic, pn * 3) &&
           rd(f, roomRgb, rn * 3) && rd(f, roomPrio, rn) && rd(f, roomShape, (size_t)F.cols * F.rows);
    }
  }
  fclose(f);
  return ok;
}

/* V7 (21/12/2026): the standing pass is a new picture, so it is off for the byte-for-byte comparison with R04. */
static void CtDioStandOff(CtDioStyle *s) { s->stand = 0; }
static void R4DioStandOff(R4DioStyle *s) { (void)s; }
#define PIPE(P, NAME, SCENE, SUN, CACHE)                                                                              \
static void NAME(int scale, int style, Out *o, int bands) {                                                          \
  P##Work wk; memset(&wk, 0, sizeof wk);                                                                             \
  wk.scale = scale; wk.rgb = o->big; wk.depth = o->depth; wk.over = o->over; wk.tmp = tmp; wk.pixels = BIG;          \
  wk.small = o->small; wk.scene = &SCENE; wk.sun = &SUN; wk.keep = keep; wk.figRgb = figRgb; wk.figA = figA;         \
  wk.figN = sizeof figA; wk.arenaOver = arenaOver; wk.xrgb = xrgb; wk.xprio = xprio; wk.xshape = xshape;             \
  wk.xTexels = sizeof xprio; wk.sceneCache = CACHE;                                                                  \
  P##Style st = P##StylePreset(style); P##StandOff(&st);                                                            \
  P##FrameIn in; memset(&in, 0, sizeof in);                                                                          \
  in.rgb = roomRgb; in.prio = roomPrio; in.shape = roomShape; in.cols = F.cols; in.rows = F.rows; in.ox = F.ox;      \
  in.oy = F.oy; in.w = F.w; in.camX = F.camX; in.camY = F.camY; in.sprDX = F.sprDX; in.sprDY = F.sprDY;              \
  in.leadX = F.leadX; in.leadY = F.leadY; in.bright = F.bright; in.blank = F.blank; in.battle = F.battle; in.m = &M; \
  in.shown = shown; in.pic = pic;                                                                                    \
  o->why = NULL; o->ok = 0; o->w = o->h = 0;                                                                         \
  if (!P##FramePrep(&in, &st, &wk, &o->why)) return;                                                                 \
  for (int b = 0; b < bands; b++)                                                                                    \
    if (!P##FrameBand(&wk, wk.outH * b / bands, wk.outH * (b + 1) / bands)) { o->why = "render"; return; }           \
  if (!P##FrameFinish(&wk)) { o->why = "finish"; return; }                                                           \
  o->w = wk.outW; o->h = wk.outH; o->ok = 1;                                                                         \
}
PIPE(CtDio, drawNew, sceneNew, sunNew, &cacheNew)
PIPE(R4Dio, drawRef, sceneRef, sunRef, NULL)

int main(int argc, char **argv) {
  int reps = 5, style = 0, files = 0, bad = 0; unsigned frames = 0, buffers = 0, refused = 0;
  double msNew[4] = { 0 }, msRef[4] = { 0 };
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--reps") && i + 1 < argc) { reps = atoi(argv[++i]); if (reps < 1) reps = 1; continue; }
    if (!strcmp(argv[i], "--style") && i + 1 < argc) { style = atoi(argv[++i]) & 3; continue; }
    if (!load(argv[i])) { fprintf(stderr, "ignorado (nao e um .dio valido): %s\n", argv[i]); continue; }
    files++;
    memset(&cacheNew, 0, sizeof cacheNew);
    for (int scale = 1; scale <= 3; scale++) {
      /* the candidate first with its scene cache cold and several bands, then again on a cache hit, in one band */
      for (int pass = 0; pass < 2; pass++) {
        drawRef(scale, style, &outRef, 1);
        drawNew(scale, style, &outNew, pass ? 1 : 8);
        frames++;
        const char *what = NULL;
        if (outRef.ok != outNew.ok) what = "aceito/recusado";
        else if (!outRef.ok) { if (!outRef.why || !outNew.why || strcmp(outRef.why, outNew.why)) what = "motivo da recusa"; else refused++; }
        else {
          size_t n = (size_t)outRef.w * outRef.h;
          if (outRef.w != outNew.w || outRef.h != outNew.h) what = "tamanho";
          else if (memcmp(outRef.big, outNew.big, n * 3)) what = "RGB";
          else if (memcmp(outRef.depth, outNew.depth, n * sizeof(float))) what = "profundidade";
          else if (memcmp(outRef.over, outNew.over, n)) what = "mascara do que flutua";
          else if (memcmp(outRef.small, outNew.small, (size_t)F.w * CT_DIO_H * 3)) what = "saida reduzida";
          else buffers += 4;
        }
        if (what) { fprintf(stderr, "DIFERENTE (%s): arquivo %d, escala %d, passada %d\n", what, files, scale, pass); bad = 1; }
      }
      if (outRef.ok && !bad) {
        double t0 = now(); for (int r = 0; r < reps; r++) drawRef(scale, style, &outRef, 1);
        double t1 = now(); for (int r = 0; r < reps; r++) drawNew(scale, style, &outNew, 1);
        double t2 = now();
        msRef[scale] += (t1 - t0) / reps; msNew[scale] += (t2 - t1) / reps;
      }
    }
  }
  if (!files) { fprintf(stderr, "uso: dio_compare [--reps N] [--style 0..3] ARQUIVO.dio...\n"); return 2; }
  printf("voxel_dio_compare: %d arquivos reais, %u quadros, %u buffers iguais byte a byte, %u recusados pelos dois lados%s\n",
         files, frames, buffers, refused, bad ? " -- HA DIFERENCAS" : "");
  for (int s = 1; s <= 3; s++)
    if (msRef[s] > 0) printf("  escala %d: R04 %.2f ms/quadro, R05 %.2f ms/quadro (%.0f%%), media de %d arquivos, 1 thread\n",
                             s, msRef[s] / files, msNew[s] / files, 100.0 * msNew[s] / msRef[s], files);
  return bad;
}
