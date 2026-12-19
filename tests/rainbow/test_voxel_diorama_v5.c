/* TE-16 V5: the diorama's own look on a synthetic room (no game data):
 * the model's base cut at the room's edges, the sun's cast shadows, figures
 * built of blocks, a fight on the same model, and the frame drawn in bands
 * (several cores) giving the very picture one pass gives.
 * Build: cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Imotor/src \
 *        tests/rainbow/test_voxel_diorama_v5.c -lm */
#include "ct_voxel_diorama.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define W 256
#define H 224
#define C 16
#define R 14
#define S3 3
static uint8_t tex[C * 16 * R * 16 * 3], prio[C * 16 * R * 16], shape[C * R], keepc[C * R];
static uint8_t shown[W * H * 3], pic[W * H * 3];
static uint8_t big[W * S3 * H * S3 * 3], big2[sizeof big], tmp[sizeof big], over[W * S3 * H * S3], small[W * H * 3];
static float depth[W * S3 * H * S3];
static uint8_t keep[CT_DIO_CELLS * CT_DIO_CELLS], figRgb[64 * 1024 * 3], figA[64 * 1024], arenaOver[CT_DIO_W * CT_DIO_H];
static CtDioScene scene, scene2;
static CtDioSun sun;
static CtMotFrame M;
static int checks;
#define CK(x) do { assert(x); checks++; } while (0)
static void fill(int cx, int cy, uint8_t r, uint8_t g, uint8_t b) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      uint8_t *p = tex + ((size_t)(cy * 16 + y) * C * 16 + cx * 16 + x) * 3;
      p[0] = (uint8_t)(r + ((x ^ y) & 3)); p[1] = g; p[2] = b;   /* a little grain */
    }
}
static CtDioWork work(int scale) {
  CtDioWork wk; memset(&wk, 0, sizeof wk);
  wk.scale = scale; wk.rgb = big; wk.depth = depth; wk.over = over; wk.tmp = tmp; wk.pixels = sizeof over;
  wk.small = small; wk.scene = &scene; wk.sun = &sun; wk.keep = keep; wk.figRgb = figRgb; wk.figA = figA;
  wk.figN = sizeof figA; wk.arenaOver = arenaOver;
  return wk;
}
/* the frame the game would show: the room at one texel a pixel, one person
 * (8 x 24 texels, magenta with a dark outline) whose foot is (128, 150) */
