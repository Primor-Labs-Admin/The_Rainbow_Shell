#ifndef CT_VOXEL_DIORAMA_H
#define CT_VOXEL_DIORAMA_H
/* TE-16 V4 -- the diorama drawn in real 3D (CPU, original code).
 *
 * The field's 2D picture is read as the projection the SNES art already is:
 * a 3/4 view where a texel at screen (x, y) with elevation z stands at the
 * ground point (x, y + z). Collision runs that block the way are stood up as
 * boxes whose front face shows the run's lower texels and whose top shows the
 * rest; priority-1 foreground over walkable cells floats as an overhang; the
 * floor stays at z = 0. A perspective camera tilted down at the same point
 * the original camera centres then draws that scene with a depth buffer, and
 * the frame's own sprites stand up as camera-facing cards at their feet.
 *
 * Nothing here touches game state: inputs are read-only copies of what the
 * compositor already drew; outputs are a presentation buffer and its depth.
 * Heights are presentation parameters, never collision or physics. */
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "motion.h"

/* R05 (1.0.9): (int)floorf(f), without the library's general path. Exact for every input: inside the range an
 * int holds, truncation toward zero is one too high only for a negative fraction ((float)i is exact there: below
 * 2^24 every integer is a float, above it f is already whole); outside it (and for a NaN) the same expression as
 * before is evaluated. */
static inline int CtDioFloorI(float f) {
  if (f > -1.0e9f && f < 1.0e9f) { int i = (int)f; return i - ((float)i > f); }
  return (int)floorf(f);
}

#define CT_DIO_ROOM 64           /* a room's cells per side, at most (a map is <= 64 x 64 tiles) */
#define CT_DIO_RING_MAX 8        /* V6: cells of the world continued round an outdoor room, at most */
#define CT_DIO_CELLS (CT_DIO_ROOM + 2 * CT_DIO_RING_MAX)   /* cells per side of what is drawn, ring included */
#define CT_DIO_W 544             /* widest picture */
#define CT_DIO_H 224
#define CT_DIO_SCALE_MAX 3       /* V5: the diorama is drawn at up to 3x the picture (CtDioView.scale) */

typedef struct {
  float pitch;     /* camera elevation in degrees (40..75): 90 would be straight down */
  float fov;       /* vertical field of view in degrees (16..50) */
  int cap;         /* tallest box, texels (16..64) */
  int overhang;    /* height of the floating foreground, texels (0 = off, else 16..48) */
  int light;       /* 0 neutral, 1 warm, 2 cool */
  int tilt;        /* 1 = miniature (tilt-shift) blur away from the focus band */
  int shadow;      /* 1 = soft shadow under each sprite */
  /* V5 (identity of its own, not the HD-2D look): */
  int sun;         /* 1 = a low sun from the south-west: boxes and figures cast real shadows (CtDioSun) */
  int plinth;      /* 1 = the room stands on a model's base, cut at the room's edges, over a studio backdrop */
  int voxel;       /* figure thickness in texels (0 = flat cards as in V4, else 1..6: each sprite texel a block) */
  /* V6 (13/12/2026, the look of a voxel diorama: a camera close and wide, the world going on past the room) */
  int ring;        /* outdoors: cells of the world continued round the room (its last cells repeated), fading into the haze */
  int haze;        /* 1 = what is far fades into the sky's haze (outdoors) or the backdrop (indoors) */
  int canopy;      /* what floats (tree tops, roofs one walks under) is a slab this thick, texels (0 = V5's sheet) */
  int sky;         /* 1 = a sky of flat bands, dithered at the picture's own pixels (V5: a smooth studio gradient) */
  int sunSE;       /* 1 = the sun in the south-east, shadows fall north-west (0 = V5's south-west) */
  int follow;      /* 1 = the camera keeps the lead inside the part of the picture the perspective does not cut */
  int ghost;       /* 1 = a character behind something shows through it as a faint silhouette */
  /* V7 (21/12/2026, "em pé ou deitado"): what floats and belongs to a thing -- a tree's crown, a flag, the top of a
   * lamp, a tent's dome -- stands up from its foot as the thing it is drawn as, instead of lying as a flat sheet; a
   * floating area deeper than CT_DIO_STAND_ROWS cells (a ceiling one walks under) keeps lying */
  int stand;
  /* V8 (22/12/2026, "deixar bonito"): standRows = the deepest column that stands (0 = CT_DIO_STAND_ROWS); mood 1 = what
   * fades away fades into a dark of the room's own colour (a dim studio) instead of a pale sky */
  int standRows;
  int mood;
} CtDioStyle;
/* V7: a column of floating cells this many cells deep, at most, stands up (a tree's crown is 2 to 8) */
#define CT_DIO_STAND_ROWS 8
/* V7: a floating thing of at most this many cells is one thing (it stands whole or lies whole) */
#define CT_DIO_STAND_SMALL 32
/* V7: how deep a standing thing is where its side shows, texels */
#define CT_DIO_STAND_DEPTH 10

/* The looks. V6 (the default since 13/12/2026): a camera nearer and wider
 * than V5's (a 36-degree lens), so the near ground is big and the far
 * ground small, the way a voxel diorama looks -- at three heights: 0 "Diorama" (45 degrees), 1 "Diorama alto" (55), 2
 * "Diorama baixo" (35, more of the world ahead). Characters are flat cards
 * facing the camera; the sun is in the south-east. 3 is V5's "Maquete" (the
 * room on a cut base, the camera far and narrow), kept for comparison. */
/* V5's three looks, kept as they were (0 "Maquete", 1 "Miniatura", 2 "Vista do alto") */
static inline CtDioStyle CtDioStyleV5(int k) {
  CtDioStyle s;
  memset(&s, 0, sizeof s);
  switch (k) {
    case 1:  s.pitch = 48; s.fov = 32; s.cap = 40; s.overhang = 32; s.light = 1; s.tilt = 1; s.shadow = 1; break;
    case 2:  s.pitch = 64; s.fov = 26; s.cap = 24; s.overhang = 24; s.light = 2; s.tilt = 0; s.shadow = 1; break;
    default: s.pitch = 55; s.fov = 28; s.cap = 32; s.overhang = 32; s.light = 0; s.tilt = 0; s.shadow = 1; break;
  }
  s.sun = 1; s.plinth = 1; s.voxel = 2;
  return s;
}
static inline CtDioStyle CtDioStylePreset(int k) {
  CtDioStyle s;
  memset(&s, 0, sizeof s);
  if (k == 3) return CtDioStyleV5(0);
  s.pitch = k == 1 ? 55 : k == 2 ? 35 : 45;
  s.fov = 36;                     /* nearer and wider than V5's 28 (a voxel diorama's 53 makes CT's dense rooms
                                     swell at the picture's bottom corners) */
  s.cap = 32; s.overhang = 32; s.light = 0; s.tilt = 0; s.shadow = 1;
  s.sun = 1; s.plinth = 0; s.voxel = 0;
  s.ring = 6; s.haze = 1; s.canopy = 6; s.sky = 1; s.sunSE = 1; s.follow = 0; s.ghost = 1;
  s.stand = 1;   /* V7: on (the producer's choice, 21/12/2026); the host turns it off with CT_TE_VOXEL_EMPE=0 */
  s.standRows = 2; s.mood = 1;   /* V8: only what is 1-2 cells deep stands (flags, lamps; crowns lie); a dim haze, no pale sky (CT_TE_VOXEL_EMPE_ROWS=8 / CT_TE_VOXEL_MOOD=0 give V7's) */
  return s;
}
/* V6's look (any of its parts on): V5's model rules stay for the V5 style */
static inline int CtDioStyleV6(const CtDioStyle *s) { return s && (s->follow || s->sky || s->ring || s->canopy); }
static inline int CtDioStyleValid(const CtDioStyle *s) {
  return s && isfinite(s->pitch) && s->pitch >= 25 && s->pitch <= 75 && isfinite(s->fov) && s->fov >= 16 &&
         s->fov <= 60 && s->cap >= 16 && s->cap <= 64 && (s->overhang == 0 || (s->overhang >= 16 && s->overhang <= 48)) &&
         s->light >= 0 && s->light <= 2 && (s->tilt == 0 || s->tilt == 1) && (s->shadow == 0 || s->shadow == 1) &&
         (s->sun == 0 || s->sun == 1) && (s->plinth == 0 || s->plinth == 1) && s->voxel >= 0 && s->voxel <= 6 &&
         s->ring >= 0 && s->ring <= CT_DIO_RING_MAX && (s->haze == 0 || s->haze == 1) && s->canopy >= 0 &&
         s->canopy <= 16 && (s->canopy == 0 || s->canopy < s->overhang) && (s->sky == 0 || s->sky == 1) &&
         (s->sunSE == 0 || s->sunSE == 1) && (s->follow == 0 || s->follow == 1) && (s->ghost == 0 || s->ghost == 1) &&
         (s->stand == 0 || (s->stand == 1 && s->overhang)) && s->standRows >= 0 && s->standRows <= 16 &&
         (s->mood == 0 || s->mood == 1);
}

struct CtDioSun;                 /* V5: the sun's shadow line over the room (below) */
struct CtDioShadeLut;            /* R05: shaded texel values already worked out (below) */

/* One room, already cut to the scroll mask: rgb/prio are (cols*16) x (rows*16). */
typedef struct {
  const uint8_t *rgb;       /* RGB24 */
  const uint8_t *prio;      /* 1 byte a texel: nonzero = a priority-1 foreground texel */
  const uint8_t *shape;     /* collision shape a cell (1 = full solid) */
  const uint8_t *keep;      /* optional: nonzero = keep this cell flat (an object stands in it) */
  int cols, rows;
  /* V7, optional (ix1 = 0: all of it): the room's own cells [ix0, ix1) x [iy0, iy1) inside a ring of continued
   * world; nothing in the ring stands (its pieces of things cut at the room's edge would float alone) */
  int ix0, iy0, ix1, iy1;
} CtDioRoom;

/* The scene the room is read as, a cell each. */
enum { CT_DIO_FLOOR = 0, CT_DIO_BOX = 1, CT_DIO_VOID = 2, CT_DIO_OVER = 3 };
typedef struct {
  uint8_t kind[CT_DIO_CELLS * CT_DIO_CELLS];
  uint8_t h[CT_DIO_CELLS * CT_DIO_CELLS];         /* a box's height (texels) */
  uint8_t top[CT_DIO_CELLS * CT_DIO_CELLS];       /* the first row of the box's run (cells) */
  uint8_t bot[CT_DIO_CELLS * CT_DIO_CELLS];       /* the last row of the box's run (cells) */
  uint8_t wall[CT_DIO_CELLS * CT_DIO_CELLS];      /* V5: 1 = the room's back wall (a run against the backdrop) */
  /* V7: 1 = this floating cell stands up (CtDioStyle.stand); top / bot then hold its column's run of floating
   * cells, whose foot is CtDioStandFoot */
  uint8_t stand[CT_DIO_CELLS * CT_DIO_CELLS];
  int boxes, voids, overs, floors, stands;
  uint8_t back[3];                                 /* the backdrop's colour (black when the room shows none) */
  /* V6, set by the frame (CtDioFramePrep): the room inside the ring of continued world (texels), the ring's span
   * and fog, the haze; ring = 0: no ring (indoors, a fight, or the style has none) */
  int ring, fx0, fy0, fx1, fy1;
  uint8_t fog[3];
  int mood;       /* V8: the haze and the sky are a dim dark of the room's own colour (CtDioStyle.mood) */
} CtDioScene;

typedef struct {
  uint8_t *rgb; float *depth;     /* w * h * 3 bytes; w * h floats (1 / distance, 0 = nothing) */
  size_t rgb_bytes, depth_count;
  int w, h;
  /* camera, set by CtDioViewSetup */
  float px, py, pz;               /* position */
  float sp, cp;                   /* sin / cos of the pitch */
  float f;                        /* focal length, px */
  float tint[3];
  /* optional (NULL = none), w * h bytes: 1 where the nearest thing drawn is
   * the floating foreground (an overhang), which a sprite the original showed
   * in front of that foreground may still cover */
  uint8_t *over; size_t over_count;
  /* V5, optional (0 / NULL = V4's): pixels a texel at the target (1..CT_DIO_SCALE_MAX), and the sun's shadows */
  int scale;
  const struct CtDioSun *sun;
  /* V5, optional: this view is the band of rows y0.. of a picture fullH rows high (0 = the whole picture) */
  int y0, fullH;
  /* optional (NULL = none), as many bytes as pixels: 1 where a figure was drawn, so the miniature blur can leave it sharp */
  uint8_t *fig;
} CtDioView;
/* Coordinates stay those of the whole picture: a band only clips rows to
 * [y0, y0 + h) and keeps its row y at buffer row y - y0, so the bands of a
 * frame draw exactly the pixels one pass would. */
static inline float CtDioCY(const CtDioView *v) { return (v->fullH ? v->fullH : v->h) * 0.5f; }
static inline int CtDioRowEnd(const CtDioView *v) { return v->y0 + v->h; }
static inline size_t CtDioAt(const CtDioView *v, int x, int y) { return (size_t)(y - v->y0) * v->w + x; }

static inline int CtDioOverlap(const void *a, size_t an, const void *b, size_t bn) {
  uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
  return x <= y ? y - x < an : x - y < bn;
}

/* ---- the scene ---- */
static inline int CtDioRoomValid(const CtDioRoom *r) {
  return r && r->rgb && r->prio && r->shape && r->cols >= 1 && r->cols <= CT_DIO_CELLS && r->rows >= 1 &&
         r->rows <= CT_DIO_CELLS;
}
/* The room's backdrop: a cell almost all of one very dark colour (the black
 * or deep brown the SNES shows outside a room). Blocking backdrop is not a
 * wall: it is left out and the picture's background takes its colour. */
static inline int CtDioCellDark(const CtDioRoom *r, int cx, int cy, uint32_t *col) {
  int rw = r->cols * 16; unsigned dark = 0, same = 0;
  const uint8_t *p0 = r->rgb + ((size_t)(cy * 16) * rw + cx * 16) * 3;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      const uint8_t *p = r->rgb + ((size_t)(cy * 16 + y) * rw + cx * 16 + x) * 3;
      unsigned m = p[0] > p[1] ? p[0] : p[1]; if (p[2] > m) m = p[2];
      dark += m <= 40; same += !memcmp(p, p0, 3);
    }
  if (col) *col = (uint32_t)p0[0] << 16 | (uint32_t)p0[1] << 8 | p0[2];
  /* V5: a backdrop cell may carry a sliver of the wall's edge art (the room's
   * outline): mostly dark is backdrop too */
  return (dark >= 240 && same >= 200) || dark >= 224;
}
/* V7: a cell half of it near black (the frame the game lays round a room, partly over its edge art) */
static inline int CtDioCellDim(const CtDioRoom *r, int cx, int cy) {
  int rw = r->cols * 16; unsigned dark = 0;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      const uint8_t *p = r->rgb + ((size_t)(cy * 16 + y) * rw + cx * 16 + x) * 3;
      unsigned m = p[0] > p[1] ? p[0] : p[1]; if (p[2] > m) m = p[2];
      dark += m <= 40;
    }
  return dark >= 128;
}
static inline int CtDioCellPrio(const CtDioRoom *r, int cx, int cy) {
  int rw = r->cols * 16; unsigned n = 0;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) n += r->prio[(size_t)(cy * 16 + y) * rw + cx * 16 + x] != 0;
  return (int)n;
}
/* A run of n blocking cells in one column. Inside a room (floor behind it:
 * a table, a stall, a terrace's wall) its front face shows the lower half of
 * the run's art, up to the style's height. A run with nothing behind it (the
 * room's backdrop, or the map's edge) begins with the room's back wall: its
 * first cells (up to three) stand up whole but a thin lip, and what follows
 * them (a cupboard, a bed against the wall) is a block of its own. */
