/* TE-16 V7 (21/12/2026): what stands and what lies, on a synthetic room (no game data). V6 laid every floating
 * thing flat as a slab at one height (and in a forest, where the crowns outnumber the ground, painted them on the
 * ground). V7 stands a short column of floating cells up at its foot, facing the camera -- a crown, a flag, a
 * lamp -- and keeps lying what is a ceiling (a deep run), a wall's or a terrace's lip, the room's edge, or part of
 * a small arch or gate. Every case below has its negative control: the same room with the rule's cause removed.
 * Build: cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Imotor/src \
 *        tests/rainbow/test_voxel_diorama_v7.c -lm */
#include "ct_voxel_diorama.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define W 256
#define H 224
#define C 16
#define R 14
static uint8_t tex[C * 16 * R * 16 * 3], prio[C * 16 * R * 16], shape[C * R];
static CtDioScene scene;
static CtDioSun sun;
static int checks;
#define CK(x) do { assert(x); checks++; } while (0)
static void fill(int cx, int cy, uint8_t r, uint8_t g, uint8_t b) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      uint8_t *p = tex + ((size_t)(cy * 16 + y) * C * 16 + cx * 16 + x) * 3;
      p[0] = (uint8_t)(r + ((x ^ y) & 3)); p[1] = g; p[2] = b;
    }
}
/* a floating cell: its art on the foreground layer, a bright green (a crown) */
static void crown(int cx, int cy) {
  fill(cx, cy, 40, 170, 60);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) prio[(size_t)(cy * 16 + y) * C * 16 + cx * 16 + x] = 1;
}
static void room0(void) {
  memset(prio, 0, sizeof prio);
  for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) { fill(x, y, 120, 120, 120); shape[y * C + x] = 0; }
}
static int build(const CtDioStyle *st) {
  CtDioRoom room = { tex, prio, shape, NULL, C, R, 0, 0, 0, 0 };
  return CtDioBuildScene(&room, st, &scene);
}
#define AT(x, y) ((y) * C + (x))

