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

#define CT_DIO_CELLS 64          /* cells per side, at most (a map is <= 64 x 64 tiles) */
#define CT_DIO_W 544             /* widest picture */
#define CT_DIO_H 224

typedef struct {
  float pitch;     /* camera elevation in degrees (40..75): 90 would be straight down */
  float fov;       /* vertical field of view in degrees (16..50) */
  int cap;         /* tallest box, texels (16..64) */
  int overhang;    /* height of the floating foreground, texels (0 = off, else 16..48) */
  int light;       /* 0 neutral, 1 warm, 2 cool */
  int tilt;        /* 1 = miniature (tilt-shift) blur away from the focus band */
  int shadow;      /* 1 = soft shadow under each sprite */
} CtDioStyle;

/* The three looks offered to the producer (a creative decision, not final):
 * 0 "Maquete" (55 degrees, neutral light), 1 "Miniatura" (48 degrees, warm
 * light, the miniature blur), 2 "Vista do alto" (64 degrees, cool light). */
static inline CtDioStyle CtDioStylePreset(int k) {
  CtDioStyle s;
  switch (k) {
    case 1:  s.pitch = 48; s.fov = 32; s.cap = 40; s.overhang = 32; s.light = 1; s.tilt = 1; s.shadow = 1; break;
    case 2:  s.pitch = 64; s.fov = 26; s.cap = 24; s.overhang = 24; s.light = 2; s.tilt = 0; s.shadow = 1; break;
    default: s.pitch = 55; s.fov = 28; s.cap = 32; s.overhang = 32; s.light = 0; s.tilt = 0; s.shadow = 1; break;
  }
  return s;
}
static inline int CtDioStyleValid(const CtDioStyle *s) {
  return s && isfinite(s->pitch) && s->pitch >= 40 && s->pitch <= 75 && isfinite(s->fov) && s->fov >= 16 &&
         s->fov <= 50 && s->cap >= 16 && s->cap <= 64 && (s->overhang == 0 || (s->overhang >= 16 && s->overhang <= 48)) &&
         s->light >= 0 && s->light <= 2 && (s->tilt == 0 || s->tilt == 1) && (s->shadow == 0 || s->shadow == 1);
}

/* One room, already cut to the scroll mask: rgb/prio are (cols*16) x (rows*16). */
typedef struct {
  const uint8_t *rgb;       /* RGB24 */
  const uint8_t *prio;      /* 1 byte a texel: nonzero = a priority-1 foreground texel */
  const uint8_t *shape;     /* collision shape a cell (1 = full solid) */
  const uint8_t *keep;      /* optional: nonzero = keep this cell flat (an object stands in it) */
  int cols, rows;
} CtDioRoom;

/* The scene the room is read as, a cell each. */
enum { CT_DIO_FLOOR = 0, CT_DIO_BOX = 1, CT_DIO_VOID = 2, CT_DIO_OVER = 3 };
typedef struct {
  uint8_t kind[CT_DIO_CELLS * CT_DIO_CELLS];
  uint8_t h[CT_DIO_CELLS * CT_DIO_CELLS];         /* a box's height (texels) */
  uint8_t top[CT_DIO_CELLS * CT_DIO_CELLS];       /* the first row of the box's run (cells) */
  uint8_t bot[CT_DIO_CELLS * CT_DIO_CELLS];       /* the last row of the box's run (cells) */
  int boxes, voids, overs, floors;
  uint8_t back[3];                                 /* the backdrop's colour (black when the room shows none) */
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
} CtDioView;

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
  return dark >= 240 && same >= 200;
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
  int walk = 0, over = 0;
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
        walk++;
        if (st->overhang && CtDioCellPrio(r, x, y) >= 96) { s->kind[i] = CT_DIO_OVER; over++; }
      }
    }
  /* A room whose whole foreground is priority 1 (the layer used as the floor)
   * is not overhangs: keep it on the ground. */
  if (over * 5 > walk * 2)
    for (int i = 0; i < C * R; i++) if (s->kind[i] == CT_DIO_OVER) s->kind[i] = CT_DIO_FLOOR;
  for (int x = 0; x < C; x++)
    for (int y = 0; y < R;) {
      if (s->kind[y * C + x] != CT_DIO_BOX) { y++; continue; }
      int y0 = y; while (y < R && s->kind[y * C + x] == CT_DIO_BOX) y++;
      int back = y0 == 0 || s->kind[(y0 - 1) * C + x] == CT_DIO_VOID;
      int wall = back ? (y - y0 < 3 ? y - y0 : 3) : 0;
      if (wall) CtDioRunSet(s, C, x, y0, y0 + wall, CtDioRunHeight(wall, st->cap, 1));
      if (y0 + wall < y) CtDioRunSet(s, C, x, y0 + wall, y, CtDioRunHeight(y - y0 - wall, st->cap, 0));
    }
  s->back[0] = (uint8_t)(backCol >> 16); s->back[1] = (uint8_t)(backCol >> 8); s->back[2] = (uint8_t)backCol;
  for (int i = 0; i < C * R; i++)
    switch (s->kind[i]) {
      case CT_DIO_BOX: s->boxes++; break; case CT_DIO_VOID: s->voids++; break;
      case CT_DIO_OVER: s->overs++; break; default: s->floors++; break;
    }
  return 1;
}