static inline int CtDioRunHeight(int n, int cap, int back) {
  int h = back ? 16 * n - 6 : 8 * n;
  if (!back && h > cap) h = cap;
  return h < 8 ? 8 : h;
}
static inline void CtDioRunSet(CtDioScene *s, int C, int x, int y0, int y1, int h) {
  for (int k = y0; k < y1; k++) {
    s->h[k * C + x] = (uint8_t)h; s->top[k * C + x] = (uint8_t)y0; s->bot[k * C + x] = (uint8_t)(y1 - 1);
  }
}
static inline int CtDioBuildScene(const CtDioRoom *r, const CtDioStyle *st, CtDioScene *s) {
  if (!CtDioRoomValid(r) || !CtDioStyleValid(st) || !s) return 0;
  int C = r->cols, R = r->rows;
  memset(s, 0, sizeof *s);
  int walk = 0, over = 0, walk0 = 0, over0 = 0;   /* (walk0 / over0: V6's count, V7 keeps its flat ground) */
  uint32_t backCol = 0; int backN = 0;
  for (int y = 0; y < R; y++)
    for (int x = 0; x < C; x++) {
      int i = y * C + x;
      if (r->shape[i] > 31) return 0;
      int solid = r->shape[i] == 1 && !(r->keep && r->keep[i]);
      uint32_t col = 0;
      if (solid && CtDioCellDark(r, x, y, &col)) {
        s->kind[i] = CT_DIO_VOID;
        if (!backN || col == backCol) { backCol = col; backN++; }
      } else if (solid) s->kind[i] = CT_DIO_BOX;
      else {
        walk++; walk0++;
        if (st->overhang && CtDioCellPrio(r, x, y) >= 96) {
          over0++;
          /* (V5: a dark foreground frame round the room -- the black border the
           *  game lays over a room's edge -- is backdrop, not a roof) */
          if (st->plinth && CtDioCellDark(r, x, y, NULL)) s->kind[i] = CT_DIO_VOID;
          /* (V7: and that dark frame is not a thing floating either: it stays on the ground, out of the count
           *  below, so a forest's many crowns are not taken for a floor drawn on the foreground layer) */
          else if (st->stand && CtDioCellDim(r, x, y)) walk--;
          else { s->kind[i] = CT_DIO_OVER; over++; }
        }
      }
    }
  /* A room whose whole foreground is priority 1 (the layer used as the floor)
   * is not overhangs: keep it on the ground. (V7: a room this rule took for one but whose foreground is not all
   * priority 1 -- a forest, its crowns grown into each other -- keeps on the ground only what does not stand,
   * below; the crowns that stand still do) */
  int flatten = 0;
  if (st->stand ? over * 4 > walk * 3 : over * 5 > walk * 2)
    for (int i = 0; i < C * R; i++) { if (s->kind[i] == CT_DIO_OVER) s->kind[i] = CT_DIO_FLOOR; }
  else if (st->stand && over0 * 5 > walk0 * 2) flatten = 1;
  for (int x = 0; x < C; x++)
    for (int y = 0; y < R;) {
      if (s->kind[y * C + x] != CT_DIO_BOX) { y++; continue; }
      int y0 = y; while (y < R && s->kind[y * C + x] == CT_DIO_BOX) y++;
      int back = y0 == 0 || s->kind[(y0 - 1) * C + x] == CT_DIO_VOID;
      int wall = back ? (y - y0 < 3 ? y - y0 : 3) : 0;
      if (wall) {
        CtDioRunSet(s, C, x, y0, y0 + wall, CtDioRunHeight(wall, st->cap, 1));
        for (int k = y0; k < y0 + wall; k++) s->wall[k * C + x] = 1;
      }
      if (y0 + wall < y) {
        int n = y - y0 - wall, h = CtDioRunHeight(n, st->cap, 0);
        CtDioRunSet(s, C, x, y0 + wall, y, h);
      }
    }
  /* V7: a column's run of floating cells that is short enough is a thing standing (a crown, a flag, a dome): it
   * stands up at its foot; a deeper run is a ceiling and keeps lying */
  if (st->stand)
    for (int x = 0; x < C; x++)
      for (int y = 0; y < R;) {
        if (s->kind[y * C + x] != CT_DIO_OVER) { y++; continue; }
        int y0 = y; while (y < R && s->kind[y * C + x] == CT_DIO_OVER) y++;
        /* (what hangs from a wall, a hedge or the room's edge -- the cell north of it blocks, or is not in the
         *  room -- is that wall's lip, not a thing of its own: it keeps lying) */
        if (r->ix1 && (x < r->ix0 || x >= r->ix1 || y0 < r->iy0 || y > r->iy1)) continue;
        if (y - y0 > (st->standRows ? st->standRows : CT_DIO_STAND_ROWS) || y0 == 0 || s->kind[(y0 - 1) * C + x] == CT_DIO_BOX ||
            s->kind[(y0 - 1) * C + x] == CT_DIO_VOID) continue;
        /* (and a thing stands on open ground: the lip of a terrace, over the cliff's face, is the terrace's) */
        if (y < R && s->kind[y * C + x] != CT_DIO_FLOOR) continue;
        for (int k = y0; k < y; k++) {
          s->stand[k * C + x] = 1; s->top[k * C + x] = (uint8_t)y0; s->bot[k * C + x] = (uint8_t)(y - 1); s->stands++;
        }
      }
  /* V7: a small floating thing (CT_DIO_STAND_SMALL cells at most: a lamp, a flag, a gate, an arch) stands whole
   * or lies whole. Its columns end at about the same row; where two side by side end two cells or more apart, or
   * a part of it cannot stand (it hangs from a wall, it is too deep, it lies over a cliff), it is an arch, a
   * gate or a ledge over a way through, not a thing standing on the ground: all of it keeps lying. A large one
   * (a forest's crowns grown into each other) is decided a column at a time. */
  if (s->stands) {
    static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    uint16_t q[CT_DIO_CELLS * CT_DIO_CELLS];
    uint8_t seen[CT_DIO_CELLS * CT_DIO_CELLS];
    memset(seen, 0, (size_t)C * R);
    for (int i0 = 0; i0 < C * R; i0++) {
      if (!s->stand[i0] || seen[i0]) continue;
      int n = 0, bad = 0; q[n++] = (uint16_t)i0; seen[i0] = 1;
      for (int h = 0; h < n; h++) {
        int i = q[h], x = i % C, y = i / C;
        if (!s->stand[i]) bad = 1;
        for (int d = 0; d < 4; d++) {
          int nx = x + dx[d], ny = y + dy[d];
          if (nx < 0 || ny < 0 || nx >= C || ny >= R) continue;
          int j = ny * C + nx;
          if (s->kind[j] != CT_DIO_OVER) continue;
          if (dy[d] == 0 && s->stand[i] && s->stand[j] && abs((int)s->bot[j] - (int)s->bot[i]) >= 2) bad = 1;
          if (!seen[j]) { seen[j] = 1; q[n++] = (uint16_t)j; }
        }
      }
      if (bad && n <= CT_DIO_STAND_SMALL)
        for (int h = 0; h < n; h++) if (s->stand[q[h]]) { s->stand[q[h]] = 0; s->stands--; }
    }
  }
  if (flatten)
    for (int i = 0; i < C * R; i++) if (s->kind[i] == CT_DIO_OVER && !s->stand[i]) s->kind[i] = CT_DIO_FLOOR;
  /* V7: a standing crown's edge. The art of a crown runs past its cells into the cells round it (fewer than 96
   * texels of it there: they stayed ground), and on the ground that edge would be cut square: a crown's top and
   * sides drawn flat behind it. A ground cell with some of that art just north of a standing column's top, or
   * beside a standing cell, stands with it (stand = 2: one cell's card at that column's foot; its ground then shows
   * the ground beside the art, as under what floats) */
  if (s->stands)
    for (int y = 0; y < R; y++)
      for (int x = 0; x < C; x++) {
        const int i = y * C + x;
        if (s->kind[i] != CT_DIO_FLOOR || s->stand[i]) continue;
        if (r->ix1 && (x < r->ix0 || x >= r->ix1 || y < r->iy0 || y >= r->iy1)) continue;
        int src = -1;
        if (y + 1 < R && s->kind[i + C] == CT_DIO_OVER && s->stand[i + C] == 1 && s->top[i + C] == y + 1) src = i + C;
        else
          for (int d = -1; d <= 1; d += 2) {
            const int nx = x + d, j = i + d;
            if (nx < 0 || nx >= C || s->kind[j] != CT_DIO_OVER || s->stand[j] != 1) continue;
            if (src < 0 || s->bot[j] > s->bot[src]) src = j;
          }
        if (src < 0) continue;
        const int n = CtDioCellPrio(r, x, y);
        if (n == 0 || n >= 96) continue;
        s->stand[i] = 2; s->top[i] = (uint8_t)y; s->bot[i] = s->bot[src];
      }
  s->back[0] = (uint8_t)(backCol >> 16); s->back[1] = (uint8_t)(backCol >> 8); s->back[2] = (uint8_t)backCol;
  for (int i = 0; i < C * R; i++)
    switch (s->kind[i]) {
      case CT_DIO_BOX: s->boxes++; break; case CT_DIO_VOID: s->voids++; break;
      case CT_DIO_OVER: s->overs++; break; default: s->floors++; break;
    }
  return 1;
}

/* V7: the ground row (texels) a standing floating cell's column stands on: the row its flat sheet's front edge
 * met (the sheet lay `overhang` south of the art, the 3/4 view it was drawn in), so a crown hinges up about that
 * edge -- its lowest texel row stays where it was and the rows above rise instead of reaching back */
static inline float CtDioStandFoot(const CtDioScene *s, int i, const CtDioStyle *st) {
  return (s->bot[i] + 1) * 16.0f + (float)st->overhang;
}

/* ---- the camera ---- */
/* (tx, ty): the ground point the original screen centres, in room texels. At
 * that point one texel across is one pixel, as in the original picture. */
static inline int CtDioViewSetup(CtDioView *v, const CtDioStyle *st, float tx, float ty) {
  int sc = v ? (v->scale ? v->scale : 1) : 1;
  if (!v || !CtDioStyleValid(st) || sc < 1 || sc > CT_DIO_SCALE_MAX || !v->rgb || !v->depth || v->w < 1 ||
      v->w > CT_DIO_W * sc || v->h < 1 || v->h > CT_DIO_H * sc || v->y0 < 0 || v->fullH < 0 ||
      v->fullH > CT_DIO_H * sc || (v->fullH && v->y0 + v->h > v->fullH) || v->rgb_bytes < (size_t)v->w * v->h * 3 || v->depth_count < (size_t)v->w * v->h ||
      CtDioOverlap(v->rgb, v->rgb_bytes, v->depth, v->depth_count * sizeof(float)) || !isfinite(tx) || !isfinite(ty) ||
      fabsf(tx) > 4096 || fabsf(ty) > 4096) return 0;
  if (v->over && (v->over_count < (size_t)v->w * v->h || CtDioOverlap(v->over, v->over_count, v->rgb, v->rgb_bytes) ||
                  CtDioOverlap(v->over, v->over_count, v->depth, v->depth_count * sizeof(float)))) return 0;
  const float rad = 3.14159265f / 180.0f;
  v->sp = sinf(st->pitch * rad); v->cp = cosf(st->pitch * rad);
  v->f = ((v->fullH ? v->fullH : v->h) * 0.5f) / tanf(st->fov * 0.5f * rad);
  float D = v->f / (float)sc;     /* one texel = one pixel at the target (scale pixels, V5) */
  v->px = tx; v->py = ty + D * v->cp; v->pz = D * v->sp;
  static const float tints[3][3] = { { 1.f, 1.f, 1.f }, { 1.07f, 1.0f, 0.88f }, { 0.88f, 0.96f, 1.10f } };
  for (int c = 0; c < 3; c++) v->tint[c] = tints[st->light][c];
  return 1;
}
/* Camera space: x right, y up, z forward (distance). */
static inline void CtDioToCam(const CtDioView *v, float x, float y, float z, float *cx, float *cy, float *cz) {
  float dx = x - v->px, dy = y - v->py, dz = z - v->pz;
  *cx = dx;
  *cz = -v->cp * dy - v->sp * dz;
  *cy = -v->sp * dy + v->cp * dz;
}

/* ---- the rasteriser: textured, perspective-correct, depth-tested ---- */
typedef struct { float x, y, z, u, v; } CtDioVert;            /* world point and its room texel */
typedef struct {
  const uint8_t *tex, *prio; int tw, th;
  float shade;          /* face light */
  int mode;             /* 0 opaque; 1 priority texels only; 2 floor (under a priority texel: the floor beside it, shaded); 3 flat */
  uint8_t flat[3];      /* mode 3: the colour */
  float aoV;            /* mode 0/2: darken texels just below this texel row (a wall's foot), < 0 = none */
  const uint8_t *kind;  /* optional: the scene's cells (kc a row); mode 0 then leaves out the art of what floats */
  int kc;
  /* V5: where a texel (u, t) of this face is in the room, for the sun: x = u, y = wa t + wb, z = wc t + wd */
  int sunq; float wa, wb, wc, wd;
  /* V6: the room inside a ring of continued world (texels [fx0, fx1) x [fy0, fy1)); a texel outside it fades
   * into fog[] with its distance from the room, all of it at fogSpan texels (fogSpan 0 = no ring) */
  int fx0, fy0, fx1, fy1; float fogSpan; uint8_t fog[3];
  /* R05, optional (NULL = none): the memo of shaded texel values the faces of one render call share */
  struct CtDioShadeLut *lut;
} CtDioPaint;
/* How far texel (tu, tv) has faded into the ring's fog (0 = inside the room). */
static inline float CtDioRingFade(const CtDioPaint *p, int tu, int tv) {
  if (!(p->fogSpan > 0)) return 0;
  int d = 0;
  if (tu < p->fx0) d = p->fx0 - tu; else if (tu >= p->fx1) d = tu - p->fx1 + 1;
  if (tv < p->fy0) { if (p->fy0 - tv > d) d = p->fy0 - tv; } else if (tv >= p->fy1) { if (tv - p->fy1 + 1 > d) d = tv - p->fy1 + 1; }
  if (!d) return 0;
  float f = 0.18f + 0.82f * (float)d / p->fogSpan;
  return f > 1 ? 1 : f;
}
static inline float CtDioSunShade(const struct CtDioSun *sun, float x, float y, float z);

/* The floor beside a floating thing's texel ti (column tu) on its own texel
 * row, mirrored across the thing's edge so it keeps its grain; (size_t)-1
 * when the thing is wider than that (a canopy). */
static inline size_t CtDioBeside(const CtDioPaint *p, size_t ti, int tu) {
  for (int d = 1; d <= 16; d++) {
    if (tu - d >= 0 && !p->prio[ti - d])
      return (tu - 2 * d + 1 >= 0 && !p->prio[ti - 2 * d + 1]) ? ti - 2 * d + 1 : ti - d;
    if (tu + d < p->tw && !p->prio[ti + d])
      return (tu + 2 * d - 1 < p->tw && !p->prio[ti + 2 * d - 1]) ? ti + 2 * d - 1 : ti + d;
  }
  return (size_t)-1;
}

/* R05 (1.0.9): what one render call (a band, on its own thread) has already worked out. Nothing is shared
 * between calls, and every value kept is the value the pixel's own expression gives.
 *
 * The shade memo. A face's texel is c * k * tint clamped to a byte (CtDioShadeByte): the same three numbers
 * always give the same byte, and a picture has few light levels k (a face's shade, in or out of the sun's shadow)
 * over many pixels. For the levels asked for most the memo keeps the byte each of the 256 texel values gives,
 * worked out the first time it is asked for. A level takes a slot only after CT_DIO_LUT_RUN pixels in a row asked
 * for it, so a gradient's ever-changing levels (a wall's foot, a shadow's edge) never do; each level has two slots
 * it may take, and takes the one not used for longer.
 *
 * The beside memo. CtDioBeside's answer depends on the texel alone (the room's priority texels do not change
 * during a call), and at scale 2 or 3 each texel is asked for several times. */