int main(void) {
  /* (V7's rules: crowns up to 8 cells deep stand; V8's default for the host is 2, tested in section 9) */
  CtDioStyle s0 = CtDioStylePreset(0); s0.standRows = 8;
  CtDioStyle off = s0; off.stand = 0;

  /* 0. V6's three cameras stand things up (the host turns it off, CT_TE_VOXEL_EMPE=0), V5's "Maquete" and
   *    "Miniatura" do not; standing needs the overhangs (it is how they are drawn) */
  for (int k = 0; k < 3; k++) {
    CtDioStyle s = CtDioStylePreset(k); CK(s.stand == 1 && CtDioStyleValid(&s));
    s.stand = 0; CK(CtDioStyleValid(&s));
  }
  { CtDioStyle s = CtDioStylePreset(3); CK(s.stand == 0); s = CtDioStyleV5(1); CK(s.stand == 0); }
  { CtDioStyle s = s0; s.overhang = 0; s.canopy = 0; CK(!CtDioStyleValid(&s)); s.stand = 0; CK(CtDioStyleValid(&s)); }
  { CtDioStyle s = s0; s.stand = 2; CK(!CtDioStyleValid(&s)); }

  /* 1. a crown two cells deep over open ground stands, whole, at its foot; with the pass off it is V6's slab */
  room0(); crown(4, 5); crown(4, 6);
  CK(build(&s0) && scene.kind[AT(4, 5)] == CT_DIO_OVER && scene.kind[AT(4, 6)] == CT_DIO_OVER);
  CK(scene.stands == 2 && scene.stand[AT(4, 5)] && scene.stand[AT(4, 6)]);
  CK(scene.top[AT(4, 5)] == 5 && scene.bot[AT(4, 5)] == 6 && scene.top[AT(4, 6)] == 5 && scene.bot[AT(4, 6)] == 6);
  CK(CtDioStandFoot(&scene, AT(4, 5), &s0) == 7 * 16 + s0.overhang);
  CK(build(&off) && scene.stands == 0 && !scene.stand[AT(4, 5)] && scene.kind[AT(4, 5)] == CT_DIO_OVER);

  /* 1b. the crown's edge: a ground cell north of it holding a little of its art (40 texels) stands with it, one
   *     cell's card at the crown's foot, and so does one beside it; with none of the art, or with the pass off,
   *     it stays ground */
  room0(); crown(4, 5); crown(4, 6);
  for (int y = 10; y < 16; y++) for (int x = 2; x < 9; x++) {
    prio[(size_t)(4 * 16 + y) * C * 16 + 4 * 16 + x] = 1; prio[(size_t)(6 * 16 + y) * C * 16 + 5 * 16 + x] = 1; }
  CK(build(&s0) && scene.kind[AT(4, 4)] == CT_DIO_FLOOR && scene.stand[AT(4, 4)] == 2 && scene.stand[AT(5, 6)] == 2);
  CK(scene.top[AT(4, 4)] == 4 && scene.bot[AT(4, 4)] == 6 && scene.stands == 2 && scene.stand[AT(3, 5)] == 0);
  CK(build(&off) && scene.stand[AT(4, 4)] == 0);
  room0(); crown(4, 5); crown(4, 6);
  CK(build(&s0) && scene.stand[AT(4, 4)] == 0 && scene.stand[AT(5, 6)] == 0);

  /* 2. a deep run (more than 8 cells, 128 texels: deeper than any crown) is a ceiling: it lies.
   *    Control: one cell shorter stands */
  CK(CT_DIO_STAND_ROWS == 8);
  room0(); for (int y = 2; y <= 10; y++) crown(9, y);
  CK(build(&s0) && scene.kind[AT(9, 3)] == CT_DIO_OVER && scene.stands == 0);
  room0(); for (int y = 2; y <= 9; y++) crown(9, y);
  CK(build(&s0) && scene.stands == 8);

  /* 3. hanging from a wall (a box just north of it) or from the room's top edge: the wall's lip, it lies.
   *    Controls: the same crown one row lower, open ground north of it, stands */
  room0(); shape[AT(4, 4)] = 1; crown(4, 5);
  CK(build(&s0) && scene.kind[AT(4, 4)] == CT_DIO_BOX && scene.kind[AT(4, 5)] == CT_DIO_OVER && scene.stands == 0);
  room0(); shape[AT(4, 3)] = 1; crown(4, 5);
  CK(build(&s0) && scene.stands == 1);
  room0(); crown(6, 0);
  CK(build(&s0) && scene.kind[AT(6, 0)] == CT_DIO_OVER && scene.stands == 0);
  room0(); crown(6, 1);
  CK(build(&s0) && scene.stands == 1);

  /* 4. over a terrace's face (a box just south of it): the terrace's lip, it lies. Control: ground south */
  room0(); crown(8, 6); shape[AT(8, 7)] = 1;
  CK(build(&s0) && scene.kind[AT(8, 7)] == CT_DIO_BOX && scene.stands == 0);
  room0(); crown(8, 6);
  CK(build(&s0) && scene.stands == 1);

  /* 5. a small arch (legs two cells deeper than its lintel) lies whole; a small thing with one part that cannot
   *    stand lies whole. Control: the same three columns ending on one row stand, all of them */
  room0(); crown(3, 6); crown(3, 7); crown(3, 8); crown(4, 6); crown(5, 6); crown(5, 7); crown(5, 8);
  CK(build(&s0) && scene.kind[AT(4, 6)] == CT_DIO_OVER && scene.stands == 0);
  room0(); crown(3, 6); crown(4, 6); crown(5, 6);
  CK(build(&s0) && scene.stands == 3);
  room0(); crown(3, 6); crown(4, 6); crown(5, 6); shape[AT(5, 7)] = 1;   /* one column over a terrace's face */
  CK(build(&s0) && scene.stands == 0);

  /* 6. a large thing (a forest's crowns grown into each other, more than CT_DIO_STAND_SMALL cells) is decided a
   *    column at a time: the column hanging from a wall lies, the others still stand */
  room0();
  for (int x = 1; x < 13; x++) for (int y = 6; y <= 8; y++) crown(x, y);   /* 36 cells */
  shape[AT(12, 5)] = 1;
  CK(build(&s0) && scene.kind[AT(12, 6)] == CT_DIO_OVER && !scene.stand[AT(12, 6)]);
  CK(scene.stands == 33 && scene.stand[AT(1, 6)] && scene.stand[AT(11, 8)]);

  /* 7. a room whose crowns outnumber the ground: V6 laid them all on the ground; V7 keeps standing what stands
   *    and lays on the ground only what does not */
  room0();
  for (int x = 0; x < C; x++) for (int y = 1; y < R - 1; y++) if ((x + y) % 4 != 0) crown(x, y);
  shape[AT(15, 0)] = 1;
  for (int y = 1; y < R; y++) shape[AT(15, y)] = 0;
  CK(build(&off) && scene.overs == 0);
  CK(build(&s0) && scene.stands > 0 && scene.overs == scene.stands);

  /* 8. the room's own cells (CtDioRoom ix0..iy1): what lies in the ring of continued world round an outdoor room
   *    keeps lying; the same crown inside the room stands */
  room0(); crown(1, 5); crown(1, 6); crown(8, 5); crown(8, 6);
  { CtDioRoom room = { tex, prio, shape, NULL, C, R, 3, 3, C - 3, R - 3 };
    CK(CtDioBuildScene(&room, &s0, &scene) && !scene.stand[AT(1, 5)] && scene.stand[AT(8, 5)] && scene.stands == 2); }

  /* 9. the picture: a standing crown is drawn (not the slab), the same twice, and the shadow it casts lies north
   *    of its foot (the sun in the south-east); with the pass off the picture is V6's */
  room0(); crown(7, 6); crown(7, 7);
  { static uint8_t o[2][W * H * 3]; static float d[W * H]; static uint8_t ov[2][W * H];
    int cnt[2];
    for (int k = 0; k < 2; k++) {
      const CtDioStyle *st = k ? &s0 : &off;
      CtDioRoom room = { tex, prio, shape, NULL, C, R, 0, 0, 0, 0 };
      CtDioView v = { o[k], d, sizeof o[k], W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, ov[k], sizeof ov[k], 1, NULL, 0, 0, NULL };
      CK(CtDioBuildScene(&room, st, &scene) && scene.stands == (k ? 2 : 0));
      CK(CtDioSunBegin(&sun, &scene, C, R, st)); CtDioSunSweep(&sun); v.sun = &sun;
      CK(CtDioViewSetup(&v, st, 128, 150) && CtDioRender(&v, &room, &scene, st));
      cnt[k] = 0; for (int i = 0; i < W * H; i++) cnt[k] += ov[k][i];
      if (k) {
        static uint8_t o2[W * H * 3];
        CtDioView v2 = v; v2.rgb = o2;
        CK(CtDioViewSetup(&v2, st, 128, 150) && CtDioRender(&v2, &room, &scene, st));
        CK(!memcmp(o2, o[1], sizeof o2));
        /* the standing crown casts a long shade north-west of it (the sun in the south-east); the ground east of
         * it and south-west of the shade is lit */
        CK(CtDioSunShade(&sun, 96, 120, 0) < 0.9f && CtDioSunShade(&sun, 88, 112, 0) < 0.9f);
        CK(CtDioSunShade(&sun, 136, 120, 0) == 1.0f && CtDioSunShade(&sun, 80, 144, 0) == 1.0f);
      }
    }
    CK(cnt[0] > 0 && cnt[1] > 0 && memcmp(o[0], o[1], sizeof o[0]));
  }

  /* 9. V8: the default looks. Only columns 1-2 cells deep stand (a flag, a lamp; a crown lies), the haze is a dark of the
   *    room's colour; 0 rows means 8, and out-of-range values are refused. Controls: the V7 value stands the 3-deep one */
  { CtDioStyle d = CtDioStylePreset(0); CK(d.standRows == 2 && d.mood == 1 && CtDioStyleValid(&d));
    for (int k = 1; k < 3; k++) { CtDioStyle q = CtDioStylePreset(k); CK(q.standRows == 2 && q.mood == 1 && CtDioStyleValid(&q)); }
    CtDioStyle b = d; b.standRows = 17; CK(!CtDioStyleValid(&b)); b = d; b.standRows = -1; CK(!CtDioStyleValid(&b));
    b = d; b.mood = 2; CK(!CtDioStyleValid(&b));
    CtDioStyle v5 = CtDioStyleV5(0); CK(v5.standRows == 0 && v5.mood == 0 && CtDioStyleValid(&v5));
    room0(); crown(4, 5); crown(4, 6); crown(4, 7);        /* three cells deep */
    CK(build(&d) && scene.stands == 0 && scene.kind[AT(4, 5)] == CT_DIO_OVER);
    CtDioStyle z = d; z.standRows = 0; CK(build(&z) && scene.stands == 3);   /* 0 = the default of 8 */
    CK(build(&s0) && scene.stands == 3);
    room0(); crown(4, 5); crown(4, 6);                      /* two cells deep: stands */
    CK(build(&d) && scene.stands == 2);
    room0(); crown(4, 5);
    CK(build(&d) && scene.stands == 1);
  }
  /* the sky of a dark mood: the scene's own fog at the bottom, a darker one at the top, nothing blue */
  { static uint8_t o[W * 2 * H * 2 * 3]; static float d[W * 2 * H * 2];
    CtDioView v = { o, d, sizeof o, W * 2 * H * 2, W * 2, H * 2, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, NULL, 0, 2, NULL, 0, 0, NULL };
    CtDioScene sc; memset(&sc, 0, sizeof sc); sc.mood = 1; sc.fog[0] = 40; sc.fog[1] = 50; sc.fog[2] = 60;
    CtDioSky(&v, &sc);
    CK(!memcmp(o + ((size_t)(H * 2 - 1) * W * 2) * 3, sc.fog, 3) && o[2] < 60 && o[0] < 40);
  }

  printf("VOXEL DIORAMA V7: %d checks, 0 failures (synthetic room)\n", checks);
  return 0;
}
