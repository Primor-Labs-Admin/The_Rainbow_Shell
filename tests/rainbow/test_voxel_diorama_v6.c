/* TE-16 V6 (13/12/2026): the diorama made usable, on a synthetic room (no
 * game data): a box's side wears its front folded round the corner (V5 smeared
 * one texel column along it: the stripes that changed shape as one walked),
 * the world going on round an outdoor room with its haze and sky, the sun in
 * the south-east, the rim of what floats, a hidden character's silhouette, a
 * scene that does not follow the sprites, and bands = one pass.
 * Build: cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Imotor/src \
 *        tests/rainbow/test_voxel_diorama_v6.c -lm */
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
static CtDioScene scene;
static uint8_t xrgb[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16 * 3], xprio[CT_DIO_CELLS * 16 * CT_DIO_CELLS * 16], xshape[CT_DIO_CELLS * CT_DIO_CELLS];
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
static uint8_t figMask[W * H * 9], sharpBuf[W * H * 9 * 3];   /* the miniature blur's figure mask and copy (scale <= 3) */
static CtDioWork work(int scale) {
  CtDioWork wk; memset(&wk, 0, sizeof wk);
  wk.scale = scale; wk.rgb = big; wk.depth = depth; wk.over = over; wk.tmp = tmp; wk.pixels = sizeof over;
  wk.small = small; wk.scene = &scene; wk.sun = &sun; wk.keep = keep; wk.figRgb = figRgb; wk.figA = figA;
  wk.figN = sizeof figA; wk.arenaOver = arenaOver;
  wk.xrgb = xrgb; wk.xprio = xprio; wk.xshape = xshape; wk.xTexels = sizeof xprio;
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
static void room0(int indoor) {
  /* grey floor; indoors a dark backdrop row 0; a blue table (rows 7-8, cols 6-7) whose art changes from column
   * to column only (so a side that smears one column is one colour along its depth) */
  memset(prio, 0, sizeof prio); memset(keepc, 0, sizeof keepc);
  for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) { fill(x, y, 120, 120, 120); shape[y * C + x] = 0; }
  if (indoor) for (int x = 0; x < C; x++) { fill(x, 0, 24, 8, 8); shape[x] = 1; }
  for (int x = 6; x <= 7; x++)
    for (int y = 7; y <= 8; y++) {
      shape[y * C + x] = 1;
      for (int yy = 0; yy < 16; yy++)
        for (int xx = 0; xx < 16; xx++) {
          uint8_t *p = tex + ((size_t)(y * 16 + yy) * C * 16 + x * 16 + xx) * 3;
          p[0] = (uint8_t)(20 + 14 * xx); p[1] = 40; p[2] = 220;
        }
    }
}
/* distinct colours along a box's east side (the camera east of it), at half its height, front to back */
static int sideColours(const CtDioStyle *st) {
  static uint8_t o[W * H * 3]; static float d[W * H];
  CtDioRoom room = { tex, prio, shape, NULL, C, R };
  CtDioView v = { o, d, sizeof o, W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, NULL, 0, 1, NULL, 0, 0, NULL };
  CK(CtDioBuildScene(&room, st, &scene) && scene.kind[8 * C + 7] == CT_DIO_BOX);
  CK(CtDioViewSetup(&v, st, 230, 120) && CtDioRender(&v, &room, &scene, st));
  float h = scene.h[8 * C + 7];
  uint8_t seen[32][3]; int n = 0, pts = 0;
  for (float y = 7 * 16 + 1.5f; y < 9 * 16 - 1; y += 1.0f) {
    float sx, sy, iz;
    if (!CtDioProject(&v, 128.0f, y, h * 0.5f, &sx, &sy, &iz)) continue;
    int px = (int)sx, py = (int)sy;
    if (px < 0 || px >= W || py < 0 || py >= H || fabsf(d[(size_t)py * W + px] - iz) > iz * 0.02f) continue;  /* (the side itself) */
    const uint8_t *p = o + ((size_t)py * W + px) * 3; pts++;
    if (p[2] < 100) continue;                  /* (only the table's own blue art) */
    int k = 0; for (; k < n; k++) if (!memcmp(seen[k], p, 3)) break;
    if (k == n && n < 32) { memcpy(seen[n], p, 3); n++; }
  }
  CK(pts > 8);
  return n;
}
int main(void) {
  /* 0. the looks: three camera heights, V5's "Maquete" kept as 3 */
  CtDioStyle s0 = CtDioStylePreset(0), s1 = CtDioStylePreset(1), s2 = CtDioStylePreset(2), s3 = CtDioStylePreset(3);
  CtDioStyle v5 = CtDioStyleV5(0);
  CK(CtDioStyleValid(&s0) && CtDioStyleValid(&s1) && CtDioStyleValid(&s2) && CtDioStyleValid(&s3));
  CK(CtDioStyleV6(&s0) && CtDioStyleV6(&s1) && CtDioStyleV6(&s2) && !CtDioStyleV6(&s3) && !memcmp(&s3, &v5, sizeof v5));
  CK(s0.pitch == 45 && s1.pitch == 55 && s2.pitch == 35 && s0.plinth == 0 && s0.voxel == 0 && s0.sunSE == 1);
  CtDioStyle bad = s0; bad.ring = CT_DIO_RING_MAX + 1; CK(!CtDioStyleValid(&bad));
  bad = s0; bad.canopy = bad.overhang; CK(!CtDioStyleValid(&bad));

  /* 1. a side wears the front folded round the corner: many colours along it; V5's one smeared column is one
   *    colour along it (negative control) */
  room0(1);
  int c6 = sideColours(&s0), c5 = sideColours(&v5);
  CK(c5 == 1 && c6 >= 4);

  /* 2. the scene does not follow the sprites: a person in the table's cell leaves it a table (V5: flat) */
  keepc[8 * C + 7] = 1;
  { CtDioRoom room = { tex, prio, shape, keepc, C, R };
    CK(CtDioBuildScene(&room, &v5, &scene) && scene.kind[8 * C + 7] == CT_DIO_FLOOR); }
  frame(0, 1); M.sprX[0] = 7 * 16 + 8; M.sprY[0] = 8 * 16 + 12;
  CtDioWork wk = work(2); const char *why = NULL; CtDioFrameIn in = input(0);
  CK(CtDioFramePrep(&in, &s0, &wk, &why) && wk.scene->kind[8 * C + 7] == CT_DIO_BOX);
  CK(CtDioFramePrep(&in, &v5, &wk, &why) && wk.scene->kind[8 * C + 7] == CT_DIO_FLOOR);
  memset(keepc, 0, sizeof keepc);

  /* 3. outdoors the world goes on round the room (a ring of its last cells), indoors and in a fight it does not */
  room0(0); frame(0, 1); in = input(0);
  CK(CtDioFramePrep(&in, &s0, &wk, &why) && wk.scene->ring == s0.ring && wk.fr.room.cols == C + 2 * s0.ring &&
     wk.fr.room.rows == R + 2 * s0.ring && wk.fr.in.ox == -16 * s0.ring);
  { int g = s0.ring * 16, rw2 = (C + 2 * s0.ring) * 16;   /* the ring repeats the room: the table again 4 cells east */
    CK(!memcmp(xrgb + ((size_t)(g + 3) * rw2 + g - 1) * 3, tex + ((size_t)3 * C * 16 + 63) * 3, 3));
    CK(wk.scene->kind[(8 + s0.ring) * (C + 2 * s0.ring) + 7 + s0.ring] == CT_DIO_BOX); }
  CtDioStyle noring = s0; noring.ring = 0;
  CK(CtDioFramePrep(&in, &noring, &wk, &why) && wk.scene->ring == 0 && wk.fr.room.cols == C);
  room0(1); frame(0, 1); in = input(0);
  CK(CtDioFramePrep(&in, &s0, &wk, &why) && wk.scene->ring == 0 && wk.fr.room.cols == C);
  room0(0); frame(1, 1); in = input(1);
  CK(CtDioFramePrep(&in, &s0, &wk, &why) && wk.scene->ring == 0);
  /* and its far ground fades into the haze: the picture is nearer the haze's colour with it than without it */
  room0(0); frame(0, 1); in = input(0);
  { CtDioStyle lo = s2; lo.pitch = 25; lo.fov = 60; uint8_t fog[3];   /* (a low wide look: the far ring in view) */ CtDioHazeColour(fog);
    long dist[2];
    for (int k = 0; k < 2; k++) {
      lo.haze = !k;
      CK(CtDioDrawFrame(&in, &lo, &wk, &why) != NULL);
      memcpy(fog, wk.scene->fog, 3);   /* (V8: the scene's own haze colour, a dark of the room's with the default mood) */
      dist[k] = 0;
      for (size_t i = 0; i < (size_t)wk.outW * wk.outH; i++)
        for (int c = 0; c < 3; c++) dist[k] += abs(big[i * 3 + c] - fog[c]);
    }
    CK(dist[0] < dist[1]); }

  /* 4. the sky: a few flat bands, blue at the top and the haze at the bottom */
  { static uint8_t o[W * 2 * H * 2 * 3]; static float d[W * 2 * H * 2];
    CtDioView v = { o, d, sizeof o, W * 2 * H * 2, W * 2, H * 2, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, NULL, 0, 2, NULL, 0, 0, NULL };
    CtDioSky(&v, NULL);
    uint8_t fog[3]; CtDioHazeColour(fog);
    CK(o[2] > o[0] + 60 && !memcmp(o + ((size_t)(H * 2 - 1) * W * 2) * 3, fog, 3));
    uint8_t seen[16][3]; int n = 0;
    for (size_t i = 0; i < (size_t)W * 2 * H * 2; i++) {
      int k = 0; for (; k < n; k++) if (!memcmp(seen[k], o + i * 3, 3)) break;
      if (k == n) { CK(n < 16); memcpy(seen[n], o + i * 3, 3); n++; }
    }
    CK(n >= 3 && n <= 6);
    /* the dither is at the picture's pixels: each 2 x 2 block (scale 2) is one colour */
    int same = 1; for (int y = 0; y < H * 2; y += 2) for (int x = 0; x < W * 2; x += 2)
      same &= !memcmp(o + ((size_t)y * W * 2 + x) * 3, o + ((size_t)(y + 1) * W * 2 + x + 1) * 3, 3);
    CK(same); }

  /* 5. the sun in the south-east: the table's shadow falls north-west of it; V5's south-west sun leaves that
   *    ground lit and shades the north-east instead (negative control) */
  room0(1);
  { CtDioRoom room = { tex, prio, shape, NULL, C, R };
    CK(CtDioBuildScene(&room, &s0, &scene) && CtDioSunBegin(&sun, &scene, C, R, &s0)); CtDioSunSweep(&sun);
    CK(CtDioSunShade(&sun, 6 * 16 - 3, 7 * 16 - 3, 0) < 0.9f && CtDioSunShade(&sun, 8 * 16 + 3, 7 * 16 - 3, 0) == 1.0f);
    CK(CtDioBuildScene(&room, &v5, &scene) && CtDioSunBegin(&sun, &scene, C, R, &v5)); CtDioSunSweep(&sun);
    CK(CtDioSunShade(&sun, 6 * 16 - 3, 7 * 16 - 3, 0) == 1.0f && CtDioSunShade(&sun, 8 * 16 + 3, 7 * 16 - 3, 0) < 0.9f); }

  /* 6. what floats has a rim: more of it drawn with the rim than without (V7 stands a lone floating cell up,
   *    so this V6 check runs with the standing pass off; the V7 test covers what stands) */
  room0(1);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(11 * 16 + y) * C * 16 + 3 * 16 + x] = 1;
  { static uint8_t o[W * H * 3]; static float d[W * H]; static uint8_t ov[W * H];
    CtDioRoom room = { tex, prio, shape, NULL, C, R };
    int cnt[2];
    for (int k = 0; k < 2; k++) {
      CtDioStyle st = s0; st.stand = 0; if (!k) st.canopy = 0;
      CtDioView v = { o, d, sizeof o, W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, ov, sizeof ov, 1, NULL, 0, 0, NULL };
      CK(CtDioBuildScene(&room, &st, &scene) && scene.kind[11 * C + 3] == CT_DIO_OVER);
      CK(CtDioViewSetup(&v, &st, 128, 150) && CtDioRender(&v, &room, &scene, &st));
      cnt[k] = 0; for (int i = 0; i < W * H; i++) cnt[k] += ov[i];
    }
    CK(cnt[0] > 0 && cnt[1] > cnt[0]); }
  memset(prio, 0, sizeof prio);

  /* 7. a person hidden behind the table still shows as a silhouette; with no silhouette, or standing in the
   *    open, the picture is the same with or without it (negative controls) */
  room0(1);
  for (int pass = 0; pass < 2; pass++) {
    frame(0, 1);
    if (!pass) { M.sprX[0] = 7 * 16; M.sprY[0] = 7 * 16 - 2; }    /* just north of the table, hidden by it */
    in = input(0);
    CtDioStyle g = s0, ng = s0; ng.ghost = 0;
    CK(CtDioDrawFrame(&in, &g, &wk, &why) != NULL);
    size_t n = (size_t)wk.outW * wk.outH * 3; memcpy(big2, big, n);
    CK(CtDioDrawFrame(&in, &ng, &wk, &why) != NULL);
    size_t diff = 0; for (size_t i = 0; i < n; i++) diff += big[i] != big2[i];
    if (!pass) CK(diff > 0); else CK(diff == 0);
  }

  /* 8. bands: every split, on every scale, draws the very picture one pass draws (ring, haze and all) */
  room0(0); frame(0, 1); in = input(0);
  for (int scale = 1; scale <= 3; scale++) {
    wk = work(scale);
    CK(CtDioDrawFrame(&in, &s0, &wk, &why) != NULL && wk.scene->ring > 0);
    size_t n = (size_t)wk.outW * wk.outH * 3;
    memcpy(big2, big, n);
    for (int b = 2; b <= 7; b += 5) {
      memset(big, 0x5a, n);
      CK(CtDioFramePrep(&in, &s0, &wk, &why));
      for (int j = b - 1; j >= 0; j--) CK(CtDioFrameBand(&wk, wk.outH * j / b, wk.outH * (j + 1) / b));
      CK(CtDioFrameFinish(&wk) == big && !memcmp(big, big2, n));
    }
  }
  /* R04: cached vs fresh RGB, depth, and ring at all three scales.
   * Changes are made at the SAME memory addresses to catch stale geometry. */
  static CtDioSceneCache cache;
  static float depthRef[W*S3*H*S3];
  static uint8_t smallRef[W*H*3];
  room0(0); frame(0,1); in=input(0);
  for(int scale=1;scale<=3;scale++){
    wk=work(scale); cache.valid=0;
    wk.sceneCache=&cache;
    unsigned h0=cache.hits,m0=cache.misses;
    for(int phase=0;phase<8;phase++){
      CtDioStyle st=s0;
      if(phase==1) tex[0]^=127;           /* animated or palette changed */
      if(phase==2) prio[0]^=1;
      if(phase==3) shape[0]^=1;
      if(phase==4) in.battle=1;
      if(phase==5) { in.battle=0; st.ring=0; }
      if(phase==6) st.cap=48;
      if(phase==7) { in.camX+=8; M.sprX[0]+=4; }
      unsigned misses=cache.misses;
      CK(CtDioDrawFrame(&in,&st,&wk,&why)!=NULL);
      CK(cache.misses==misses+1 || phase==7);
      size_t n=(size_t)wk.outW*wk.outH;
      memcpy(big2,big,n*3);memcpy(depthRef,depth,n*sizeof(float));memcpy(smallRef,small,sizeof small);
      unsigned hits=cache.hits;
      CK(CtDioDrawFrame(&in,&st,&wk,&why)!=NULL && cache.hits==hits+1);
      CK(!memcmp(big,big2,n*3) && !memcmp(depth,depthRef,n*sizeof(float)) && !memcmp(small,smallRef,sizeof small));
      /* Uncached reference uses the same inputs and the same ring buffers. */
      wk.sceneCache=NULL;
      CK(CtDioDrawFrame(&in,&st,&wk,&why)!=NULL);
      CK(!memcmp(big,big2,n*3) && !memcmp(depth,depthRef,n*sizeof(float)) && !memcmp(small,smallRef,sizeof small));
      wk.sceneCache=&cache;
    }
    CK(cache.hits>=h0+8 && cache.misses>=m0+7);
  }
  /* A malformed shape must invalidate, even at a previously cached address. */
  shape[0]=255; CK(!CtDioFramePrep(&in,&s0,&wk,&why) && !cache.valid);
  shape[0]=0;
  CK(CtDioFramePrep(&in,&s0,&wk,&why) && cache.valid);
  /* without the ring buffers there is no ring, and still a picture */
  wk = work(2); wk.xrgb = NULL;
  CK(CtDioDrawFrame(&in, &s0, &wk, &why) != NULL && wk.scene->ring == 0);
  /* the miniature blur (tilt) spares the figures: with the mask the person's pixels are the sharp render's, without it
   * (the control) the blur reaches them; the world outside them is blurred the same either way */
  {
    CtDioStyle tl = s0; tl.tilt = 1; CtDioFrameIn pin = input(0); pin.leadY = 10;   /* the focus far from the person */
    CtDioWork wa = work(2), wb = work(2); wb.fig = figMask; wb.sharp = sharpBuf;
    static uint8_t ra[W * 2 * H * 2 * 3], rb[W * 2 * H * 2 * 3], rs[W * 2 * H * 2 * 3];
    CK(CtDioDrawFrame(&pin, &tl, &wa, &why) != NULL); memcpy(ra, wa.rgb, sizeof ra);
    CK(CtDioDrawFrame(&pin, &tl, &wb, &why) != NULL); memcpy(rb, wb.rgb, sizeof rb);
    CtDioStyle sh = s0; sh.tilt = 0; wa = work(2);
    CK(CtDioDrawFrame(&pin, &sh, &wa, &why) != NULL); memcpy(rs, wa.rgb, sizeof rs);
    size_t masked = 0, fixed = 0, blurredDiff = 0;
    for (size_t i = 0; i < (size_t)W * 2 * H * 2; i++) {
      if (figMask[i]) { masked++; if (!memcmp(rb + i * 3, rs + i * 3, 3)) fixed++; }
      else if (memcmp(ra + i * 3, rb + i * 3, 3)) blurredDiff++;
    }
    CK(masked > 0);                       /* the person is in the mask (count > 0) */
    CK(fixed == masked);                  /* ... and every masked pixel is the sharp picture's */
    CK(blurredDiff == 0);                 /* nothing outside the mask changed */
    CK(memcmp(ra, rb, sizeof ra) != 0);   /* control: without the mask the blur did reach the figure */
  }
  printf("VOXEL DIORAMA V6: %d checks, 0 failures (synthetic room)\n", checks);
  return 0;
}