/* ---- the camera ---- */
/* (tx, ty): the ground point the original screen centres, in room texels. At
 * that point one texel across is one pixel, as in the original picture. */
static inline int CtDioViewSetup(CtDioView *v, const CtDioStyle *st, float tx, float ty) {
  if (!v || !CtDioStyleValid(st) || !v->rgb || !v->depth || v->w < 1 || v->w > CT_DIO_W || v->h < 1 ||
      v->h > CT_DIO_H || v->rgb_bytes < (size_t)v->w * v->h * 3 || v->depth_count < (size_t)v->w * v->h ||
      CtDioOverlap(v->rgb, v->rgb_bytes, v->depth, v->depth_count * sizeof(float)) || !isfinite(tx) || !isfinite(ty) ||
      fabsf(tx) > 4096 || fabsf(ty) > 4096) return 0;
  if (v->over && (v->over_count < (size_t)v->w * v->h || CtDioOverlap(v->over, v->over_count, v->rgb, v->rgb_bytes) ||
                  CtDioOverlap(v->over, v->over_count, v->depth, v->depth_count * sizeof(float)))) return 0;
  const float rad = 3.14159265f / 180.0f;
  v->sp = sinf(st->pitch * rad); v->cp = cosf(st->pitch * rad);
  v->f = (v->h * 0.5f) / tanf(st->fov * 0.5f * rad);
  float D = v->f;                 /* one texel = one pixel at the target */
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
} CtDioPaint;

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