#define CT_DIO_LUT_SLOTS 32
#define CT_DIO_LUT_RUN 8
#define CT_DIO_BESIDE_SLOTS 256
typedef struct CtDioShadeLut {
  uint32_t key[CT_DIO_LUT_SLOTS], age[CT_DIO_LUT_SLOTS], tick;
  uint8_t used[CT_DIO_LUT_SLOTS];
  int last;                                   /* the slot the last pixel used */
  uint32_t cand; int run;
  uint16_t val[CT_DIO_LUT_SLOTS][3][256];     /* 0: not worked out yet; else 0x100 | the byte */
  size_t besideKey[CT_DIO_BESIDE_SLOTS], besideVal[CT_DIO_BESIDE_SLOTS];   /* key: the texel + 1 (0 = empty) */
} CtDioShadeLut;
static inline void CtDioShadeLutReset(CtDioShadeLut *L) {
  memset(L->used, 0, sizeof L->used); memset(L->age, 0, sizeof L->age); memset(L->key, 0, sizeof L->key);
  L->tick = 0; L->last = 0; L->cand = 0; L->run = 0;
  memset(L->besideKey, 0, sizeof L->besideKey);
}
static inline uint8_t CtDioShadeByte(uint8_t c, float k, float tint) {
  float o = c * k * tint;
  return (uint8_t)(o > 255 ? 255 : o < 0 ? 0 : o);
}
/* The memo's slot for level k, or -1: the pixel works its bytes out itself. */
static inline int CtDioShadeSlot(CtDioShadeLut *L, float k) {
  uint32_t kb; memcpy(&kb, &k, sizeof kb);
  int a = L->last;
  if (L->key[a] == kb && L->used[a]) return a;
  unsigned h1 = (kb * 2654435761u) >> 27, h2 = ((kb ^ (kb >> 15)) * 2246822519u) >> 27;   /* 5 bits: CT_DIO_LUT_SLOTS */
  if (h2 == h1) h2 = (h1 + 1) & (CT_DIO_LUT_SLOTS - 1);
  if (L->used[h1] && L->key[h1] == kb) { L->last = (int)h1; L->age[h1] = ++L->tick; return (int)h1; }
  if (L->used[h2] && L->key[h2] == kb) { L->last = (int)h2; L->age[h2] = ++L->tick; return (int)h2; }
  if (L->cand != kb || !L->run) { L->cand = kb; L->run = 1; return -1; }
  if (++L->run < CT_DIO_LUT_RUN) return -1;
  unsigned h = !L->used[h1] ? h1 : !L->used[h2] ? h2 : L->age[h1] <= L->age[h2] ? h1 : h2;
  L->key[h] = kb; L->used[h] = 1; L->age[h] = ++L->tick; L->last = (int)h; L->run = 0;
  memset(L->val[h], 0, sizeof L->val[h]);
  return (int)h;
}
static inline size_t CtDioBesideMemo(CtDioShadeLut *L, const CtDioPaint *p, size_t ti, int tu) {
  if (!L) return CtDioBeside(p, ti, tu);
  size_t q = ti & (CT_DIO_BESIDE_SLOTS - 1);
  if (L->besideKey[q] != ti + 1) { L->besideVal[q] = CtDioBeside(p, ti, tu); L->besideKey[q] = ti + 1; }
  return L->besideVal[q];
}

static inline void CtDioTri(CtDioView *v, const CtDioPaint *p, const float s[3][5]) {
  /* s[k] = { sx, sy, 1/z, u/z, v/z } */
  float minx = fminf(s[0][0], fminf(s[1][0], s[2][0])), maxx = fmaxf(s[0][0], fmaxf(s[1][0], s[2][0]));
  float miny = fminf(s[0][1], fminf(s[1][1], s[2][1])), maxy = fmaxf(s[0][1], fmaxf(s[1][1], s[2][1]));
  if (maxx < 0 || maxy < v->y0 || minx >= v->w || miny >= CtDioRowEnd(v)) return;
  float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
  if (fabsf(area) < 1e-6f) return;
  int x0 = (int)fmaxf(0, floorf(minx)), x1 = (int)fminf(v->w - 1, ceilf(maxx));
  int y0 = (int)fmaxf((float)v->y0, floorf(miny)), y1 = (int)fminf((float)(CtDioRowEnd(v) - 1), ceilf(maxy));
  float ia = 1.0f / area;
  /* w0 = A0 x + B0 y + C0 (and w1), stepped along each row */
  float A0 = (s[1][1] - s[2][1]) * ia, B0 = (s[2][0] - s[1][0]) * ia;
  float C0 = (s[1][0] * s[2][1] - s[2][0] * s[1][1]) * ia;
  float A1 = (s[2][1] - s[0][1]) * ia, B1 = (s[0][0] - s[2][0]) * ia;
  float C1 = (s[2][0] * s[0][1] - s[0][0] * s[2][1]) * ia;
  /* R05: what the pixel loop reads is copied out first. The picture is bytes, and as far as the compiler knows a
   * store to it could change the face, the view or the corners, so each was read again for every pixel. Every
   * expression below is the one it was: same operands, same order. */
  const CtDioPaint pp = *p;
  const float z0 = s[0][2], z1 = s[1][2], z2 = s[2][2], u0 = s[0][3], u1 = s[1][3], u2 = s[2][3];
  const float t0 = s[0][4], t1 = s[1][4], t2 = s[2][4];
  const float tint[3] = { v->tint[0], v->tint[1], v->tint[2] };
  const struct CtDioSun *sun = pp.sunq ? v->sun : NULL;
  CtDioShadeLut *const lut = pp.lut;
  uint8_t *const rgb = v->rgb, *const over = v->over; float *const depth = v->depth;
  const int vw = v->w, vy0 = v->y0;
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f, px0 = x0 + 0.5f;
    float w0 = A0 * px0 + B0 * py + C0, w1 = A1 * px0 + B1 * py + C1;
    const size_t row = (size_t)(y - vy0) * vw;
    for (int x = x0; x <= x1; x++, w0 += A0, w1 += A1) {
      float w2 = 1.0f - w0 - w1;
      if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) continue;
      float iz = w0 * z0 + w1 * z1 + w2 * z2;
      size_t at = row + x;
      if (iz <= depth[at]) continue;
      float u = (w0 * u0 + w1 * u1 + w2 * u2) / iz;
      float t = (w0 * t0 + w1 * t1 + w2 * t2) / iz;
      int tu = CtDioFloorI(u), tv = CtDioFloorI(t);
      if (tu < 0) tu = 0; else if (tu >= pp.tw) tu = pp.tw - 1;
      if (tv < 0) tv = 0; else if (tv >= pp.th) tv = pp.th - 1;
      size_t ti = (size_t)tv * pp.tw + tu;
      float k = pp.shade;
      if (pp.mode == 3) {
        for (int ch = 0; ch < 3; ch++) {
          float o = pp.flat[ch] * k * tint[ch];
          rgb[at * 3 + ch] = (uint8_t)(o > 255 ? 255 : o);
        }
        depth[at] = iz; if (over) over[at] = 0; continue;
      }
      if (pp.mode == 1) { if (!pp.prio[ti]) continue; }
      else if (pp.mode == 2 && pp.prio[ti]) {
        /* What lies under a floating thing was never drawn: take the floor
         * beside it, in its shade (a balloon or a sign floats once, not
         * twice). A wide canopy keeps its own art, darker. */
        size_t alt = CtDioBesideMemo(lut, &pp, ti, tu);
        if (alt != (size_t)-1) { ti = alt; k *= 0.80f; } else k *= 0.58f;
      }
      else if (pp.mode == 0 && pp.kind && pp.prio[ti] && pp.kind[(size_t)(tv >> 4) * pp.kc + (tu >> 4)] == CT_DIO_OVER) {
        /* a box's top reads the art north of it: what floats there is drawn
         * once, floating, not also painted on the top */
        size_t alt = CtDioBesideMemo(lut, &pp, ti, tu);
        if (alt != (size_t)-1) ti = alt;
      }
      if (pp.aoV >= 0) { float d = t - pp.aoV; if (d >= 0 && d < 8) k *= 0.62f + 0.38f * d / 8.0f; }
      if (sun) k *= CtDioSunShade(sun, u, pp.wa * t + pp.wb, pp.wc * t + pp.wd);
      const uint8_t *c = pp.tex + ti * 3;
      float fade = CtDioRingFade(&pp, tu, tv);
      int slot = (lut && !(fade > 0)) ? CtDioShadeSlot(lut, k) : -1;
      if (slot >= 0) {
        for (int ch = 0; ch < 3; ch++) {
          uint16_t *e = &lut->val[slot][ch][c[ch]];
          if (!*e) *e = (uint16_t)(0x100 | CtDioShadeByte(c[ch], k, tint[ch]));
          rgb[at * 3 + ch] = (uint8_t)*e;
        }
      } else
        for (int ch = 0; ch < 3; ch++) {
          float o = c[ch] * k * tint[ch];
          if (fade > 0) o += (pp.fog[ch] - o) * fade;
          rgb[at * 3 + ch] = (uint8_t)(o > 255 ? 255 : o < 0 ? 0 : o);
        }
      depth[at] = iz;
      if (over) over[at] = pp.mode == 1;
    }
  }
}
/* A planar polygon (3..4 world vertices), clipped at the near plane. */
static inline void CtDioPoly(CtDioView *v, const CtDioPaint *p, const CtDioVert *q, int n) {
  const float nearZ = 2.0f;
  float cam[8][5]; int m = 0;
  float c[4][5];
  for (int k = 0; k < n; k++) {
    CtDioToCam(v, q[k].x, q[k].y, q[k].z, &c[k][0], &c[k][1], &c[k][2]);
    c[k][3] = q[k].u; c[k][4] = q[k].v;
  }
  /* R05: a polygon wholly in front of the near plane (nearly all of them) is its own clipped polygon: the
   * loop below would copy every corner and cut nothing */
  int ahead = 1;
  for (int k = 0; k < n; k++) ahead &= c[k][2] >= nearZ;
  if (ahead) { memcpy(cam, c, (size_t)n * sizeof cam[0]); m = n; }
  else
    for (int k = 0; k < n; k++) {
      const float *a = c[k], *b = c[(k + 1) % n];
      int ain = a[2] >= nearZ, bin = b[2] >= nearZ;
      if (ain) { memcpy(cam[m], a, sizeof cam[m]); m++; }
      if (ain != bin) {
        float t = (nearZ - a[2]) / (b[2] - a[2]);
        for (int j = 0; j < 5; j++) cam[m][j] = a[j] + (b[j] - a[j]) * t;
        m++;
      }
    }
  if (m < 3) return;
  float s[8][5];
  for (int k = 0; k < m; k++) {
    float iz = 1.0f / cam[k][2];
    s[k][0] = v->w * 0.5f + v->f * cam[k][0] * iz;
    s[k][1] = CtDioCY(v) - v->f * cam[k][1] * iz;
    s[k][2] = iz; s[k][3] = cam[k][3] * iz; s[k][4] = cam[k][4] * iz;
  }
  /* R05: a polygon whose every corner is beyond the same edge of the picture (or of this band) has no triangle
   * inside it: each triangle's own test (CtDioTri's first, the same comparisons over a subset of these corners)
   * would send it away */
  {
    float minx = s[0][0], maxx = s[0][0], miny = s[0][1], maxy = s[0][1];
    for (int k = 1; k < m; k++) {
      minx = fminf(minx, s[k][0]); maxx = fmaxf(maxx, s[k][0]); miny = fminf(miny, s[k][1]); maxy = fmaxf(maxy, s[k][1]);
    }
    if (maxx < 0 || maxy < v->y0 || minx >= v->w || miny >= CtDioRowEnd(v)) return;
  }
  for (int k = 1; k + 1 < m; k++) {
    float t[3][5];
    memcpy(t[0], s[0], sizeof t[0]); memcpy(t[1], s[k], sizeof t[1]); memcpy(t[2], s[k + 1], sizeof t[2]);
    CtDioTri(v, p, t);
  }
}
static inline void CtDioQuad(CtDioView *v, const CtDioPaint *p, float x0, float y0, float z0, float u0, float v0,
                             float x1, float y1, float z1, float u1, float v1, float x2, float y2, float z2, float u2,
                             float v2, float x3, float y3, float z3, float u3, float v3) {
  CtDioVert q[4] = { { x0, y0, z0, u0, v0 }, { x1, y1, z1, u1, v1 }, { x2, y2, z2, u2, v2 }, { x3, y3, z3, u3, v3 } };
  CtDioPoly(v, p, q, 4);
}

/* V5: the studio behind the model -- a soft vertical gradient from the scene's
 * own backdrop colour (indoors) or a pale sky (a room with no backdrop cells). */
/* V6: the haze outdoors (the sky at the horizon, and what the world fades into) */
static inline void CtDioHazeColour(uint8_t fog[3]) { fog[0] = 202; fog[1] = 218; fog[2] = 228; }
/* V6: an 8-bit sky -- a few flat bands from a deep blue down to the haze, their edges dithered at the
 * picture's own pixels (a texel = scale pixels), as a 2D game would draw it */
static inline void CtDioSky(CtDioView *v, const CtDioScene *scn) {
  static const uint8_t bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
  uint8_t fog[3]; CtDioHazeColour(fog);
  float top[3] = { 96, 148, 212 };
  if (scn && scn->mood) { for (int c = 0; c < 3; c++) { fog[c] = scn->fog[c]; top[c] = scn->fog[c] * 0.45f; } }
  const int fh = v->fullH ? v->fullH : v->h, sc = v->scale > 1 ? v->scale : 1, bands = 5;
  /* R05: a pixel's colour depends on its texel row (y / sc) and on its texel column's place in the 4 x 4 dither
   * ((x / sc) & 3) alone: four colours a texel row, worked out by the expressions each pixel used, then laid along
   * the row; the other rows of the same texel row are that row again. */
  const uint8_t *prev = NULL; int prevTy = -1;
  for (int y = v->y0; y < CtDioRowEnd(v); y++) {
    uint8_t *row = v->rgb + CtDioAt(v, 0, y) * 3;
    if (prev && y / sc == prevTy) { memcpy(row, prev, (size_t)v->w * 3); continue; }
    float t = ((y / sc) * sc + sc * 0.5f) / (fh * 0.7f); if (t > 1) t = 1;   /* (a texel row is one row of bands) */
    uint8_t col[4][3];
    for (int q = 0; q < 4; q++) {
      float d = (bayer[(y / sc) & 3][q] + 0.5f) / 16.0f;
      int lv = (int)floorf(t * bands + d - 0.5f); if (lv < 0) lv = 0; if (lv > bands) lv = bands;
      float k = (float)lv / bands;
      for (int c = 0; c < 3; c++) col[q][c] = (uint8_t)(top[c] + (fog[c] - top[c]) * k);
    }
    for (int x = 0; x < v->w; x++) memcpy(row + x * 3, col[(x / sc) & 3], 3);
    prev = row; prevTy = y / sc;
  }
}
static inline void CtDioBackdrop(CtDioView *v, const CtDioScene *s, int plinth) {
  size_t n = (size_t)v->w * v->h;
  if (!plinth && s->ring) { CtDioSky(v, s); return; }
  if (!plinth) { for (size_t i = 0; i < n; i++) memcpy(v->rgb + i * 3, s->back, 3); return; }
  float top[3], bot[3];
  if (s->voids) {
    for (int c = 0; c < 3; c++) { top[c] = s->back[c] * 0.6f + 30.0f + (c == 2 ? 10.0f : 0.0f); bot[c] = s->back[c] * 0.4f + 6.0f; }
  } else {
    static const float st[3] = { 124, 164, 214 }, sb[3] = { 206, 220, 232 };
    for (int c = 0; c < 3; c++) { top[c] = st[c]; bot[c] = sb[c]; }
  }
  const int fh = v->fullH ? v->fullH : v->h;
  for (int y = v->y0; y < CtDioRowEnd(v); y++) {
    float t = (y + 0.5f) / fh; uint8_t col[3];
    for (int c = 0; c < 3; c++) { float o = top[c] + (bot[c] - top[c]) * t; col[c] = (uint8_t)(o > 255 ? 255 : o < 0 ? 0 : o); }
    uint8_t *row = v->rgb + CtDioAt(v, 0, y) * 3;
    for (int x = 0; x < v->w; x++) memcpy(row + x * 3, col, 3);
  }
}
#define CT_DIO_PLINTH 20         /* V5: how deep the model's base is cut, texels */

