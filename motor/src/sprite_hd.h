// sprite_hd.h -- a mod (picture only): whole HD frames in place of a field character's pixels.
//
// CT_SPRITES_HD=<folder> with hd.txt and RGBA PNGs of the mod's own art:
//     escala 4                                    the art's scale: 4 (pixels per game pixel)
//     celula W H OX OY                            the cell in game pixels and the actor's anchor inside it
//     folha NAME.png                              the sheet the next lines read (cells left to right, top to bottom)
//     quadro SPRITE FRAME CELL                    sprite id (0-6: Crono, Marle, Lucca, Robo, Frog, Ayla, Magus), its
//                                                 animation frame, and the cell that replaces it
//     anima SPRITE FRAME CELL N T LOOP            the same, with N cells in a row (from CELL) shown T game frames each while
//                                                 the game holds that frame; LOOP 1 = around again, 0 = stay on the last
// A frame without art keeps the game's own pixels. The game state never sees any of this: fieldnative.c draws the art when
// it redraws the frame at 4x, only where the pixels the game recorded for that object ARE that frame of that sprite.
// Without CT_SPRITES_HD (or with a folder that does not load) nothing changes.
#ifndef CT_SPRITE_HD_H
#define CT_SPRITE_HD_H
#include <stdint.h>
#include "assets.h"
#include "motion.h"

#define CT_SPRHD_SCALE 4
#define CT_SPRHD_CRIT 256             // FRAME + 256 in hd.txt: the art of that frame while its owner's attack is a critical hit
typedef struct CtSprHdFrame { const uint8_t* rgba; int stride; int w, h, ox, oy; int n, t, loop, cell, cols; } CtSprHdFrame;   // stride in pixels; w, h: game pixels

int  CtSprHdOn(void);                                    // 1 = a folder is loaded (read once)
void CtSprHdAssets(const CtAssets* a);                   // the container the original frames are compared with
const CtSprHdFrame* CtSprHdGet(int sprite, int frame);   // NULL = the game's own

// One object of a frame drawn from art. `last`: its last record in spx (the art is painted at that turn).
typedef struct CtSprHdObj {
  const CtSprHdFrame* fr; int last, tag;
  int x, y;                                              // the anchor on the picture, game pixels
  int gain[3];                                           // 256 = the art's colours; else the tint the game gives the sprite
  int8_t row[CT_MOT_H];                                  // per picture line: 1 behind the foreground, 2 in front, 0 hidden
} CtSprHdObj;
// The objects of `m` with art. of[i] (CT_MOT_MAXSPR) = 1 + index in out[] of the object draw tag i belongs to, 0 = none.
int CtSprHdObjects(const CtMotFrame* m, CtSprHdObj* out, int max, uint8_t* of);
#endif
