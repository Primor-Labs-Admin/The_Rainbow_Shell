/* TE-16 V4: the diorama renderer on a synthetic room (no game data).
 * Build: cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Imotor/src \
 *        tests/rainbow/test_voxel_diorama.c -lm */
#include "ct_voxel_diorama.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define W 398
#define H 224
#define C 16
#define R 14
static uint8_t tex[C * 16 * R * 16 * 3], prio[C * 16 * R * 16], shape[C * R], keep[C * R];
static uint8_t out[W * H * 3], out2[W * H * 3], tmp[W * H * 3];
static float depth[W * H], depth2[W * H];
static uint8_t over[W * H], over2[W * H];
static CtDioScene scene, scene2;
static int checks;
#define CK(x) do { assert(x); checks++; } while (0)
static void fill(int cx, int cy, uint8_t r, uint8_t g, uint8_t b) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      uint8_t *p = tex + ((size_t)(cy * 16 + y) * C * 16 + cx * 16 + x) * 3;
      p[0] = r; p[1] = g; p[2] = b;
    }
}
static int lit(const uint8_t *img, int x, int y) { const uint8_t *p = img + ((size_t)y * W + x) * 3; return p[0] + p[1] + p[2]; }
int main(void) {
  /* a room: grey floor; row 0 is backdrop (dark, solid); a back wall of two
   * cells (rows 1-2, red); a table (rows 7-8, cols 6-7, blue); an overhang
   * (row 10, col 12, priority texels, green) */
  for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) fill(x, y, 120, 120, 120);
  for (int x = 0; x < C; x++) { fill(x, 0, 24, 8, 8); shape[x] = 1; }
  for (int x = 0; x < C; x++) for (int y = 1; y <= 2; y++) { fill(x, y, 200, 40, 40); shape[y * C + x] = 1; }
  for (int x = 6; x <= 7; x++) for (int y = 7; y <= 8; y++) { fill(x, y, 40, 40, 220); shape[y * C + x] = 1; }
  fill(12, 10, 30, 200, 30);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(10 * 16 + y) * C * 16 + 12 * 16 + x] = 1;
  CtDioRoom room = { tex, prio, shape, keep, C, R };
  CtDioStyle st = CtDioStyleV5(0);
  CK(CtDioStyleValid(&st));
  CK(CtDioBuildScene(&room, &st, &scene));
  CK(scene.kind[0] == CT_DIO_VOID && scene.voids == C);
  CK(scene.back[0] == 24 && scene.back[1] == 8 && scene.back[2] == 8);
  CK(scene.kind[1 * C + 3] == CT_DIO_BOX && scene.h[1 * C + 3] == 2 * 16 - 6);          /* back wall: stands whole */
  CK(scene.kind[7 * C + 6] == CT_DIO_BOX && scene.h[7 * C + 6] == 16);                   /* table: half its art */
  CK(scene.top[8 * C + 6] == 7 && scene.bot[7 * C + 6] == 8);
  CK(scene.kind[10 * C + 12] == CT_DIO_OVER && scene.overs == 1);
  CK(scene.boxes == 2 * C + 4);
  /* a kept cell (someone stands in it) stays floor */
  keep[7 * C + 6] = 1; CK(CtDioBuildScene(&room, &st, &scene2));
  CK(scene2.kind[7 * C + 6] == CT_DIO_FLOOR && scene2.kind[8 * C + 6] == CT_DIO_BOX && scene2.h[8 * C + 6] == 8);
  keep[7 * C + 6] = 0;
  /* refusals (negative controls): nothing is drawn from them */
  CtDioStyle bad = st; bad.pitch = 90; CK(!CtDioStyleValid(&bad) && !CtDioBuildScene(&room, &bad, &scene2));
  CtDioRoom big = room; big.cols = CT_DIO_CELLS + 1; CK(!CtDioBuildScene(&big, &st, &scene2));
  shape[5 * C + 5] = 32; CK(!CtDioBuildScene(&room, &st, &scene2)); shape[5 * C + 5] = 0;
  CtDioView v = { out, depth, sizeof out, W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, over, sizeof over, 1, NULL, 0, 0, NULL };
  CtDioView small = v; small.depth_count = 10; CK(!CtDioViewSetup(&small, &st, 128, 112));
  CtDioView alias = v; alias.depth = (float *)(void *)out; CK(!CtDioViewSetup(&alias, &st, 128, 112));
  CK(!CtDioViewSetup(&v, &st, NAN, 112));
  CtDioView ovs = v; ovs.over_count = 10; CK(!CtDioViewSetup(&ovs, &st, 128, 112));
  CtDioView ova = v; ova.over = out; CK(!CtDioViewSetup(&ova, &st, 128, 112));
  /* the camera centres (128, 120) on the ground at one pixel a texel */
  CK(CtDioViewSetup(&v, &st, 128, 120));
  float sx, sy, iz; CK(CtDioProject(&v, 128, 120, 0, &sx, &sy, &iz));
  CK(fabsf(sx - W / 2.0f) < 0.01f && fabsf(sy - H / 2.0f) < 0.01f && fabsf(iz * v.f - 1) < 1e-4f);
  float sx2, sy2, iz2; CK(CtDioProject(&v, 129, 120, 0, &sx2, &sy2, &iz2)); CK(fabsf(sx2 - sx - 1) < 1e-3f);
  /* perspective: a farther row is smaller, a higher point is higher on screen */
  float fx, fy, fiz; CK(CtDioProject(&v, 128, 40, 0, &fx, &fy, &fiz)); CK(fiz < iz && fy < sy);
  float hx, hy, hiz; CK(CtDioProject(&v, 128, 120, 16, &hx, &hy, &hiz)); CK(hy < sy && hiz > iz);
  CK(CtDioRender(&v, &room, &scene, &st));
  int drawn = 0; for (int i = 0; i < W * H; i++) drawn += depth[i] > 0;
  CK(drawn > W * H / 4);
  /* the table's front face stands: just above where its foot projects, the
   * pixel is the table (blue), nearer than the floor behind it would be */
  float tbx, tby, tbiz; CK(CtDioProject(&v, 7 * 16, 9 * 16, 4, &tbx, &tby, &tbiz));
  { const uint8_t *p = out + ((size_t)(int)tby * W + (int)tbx) * 3; CK(p[2] > p[0] && p[2] > 100); }
  CK(depth[(size_t)(int)tby * W + (int)tbx] > 0);
  /* determinism: the same inputs draw the same picture */
  CtDioView v2 = v; v2.rgb = out2; v2.depth = depth2; v2.over = over2;
  CK(CtDioRender(&v2, &room, &scene, &st)); CK(!memcmp(out, out2, sizeof out) && !memcmp(depth, depth2, sizeof depth));
  /* the overhang (green, priority texels) floats once: the floor under it
   * shows the grey floor beside it, not a second, darker green copy */
  int ghost = 0, floating = 0, marked = 0;
  for (int i = 0; i < W * H; i++) {
    const uint8_t *p = out + (size_t)i * 3;
    ghost += p[1] > 60 && p[1] < 150 && p[0] < 40 && p[2] < 40;          /* green * 0.58 */
    floating += p[1] > 170 && p[0] < 50 && p[2] < 50;                     /* green, lit */
    marked += over[i];
  }
  CK(ghost == 0 && floating > 0 && marked > 0 && marked <= floating);
  /* a sprite texel standing south of the table shows; one standing behind it
   * (north) is covered where the table is in front */
  uint8_t pink[3] = { 255, 0, 255 };
  float px, py, piz; CK(CtDioProject(&v, 7 * 16, 10 * 16 + 4, 0, &px, &py, &piz));
  CtDioSpriteTexel(&v, 7 * 16, 10 * 16 + 4, 0, 0, -2, pink, 0);
  { int ix = (int)(px), iy = (int)(py - 2 * piz * v.f); const uint8_t *p = out + ((size_t)iy * W + ix) * 3; CK(p[0] == 255 && p[1] == 0); }
  float bx, by, biz; CK(CtDioProject(&v, 7 * 16, 7 * 16 - 2, 0, &bx, &by, &biz));
  /* texels above a foot behind the table: the table's top/face is nearer there */
  int hidden = 0, shown = 0, wrong = 0;
  for (int dy = -1; dy >= -30; dy--) {
    float ax = bx, ay = by + dy * biz * v.f;
    if (ay < 0) break;
    size_t at = (size_t)(int)ay * W + (int)ax;
    float before = depth[at];
    int front = before >= CtDioCardDepth(&v, biz, dy);
    CtDioSpriteTexel(&v, 7 * 16, 7 * 16 - 2, 0, 0, dy, pink, 0);
    int pinkNow = out[at * 3] == 255 && out[at * 3 + 1] == 0 && out[at * 3 + 2] == 255;
    if (front && pinkNow) wrong++;
    else if (front) hidden++;
    else if (pinkNow) shown++;
  }
  CK(shown > 0 && hidden > 0 && wrong == 0);
  /* a sprite standing just north of where the overhang floats: the floating
   * foreground covers its upper texels; the same texels marked as shown in
   * front of the foreground by the original picture are not covered */
  memcpy(out2, out, sizeof out); memcpy(depth2, depth, sizeof depth); memcpy(over2, over, sizeof over);
  int coveredBack = 0, shownFront = 0, overHits = 0;
  float ox, oy, oiz; CK(CtDioProject(&v, 12 * 16 + 8, 11 * 16 + 4, 0, &ox, &oy, &oiz));
  for (int pass = 0; pass < 2; pass++) {
    if (pass) { memcpy(out, out2, sizeof out); memcpy(depth, depth2, sizeof depth); memcpy(over, over2, sizeof over); }
    for (int dy = -1; dy >= -40; dy--) {
      float ay = oy + dy * oiz * v.f; if (ay < 0.5f) break;
      size_t at = (size_t)(int)ceilf(ay - 0.5f) * W + (int)ceilf(ox - 0.5f);   /* the texel's first pixel */
      int wasOver = over[at] && depth[at] >= CtDioCardDepth(&v, oiz, dy);
      CtDioSpriteTexel(&v, 12 * 16 + 8, 11 * 16 + 4, 0, 0, dy, pink, pass);
      int pinkNow = out[at * 3] == 255 && out[at * 3 + 1] == 0 && out[at * 3 + 2] == 255;
      if (!wasOver) continue;
      overHits += !pass;
      if (!pass) coveredBack += !pinkNow; else shownFront += pinkNow;
    }
  }
  CK(overHits > 0 && coveredBack == overHits && shownFront == overHits);
  /* shadows darken only the ground around the foot */
  memcpy(out2, out, sizeof out);
  CtDioShadow(&v, 3 * 16, 11 * 16, 0);
  int darker = 0; for (int i = 0; i < W * H * 3; i++) darker += out[i] < out2[i];
  CK(darker > 0);
  /* the miniature blur leaves the focus band alone and softens far rows */
  memcpy(out2, out, sizeof out);
  CtDioTiltShift(&v, H / 2.0f, tmp, sizeof tmp);
  CK(!memcmp(out + (size_t)(H / 2) * W * 3, out2 + (size_t)(H / 2) * W * 3, W * 3));
  int changed = 0; for (size_t i = 0; i < (size_t)W * 40 * 3; i++) changed += out[i] != out2[i];
  for (size_t i = (size_t)W * 184 * 3; i < sizeof out; i++) changed += out[i] != out2[i];
  CK(changed > 0);
  CtDioTiltShift(&v, H / 2.0f, out, sizeof out);  /* refused: tmp overlaps the picture */
  (void)lit;
  /* something floating just north of the table (yellow, priority texels on a
   * walkable cell): the table's top reads that art, yet the yellow is drawn
   * only once, floating; nothing else (floor, top) shows it */
  fill(6, 6, 220, 220, 0);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(6 * 16 + y) * C * 16 + 6 * 16 + x] = 1;
  CK(CtDioBuildScene(&room, &st, &scene2) && scene2.kind[6 * C + 6] == CT_DIO_OVER && scene2.overs == 2);
  CK(CtDioRender(&v, &room, &scene2, &st));
  int yFloat = 0, yElse = 0;
  for (int i = 0; i < W * H; i++) {
    const uint8_t *p = out + (size_t)i * 3;
    if (p[0] > 90 && p[1] > 90 && p[2] < 40 && abs(p[0] - p[1]) < 12) { if (over[i]) yFloat++; else yElse++; }
  }
  CK(yFloat > 0 && yElse == 0);
  /* the three looks are valid and differ */
  CK(!CtDioStyleValid(&(CtDioStyle){ 0 }));
  CtDioStyle a = CtDioStyleV5(0), b = CtDioStyleV5(1), c = CtDioStyleV5(2);
  CK(CtDioStyleValid(&a) && CtDioStyleValid(&b) && CtDioStyleValid(&c));
  CK(a.pitch != b.pitch && b.pitch != c.pitch && a.light != c.light && b.tilt == 1);
  printf("VOXEL DIORAMA: %d checks, 0 failures (synthetic room)\n", checks);
  return 0;
}