/* Broad-phase visibility, in independent 8x8 cell groups. A group bounds
 * the geometry emitted by its cells, including the full box runs (whose
 * top can reach another group), the canopy's southward offset and plinth.
 * Only reject if every corner is beyond the same screen plane, or all are
 * behind the near plane. Intersecting groups stay on the exact raster path.
 * This is presentation-only, with no effect on scene/sun construction. */
#define CT_DIO_GROUP 8
#define CT_DIO_GROUPS ((CT_DIO_CELLS + CT_DIO_GROUP - 1) / CT_DIO_GROUP)
static inline int CtDioGroupVisible(const CtDioView *v, float x0, float y0, float z0,
                                   float x1, float y1, float z1) {
  unsigned outside = 31;
  const float side = v->w * 0.5f + 2.0f;
  const float top = CtDioCY(v) - v->y0 + 2.0f;
  const float bottom = CtDioRowEnd(v) - CtDioCY(v) + 2.0f;
  for (int i = 0; i < 8; i++) {
    float x, y, z;
    CtDioToCam(v, i & 1 ? x1 : x0, i & 2 ? y1 : y0, i & 4 ? z1 : z0, &x, &y, &z);
    /* Homogeneous screen planes: valid even if an edge crosses the near
     * plane. The extra two pixels and epsilon keep boundary cases. */
    unsigned mask = (v->f * x + side * z < -0.01f ? 1u : 0u) |
                    (v->f * x - side * z > 0.01f ? 2u : 0u) |
                    (v->f * y - top * z > 0.01f ? 4u : 0u) |
                    (v->f * y + bottom * z < -0.01f ? 8u : 0u) |
                    (z < 1.99f ? 16u : 0u);
    outside &= mask;
    if (!outside) return 1;
  }
  return !outside;
}
static inline void CtDioVisibility(const CtDioView *v, const CtDioRoom *r, const CtDioScene *s,
                                  const CtDioStyle *st, uint8_t visible[CT_DIO_GROUPS][CT_DIO_GROUPS]) {
  for (int gy = 0; gy < r->rows; gy += CT_DIO_GROUP)
    for (int gx = 0; gx < r->cols; gx += CT_DIO_GROUP) {
      int ex = gx + CT_DIO_GROUP, ey = gy + CT_DIO_GROUP;
      if (ex > r->cols) ex = r->cols;
      if (ey > r->rows) ey = r->rows;
      float ymin = gy * 16.f, ymax = ey * 16.f, zmax = 0;
      for (int y = gy; y < ey; y++) for (int x = gx; x < ex; x++) {
        int i = y * r->cols + x;
        if (s->kind[i] == CT_DIO_BOX) {
          float top = s->top[i] * 16.f, bot = (s->bot[i] + 1) * 16.f;
          if (top < ymin) ymin = top;
          if (bot > ymax) ymax = bot;
          if (s->h[i] > zmax) zmax = s->h[i];
        } else if (s->stand[i]) {
          /* V7: the cell's piece of its standing column (or of a crown's edge), at the column's foot */
          float foot = CtDioStandFoot(s, i, st), tall = foot - y * 16.f;
          if (foot > ymax) ymax = foot;
          if (tall > zmax) zmax = tall;
        } else if (s->kind[i] == CT_DIO_OVER) {
          float end = (y + 1) * 16.f + st->overhang;
          if (end > ymax) ymax = end;
          if (st->overhang > zmax) zmax = (float)st->overhang;
        }
      }
      visible[gy / CT_DIO_GROUP][gx / CT_DIO_GROUP] = (uint8_t)CtDioGroupVisible(v,
          gx * 16.f, ymin, st->plinth ? -CT_DIO_PLINTH : 0, ex * 16.f, ymax, zmax);
    }
}
/* Draw the room. The buffer starts at the backdrop, empty (depth 0). */
static inline int CtDioRenderInternal(CtDioView *v, const CtDioRoom *r, const CtDioScene *s, const CtDioStyle *st, int cull) {
  if (!v || !CtDioRoomValid(r) || !s || !CtDioStyleValid(st) || !v->rgb || !v->depth || v->f <= 0) return 0;
  size_t n = (size_t)v->w * v->h;
  CtDioBackdrop(v, s, st->plinth);
  memset(v->depth, 0, n * sizeof(float));
  if (v->over) memset(v->over, 0, n);
  int C = r->cols, R = r->rows, tw = C * 16, th = R * 16;
  uint8_t visible[CT_DIO_GROUPS][CT_DIO_GROUPS];
  if (cull) CtDioVisibility(v,r,s,st,visible);

#define CT_DIO_VISIBLE (!cull || visible[y / CT_DIO_GROUP][x / CT_DIO_GROUP])
  CtDioPaint paint = { r->rgb, r->prio, tw, th, 1.0f, 0, { 0, 0, 0 }, -1.0f, s->kind, C, 0, 0, 0, 0, 0,
                       s->fx0, s->fy0, s->fx1, s->fy1, s->ring ? s->ring * 16.0f : 0.0f, { s->fog[0], s->fog[1], s->fog[2] },
                       NULL };
  /* R05: the shaded texel memo of this call (cull = 0, the reference path of the tests, has none) */
  CtDioShadeLut lut;
  if (cull) { CtDioShadeLutReset(&lut); paint.lut = &lut; }
  const int sun = st->sun && v->sun;
  /* face light: V4's, or with the sun in the south-west the west and south faces lit, the east one in shade */
  const int v6 = CtDioStyleV6(st), se = sun && st->sunSE;
  const float fFront = sun ? 0.84f : 0.80f, fWest = se ? 0.54f : sun ? 0.76f : 0.64f, fEast = se ? 0.76f : sun ? 0.54f : 0.64f;
  /* V7: what stands is drawn first: the floor and the boxes behind it then fail the depth test at once instead
   * of being painted and covered (the picture is the same: every face is depth-tested) */
  if (st->stand && st->overhang && s->stands) {
    paint.mode = 1; paint.sunq = 0; paint.aoV = -1.0f;
    /* one card a standing column run (a run stands whole), and one side a stretch of rows with the same back */
    for (int x = 0; x < C; x++)
      for (int y0 = 0; y0 < R; y0++) {
        const int i = y0 * C + x;
        if (s->kind[i] != CT_DIO_OVER || !s->stand[i] || s->top[i] != y0) continue;
        const int y1 = s->bot[i];
        int seen = 0;
        for (int y = y0; y <= y1 && !seen; y++) seen = CT_DIO_VISIBLE;
        if (!seen) continue;
        /* V7: the run's rows stand on the plane of its foot, row v at height foot - v (the art's own 3/4
         * reading: a texel n rows above the foot is n high), facing the camera; a side shows where the next
         * column does not stand as far south (its own thing, or the step to a column standing behind) */
        const float X0 = x * 16.f, X1 = X0 + 16, T = y0 * 16.f, B = (y1 + 1) * 16.f;
        const float F = CtDioStandFoot(s, i, st), D = CT_DIO_STAND_DEPTH;
        paint.shade = 0.96f;
        CtDioQuad(v, &paint, X0, F, F - B, X0, B, X1, F, F - B, X1, B, X1, F, F - T, X1, T, X0, F, F - T, X0, T);
        for (int side = 0; side < 2; side++) {
          /* (a side facing away from the camera lies behind the card: not drawn) */
          if (side ? v->px <= X1 : v->px >= X0) continue;
          const int nx = side ? x + 1 : x - 1;
          const float ex = side ? X1 : X0, eu = side ? X1 - 0.5f : X0 + 0.5f;
          paint.shade = (side ? fEast : fWest) * 0.92f;
          int ya = y0; float backA = 0; int drawA = 0;
          for (int y = y0; y <= y1 + 1; y++) {
            int draw = 0; float back = F - D;
            if (y <= y1) {
              draw = 1;
              if (nx >= 0 && nx < C && s->kind[y * C + nx] == CT_DIO_OVER && s->stand[y * C + nx]) {
                const float Fn = CtDioStandFoot(s, y * C + nx, st);
                if (Fn >= F) draw = 0;
                else if (Fn > back) back = Fn;
              }
            }
            if (y > y0 && (y > y1 || draw != drawA || (draw && back != backA))) {
              if (drawA) {
                const float Ya = ya * 16.f, Yb = y * 16.f;
                CtDioQuad(v, &paint, ex, backA, F - Yb, eu, Yb, ex, F, F - Yb, eu, Yb, ex, F, F - Ya, eu, Ya, ex, backA, F - Ya, eu, Ya);
              }
              ya = y;
            }
            if (y == y0 || ya == y) { drawA = draw; backA = back; }
          }
        }
      }
    /* a crown's edge: one cell's card at its column's foot, no sides */
    paint.shade = 0.96f;
    for (int y = 0; y < R; y++)
      for (int x = 0; x < C; x++) {
        const int i = y * C + x;
        if (s->stand[i] != 2 || !CT_DIO_VISIBLE) continue;
        const float X0 = x * 16.f, X1 = X0 + 16, T = y * 16.f, B = T + 16, F = CtDioStandFoot(s, i, st);
        CtDioQuad(v, &paint, X0, F, F - B, X0, B, X1, F, F - B, X1, B, X1, F, F - T, X1, T, X0, F, F - T, X0, T);
      }
  }
  /* floors (and the floor under an overhang) */
  paint.sunq = sun; paint.wa = 1; paint.wb = 0; paint.wc = 0; paint.wd = 0;
  for (int y = 0; y < R; y++)
    for (int x = 0; x < C; x++) {
      int i = y * C + x, k = s->kind[i];
      if (k != CT_DIO_FLOOR && k != CT_DIO_OVER) continue;
      float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
      paint.mode = (k == CT_DIO_OVER || s->stand[i]) ? 2 : 0; paint.shade = 1.0f;
      paint.aoV = (y > 0 && s->kind[i - C] == CT_DIO_BOX) ? Y0 : -1.0f;
      if (CT_DIO_VISIBLE) CtDioQuad(v, &paint, X0, Y0, 0, X0, Y0, X1, Y0, 0, X1, Y0, X1, Y1, 0, X1, Y1, X0, Y1, 0, X0, Y1);
    }
  paint.aoV = -1.0f;
  /* boxes: one front face and one top a run, a side where the neighbour is lower */
  for (int x = 0; x < C; x++)
    for (int y = 0; y < R; y++) {
      int i = y * C + x;
      if (s->kind[i] != CT_DIO_BOX) continue;
      if (!CT_DIO_VISIBLE) {
        /* A run's final cell sets the paint mode for subsequent sides,
         * even if none of its faces need rasterizing. */
        if (y == s->bot[i]) { paint.mode = 0; paint.sunq = 0; }
        continue;
      }
      float h = s->h[i], X0 = x * 16.f, X1 = X0 + 16;
      float ty0 = s->top[i] * 16.f, yb = (s->bot[i] + 1) * 16.f, vtop = yb - h;
      if (vtop < ty0) vtop = ty0;
      /* The top keeps the art's own scale: ground row g at height h shows
       * texel row g - h (the 3/4 view the art was drawn in). Its back part,
       * which the original view never showed, so continues what lies north
       * of the run: the floor behind a table, a terrace's upper ground, the
       * backdrop behind a room's wall. */
      /* V5: the room's back wall is a thin wall, as a model's is: its top is
       * the art's own top trim (the rows above the front), and behind it the
       * backdrop shows, not a dark lid as deep as the run */
      const int thin = st->plinth && s->wall[i];
      if (thin) {
        float d = yb - ty0 - h; if (d < 4) d = 4; if (d > 16) d = 16;
        ty0 = yb - d;
        if (y != s->bot[i]) continue;
      }
      if (y == s->bot[i]) {
        paint.mode = 0; paint.shade = fFront;
        paint.sunq = sun; paint.wa = 0; paint.wb = yb + 1.0f; paint.wc = -1; paint.wd = yb;   /* (the face's foot row: the sun asks south of it) */
        CtDioQuad(v, &paint, X0, yb, 0, X0, yb, X1, yb, 0, X1, yb, X1, yb, h, X1, vtop, X0, yb, h, X0, vtop);
        paint.shade = 1.0f;
        paint.wa = 1; paint.wb = h; paint.wc = 0; paint.wd = h;
        CtDioQuad(v, &paint, X0, ty0, h, X0, ty0 - h, X1, ty0, h, X1, ty0 - h, X1, yb, h, X1, yb - h, X0, yb, h, X0, yb - h);
        paint.sunq = 0;
      }
      /* sides, a cell at a time (the neighbour's height can change down the
       * run): the top's edge texel column */
      float Y0 = thin ? ty0 : y * 16.f, Y1 = y * 16.f + 16, va = Y0 - h, vb = Y1 - h;
      for (int side = 0; side < 2; side++) {
        int nx = side ? x + 1 : x - 1;
        float hn = (nx >= 0 && nx < C && s->kind[y * C + nx] == CT_DIO_BOX) ? s->h[y * C + nx] : 0;
        if (hn >= h) continue;
        paint.shade = side ? fEast : fWest;
        float ex = side ? X1 : X0, eu = side ? X1 - 0.5f : X0 + 0.5f;
        if (v6) {
          /* V6: a side wears the south face folded round the corner (its columns going back from the corner,
           * a cell's width a cell, row for height): the drawing goes on round the object, never one texel
           * column smeared along it */
          float uF = side ? X1 - 0.5f : X0 + 0.5f, uB = side ? X0 + 0.5f : X1 - 0.5f;
          CtDioQuad(v, &paint, ex, Y0, hn, uB, yb - hn, ex, Y1, hn, uF, yb - hn, ex, Y1, h, uF, yb - h, ex, Y0, h, uB, yb - h);
        }
        else
          CtDioQuad(v, &paint, ex, Y0, hn, eu, va, ex, Y1, hn, eu, vb, ex, Y1, h, eu, vb, ex, Y0, h, eu, va);
      }
    }
  /* V5: the model's base, cut where the room ends (or meets the backdrop):
   * the south, west and east cuts, the edge texels stretched down, darker */
  if (st->plinth) {
    const float P = CT_DIO_PLINTH;
    paint.mode = 0; paint.sunq = 0;
    for (int y = 0; y < R; y++)
      for (int x = 0; x < C; x++) {
        int i = y * C + x;
        if (s->kind[i] == CT_DIO_VOID || !CT_DIO_VISIBLE) continue;
        float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
        int south = y == R - 1 || s->kind[i + C] == CT_DIO_VOID;
        int west = x == 0 || s->kind[i - 1] == CT_DIO_VOID, east = x == C - 1 || s->kind[i + 1] == CT_DIO_VOID;
        if (south) {
          float tv = Y1 - 0.5f; paint.shade = 0.50f;
          CtDioQuad(v, &paint, X0, Y1, 0, X0, tv, X1, Y1, 0, X1, tv, X1, Y1, -P, X1, tv, X0, Y1, -P, X0, tv);
        }
        if (west) {
          float tu = X0 + 0.5f; paint.shade = 0.44f;
          CtDioQuad(v, &paint, X0, Y0, 0, tu, Y0, X0, Y1, 0, tu, Y1, X0, Y1, -P, tu, Y1, X0, Y0, -P, tu, Y0);
        }
        if (east) {
          float tu = X1 - 0.5f; paint.shade = 0.34f;
          CtDioQuad(v, &paint, X1, Y0, 0, tu, Y0, X1, Y1, 0, tu, Y1, X1, Y1, -P, tu, Y1, X1, Y0, -P, tu, Y0);
        }
      }
  }
  /* overhangs: the priority texels float at the style's height, a texel row
   * for a texel row shifted south by it (the 3/4 view they were drawn in) */
  if (st->overhang) {
    float H = (float)st->overhang;
    paint.mode = 1; paint.shade = 0.96f; paint.sunq = 0;
    for (int y = 0; y < R; y++)
      for (int x = 0; x < C; x++) {
        if (s->kind[y * C + x] != CT_DIO_OVER || !CT_DIO_VISIBLE) continue;
        float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
        if (s->stand[y * C + x]) continue;   /* (V7: drawn first, above) */
        CtDioQuad(v, &paint, X0, Y0 + H, H, X0, Y0, X1, Y0 + H, H, X1, Y0, X1, Y1 + H, H, X1, Y1, X0, Y1 + H, H, X0, Y1);
      }
    /* V6: what floats is a slab (a tree's crown, a roof one walks under): its rim, the edge texels hanging
     * down `canopy` texels on the south, west and east where the next cell does not float */
    if (st->canopy) {
      const float L = H - (float)st->canopy;
      for (int y = 0; y < R; y++)
        for (int x = 0; x < C; x++) {
          int i = y * C + x;
          if (s->kind[i] != CT_DIO_OVER || s->stand[i] || !CT_DIO_VISIBLE) continue;
          float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
          /* (the rim shows the edge's own last rows going inward, so it keeps the leaves' grain) */
          const float cn = (float)st->canopy;
          if (y == R - 1 || s->kind[i + C] != CT_DIO_OVER) {
            paint.shade = 0.80f;
            CtDioQuad(v, &paint, X0, Y1 + H, L, X0, Y1 - cn, X1, Y1 + H, L, X1, Y1 - cn, X1, Y1 + H, H, X1, Y1 - 0.5f, X0, Y1 + H,
                      H, X0, Y1 - 0.5f);
          }
          for (int side = 0; side < 2; side++) {
            int nx = side ? x + 1 : x - 1;
            if (nx >= 0 && nx < C && s->kind[y * C + nx] == CT_DIO_OVER) continue;
            float ex = side ? X1 : X0, eu = side ? X1 - 0.5f : X0 + 0.5f, ei = side ? X1 - cn : X0 + cn;
            paint.shade = (side ? fEast : fWest) * 0.92f;
            CtDioQuad(v, &paint, ex, Y0 + H, L, ei, Y0, ex, Y1 + H, L, ei, Y1, ex, Y1 + H, H, eu, Y1, ex, Y0 + H, H, eu, Y0);
          }
        }
    }
  }
#undef CT_DIO_VISIBLE
  return 1;
}
static inline int CtDioRender(CtDioView *v, const CtDioRoom *r, const CtDioScene *s, const CtDioStyle *st) {
  return CtDioRenderInternal(v,r,s,st,1);
}