static void frame(int battle, int withSprite) {
  memset(&M, 0, sizeof M);
  M.valid = 1; M.w = W; M.scene = battle ? 0x20000 : 1;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)y * W + x;
      memcpy(shown + i * 3, tex + ((size_t)y * C * 16 + x) * 3, 3);
      M.own[i] = CT_MOT_BG1;
    }
  if (withSprite) {
    M.nspr = 1; M.sprKey[0] = battle ? 0x30000 : 5; M.sprX[0] = 128; M.sprY[0] = 150;
    for (int y = 126; y < 150; y++)
      for (int x = 124; x < 132; x++) {
        int edge = x == 124 || x == 131 || y == 126 || y == 149;
        uint8_t r = edge ? 60 : 250, g = edge ? 0 : 20, b = edge ? 60 : 240;
        size_t i = (size_t)y * W + x;
        uint8_t *p = shown + i * 3; p[0] = r; p[1] = g; p[2] = b;
        M.own[i] = CT_MOT_SPR;
        M.spx[M.nspx].x = (int16_t)x; M.spx[M.nspx].y = (int16_t)y;
        M.spx[M.nspx].r = r; M.spx[M.nspx].g = g; M.spx[M.nspx].b = b; M.spx[M.nspx].own = CT_MOT_SPR;
        M.spx[M.nspx].pal = 0xFF; M.nspx++;
      }
  }
  memcpy(pic, shown, sizeof pic);
}
static CtDioFrameIn input(int battle) {
  CtDioFrameIn in; memset(&in, 0, sizeof in);
  in.rgb = tex; in.prio = prio; in.shape = shape; in.cols = C; in.rows = R; in.w = W;
  in.leadX = 128; in.leadY = 150; in.bright = 15; in.battle = battle; in.m = &M; in.shown = shown; in.pic = pic;
  return in;
}
static int magenta(const uint8_t *p) { return p[0] > 120 && p[2] > 110 && p[1] < 60; }
static int figurePixels(const uint8_t *img, size_t n) {   /* the face, its lit top and its shaded side */
  int k = 0;
  for (size_t i = 0; i < n; i++) { const uint8_t *p = img + i * 3; k += p[1] < 70 && p[0] > 35 && p[2] > 35 && abs(p[0] - p[2]) < 40 && p[0] > p[1] + 30; }
  return k;
}
int main(void) {
  /* the room of the V4 test: grey floor, a dark backdrop row, a red back wall
   * (rows 1-2), a blue table (rows 7-8, cols 6-7) */
  for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) fill(x, y, 120, 120, 120);
  for (int x = 0; x < C; x++) { fill(x, 0, 24, 8, 8); shape[x] = 1; }
  for (int x = 0; x < C; x++) for (int y = 1; y <= 2; y++) { fill(x, y, 200, 40, 40); shape[y * C + x] = 1; }
  for (int x = 6; x <= 7; x++) for (int y = 7; y <= 8; y++) { fill(x, y, 40, 40, 220); shape[y * C + x] = 1; }
  CtDioStyle st = CtDioStyleV5(0);
  CK(CtDioStyleValid(&st) && st.sun == 1 && st.plinth == 1 && st.voxel >= 1);
  CtDioStyle badv = st; badv.voxel = 7; CK(!CtDioStyleValid(&badv));
  CtDioStyle bads = st; bads.sun = 2; CK(!CtDioStyleValid(&bads));

  /* 1. the base: a dark cell of floating art (the dark around a room) is the
   *    model's outside, not a slab floating over it; without the base it floats */
  fill(3, 12, 10, 6, 6);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(12 * 16 + y) * C * 16 + 3 * 16 + x] = 1;
  CtDioRoom room = { tex, prio, shape, keepc, C, R };
  CK(CtDioBuildScene(&room, &st, &scene) && scene.kind[12 * C + 3] == CT_DIO_VOID);
  CtDioStyle flat = st; flat.plinth = 0;
  CK(CtDioBuildScene(&room, &flat, &scene2) && scene2.kind[12 * C + 3] == CT_DIO_OVER);
  fill(3, 12, 120, 120, 120);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(12 * 16 + y) * C * 16 + 3 * 16 + x] = 0;
  /* the back wall is a thin wall (its art faces the camera), the table is not */
  CK(CtDioBuildScene(&room, &st, &scene) && scene.wall[1 * C + 3] && !scene.wall[7 * C + 6]);

  /* 2. the cut: below the room's south edge the base shows its cut face
   *    (drawn, darker than the floor); without the base, the backdrop */
  {
    static uint8_t o1[W * H * 3], o2[W * H * 3]; static float d1[W * H], d2[W * H];
    CtDioView v1 = { o1, d1, sizeof o1, W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, NULL, 0, 1, NULL, 0, 0, NULL };
    CtDioView v2 = v1; v2.rgb = o2; v2.depth = d2;
    CK(CtDioViewSetup(&v1, &st, 128, 190) && CtDioViewSetup(&v2, &flat, 128, 190));
    CK(CtDioBuildScene(&room, &st, &scene) && CtDioRender(&v1, &room, &scene, &st));
    CK(CtDioBuildScene(&room, &flat, &scene2) && CtDioRender(&v2, &room, &scene2, &flat));
    float sx, sy, iz; CK(CtDioProject(&v1, 128, R * 16, 0, &sx, &sy, &iz) && sy + 4 < H);
    size_t at = (size_t)(int)(sy + 3) * W + (int)sx;
    CK(d1[at] > 0 && d2[at] == 0);
    const uint8_t *cut = o1 + at * 3, *floor = o1 + ((size_t)(int)(sy - 6) * W + (int)sx) * 3;
    CK(cut[0] + cut[1] + cut[2] < floor[0] + floor[1] + floor[2]);
  }

  /* 3. the sun (south-west, low): the table's shadow falls north-east of it,
   *    the floor south-west of it stays lit; no sun, no shadow */
  CK(CtDioBuildScene(&room, &st, &scene) && CtDioSunBegin(&sun, &scene, C, R, &st));
  CtDioSunSweep(&sun);
  CK(CtDioSunShade(&sun, 8 * 16 + 3, 7 * 16 - 3, 0) < 0.9f);      /* north-east of the table */
  CK(CtDioSunShade(&sun, 6 * 16 - 6, 9 * 16 + 6, 0) == 1.0f);     /* south-west of it */
  CK(CtDioSunShade(&sun, 8 * 16 + 3, 7 * 16 - 3, 40) == 1.0f);    /* high above the shadow */
  CK(CtDioSunShade(NULL, 8 * 16 + 3, 7 * 16 - 3, 0) == 1.0f);
  CtDioSun none; CK(!CtDioSunBegin(&none, &scene, 0, R, &st));

  /* 4. a frame, one pass: the person stands as blocks; flat cards (V4) have
   *    fewer of the person's pixels; no person, none of them */
  CtDioWork wk = work(2);
  frame(0, 1);
  CtDioFrameIn in = input(0);
  const char *why = NULL;
  CtDioStyle cards = st; cards.voxel = 0;
  CK(CtDioDrawFrame(&in, &cards, &wk, &why) != NULL);
  int flatPx = figurePixels(big, (size_t)wk.outW * wk.outH);
  CK(CtDioDrawFrame(&in, &st, &wk, &why) != NULL && wk.outW == W * 2 && wk.outH == H * 2);
  int blockPx = figurePixels(big, (size_t)wk.outW * wk.outH);
  CK(flatPx > 0 && blockPx > flatPx);
  frame(0, 0); in = input(0);
  CK(CtDioDrawFrame(&in, &st, &wk, &why) != NULL);
  { int k = 0; for (size_t i = 0; i < (size_t)wk.outW * wk.outH; i++) k += magenta(big + i * 3); CK(k == 0); }
  /* the small picture is the big one averaged (2 x 2) */
  { size_t x = 100, y = 120; unsigned a = 0;
    for (int yy = 0; yy < 2; yy++) for (int xx = 0; xx < 2; xx++) a += big[((y * 2 + yy) * W * 2 + x * 2 + xx) * 3];
    CK(small[(y * W + x) * 3] == a / 4); }

  /* 5. bands: every split, on every scale, draws the very picture one pass draws */
  frame(0, 1); in = input(0);
  for (int scale = 1; scale <= 3; scale++) {
    wk = work(scale);
    CK(CtDioDrawFrame(&in, &st, &wk, &why) != NULL);
    size_t n = (size_t)wk.outW * wk.outH * 3;
    memcpy(big2, big, n);
    static const int splits[4][6] = { { 2, 0 }, { 3, 0 }, { 7, 0 }, { -1 } };
    for (int k = 0; k < 4; k++) {
      memset(big, 0x5a, n);
      CK(CtDioFramePrep(&in, &st, &wk, &why));
      int Hh = wk.outH;
      if (splits[k][0] > 0) {
        int b = splits[k][0];
        for (int j = b - 1; j >= 0; j--) CK(CtDioFrameBand(&wk, Hh * j / b, Hh * (j + 1) / b));   /* any order */
      } else {
        int y = 0; unsigned seed = 7;
        while (y < Hh) { seed = seed * 1103515245u + 12345u; int step = 1 + (int)(seed >> 16) % 57; CK(CtDioFrameBand(&wk, y, y + step)); y += step; }
      }
      CK(CtDioFrameFinish(&wk) == big && !memcmp(big, big2, n));
    }
    int distinct = 0; for (size_t i = 3; i < n; i += 3) distinct += memcmp(big + i, big + i - 3, 3) != 0;
    CK(distinct > 1000);
  }
  /* a band that draws nothing is refused nowhere and changes nothing */
  wk = work(2); CK(CtDioFramePrep(&in, &st, &wk, &why)); CK(CtDioFrameBand(&wk, 50, 50));

  /* 6. a fight on the model: the arena is the room; a spell's flash drawn on
   *    the arena stays as the game drew it; an effect covering most of the
   *    arena hands the frame back to 2D (negative control) */
  wk = work(2);
  frame(1, 1);
  for (int y = 40; y < 60; y++) for (int x = 40; x < 60; x++) memset(shown + ((size_t)y * W + x) * 3, 255, 3);
  in = input(1);
  CK(CtDioDrawFrame(&in, &st, &wk, &why) != NULL);
  CK(wk.arenaOverN == 400);
  { const uint8_t *p = big + ((size_t)(50 * 2) * W * 2 + 50 * 2) * 3; CK(p[0] == 255 && p[1] == 255 && p[2] == 255); }
  { int k = 0; for (size_t i = 0; i < (size_t)wk.outW * wk.outH; i++) k += magenta(big + i * 3); CK(k > 0); }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (M.own[(size_t)y * W + x] == CT_MOT_BG1) memset(shown + ((size_t)y * W + x) * 3, 255, 3);
  CK(CtDioDrawFrame(&in, &st, &wk, &why) == NULL && why && !strcmp(why, "arenafx"));
  /* a fight's figure key (0x30000+) is a person there, a field object's is not */
  frame(0, 1); M.sprKey[0] = 0x30000; in = input(0);
  CK(CtDioFramePrep(&in, &st, &wk, &why) && wk.fr.nf == 1 && !wk.fr.fig[0].contact);
  frame(0, 1); in = input(0);
  CK(CtDioFramePrep(&in, &st, &wk, &why) && wk.fr.nf == 1 && wk.fr.fig[0].contact);

  /* refusals: a bad scale, a short buffer */
  CtDioWork bad = work(4); CK(!CtDioFramePrep(&in, &st, &bad, &why));
  bad = work(3); bad.pixels = 100; CK(!CtDioFramePrep(&in, &st, &bad, &why));
  printf("VOXEL DIORAMA V5: %d checks, 0 failures (synthetic room)\n", checks);
  return 0;
}