static inline void CtDioTri(CtDioView *v, const CtDioPaint *p, const float s[3][5]) {
  /* s[k] = { sx, sy, 1/z, u/z, v/z } */
  float minx = fminf(s[0][0], fminf(s[1][0], s[2][0])), maxx = fmaxf(s[0][0], fmaxf(s[1][0], s[2][0]));
  float miny = fminf(s[0][1], fminf(s[1][1], s[2][1])), maxy = fmaxf(s[0][1], fmaxf(s[1][1], s[2][1]));
  if (maxx < 0 || maxy < 0 || minx >= v->w || miny >= v->h) return;
  float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
  if (fabsf(area) < 1e-6f) return;
  int x0 = (int)fmaxf(0, floorf(minx)), x1 = (int)fminf(v->w - 1, ceilf(maxx));
  int y0 = (int)fmaxf(0, floorf(miny)), y1 = (int)fminf(v->h - 1, ceilf(maxy));
  float ia = 1.0f / area;
  /* w0 = A0 x + B0 y + C0 (and w1), stepped along each row */
  float A0 = (s[1][1] - s[2][1]) * ia, B0 = (s[2][0] - s[1][0]) * ia;
  float C0 = (s[1][0] * s[2][1] - s[2][0] * s[1][1]) * ia;
  float A1 = (s[2][1] - s[0][1]) * ia, B1 = (s[0][0] - s[2][0]) * ia;
  float C1 = (s[2][0] * s[0][1] - s[0][0] * s[2][1]) * ia;
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f, px0 = x0 + 0.5f;
    float w0 = A0 * px0 + B0 * py + C0, w1 = A1 * px0 + B1 * py + C1;
    for (int x = x0; x <= x1; x++, w0 += A0, w1 += A1) {
      float w2 = 1.0f - w0 - w1;
      if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) continue;
      float iz = w0 * s[0][2] + w1 * s[1][2] + w2 * s[2][2];
      size_t at = (size_t)y * v->w + x;
      if (iz <= v->depth[at]) continue;
      float u = (w0 * s[0][3] + w1 * s[1][3] + w2 * s[2][3]) / iz;
      float t = (w0 * s[0][4] + w1 * s[1][4] + w2 * s[2][4]) / iz;
      int tu = (int)floorf(u), tv = (int)floorf(t);
      if (tu < 0) tu = 0; else if (tu >= p->tw) tu = p->tw - 1;
      if (tv < 0) tv = 0; else if (tv >= p->th) tv = p->th - 1;
      size_t ti = (size_t)tv * p->tw + tu;
      float k = p->shade;
      if (p->mode == 3) {
        for (int ch = 0; ch < 3; ch++) {
          float o = p->flat[ch] * k * v->tint[ch];
          v->rgb[at * 3 + ch] = (uint8_t)(o > 255 ? 255 : o);
        }
        v->depth[at] = iz; if (v->over) v->over[at] = 0; continue;
      }
      if (p->mode == 1) { if (!p->prio[ti]) continue; }
      else if (p->mode == 2 && p->prio[ti]) {
        /* What lies under a floating thing was never drawn: take the floor
         * beside it, in its shade (a balloon or a sign floats once, not
         * twice). A wide canopy keeps its own art, darker. */
        size_t alt = CtDioBeside(p, ti, tu);
        if (alt != (size_t)-1) { ti = alt; k *= 0.80f; } else k *= 0.58f;
      }
      else if (p->mode == 0 && p->kind && p->prio[ti] && p->kind[(size_t)(tv >> 4) * p->kc + (tu >> 4)] == CT_DIO_OVER) {
        /* a box's top reads the art north of it: what floats there is drawn
         * once, floating, not also painted on the top */
        size_t alt = CtDioBeside(p, ti, tu);
        if (alt != (size_t)-1) ti = alt;
      }
      if (p->aoV >= 0) { float d = t - p->aoV; if (d >= 0 && d < 8) k *= 0.62f + 0.38f * d / 8.0f; }
      const uint8_t *c = p->tex + ti * 3;
      for (int ch = 0; ch < 3; ch++) {
        float o = c[ch] * k * v->tint[ch];
        v->rgb[at * 3 + ch] = (uint8_t)(o > 255 ? 255 : o);
      }
      v->depth[at] = iz;
      if (v->over) v->over[at] = p->mode == 1;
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
    s[k][1] = v->h * 0.5f - v->f * cam[k][1] * iz;
    s[k][2] = iz; s[k][3] = cam[k][3] * iz; s[k][4] = cam[k][4] * iz;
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

/* Draw the room. The buffer starts at the backdrop colour, empty (depth 0). */
static inline int CtDioRender(CtDioView *v, const CtDioRoom *r, const CtDioScene *s, const CtDioStyle *st) {
  if (!v || !CtDioRoomValid(r) || !s || !CtDioStyleValid(st) || !v->rgb || !v->depth || v->f <= 0) return 0;
  size_t n = (size_t)v->w * v->h;
  for (size_t i = 0; i < n; i++) memcpy(v->rgb + i * 3, s->back, 3);
  memset(v->depth, 0, n * sizeof(float));
  if (v->over) memset(v->over, 0, n);
  int C = r->cols, R = r->rows, tw = C * 16, th = R * 16;
  CtDioPaint paint = { r->rgb, r->prio, tw, th, 1.0f, 0, { 0, 0, 0 }, -1.0f, s->kind, C };
  /* floors (and the floor under an overhang) */
  for (int y = 0; y < R; y++)
    for (int x = 0; x < C; x++) {
      int i = y * C + x, k = s->kind[i];
      if (k != CT_DIO_FLOOR && k != CT_DIO_OVER) continue;
      float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
      paint.mode = k == CT_DIO_OVER ? 2 : 0; paint.shade = 1.0f;
      paint.aoV = (y > 0 && s->kind[i - C] == CT_DIO_BOX) ? Y0 : -1.0f;
      CtDioQuad(v, &paint, X0, Y0, 0, X0, Y0, X1, Y0, 0, X1, Y0, X1, Y1, 0, X1, Y1, X0, Y1, 0, X0, Y1);
    }
  paint.aoV = -1.0f;
  /* boxes: one front face and one top a run, a side where the neighbour is lower */
  for (int x = 0; x < C; x++)
    for (int y = 0; y < R; y++) {
      int i = y * C + x;
      if (s->kind[i] != CT_DIO_BOX) continue;
      float h = s->h[i], X0 = x * 16.f, X1 = X0 + 16;
      float ty0 = s->top[i] * 16.f, yb = (s->bot[i] + 1) * 16.f, vtop = yb - h;
      if (vtop < ty0) vtop = ty0;
      /* The top keeps the art's own scale: ground row g at height h shows
       * texel row g - h (the 3/4 view the art was drawn in). Its back part,
       * which the original view never showed, so continues what lies north
       * of the run: the floor behind a table, a terrace's upper ground, the
       * backdrop behind a room's wall. */
      if (y == s->bot[i]) {
        paint.mode = 0; paint.shade = 0.80f;
        CtDioQuad(v, &paint, X0, yb, 0, X0, yb, X1, yb, 0, X1, yb, X1, yb, h, X1, vtop, X0, yb, h, X0, vtop);
        paint.shade = 1.0f;
        CtDioQuad(v, &paint, X0, ty0, h, X0, ty0 - h, X1, ty0, h, X1, ty0 - h, X1, yb, h, X1, yb - h, X0, yb, h, X0, yb - h);
      }
      /* sides, a cell at a time (the neighbour's height can change down the
       * run): the top's edge texel column */
      float Y0 = y * 16.f, Y1 = Y0 + 16, va = Y0 - h, vb = Y1 - h;
      paint.shade = 0.64f;
      for (int side = 0; side < 2; side++) {
        int nx = side ? x + 1 : x - 1;
        float hn = (nx >= 0 && nx < C && s->kind[y * C + nx] == CT_DIO_BOX) ? s->h[y * C + nx] : 0;
        if (hn >= h) continue;
        float ex = side ? X1 : X0, eu = side ? X1 - 0.5f : X0 + 0.5f;
        CtDioQuad(v, &paint, ex, Y0, hn, eu, va, ex, Y1, hn, eu, vb, ex, Y1, h, eu, vb, ex, Y0, h, eu, va);
      }
    }
  /* overhangs: the priority texels float at the style's height, a texel row
   * for a texel row shifted south by it (the 3/4 view they were drawn in) */
  if (st->overhang) {
    float H = (float)st->overhang;
    paint.mode = 1; paint.shade = 0.96f;
    for (int y = 0; y < R; y++)
      for (int x = 0; x < C; x++) {
        if (s->kind[y * C + x] != CT_DIO_OVER) continue;
        float X0 = x * 16.f, X1 = X0 + 16, Y0 = y * 16.f, Y1 = Y0 + 16;
        CtDioQuad(v, &paint, X0, Y0 + H, H, X0, Y0, X1, Y0 + H, H, X1, Y0, X1, Y1 + H, H, X1, Y1, X0, Y1 + H, H, X0, Y1);
      }
  }
  return 1;
}

/* Project a room point; returns 0 behind the camera. */
static inline int CtDioProject(const CtDioView *v, float x, float y, float z, float *sx, float *sy, float *iz) {
  float cx, cy, cz; CtDioToCam(v, x, y, z, &cx, &cy, &cz);
  if (cz < 2.0f) return 0;
  *iz = 1.0f / cz; *sx = v->w * 0.5f + v->f * cx * *iz; *sy = v->h * 0.5f - v->f * cy * *iz;
  return 1;
}
/* A soft shadow on the ground under a foot. */
static inline void CtDioShadow(CtDioView *v, float fx, float fy, float fz) {
  float sx, sy, iz; if (!CtDioProject(v, fx, fy, fz, &sx, &sy, &iz)) return;
  float k = v->f * iz, rx = 7.0f * k, ry = 7.0f * k * v->sp * 0.55f + 0.5f;
  int x0 = (int)floorf(sx - rx), x1 = (int)ceilf(sx + rx), y0 = (int)floorf(sy - ry), y1 = (int)ceilf(sy + ry);
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < v->h; y++)
    for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < v->w; x++) {
      float dx = (x + 0.5f - sx) / rx, dy = (y + 0.5f - sy) / ry, d = dx * dx + dy * dy;
      if (d >= 1) continue;
      size_t at = (size_t)y * v->w + x;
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
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < v->h; y++)
    for (int x = x0 < 0 ? 0 : x0; x < x1 && x < v->w; x++) {
      size_t at = (size_t)y * v->w + x;
      if (zt <= v->depth[at] && !(front && v->over && v->over[at])) continue;
      if (zt > v->depth[at]) v->depth[at] = zt;
      if (v->over) v->over[at] = 0;
      for (int c = 0; c < 3; c++) {
        float o = rgb[c] * v->tint[c];
        v->rgb[at * 3 + c] = (uint8_t)(o > 255 ? 255 : o);
      }
    }
}
/* The miniature look: rows blur more the farther they are from the band
 * around focusY. Uses tmp (w*h*3 bytes). */
static inline void CtDioTiltShift(CtDioView *v, float focusY, uint8_t *tmp, size_t tmp_bytes) {
  size_t n = (size_t)v->w * v->h * 3;
  if (!tmp || tmp_bytes < n || CtDioOverlap(tmp, tmp_bytes, v->rgb, n)) return;
  int rad[CT_DIO_H];
  for (int y = 0; y < v->h; y++) {
    float d = fabsf(y + 0.5f - focusY) - 44.0f;
    int r = d <= 0 ? 0 : (int)(d / 22.0f) + 1;
    rad[y] = r > 3 ? 3 : r;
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
#endif