/* Project a room point; returns 0 behind the camera. */
static inline int CtDioProject(const CtDioView *v, float x, float y, float z, float *sx, float *sy, float *iz) {
  float cx, cy, cz; CtDioToCam(v, x, y, z, &cx, &cy, &cz);
  if (cz < 2.0f) return 0;
  *iz = 1.0f / cz; *sx = v->w * 0.5f + v->f * cx * *iz; *sy = CtDioCY(v) - v->f * cy * *iz;
  return 1;
}
/* A soft shadow on the ground under a foot. */
static inline void CtDioShadow(CtDioView *v, float fx, float fy, float fz) {
  float sx, sy, iz; if (!CtDioProject(v, fx, fy, fz, &sx, &sy, &iz)) return;
  float k = v->f * iz, rx = 7.0f * k, ry = 7.0f * k * v->sp * 0.55f + 0.5f;
  int x0 = (int)floorf(sx - rx), x1 = (int)ceilf(sx + rx), y0 = (int)floorf(sy - ry), y1 = (int)ceilf(sy + ry);
  for (int y = y0 < v->y0 ? v->y0 : y0; y <= y1 && y < CtDioRowEnd(v); y++)
    for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < v->w; x++) {
      float dx = (x + 0.5f - sx) / rx, dy = (y + 0.5f - sy) / ry, d = dx * dx + dy * dy;
      if (d >= 1) continue;
      size_t at = CtDioAt(v, x, y);
      float dz = v->depth[at];
      if (dz <= 0 || fabsf(dz - iz) > iz * 0.06f) continue;     /* only the ground around the foot */
      float m = 1.0f - 0.42f * (1.0f - d);
      for (int c = 0; c < 3; c++) v->rgb[at * 3 + c] = (uint8_t)(v->rgb[at * 3 + c] * m);
    }
}
/* The depth (1 / distance) of a card texel dy rows above (dy < 0) its foot,
 * whose own is footIz: the card stands upright, so a texel n screen rows up
 * stands n / cos(pitch) high, sin(pitch) of that nearer a camera looking down
 * (a head is nearer than the wall behind the feet). A tiny bias wins ties
 * with the floor. */
static inline float CtDioCardDepth(const CtDioView *v, float footIz, int dy) {
  float cz = 1.0f / footIz + v->sp / v->cp * (float)dy;
  if (cz < 2.0f) cz = 2.0f;
  return 1.004f / cz;
}
/* One sprite texel standing on a camera-facing card whose foot is (fx, fy, fz);
 * (dx, dy) is its offset from the foot in the original picture. Its depth is
 * that of an upright card (CtDioCardDepth), so what stands nearer covers it;
 * and a texel the original showed in front of the foreground (front = 1: a
 * vendor under a tent's awning) is not hidden by that foreground floating. */
static inline void CtDioSpriteTexel(CtDioView *v, float fx, float fy, float fz, int dx, int dy, const uint8_t rgb[3],
                                    int front) {
  float sx, sy, iz; if (!CtDioProject(v, fx, fy, fz, &sx, &sy, &iz)) return;
  float k = v->f * iz, zt = CtDioCardDepth(v, iz, dy);
  float ax = sx + dx * k, ay = sy + dy * k;
  int x0 = (int)ceilf(ax - 0.5f), x1 = (int)ceilf(ax + k - 0.5f), y0 = (int)ceilf(ay - 0.5f), y1 = (int)ceilf(ay + k - 0.5f);
  if (x1 <= x0) x1 = x0 + 1;
  if (y1 <= y0) y1 = y0 + 1;
  for (int y = y0 < v->y0 ? v->y0 : y0; y < y1 && y < CtDioRowEnd(v); y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < v->w; x++) {
      size_t at = CtDioAt(v, x, y);
      if (zt <= v->depth[at] && !(front && v->over && v->over[at])) continue;
      if (zt > v->depth[at]) v->depth[at] = zt;
      if (v->over) v->over[at] = 0;
      for (int c = 0; c < 3; c++) {
        float o = rgb[c] * v->tint[c];
        v->rgb[at * 3 + c] = (uint8_t)(o > 255 ? 255 : o);
      }
    }
}

/* ---- V5: the sun (south-west, low) and the shadows it casts ----
 *
 * The room on a grid of CT_DIO_SG texels: occ is the top of whatever stands
 * there (a box, an overhang, a figure's column); up is the sun's shadow line,
 * swept from the sun side: a point at height z under up does not see the sun.
 * The light travels north-east, so the upwind neighbour of a cell is its
 * south-west one, and the line falls by `drop` a diagonal step. */
#define CT_DIO_SG 2
#define CT_DIO_SUNMAX (CT_DIO_CELLS * 16 / CT_DIO_SG)
typedef struct CtDioSun {
  float occ[CT_DIO_SUNMAX * CT_DIO_SUNMAX], up[CT_DIO_SUNMAX * CT_DIO_SUNMAX];
  int gw, gh;
  float drop;
  int se;                        /* V6: 1 = the sun in the south-east (the upwind neighbour is the south-east one) */
} CtDioSun;
#define CT_DIO_SUN_ELEV 42.0f    /* the sun's elevation, degrees */
#define CT_DIO_SUN_DARK 0.60f    /* light left in a shadow */
static inline int CtDioSunBegin(CtDioSun *sun, const CtDioScene *s, int cols, int rows, const CtDioStyle *st) {
  if (!sun || !s || cols < 1 || cols > CT_DIO_CELLS || rows < 1 || rows > CT_DIO_CELLS) return 0;
  sun->gw = cols * 16 / CT_DIO_SG; sun->gh = rows * 16 / CT_DIO_SG; sun->se = st && st->sunSE;
  sun->drop = 1.41421356f * CT_DIO_SG * tanf(CT_DIO_SUN_ELEV * 3.14159265f / 180.0f);
  const int per = 16 / CT_DIO_SG;
  for (int gy = 0; gy < sun->gh; gy++)
    for (int gx = 0; gx < sun->gw; gx++) {
      int i = (gy / per) * cols + gx / per; float o = 0;
      if (s->kind[i] == CT_DIO_BOX) o = s->h[i];
      else if (s->kind[i] == CT_DIO_OVER && st && st->overhang && !s->stand[i]) o = (float)st->overhang;
      sun->occ[(size_t)gy * sun->gw + gx] = o;
    }
  /* V7: a standing thing is as tall as its run of cells over its foot, along the strip it stands on */
  if (st && st->stand && s->stands)
    for (int x = 0; x < cols; x++)
      for (int y = 0; y < rows; y++) {
        int i = y * cols + x;
        if (s->stand[i] != 1 || y != s->top[i]) continue;
        float foot = CtDioStandFoot(s, i, st), tall = foot - y * 16.0f;
        int g0 = (int)floorf((foot - CT_DIO_STAND_DEPTH) / CT_DIO_SG), g1 = (int)floorf((foot - 0.5f) / CT_DIO_SG);
        for (int gy = g0 < 0 ? 0 : g0; gy <= g1 && gy < sun->gh; gy++)
          for (int gx = x * per; gx < (x + 1) * per; gx++) {
            float *q = &sun->occ[(size_t)gy * sun->gw + gx];
            if (tall > *q) *q = tall;
          }
      }
  return 1;
}
/* something standing at room point (x, y) up to height top (a figure's column) */
static inline void CtDioSunColumn(CtDioSun *sun, float x, float y, float top) {
  int gx = (int)floorf(x / CT_DIO_SG), gy = (int)floorf(y / CT_DIO_SG);
  if (!sun || gx < 0 || gy < 0 || gx >= sun->gw || gy >= sun->gh || !(top > 0)) return;
  float *o = &sun->occ[(size_t)gy * sun->gw + gx];
  if (top > *o) *o = top;
}
static inline void CtDioSunSweep(CtDioSun *sun) {
  const int W = sun->gw;
  for (int gy = sun->gh - 1; gy >= 0; gy--)
    for (int gx = 0; gx < W; gx++) {
      float u = 0;
      int ux = sun->se ? gx + 1 : gx - 1;
      if (ux >= 0 && ux < W && gy + 1 < sun->gh) {
        size_t q = (size_t)(gy + 1) * W + ux;
        float a = sun->occ[q] > sun->up[q] ? sun->occ[q] : sun->up[q];
        u = a - sun->drop; if (u < 0) u = 0;
      }
      sun->up[(size_t)gy * W + gx] = u;
    }
}
/* Static light is independent of camera, RGB and sprites. Cache the
 * exact geometry that casts it, then overlay moving figures only on the
 * independent diagonals they affect. Never accumulate last frame's figures. */
typedef struct {
  int valid, cols, rows, se, overhang, stand;
  unsigned hits, misses;
  uint8_t kind[CT_DIO_CELLS * CT_DIO_CELLS], h[CT_DIO_CELLS * CT_DIO_CELLS];
  CtDioSun base;
} CtDioSunCache;
typedef struct {
  int lo[2 * CT_DIO_SUNMAX], hi[2 * CT_DIO_SUNMAX];
} CtDioSunDirty;

static inline int CtDioSunCachedBegin(CtDioSun *sun, const CtDioScene *s, int cols, int rows,
                                     const CtDioStyle *st, CtDioSunCache *c, CtDioSunDirty *dirty) {
  if (!sun || !s || !c || !dirty || cols < 1 || cols > CT_DIO_CELLS || rows < 1 || rows > CT_DIO_CELLS) return 0;
  const size_t cells = (size_t)cols * rows;
  const int se = st && st->sunSE, overhang = st ? st->overhang : 0, stand = st ? st->stand : 0;
  if (c->valid && c->cols == cols && c->rows == rows && c->se == se && c->overhang == overhang && c->stand == stand &&
      !memcmp(c->kind,s->kind,cells) && !memcmp(c->h,s->h,cells)) {
    c->hits++;
  } else {
    c->valid = 0;
    if (!CtDioSunBegin(&c->base,s,cols,rows,st)) return 0;
    CtDioSunSweep(&c->base);
    c->cols = cols; c->rows = rows; c->se = se; c->overhang = overhang; c->stand = stand;
    memcpy(c->kind,s->kind,cells); memcpy(c->h,s->h,cells);
    c->valid = 1; c->misses++;
  }
  sun->gw = c->base.gw; sun->gh = c->base.gh; sun->drop = c->base.drop; sun->se = c->base.se;
  const size_t bytes = (size_t)sun->gw * sun->gh * sizeof(float);
  memcpy(sun->occ,c->base.occ,bytes); memcpy(sun->up,c->base.up,bytes);
  for (int i = 0; i < sun->gw + sun->gh - 1; i++) { dirty->lo[i] = sun->gh; dirty->hi[i] = -1; }
  return 1;
}
static inline void CtDioSunCachedColumn(CtDioSun *sun, CtDioSunDirty *dirty, float x, float y, float top) {
  int gx = (int)floorf(x / CT_DIO_SG), gy = (int)floorf(y / CT_DIO_SG);
  if (!sun || !dirty || gx < 0 || gy < 0 || gx >= sun->gw || gy >= sun->gh || !(top > 0)) return;
  size_t i = (size_t)gy * sun->gw + gx;
  if (!(top > sun->occ[i])) return;
  sun->occ[i] = top;
  if (top <= sun->up[i]) return;
  int d = sun->se ? gx - gy + sun->gh - 1 : gx + gy;
  if (gy < dirty->lo[d]) dirty->lo[d] = gy;
  if (gy > dirty->hi[d]) dirty->hi[d] = gy;
}
static inline void CtDioSunCachedSweep(CtDioSun *sun, const CtDioSunDirty *dirty) {
  const int W = sun->gw, H = sun->gh, dx = sun->se ? -1 : 1;
  for (int d = 0; d < W + H - 1; d++) {
    int gy = dirty->hi[d];
    if (gy < 1) continue;
    int gx = sun->se ? d + gy - H + 1 : d - gy;
    /* All changes already in occ. Same recurrence, same per-step float
     * operations as a full sweep, with at most one visit per grid cell. */
    while (gy > 0 && gx + dx >= 0 && gx + dx < W) {
      size_t q = (size_t)gy * W + gx;
      float a = sun->occ[q] > sun->up[q] ? sun->occ[q] : sun->up[q];
      float u = a - sun->drop; if (u < 0) u = 0;
      gy--; gx += dx;
      size_t i = (size_t)gy * W + gx;
      if (u == sun->up[i] && gy < dirty->lo[d]) break;
      sun->up[i] = u;
    }
  }
}

