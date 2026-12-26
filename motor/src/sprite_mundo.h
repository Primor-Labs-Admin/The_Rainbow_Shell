// sprite_mundo.h -- a mod (picture only): the party's little figures on the overworld drawn from new art at 4x.
//
// CT_SPRITES_MUNDO=<folder> with mundo.txt and RGBA PNGs of the mod's own art:
//     escala 4                                    the art's scale: 4 (pixels per game pixel)
//     celula W H OX OY                            the cell in game pixels and the object's place inside it (the feet)
//     folha NAME.png                              the sheet the next lines read (cells left to right, top to bottom)
//     parado HERO DIR CELL                        HERO 0-6 (Crono, Marle, Lucca, Robo, Frog, Ayla, Magus); DIR 0 up, 1 down,
//                                                 2 left, 3 right (the game's own order)
//     anda HERO DIR CELL N T                      N cells in a row (from CELL), T game frames each, around while it walks
// A hero is replaced only when all four directions have both lines; the others keep the game's own pixels. The game state
// never sees any of this: field.c owRasterNative draws the art where it redraws the overworld at 4x.
#ifndef CT_SPRITE_MUNDO_H
#define CT_SPRITE_MUNDO_H
#include <stdint.h>
#define CT_SPRMUNDO_SCALE 4
#define CT_SPRMUNDO_MAX 3
typedef struct CtSprMundoArt { const uint8_t* rgba; int stride, w, h, ox, oy; } CtSprMundoArt;   // stride in pixels; w, h: game pixels
typedef struct CtSprMundoObj {
  int key, pri, ord, x, y;                         // the object (world.h's key), its OBJ priority, its place in the OAM's order
  CtSprMundoArt art;                               // and on the screen (game pixels)
} CtSprMundoObj;
int  CtSprMundoOn(void);                           // 1 = a folder is loaded (read once)
int  CtSprMundoHas(int hero);
// The cell object `key` shows this game frame (called once a frame for each hero on the screen).
CtSprMundoArt CtSprMundoStep(int key, int hero, int dir, int walking, uint32_t tick);
#endif
