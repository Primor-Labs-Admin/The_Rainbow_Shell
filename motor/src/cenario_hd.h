// cenario_hd.h -- a mod (HD-World): a room's own art in place of the map layers' pixels, at 4x, and its own walls.
//
// CT_CENARIO_HD=<folder> with cenario.txt:
//     igual SCENE OTHER...                  the other scenes have the very same map: they use SCENE's areas
//     area SCENE X Y MARKS.txt ART.png      the map place (game pixels); the art (1, 2 or 4 pixels a game pixel) and the
//                                           marks of the picture it was drawn for: "marcas W H" and one FNV-1a (64 bits,
//                                           hex) per 8x8 block, over the RGB of its pixels the art covers. The marks say
//                                           which picture the game is showing without carrying a pixel of it.
//     solido SCENE X,Y X,Y X,Y ...          a polygon (map pixels) the player's feet do not enter
//     luz SCENE S R G B                     the room's light on the characters drawn from art (sprite_hd.h): how much of their
//                                           colour stays, then each channel, in 256ths (256 256 256 256: as drawn)
// Several areas may cover the same place (the room with the curtain open / closed). A block of the frame whose mark is
// none of theirs keeps the game's own pixels. The polygons only add walls to the game's, for the player's own steps:
// scripted walks and the other characters use the game's grid, and a player already inside one is never held there.
// Without the folder nothing here runs.
#ifndef CT_CENARIO_HD_H
#define CT_CENARIO_HD_H
#include <stdint.h>
#include "scene.h"
int CtCenHdOn(void);
int CtCenHdFrame(int scene, const CtSceneLayers* L);     // the blocks of this frame; 0 = nothing of this scene to draw
// The art for one output row: map row y (of a layer w wide) at sub row sy of k (k <= 16); 0 = no art in it. Then the
// colour for map pixel x, sub pixel sx, or NULL (the game's own). The row's part is worked out once, not at every pixel.
enum { CT_CEN_AREAS = 192 };
typedef struct {
  const uint8_t* who;                          // the area of each map pixel in this row, from 1 (0: none)
  const uint8_t* art[CT_CEN_AREAS + 1]; int x0[CT_CEN_AREAS + 1], step[CT_CEN_AREAS + 1];   // that area's row of the art
  uint8_t at[CT_CEN_AREAS + 1][16];            // the byte of sub pixel sx
} CtCenHdRow;
int CtCenHdRowAt(CtCenHdRow* r, int w, int y, int sy, int k);
static inline const uint8_t* CtCenHdRowPixel(const CtCenHdRow* r, int x, int sx) {
  const int n = r->who[x];
  if (!n) return 0;
  const uint8_t* p = r->art[n] + (x - r->x0[n]) * r->step[n] + r->at[n][sx];
  return p[3] >= 128 ? p : 0;
}
// the light of the scene on its characters (S R G B, 256ths), or NULL: as drawn
const int* CtCenHdLight(int scene);
// 1 = map pixel (x,y) is a wall of the mod for a player whose feet are at map pixel (px,py)
int CtCenHdSolid(int scene, int x, int y, int px, int py);
// `livre SCENE X,Y X,Y ...` (only with the rooms in depth): the ground behind a piece, which the flat picture had to keep shut.
int CtCenHdOpen(int scene, int x, int y);
// (cenario_25d.h) the pieces of the room this frame shows, if map pixel (cx,cy) is in it and its picture is (all but) whole; 0 = none
int CtCenHdPieces(int scene, int cx, int cy, int* x, int* y, int* w);
// 1 = the map place (x, y) is in another room in pieces than the one at (ax, ay), the only one drawn: who stands there is not seen
int CtCenHdElsewhere(int ax, int ay, int x, int y);
// the file of the art map pixel (x,y) shows in this frame, or NULL
const char* CtCenHdArtAt(int x, int y);
void CtCenHdNear(int scene);                  // the game is loading that scene: its rooms in pieces start to come
#endif