static inline float CtDioSunShade(const struct CtDioSun *sun, float x, float y, float z) {
  int gx = CtDioFloorI(x / CT_DIO_SG), gy = CtDioFloorI(y / CT_DIO_SG);
  if (!sun || gx < 0 || gy < 0 || gx >= sun->gw || gy >= sun->gh) return 1.0f;
  float d = sun->up[(size_t)gy * sun->gw + gx] - z;
  if (d <= 0.5f) return 1.0f;
  if (d >= 3.5f) return CT_DIO_SUN_DARK;
  return 1.0f - (1.0f - CT_DIO_SUN_DARK) * (d - 0.5f) / 3.0f;
}

/* ---- V5: figures made of blocks ----
 *
 * A figure is the picture's own sprite texels, gathered into a bitmap with its
 * foot. Each texel is a block `thick` texels deep standing behind its face:
 * the face is the texel as the game drew it (rows stay face-on, as V4's card),
 * and where a neighbour is empty the block's top and inner side show, lit
 * from above and shaded on the side, with a darker back edge -- the look of
 * pixel art built out of cubes, which a flat card (the HD-2D look) has not. */
typedef struct {
  int w, h;                /* bitmap size (texels) */
  float ax, ay;            /* the foot inside the bitmap: column ax, row ay (the first row below the feet) */
  const uint8_t *rgb;      /* w * h * 3 */
  const uint8_t *a;        /* w * h: 0 empty, 1 a texel, 2 a texel the original showed in front of its foreground */
} CtDioFig;
static inline void CtDioBlock(CtDioView *v, float x0f, float y0f, float k, float z, const float rgb[3], int front,
                              int ghost) {
  int x0 = (int)ceilf(x0f - 0.5f), x1 = (int)ceilf(x0f + k - 0.5f), y0 = (int)ceilf(y0f - 0.5f), y1 = (int)ceilf(y0f + k - 0.5f);
  if (x1 <= x0) x1 = x0 + 1;
  if (y1 <= y0) y1 = y0 + 1;
  uint8_t c[3];
  for (int ch = 0; ch < 3; ch++) { float o = rgb[ch] * v->tint[ch]; c[ch] = (uint8_t)(o > 255 ? 255 : o < 0 ? 0 : o); }
  for (int y = y0 < v->y0 ? v->y0 : y0; y < y1 && y < CtDioRowEnd(v); y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < v->w; x++) {
      size_t at = CtDioAt(v, x, y);
      if (z <= v->depth[at] && !(front && v->over && v->over[at])) {
        /* V6: hidden behind something, a character still shows as a faint dark silhouette */
        if (ghost) for (int ch = 0; ch < 3; ch++) v->rgb[at * 3 + ch] = (uint8_t)(v->rgb[at * 3 + ch] * 0.58f + c[ch] * 0.12f);
        continue;
      }
      if (z > v->depth[at]) v->depth[at] = z;
      if (v->over) v->over[at] = 0;
      if (v->fig) v->fig[at] = 1;
      memcpy(v->rgb + at * 3, c, 3);
    }
}
static inline void CtDioFigureDraw(CtDioView *v, const CtDioFig *g, float fx, float fy, float fz, int thick,
                                   const CtDioSun *sun, int ghost) {
  float sx, sy, iz;
  if (!v || !g || !g->rgb || !g->a || g->w < 1 || g->h < 1 || !CtDioProject(v, fx, fy, fz, &sx, &sy, &iz)) return;
  const float k = v->f * iz;
  /* the block's depth seen from the camera (the card stands upright, V4's): a
   * texel deeper shows sin(pitch) of a texel higher, and moves off the centre
   * of the picture by the perspective */
  const float tUp = v->sp * k, tSide = -(sx - v->w * 0.5f) * v->cp * iz;
  int steps = 0;
  if (thick > 0) {
    float m = fmaxf(fabsf(tUp), fabsf(tSide)) * thick;
    steps = (int)ceilf(m); if (steps < 1) steps = 1; if (steps > 24) steps = 24;
  }
  /* R05: a band draws every figure, and most of a figure's rows are another band's. A texel's blocks all start
   * between its own row and thick * tUp above it and are k (at least one pixel) high: a row whose every block
   * ends above this band or starts below it (two pixels to spare for the rounding) draws nothing here. */
  const float reach = steps ? fabsf(tUp) * thick : 0.0f, kTall = k > 1.0f ? k : 1.0f;
  const float bandTop = (float)v->y0 - 2.0f, bandEnd = (float)CtDioRowEnd(v) + 2.0f;
  for (int j = 0; j < g->h; j++) {
    const float rowY = sy + (j - g->ay) * k;
    if (rowY + kTall < bandTop || rowY - reach > bandEnd) continue;
    for (int i = 0; i < g->w; i++) {
      size_t ti = (size_t)j * g->w + i;
      int a = g->a[ti]; if (!a) continue;
      float dx = i - g->ax, dy = j - g->ay;              /* dy < 0: above the foot */
      float px = sx + dx * k, py = sy + dy * k, zt = CtDioCardDepth(v, iz, CtDioFloorI(dy));
      const uint8_t *c = g->rgb + ti * 3;
      float lit = sun ? CtDioSunShade(sun, fx + dx + 0.5f, fy + 1.0f, fz - dy) : 1.0f;
      float face[3] = { c[0] * lit, c[1] * lit, c[2] * lit };
      if (steps) {
        int openUp = j == 0 || !g->a[ti - g->w];
        int openL = i == 0 || !g->a[ti - 1], openR = i == g->w - 1 || !g->a[ti + 1];
        int openSide = tSide < 0 ? openL : openR;
        if (openUp || openSide) {
          float top[3], edge[3];
          for (int ch = 0; ch < 3; ch++) {
            float t = c[ch] * 1.12f * lit + 8.0f; top[ch] = t > 255 ? 255 : t;
            edge[ch] = c[ch] * 0.78f * lit;
          }
          for (int st = steps; st >= 1; st--) {
            float f = (float)st / steps, ox = tSide * thick * f, oy = -tUp * thick * f;
            const float *col = st == steps ? edge : (openUp && fabsf(oy) >= fabsf(ox)) ? top : face;
            float side[3];
            if (col == face) { for (int ch = 0; ch < 3; ch++) side[ch] = face[ch] * 0.68f; col = side; }
            CtDioBlock(v, px + ox, py + oy, k, zt * (1.0f - 0.0006f * st), col, a == 2, 0);
          }
        }
      }
      CtDioBlock(v, px, py, k, zt, face, a == 2, ghost);
    }
  }
}

/* The miniature look: rows blur more the farther they are from the band
 * around focusY. Uses tmp (w*h*3 bytes). */
static inline void CtDioTiltShift(CtDioView *v, float focusY, uint8_t *tmp, size_t tmp_bytes) {
  size_t n = (size_t)v->w * v->h * 3;
  if (!tmp || tmp_bytes < n || CtDioOverlap(tmp, tmp_bytes, v->rgb, n)) return;
  int rad[CT_DIO_H * CT_DIO_SCALE_MAX], sc = v->scale > 1 ? v->scale : 1;
  if (v->h > CT_DIO_H * CT_DIO_SCALE_MAX) return;
  for (int y = 0; y < v->h; y++) {
    float d = fabsf(y + 0.5f - focusY) - 44.0f * sc;
    int r = d <= 0 ? 0 : (int)(d / (22.0f * sc)) + 1;
    rad[y] = (r > 3 ? 3 : r) * sc;
  }
  memcpy(tmp, v->rgb, n);
  for (int y = 0; y < v->h; y++) {
    int r = rad[y]; if (!r) continue;
    for (int x = 0; x < v->w; x++) {
      unsigned acc[3] = { 0, 0, 0 }, cnt = 0;
      for (int k = -r; k <= r; k++) {
        int xx = x + k; if (xx < 0 || xx >= v->w) continue;
        const uint8_t *p = v->rgb + ((size_t)y * v->w + xx) * 3;
        acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2]; cnt++;
      }
      uint8_t *o = tmp + ((size_t)y * v->w + x) * 3;
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)(acc[c] / cnt);
    }
  }
  for (int y = 0; y < v->h; y++) {
    int r = rad[y]; if (!r) { memcpy(v->rgb + (size_t)y * v->w * 3, tmp + (size_t)y * v->w * 3, (size_t)v->w * 3); continue; }
    for (int x = 0; x < v->w; x++) {
      unsigned acc[3] = { 0, 0, 0 }, cnt = 0;
      for (int k = -r; k <= r; k++) {
        int yy = y + k; if (yy < 0 || yy >= v->h) continue;
        const uint8_t *p = tmp + ((size_t)yy * v->w + x) * 3;
        acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2]; cnt++;
      }
      uint8_t *o = v->rgb + ((size_t)y * v->w + x) * 3;
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)(acc[c] / cnt);
    }
  }
}

/* ---- V5: one frame of the game drawn as the diorama ----
 *
 * The caller (field.c) hands the room cut to the scroll mask, where the
 * picture's (0,0) is on the map, and the frame's own motion record (its
 * sprites' texels and feet, its owners); out comes the diorama at `scale`
 * times the picture, with every screen-fixed overlay (text boxes, the battle's
 * HUD and effects drawn over the arena) put back where the game drew it, and
 * the same picture reduced to the game's size. NULL and *why: the caller
 * presents the original 2D frame. In a fight (battle = 1) the same room is the
 * arena: the combatants (keys 0x30000 + c) stand on it as figures. */
typedef struct {
  const uint8_t *rgb, *prio, *shape; int cols, rows, ox, oy;  /* the room, and its texel (0,0) on the map */
  int w;                         /* the picture's width (256..CT_DIO_W), CT_DIO_H lines */
  float camX, camY;              /* the map pixel at the picture's (0,0) */
  float sprDX, sprDY;            /* added to the record's sprX / sprY to make map pixels */
  float leadX, leadY;            /* the lead, map pixels (the miniature's focus) */
  int bright, blank, battle;
  const CtMotFrame *m;
  const uint8_t *shown, *pic;    /* the final picture, and the picture before the overlays */
} CtDioFrameIn;
/* Optional single-room cache: exact byte snapshots, not pointer identity or
 * hashes. The owner exclusively owns the ring scratch buffers until the next
 * call. Camera, figures, shadows and overlays are always recomputed.
 * Static storage in the live host; tests may leave sceneCache NULL. */
#define CT_DIO_CACHE_TEXELS (CT_DIO_CELLS*16*CT_DIO_CELLS*16)
typedef struct {
  int valid, cols, rows, cap, overhang, plinth, ringStyle, battle, hasKeep, stand, standRows, mood;
  unsigned hits, misses;
  const uint8_t *xrgb, *xprio, *xshape;
  size_t xTexels;
  CtDioScene scene;
  CtDioSunCache sunCache; /* independent exact geometry key, even if RGB changes */
  uint8_t rgb[CT_DIO_CACHE_TEXELS*3], prio[CT_DIO_CACHE_TEXELS];
  uint8_t shape[CT_DIO_CELLS*CT_DIO_CELLS], keep[CT_DIO_CELLS*CT_DIO_CELLS];
} CtDioSceneCache;
#define CT_DIO_FIGMAX 64         /* figures a frame */
typedef struct {
  int scale;                     /* 1..CT_DIO_SCALE_MAX */
  uint8_t *fig, *sharp;          /* optional: the figures' mask (pixels bytes) and a copy of the picture (pixels * 3): with both, the miniature blur spares the figures */
  uint8_t *rgb; float *depth; uint8_t *over, *tmp; size_t pixels;   /* the big buffers: pixels each (w*scale x 224*scale) */
  uint8_t *small;                /* w x 224 x 3: the diorama at the game's size */
  CtDioScene *scene; CtDioSun *sun;
  uint8_t *keep;                 /* CT_DIO_CELLS^2 */
  /* V6, optional (NULL = no ring): the room with the world continued round it, (CT_DIO_CELLS*16)^2 texels each */
  uint8_t *xrgb, *xprio, *xshape; size_t xTexels;
  uint8_t *figRgb, *figA; size_t figN;   /* scratch for the figures' bitmaps: figN texels */
  int outW, outH;                /* set: the big picture's size */
  uint8_t *arenaOver;            /* optional, CT_DIO_W x 224: (a fight) 1 where the arena shows what the room does not */
  int arenaOverN;                /* set: how many */
  /* the frame between CtDioFramePrep and CtDioFrameFinish (CtDioFrameBand reads it, from any thread) */
  struct {
    CtDioFrameIn in; CtDioStyle st; CtDioRoom room; CtDioView view; const CtDioSun *sun;
    int nf; struct { int w, h, thick, contact, ghost; size_t at; float ax, ay, fx, fy, fz; } fig[CT_DIO_FIGMAX];
  } fr;
  CtDioSceneCache *sceneCache; /* optional; zero-initialize before first use */
} CtDioWork;
/* V6: the room as drawn. Outdoors (no backdrop cells, not a fight) the world goes on round the room: a ring of
 * `ring` cells repeating the room's last cells on each side (a translation, never a mirror: the 3/4 drawing must
 * keep its up), which the haze then swallows. Returns the room in ring coordinates (*ring cells of it are the
 * ring); the scene is built in the same coordinates. */
