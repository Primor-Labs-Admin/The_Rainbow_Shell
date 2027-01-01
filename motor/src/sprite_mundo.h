// sprite_mundo.h -- a mod (picture only): the party's little figures on the overworld drawn from new art at 4x.
//
// CT_SPRITES_MUNDO=<folder> with mundo.txt and RGBA PNGs of the mod's own art:
//     escala 4                                    the art's scale: 4 (pixels per game pixel)
//     celula W H OX OY                            the cell in game pixels and the object's place inside it (the feet)
//     folha NAME.png                              the sheet the next lines read (cells left to right, top to bottom)
//     parado HERO DIR CELL                        HERO 0-6 (Crono, Marle, Lucca, Robo, Frog, Ayla, Magus); DIR 0 up, 1 down,
//                                                 2 left, 3 right (the game's own order)
//     anda HERO DIR CELL N T                      N cells in a row (from CELL), T game frames each, around while it walks
//     ocioso HERO CELL                            2 cells in a row (from CELL): the pose the game turns to when nobody has
//                                                 pressed anything for 240 frames, in the game's own steps; optional
//     quadro ANIM CELL [N T]                      the Epoch and its shadow, the ferry, the gulls, the whirlpool: the cell for the animation step
//                                                 the game holds at C3:ANIM (hex: the address of its `04` step); with N T, N cells in a
//                                                 row (from CELL), T game frames each, around (the whirlpool: the game only turns its colours)
// `celula` holds for the lines after it (each sheet may have its own). A hero is replaced only when all four directions have
// both lines, and a step of the Epoch only when it is listed; the others keep the game's own pixels. The game state
// never sees any of this: field.c owRasterNative draws the art where it redraws the overworld at 4x.
#ifndef CT_SPRITE_MUNDO_H
#define CT_SPRITE_MUNDO_H
#include <stdint.h>
#define CT_SPRMUNDO_SCALE 4
#define CT_SPRMUNDO_MAX 32                         // the party's three, the Epoch and its shadow, the ferry, the gulls
typedef struct CtSprMundoArt { const uint8_t* rgba; int stride, w, h, ox, oy; } CtSprMundoArt;   // stride in pixels; w, h: game pixels
typedef struct CtSprMundoObj {
  int key, pri, math, ord, x, y;                   // the object (world.h's key), its OBJ priority, 1 = its palette takes the
                                                   // colour math (PPU: OBJ palettes 4-7), its place in the OAM's order
  CtSprMundoArt art;                               // and on the screen (game pixels)
} CtSprMundoObj;
int  CtSprMundoOn(void);                           // 1 = a folder is loaded (read once)
int  CtSprMundoHas(int hero);
// The cell for the animation step at C3:`anim`; rgba NULL = none listed (the game's own pixels).
CtSprMundoArt CtSprMundoFrame(int anim, uint32_t tick);
// The cell object `key` shows this game frame (called once a frame for each hero on the screen). anim: the animation step the
// game holds for it at C3 (its idle scripts, ids A2-A4, choose the `ocioso` cell).
CtSprMundoArt CtSprMundoStep(int key, int hero, int dir, int walking, int anim, uint32_t tick);
#endif
