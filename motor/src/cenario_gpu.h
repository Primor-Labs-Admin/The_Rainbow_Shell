// cenario_gpu.h -- the pieces of a room (cenario_25d.h) drawn by the graphics card. Picture only, and optional: whatever the
// card cannot do answers 0 and cenario_25d.c draws the frame itself, as before.
//
// The card is reached without a window (EGL on Linux, a hidden one on Windows) and from a thread of its own, so that the
// host's window, its own renderer and the Abalone, which gets the picture as bytes, never notice.
// CT_GPU=0 turns it off; CT_GPU=forca also takes a card that is only a program (for tests).
#ifndef CT_CENARIO_GPU_H
#define CT_CENARIO_GPU_H
#include <stdint.h>
typedef struct { float x, d, h, u, v, bu, bv, bx, by, lum, cond; } CtGpuVert;       // (u, v less the piece's corner bu, bv; bx, by: its flat place's corner)
typedef struct { float x, y, iz, u, v; } CtGpuPt;                                   // (on the screen; the texel there)
typedef struct {
  const uint8_t* px; int w, h, stride, fixed;                                       // fixed: these bytes never change while the program runs
  const int* gain; int sat; const uint8_t* flat; const int8_t* row; int row0, rowE, rows;
  CtGpuPt p[2][4]; int over, under; float bias;
} CtGpuBody;
typedef struct {
  int set, W, H, k, w; uint64_t lightKey;
  const CtGpuVert* (*verts)(int set, int* n); const uint8_t* (*atlas)(int set, int* w, int* h);   // (asked for once a set)
  const uint8_t* (*sol)(int set, int* w, int* h, float* pos);                       // the sun's shade (RGBA, 128 = none), or NULL
  float cam[14]; const uint8_t* on; int nOn;                                        // cam: tx td rx rd ux ud uh fx fd fh cx cy F DIST
  const int16_t* light; int lw, lh;
  const int* mul; const int* add; const int16_t* dif;                               // (the wash over the room; dif: w x H/k)
  const CtGpuBody* b; int nb; int bright; int same;                                 // same: the room is the last one drawn
  uint8_t* out;                                                                     // where the picture goes; NULL: a buffer of the card's own
} CtGpuFrame;
// The whole picture, W * H pixels of 3 bytes, valid until the next call; NULL = not drawn.
const uint8_t* CtGpuDraw(const CtGpuFrame* f);

// The world map in blocks (mapa_25d.h): sheets of points, each with its height, and the things standing on them.
typedef struct {
  const uint8_t* c; int w, h, e, sub, hmax; double x0, y0;                          // c: RGBA, the alpha its height + sub (sub -1: flat, 0 = nothing); e points a map pixel;
  const uint8_t* ok; int bw; const uint8_t* ag;                                     // x0, y0: its corner from the camera's centre; ok: a byte a block; ag: a byte a point, the colour it follows
} CtGpuSheet;
typedef struct { const uint8_t* rgba; int w, h, stride, scale, over; double X0, Y0, q, z, up; } CtGpuFig;   // X0, Y0: its corner on the picture; q: picture pixels one of its own; z: how far its feet are; up: the feet's row
typedef struct { int W, H, k; double dist; const CtGpuSheet* s; int ns; const int16_t (*mv)[3]; const CtGpuFig* b; int nb; uint8_t* out; } CtGpuMap;   // s[0]: the game's own ground, new every frame; the others' c and ag never change
void* CtGpuMapBuild(const CtGpuSheet* s);                                           // which of its points are drawn, and how: on any thread; NULL = cannot
void CtGpuMapAdd(void* built);                                                      // (the drawing thread) from now on the card may draw that sheet
void CtGpuMapDrop(const uint8_t* c);                                                // (the drawing thread) the sheet's points are about to go
void CtGpuMapForget(void* built);                                                   // one that was never added
void CtGpuWarm(void);                                                              // open the card now, on its own thread: the first picture need not wait for it
int CtGpuMapDraw(const CtGpuMap* m);                                                // 1 = drawn in m->out
#endif