static inline int CtDioWrap(int t, int n, int P) {
  if (t < 0) { int m = t % P; return m < 0 ? m + P : m; }
  if (t >= n) return n - P + (t - n) % P;
  return t;
}
static inline int CtDioSceneForUncached(const CtDioFrameIn *in, const CtDioStyle *st, CtDioWork *wk, const uint8_t *keep,
                                CtDioRoom *room, int *ring) {
  CtDioRoom r0 = { in->rgb, in->prio, in->shape, keep, in->cols, in->rows, 0, 0, 0, 0 };
  *ring = 0; *room = r0;
  if (!CtDioBuildScene(&r0, st, wk->scene)) return 0;
  int g = st->ring, C = in->cols, R = in->rows;
  int big = C > R ? C : R;
  if (g > (CT_DIO_CELLS - big) / 2) g = (CT_DIO_CELLS - big) / 2;
  /* (outdoors: a few dark cells -- a chasm, a cave's mouth -- are not a room's backdrop) */
  if (g <= 0 || in->battle || wk->scene->voids * 25 > C * R || !wk->xrgb || !wk->xprio || !wk->xshape) return 1;
  const int C2 = C + 2 * g, R2 = R + 2 * g, rw = C * 16, rh = R * 16, tw = C2 * 16, th = R2 * 16;
  if (wk->xTexels < (size_t)tw * th) return 1;
  const int PX = (C < 4 ? C : 4) * 16, PY = (R < 4 ? R : 4) * 16;
  int sxs[CT_DIO_CELLS * 16];
  for (int X = 0; X < tw; X++) sxs[X] = CtDioWrap(X - g * 16, rw, PX);
  for (int Y = 0; Y < th; Y++) {
    int sy = CtDioWrap(Y - g * 16, rh, PY);
    const uint8_t *srow = in->rgb + (size_t)sy * rw * 3, *prow = in->prio + (size_t)sy * rw;
    uint8_t *drow = wk->xrgb + (size_t)Y * tw * 3, *qrow = wk->xprio + (size_t)Y * tw;
    if (Y >= g * 16 && Y < g * 16 + rh) {      /* the room itself: its rows whole, the ring beside them */
      memcpy(drow + (size_t)g * 16 * 3, srow, (size_t)rw * 3); memcpy(qrow + g * 16, prow, (size_t)rw);
      for (int X = 0; X < g * 16; X++) {
        memcpy(drow + (size_t)X * 3, srow + (size_t)sxs[X] * 3, 3); qrow[X] = prow[sxs[X]];
        int X2 = tw - 1 - X; memcpy(drow + (size_t)X2 * 3, srow + (size_t)sxs[X2] * 3, 3); qrow[X2] = prow[sxs[X2]];
      }
    } else
      for (int X = 0; X < tw; X++) { memcpy(drow + (size_t)X * 3, srow + (size_t)sxs[X] * 3, 3); qrow[X] = prow[sxs[X]]; }
  }
  for (int y = 0; y < R2; y++)
    for (int x = 0; x < C2; x++)
      wk->xshape[y * C2 + x] = in->shape[(CtDioWrap(y * 16 - g * 16, rh, PY) / 16) * C + CtDioWrap(x * 16 - g * 16, rw, PX) / 16];
  CtDioRoom r1 = { wk->xrgb, wk->xprio, wk->xshape, NULL, C2, R2, g, g, g + C, g + R };
  if (!CtDioBuildScene(&r1, st, wk->scene)) { CtDioBuildScene(&r0, st, wk->scene); return 1; }
  CtDioScene *s = wk->scene;
  for (int i = 0; i < C2 * R2; i++)     /* (outdoors a dark cell is the ground's own shade, not a hole to the sky) */
    if (s->kind[i] == CT_DIO_VOID) { s->kind[i] = CT_DIO_FLOOR; s->voids--; s->floors++; }
  s->ring = g; s->fx0 = g * 16; s->fy0 = g * 16; s->fx1 = g * 16 + rw; s->fy1 = g * 16 + rh;
  CtDioHazeColour(s->fog);
  s->mood = st->mood;
  if (st->mood) {   /* V8: a dark of the room's own colour -- its mean (every 7th texel), a third as bright, a cool lift */
    const size_t nt = (size_t)C * R * 256; unsigned long sum[3] = { 0, 0, 0 }; size_t cnt = 0;
    for (size_t i = 0; i < nt; i += 7) { for (int c = 0; c < 3; c++) sum[c] += in->rgb[i * 3 + c]; cnt++; }
    static const float lift[3] = { 6, 9, 16 };
    for (int c = 0; c < 3; c++) { float m = cnt ? (float)sum[c] / cnt : 0; float o = m * 0.30f + lift[c]; s->fog[c] = (uint8_t)(o > 255 ? 255 : o); }
  }
  *room = r1; *ring = g;
  return 1;
}
/* Reuse the scene and its expanded textures only when every geometry input
 * is identical. Animated tiles, palette changes, priority/collision changes,
 * V5 keep cells, battles and style changes all invalidate as needed. */
static inline int CtDioSceneFor(const CtDioFrameIn *in, const CtDioStyle *st, CtDioWork *wk, const uint8_t *keep,
                                CtDioRoom *room, int *ring) {
  CtDioRoom r0 = { in->rgb, in->prio, in->shape, keep, in->cols, in->rows, 0, 0, 0, 0 };
  CtDioSceneCache *c=wk->sceneCache;
  if (!c) return CtDioSceneForUncached(in,st,wk,keep,room,ring);
  if (!CtDioRoomValid(&r0) || !CtDioStyleValid(st) || !wk->scene) { c->valid=0; return 0; }
  size_t cells=(size_t)in->cols*in->rows, pixels=cells*256;
  if (c->valid && c->cols==in->cols && c->rows==in->rows && c->cap==st->cap &&
      c->overhang==st->overhang && c->plinth==st->plinth && c->ringStyle==st->ring && c->stand==st->stand && c->standRows==st->standRows && c->mood==st->mood &&
      c->battle==in->battle && c->hasKeep==!!keep && c->xrgb==wk->xrgb &&
      c->xprio==wk->xprio && c->xshape==wk->xshape && c->xTexels==wk->xTexels &&
      !memcmp(c->shape,in->shape,cells) && (!keep || !memcmp(c->keep,keep,cells)) &&
      !memcmp(c->prio,in->prio,pixels) && !memcmp(c->rgb,in->rgb,pixels*3)) {
    *wk->scene=c->scene;
    *ring=c->scene.ring;
    *room=r0;
    if (*ring) *room=(CtDioRoom){wk->xrgb,wk->xprio,wk->xshape,NULL,
                               in->cols+2*(*ring),in->rows+2*(*ring),
                               *ring,*ring,*ring+in->cols,*ring+in->rows};
    c->hits++;
    return 1;
  }
  c->valid=0; c->misses++;
  if (!CtDioSceneForUncached(in,st,wk,keep,room,ring)) return 0;
  c->cols=in->cols; c->rows=in->rows; c->cap=st->cap; c->overhang=st->overhang;
  c->plinth=st->plinth; c->ringStyle=st->ring; c->stand=st->stand; c->standRows=st->standRows; c->mood=st->mood; c->battle=in->battle; c->hasKeep=!!keep;
  c->xrgb=wk->xrgb; c->xprio=wk->xprio; c->xshape=wk->xshape; c->xTexels=wk->xTexels;
  memcpy(c->shape,in->shape,cells);
  if (keep) memcpy(c->keep,keep,cells);
  memcpy(c->prio,in->prio,pixels);
  memcpy(c->rgb,in->rgb,pixels*3);
  c->scene=*wk->scene; c->valid=1;
  return 1;
}
/* 1: the frame is prepared (the scene, the sun, the figures); 0 and *why: keep the 2D frame */
static inline int CtDioFramePrep(const CtDioFrameIn *in, const CtDioStyle *st0, CtDioWork *wk, const char **why) {
  static const char *dummy; if (!why) why = &dummy; *why = NULL;
#define CT_DIO_NO(r) do { *why = (r); return 0; } while (0)
  if (!in || !st0 || !wk || !in->m || !in->shown || !in->pic || !in->rgb || !in->prio || !in->shape) CT_DIO_NO("inputs");
  const CtMotFrame *m = in->m;
  const int w = in->w, H = CT_DIO_H, S = wk->scale, C = in->cols, R = in->rows, rw = C * 16, rh = R * 16;
  if (w < 256 || w > CT_DIO_W || m->w != w || C < 1 || C > CT_DIO_CELLS || R < 1 || R > CT_DIO_CELLS) CT_DIO_NO("size");
  if (S < 1 || S > CT_DIO_SCALE_MAX || wk->pixels < (size_t)w * S * H * S || !wk->rgb || !wk->depth || !wk->over ||
      !wk->small || !wk->scene || !wk->keep || !wk->figRgb || !wk->figA || wk->figN < 64) CT_DIO_NO("work");
  if (m->nspr < 0 || m->nspr > CT_MOT_MAXSPR || m->nspx < 0 || m->nspx > CT_MOT_MAXSPX) CT_DIO_NO("sprites");
  if (!isfinite(in->camX) || !isfinite(in->camY) || fabsf(in->camX) > 8192 || fabsf(in->camY) > 8192) CT_DIO_NO("camera");
  const float cx = in->camX - in->ox, cy = in->camY - in->oy;      /* picture -> room */
  /* (a fight: the arena is the room, but an effect may draw on it -- a spell's
   *  layer, a flash. Where the picture's arena is not the room's texel, the
   *  game's own pixels stay, as for any overlay; a mostly changed arena is the
   *  effect's whole screen: the caller keeps the 2D frame) */
  wk->arenaOverN = 0;
  if (in->battle && wk->arenaOver) {
    int arena = 0;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; wk->arenaOver[i] = 0;
        if ((m->own[i] & 0x7f) >= CT_MOT_SPR || m->own[i] == CT_MOT_FIXED || (in->blank && y >= 211)) continue;
        int rx = CtDioFloorI(x + cx), ry = CtDioFloorI(y + cy);
        if (rx < 0 || ry < 0 || rx >= rw || ry >= rh) continue;
        arena++;
        const uint8_t *tp = in->rgb + ((size_t)ry * rw + rx) * 3, *sp = in->shown + i * 3;
        int d = 0;
        for (int c = 0; c < 3; c++) {
          int e = in->bright >= 15 ? tp[c] : in->bright <= 0 ? 0 : tp[c] * in->bright / 15;
          d |= abs(sp[c] - e) > 6;
        }
        if (d) { wk->arenaOver[i] = 1; wk->arenaOverN++; }
      }
    if (arena && wk->arenaOverN * 10 > arena * 6) CT_DIO_NO("arenafx");
  }
  /* The sprites: each one's foot, and the box of its texels (an OAM entry
   * without an object stands at the bottom centre of what it drew). */
  int bx0[CT_MOT_MAXSPR], by0[CT_MOT_MAXSPR], bx1[CT_MOT_MAXSPR], by1[CT_MOT_MAXSPR], cnt[CT_MOT_MAXSPR], grp[CT_MOT_MAXSPR];
  float footX[CT_MOT_MAXSPR], footY[CT_MOT_MAXSPR], footZ[CT_MOT_MAXSPR]; int prop[CT_MOT_MAXSPR], obj[CT_MOT_MAXSPR];
  for (int i = 0; i < m->nspr; i++) {
    bx0[i] = by0[i] = 1 << 20; bx1[i] = by1[i] = -(1 << 20); cnt[i] = 0; grp[i] = i;
    int key = m->sprKey[i];
    obj[i] = in->battle ? (key >= 0x30000 && key < 0x30100) : (key >= 0 && key < 0x10000);
  }
  for (int k = 0; k < m->nspx; k++) {
    int i = (m->spx[k].own & 0x7f) - CT_MOT_SPR;
    if (i < 0 || i >= m->nspr) CT_DIO_NO("spriteown");
    if (m->spx[k].hole) continue;
    int x = m->spx[k].x, y = m->spx[k].y;
    if (x < bx0[i]) { bx0[i] = x; } if (x > bx1[i]) { bx1[i] = x; } if (y < by0[i]) { by0[i] = y; } if (y > by1[i]) { by1[i] = y; } cnt[i]++;
  }
  /* One object is drawn as several OAM pieces, each recorded with the same
   * key: they share one foot and one size. Pieces of no object that touch
   * share one foot (a balloon, a sparkle). */
  for (int i = 0; i < m->nspr; i++) {
    if (!obj[i]) continue;
    for (int j = 0; j < i; j++) if (grp[j] == j && obj[j] && m->sprKey[j] == m->sprKey[i]) { grp[i] = j; break; }
    int g = grp[i];
    if (g != i && cnt[i]) {
      if (!cnt[g]) { bx0[g] = bx0[i]; by0[g] = by0[i]; bx1[g] = bx1[i]; by1[g] = by1[i]; }
      if (bx0[i] < bx0[g]) { bx0[g] = bx0[i]; } if (bx1[i] > bx1[g]) { bx1[g] = bx1[i]; }
      if (by0[i] < by0[g]) { by0[g] = by0[i]; } if (by1[i] > by1[g]) { by1[g] = by1[i]; }
      cnt[g] += cnt[i];
    }
  }
  for (int i = 0; i < m->nspr; i++) {
    if (!cnt[i] || obj[i]) continue;
    for (int j = 0; j < i; j++) {
      if (!cnt[j] || obj[j]) continue;
      if (bx0[i] > bx1[j] + 1 || bx0[j] > bx1[i] + 1 || by0[i] > by1[j] + 1 || by0[j] > by1[i] + 1) continue;
      int a = i, b = j; while (grp[a] != a) a = grp[a]; while (grp[b] != b) b = grp[b];
      if (a != b) { int lo = a < b ? a : b, hi = a < b ? b : a; grp[hi] = lo;
        if (bx0[hi] < bx0[lo]) { bx0[lo] = bx0[hi]; } if (bx1[hi] > bx1[lo]) { bx1[lo] = bx1[hi]; }
        if (by0[hi] < by0[lo]) { by0[lo] = by0[hi]; } if (by1[hi] > by1[lo]) { by1[lo] = by1[hi]; } cnt[lo] += cnt[hi]; }
    }
  }
  /* V6: the scene does not follow the sprites (a cell a person walks into no longer drops flat under them, and
   * the model holds still while anything moves); V5 kept such cells flat a frame at a time */
  const int v6 = CtDioStyleV6(st0);
  memset(wk->keep, 0, (size_t)C * R);
  for (int i = 0; i < m->nspr; i++) {
    footZ[i] = 0; prop[i] = 0;
    int g = i; while (grp[g] != g) g = grp[g];
    if (!cnt[g]) { footX[i] = footY[i] = -1; continue; }
    float fx = obj[i] ? m->sprX[i] + in->sprDX - in->ox : (bx0[g] + bx1[g] + 1) * 0.5f + cx;
    float fy = obj[i] ? m->sprY[i] + in->sprDY - in->oy : (float)(by1[g] + 1) + cy;
    footX[i] = fx; footY[i] = fy;
    /* A small object (a plate, a pot) sits on what it stands on; a person
     * standing in a blocked cell (behind a counter) keeps that cell flat (V5). */
    prop[i] = by1[g] - by0[g] < 20;
    int kx = (int)floorf(fx / 16), ky = (int)floorf((fy - 1) / 16);
    if (!v6 && obj[i] && !prop[i] && kx >= 0 && kx < C && ky >= 0 && ky < R) wk->keep[ky * C + kx] = 1;
  }
  wk->fr.in = *in; wk->fr.st = *st0;
  CtDioStyle *st = &wk->fr.st;
  /* V6: the scene of a room is built once (CtDioSceneFor) and kept while the room is the same; outdoors the
   * world goes on past the room's edges (a ring of its edge strips) and fades into the haze */
  int ring = 0;
  CtDioRoom room;
  if (!CtDioSceneFor(in, st, wk, v6 ? NULL : wk->keep, &room, &ring)) CT_DIO_NO("scene");
  const CtDioScene *scene = wk->scene;
  const float R16 = ring * 16.0f;
  if (ring) {                                   /* everything below is in the ringed room's texels */
    wk->fr.in.rgb = room.rgb; wk->fr.in.prio = room.prio; wk->fr.in.shape = room.shape;
    wk->fr.in.cols = room.cols; wk->fr.in.rows = room.rows; wk->fr.in.ox = in->ox - ring * 16; wk->fr.in.oy = in->oy - ring * 16;
    for (int i = 0; i < m->nspr; i++) if (footX[i] >= 0 && footY[i] >= 0) { footX[i] += R16; footY[i] += R16; }
  }
  wk->fr.room = room;
  const int Cx = room.cols, Rx = room.rows, rwx = Cx * 16, rhx = Rx * 16;
  const float cxx = cx + R16, cyx = cy + R16;   /* picture -> (ringed) room */
  for (int i = 0; i < m->nspr; i++) {
    if (!prop[i] || footX[i] < 0 || footY[i] < 0 || footX[i] >= rwx || footY[i] >= rhx) continue;
    int c = (int)floorf((footY[i] - 1) / 16) * Cx + (int)floorf(footX[i] / 16);
    if (c >= 0 && c < Cx * Rx && scene->kind[c] == CT_DIO_BOX) footZ[i] = scene->h[c];
  }
  const int bw = w * S, bh = H * S;
  CtDioView view = { wk->rgb, wk->depth, (size_t)bw * bh * 3, (size_t)bw * bh, bw, bh, 0, 0, 0, 0, 0, 0, { 1, 1, 1 },
                     wk->over, (size_t)bw * bh, S, NULL, 0, 0, NULL };
  float tx = cxx + w * 0.5f, ty = cyx + H * 0.5f;
  /* V6: the near ground is big and the far ground small, so the picture's lower rows and its sides near the
   * bottom show less than the 2D picture did. Where the game's own camera stops at a room's edge and the lead
   * walks on toward it, the camera follows the lead enough to keep it in the part of the picture that shows. */
  if (st->follow && !in->battle && isfinite(in->leadX) && isfinite(in->leadY)) {
    float lx = in->leadX - in->ox + R16, ly = in->leadY - in->oy + R16;
    float dy = ly - ty, dx = lx - tx;
    const float south = H * 0.22f, north = H * 0.34f, side = w * 0.30f;
    if (dy > south) ty += dy - south; else if (dy < -north) ty += dy + north;
    if (dx > side) tx += dx - side; else if (dx < -side) tx += dx + side;
  }
  if (!CtDioViewSetup(&view, st, tx, ty)) CT_DIO_NO("view");
  /* The figures, as bitmaps (a group's texels; the one the picture shows wins a place two pieces share) */
  int nf = 0; size_t used = 0; int figG[CT_DIO_FIGMAX], figX0[CT_DIO_FIGMAX], figY0[CT_DIO_FIGMAX];
  for (int i = 0; i < m->nspr && nf < CT_DIO_FIGMAX; i++) {
    if (grp[i] != i || !cnt[i] || footX[i] < 0 || footY[i] < 0 || footX[i] >= rwx || footY[i] >= rhx) continue;
    int fw = bx1[i] - bx0[i] + 1, fh = by1[i] - by0[i] + 1;
    if (fw < 1 || fh < 1 || fw > 256 || fh > CT_DIO_H || used + (size_t)fw * fh > wk->figN) continue;
    figG[nf] = i; figX0[nf] = bx0[i]; figY0[nf] = by0[i];
    wk->fr.fig[nf].w = fw; wk->fr.fig[nf].h = fh; wk->fr.fig[nf].at = used;
    memset(wk->figA + used, 0, (size_t)fw * fh);
    used += (size_t)fw * fh; nf++;
  }
  int figOf[CT_MOT_MAXSPR];
  for (int i = 0; i < m->nspr; i++) {
    int g = i; while (grp[g] != g) g = grp[g]; figOf[i] = -1;
    for (int q = 0; q < nf; q++) if (figG[q] == g) { figOf[i] = q; break; }
  }
  for (int k = 0; k < m->nspx; k++) {
    if (m->spx[k].hole) continue;
    int i = (m->spx[k].own & 0x7f) - CT_MOT_SPR, q = figOf[i];
    if (q < 0) continue;
    int x = m->spx[k].x, y = m->spx[k].y, fi = x - figX0[q], fj = y - figY0[q];
    if (fi < 0 || fj < 0 || fi >= wk->fr.fig[q].w || fj >= wk->fr.fig[q].h) continue;
    size_t at = wk->fr.fig[q].at + (size_t)fj * wk->fr.fig[q].w + fi;
    int shownHere = x >= 0 && x < w && y >= 0 && y < H && m->own[(size_t)y * w + x] == m->spx[k].own;
    if (wk->figA[at] == 2 && !shownHere) continue;
    wk->figA[at] = shownHere ? 2 : 1;
    wk->figRgb[at * 3] = m->spx[k].r; wk->figRgb[at * 3 + 1] = m->spx[k].g; wk->figRgb[at * 3 + 2] = m->spx[k].b;
  }
  /* (shown in front: only the texels the original drew in front of the foreground keep that power) */
  for (int q = 0; q < nf; q++)
    for (int j = 0; j < wk->fr.fig[q].h; j++)
      for (int i2 = 0; i2 < wk->fr.fig[q].w; i2++) {
        size_t at = wk->fr.fig[q].at + (size_t)j * wk->fr.fig[q].w + i2;
        if (wk->figA[at] != 2) continue;
        int x = figX0[q] + i2, y = figY0[q] + j;
        if (!(x >= 0 && x < w && y >= 0 && y < H && (m->own[(size_t)y * w + x] & CT_MOT_FRONT))) wk->figA[at] = 1;
      }
  for (int q = 0; q < nf; q++) {
    int g = figG[q];
    wk->fr.fig[q].ax = footX[g] - (figX0[q] + cxx); wk->fr.fig[q].ay = footY[g] - (figY0[q] + cyx);
    wk->fr.fig[q].fx = footX[g]; wk->fr.fig[q].fy = footY[g]; wk->fr.fig[q].fz = footZ[g];
    wk->fr.fig[q].thick = prop[g] && !obj[g] ? (st->voxel > 1 ? st->voxel - 1 : st->voxel) : st->voxel;
    wk->fr.fig[q].contact = st->shadow && cnt[g] >= 8 && !prop[g] && obj[g];
    wk->fr.fig[q].ghost = st->ghost && cnt[g] >= 8 && !prop[g] && obj[g];
  }
  wk->fr.nf = nf;
  /* the sun: what stands (boxes, what floats, each figure's columns), swept */
  CtDioSunDirty dirty;
  CtDioSunCache *sunCache = wk->sceneCache ? &wk->sceneCache->sunCache : NULL;
  CtDioSun *sun = NULL;
  if (st->sun && wk->sun) {
    int ok = sunCache ? CtDioSunCachedBegin(wk->sun,scene,Cx,Rx,st,sunCache,&dirty)
                      : CtDioSunBegin(wk->sun,scene,Cx,Rx,st);
    if (ok) sun = wk->sun;
  }
  if (sun) {
    for (int q = 0; q < nf; q++) {
      int g = figG[q]; if (prop[g] && !obj[g]) continue;
      for (int i2 = 0; i2 < wk->fr.fig[q].w; i2++) {
        int top = -1;
        for (int j = 0; j < wk->fr.fig[q].h; j++) if (wk->figA[wk->fr.fig[q].at + (size_t)j * wk->fr.fig[q].w + i2]) { top = j; break; }
        if (top < 0) continue;
        float ht = wk->fr.fig[q].ay - top; if (ht < 1) continue;
        float sx = footX[g] + (i2 - wk->fr.fig[q].ax) + 0.5f;
        if (sunCache) CtDioSunCachedColumn(sun,&dirty,sx,footY[g] - 1.0f,footZ[g] + ht);
        else CtDioSunColumn(sun,sx,footY[g] - 1.0f,footZ[g] + ht);
      }
    }
    if (sunCache) CtDioSunCachedSweep(sun,&dirty);
    else CtDioSunSweep(sun);
  }
  view.sun = sun; wk->fr.sun = sun; wk->fr.view = view;
  wk->outW = bw; wk->outH = bh;
  return 1;
#undef CT_DIO_NO
}
/* Draw the prepared frame's rows y0..y1 (of the big picture): bands of one
 * frame touch disjoint rows, so they may be drawn at once on several threads. */
static inline int CtDioFrameBand(CtDioWork *wk, int y0, int y1) {
  CtDioView v = wk->fr.view;
  if (y0 < 0) { y0 = 0; }
  if (y1 > v.h) { y1 = v.h; }
  if (y1 <= y0) return 1;
  size_t off = (size_t)y0 * v.w;
  v.rgb = wk->rgb + off * 3; v.depth = wk->depth + off; v.over = wk->over + off;
  v.rgb_bytes = (size_t)(y1 - y0) * v.w * 3; v.depth_count = v.over_count = (size_t)(y1 - y0) * v.w;
  v.fullH = v.h; v.y0 = y0; v.h = y1 - y0;
  v.fig = NULL;
  if (wk->fig && wk->sharp && wk->fr.st.tilt) { v.fig = wk->fig + off; memset(v.fig, 0, (size_t)v.w * v.h); }
  if (!CtDioRender(&v, &wk->fr.room, wk->scene, &wk->fr.st)) return 0;
  for (int q = 0; q < wk->fr.nf; q++)
    if (wk->fr.fig[q].contact) CtDioShadow(&v, wk->fr.fig[q].fx, wk->fr.fig[q].fy, wk->fr.fig[q].fz);
  for (int q = 0; q < wk->fr.nf; q++) {
    CtDioFig fig = { wk->fr.fig[q].w, wk->fr.fig[q].h, wk->fr.fig[q].ax, wk->fr.fig[q].ay,
                     wk->figRgb + wk->fr.fig[q].at * 3, wk->figA + wk->fr.fig[q].at };
    CtDioFigureDraw(&v, &fig, wk->fr.fig[q].fx, wk->fr.fig[q].fy, wk->fr.fig[q].fz, wk->fr.fig[q].thick, wk->fr.sun,
                    wk->fr.fig[q].ghost);
  }
  /* V6: distance haze -- outdoors what is far fades into the sky's haze, indoors into the room's dark */
  if (wk->fr.st.haze) {
    const CtDioScene *sc = wk->scene;
    uint8_t fog[3]; float mx;
    if (sc->ring) { memcpy(fog, sc->fog, 3); mx = 0.80f; } else { memcpy(fog, sc->back, 3); mx = 0.45f; }
    const float D = v.f / (float)(v.scale ? v.scale : 1), dA = 1.4f * D, dB = 3.6f * D;
    size_t n = (size_t)v.w * v.h;
    /* R05: most of a picture is nearer than the haze begins (1 / iz <= dA), and the division only said so. A
     * float division is correctly rounded, so 1.0f / iz never grows with iz: there is one smallest iz that passes
     * `1.0f / iz <= dA`, found here by that very test; at or above it a pixel is skipped as it was, below it the
     * division is made as before. (No such number found in a few steps: every pixel takes the division.) */
    float izNear = INFINITY;
    if (dA > 0 && isfinite(dA)) {
      float z = 1.0f / dA; int steps = 0;
      while (!(1.0f / z <= dA) && steps < 16) { z = nextafterf(z, INFINITY); steps++; }
      while (z > 0 && 1.0f / nextafterf(z, 0.0f) <= dA && steps < 16) { z = nextafterf(z, 0.0f); steps++; }
      if (steps < 16 && 1.0f / z <= dA && !(1.0f / nextafterf(z, 0.0f) <= dA)) izNear = z;
    }
    for (size_t i = 0; i < n; i++) {
      float iz = v.depth[i]; if (iz <= 0 || iz >= izNear) continue;
      float d = 1.0f / iz; if (d <= dA) continue;
      float f = (d - dA) / (dB - dA); if (f > 1) f = 1; f *= mx;
      for (int c = 0; c < 3; c++) v.rgb[i * 3 + c] = (uint8_t)(v.rgb[i * 3 + c] + (fog[c] - v.rgb[i * 3 + c]) * f);
    }
  }
  /* A door's fade dims the diorama the way the original dims its picture
   * (the same per-channel rule), so the scene stays 3D through it. */
  const int bright = wk->fr.in.bright;
  if (bright < 15 && !wk->fr.st.tilt) {
    size_t n3 = (size_t)v.w * v.h * 3;
    uint8_t dim[256];                 /* R05: the rule once a byte value, not once a byte */
    for (int c = 0; c < 256; c++) dim[c] = bright <= 0 ? 0 : (uint8_t)(c * bright / 15);
    for (size_t i = 0; i < n3; i++) v.rgb[i] = dim[v.rgb[i]];
  }
  return 1;
}
/* The overlays and the game-size picture; returns the big picture. */
static inline const uint8_t *CtDioFrameFinish(CtDioWork *wk) {
  const CtDioFrameIn *in = &wk->fr.in; const CtMotFrame *m = in->m;
  const int w = in->w, H = CT_DIO_H, S = wk->scale, bw = w * S, bh = H * S;
  CtDioView view = wk->fr.view;
  if (wk->fr.st.tilt && wk->tmp) {
    float sx, sy, iz, fy = bh * 0.5f;
    if (CtDioProject(&view, in->leadX - in->ox, in->leadY - in->oy, 0, &sx, &sy, &iz)) fy = sy - 12 * S;
    const int spare = wk->fig && wk->sharp && wk->pixels >= (size_t)bw * bh;
    if (spare) memcpy(wk->sharp, wk->rgb, (size_t)bw * bh * 3);
    CtDioTiltShift(&view, fy, wk->tmp, wk->pixels * 3);
    if (spare)       /* the world goes soft, the figures on it stay sharp (the mod's lens leaves its subjects alone too) */
      for (size_t i = 0; i < (size_t)bw * bh; i++) if (wk->fig[i]) memcpy(wk->rgb + i * 3, wk->sharp + i * 3, 3);
    if (in->bright < 15) {
      size_t n3 = (size_t)bw * bh * 3;
      for (size_t i = 0; i < n3; i++) wk->rgb[i] = in->bright <= 0 ? 0 : (uint8_t)(wk->rgb[i] * in->bright / 15);
    }
  }
  /* All screen-fixed overlays stay where the game drew them (scaled by
   * whole pixels); the IRQ's blank lines at the bottom stay blank. */
  for (int y = 0; y < H; y++)
    for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x;
      const uint8_t *sp = in->shown + i * 3, *mp = in->pic + i * 3;
      int over = m->own[i] == CT_MOT_FIXED && !m->world[i];
      if (over) {
        over = 0;
        for (int c = 0; c < 3; c++) { int d = in->bright >= 15 ? mp[c] : in->bright <= 0 ? 0 : mp[c] * in->bright / 15; over |= sp[c] != d; }
      } else if (in->battle && (m->own[i] & 0x7f) < CT_MOT_SPR && wk->arenaOver) over = wk->arenaOver[i];
      if ((in->blank && y >= 211) || over)
        for (int yy = 0; yy < S; yy++)
          for (int xx = 0; xx < S; xx++) memcpy(wk->rgb + ((size_t)(y * S + yy) * bw + x * S + xx) * 3, sp, 3);
    }
  /* At native resolution the final pixels already are the game-size picture.
   * Preserve the overlay pass above, but avoid a redundant per-pixel average. */
  if (S == 1) {
    memcpy(wk->small, wk->rgb, (size_t)w * H * 3);
    return wk->rgb;
  }
  /* the same picture at the game's size (what the probes and the recorders read) */
  /* R05: the mean of S x S pixels, S known in each loop -- the same sums and the same whole division, without a
   * division instruction three times a pixel */
  if (S == 2) {
    for (int y = 0; y < H; y++) {
      const uint8_t *r0 = wk->rgb + (size_t)(y * 2) * bw * 3, *r1 = r0 + (size_t)bw * 3;
      uint8_t *o = wk->small + (size_t)y * w * 3;
      for (int x = 0; x < w; x++, r0 += 6, r1 += 6, o += 3)
        for (int c = 0; c < 3; c++) o[c] = (uint8_t)(((unsigned)r0[c] + r0[c + 3] + r1[c] + r1[c + 3]) / 4u);
    }
    return wk->rgb;
  }
  if (S == 3) {
    for (int y = 0; y < H; y++) {
      const uint8_t *r0 = wk->rgb + (size_t)(y * 3) * bw * 3, *r1 = r0 + (size_t)bw * 3, *r2 = r1 + (size_t)bw * 3;
      uint8_t *o = wk->small + (size_t)y * w * 3;
      for (int x = 0; x < w; x++, r0 += 9, r1 += 9, r2 += 9, o += 3)
        for (int c = 0; c < 3; c++)
          o[c] = (uint8_t)(((unsigned)r0[c] + r0[c + 3] + r0[c + 6] + r1[c] + r1[c + 3] + r1[c + 6] + r2[c] + r2[c + 3] + r2[c + 6]) / 9u);
    }
    return wk->rgb;
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < w; x++) {
      unsigned acc[3] = { 0, 0, 0 };
      for (int yy = 0; yy < S; yy++)
        for (int xx = 0; xx < S; xx++) {
          const uint8_t *p = wk->rgb + ((size_t)(y * S + yy) * bw + x * S + xx) * 3;
          acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2];
        }
      uint8_t *o = wk->small + ((size_t)y * w + x) * 3;
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)(acc[c] / (unsigned)(S * S));
    }
  return wk->rgb;
}
/* One frame on one thread: prepare, draw every row, finish. */
static inline const uint8_t *CtDioDrawFrame(const CtDioFrameIn *in, const CtDioStyle *st0, CtDioWork *wk, const char **why) {
  if (!CtDioFramePrep(in, st0, wk, why)) return NULL;
  if (!CtDioFrameBand(wk, 0, wk->outH)) { if (why) *why = "render"; return NULL; }
  return CtDioFrameFinish(wk);
}

#endif
