// mapa_25d.h -- a mod (HD-World, a test): the overworld in redrawn art standing in blocks, each art pixel at its height.
// Picture only: the game never sees it.
//
// CT_MAPA_25D=<folder> with mapa.txt and RGBA PNGs of the mod's own art, 2 or 4 art pixels a map pixel
// (what MARCAS.txt's size says):
//     regiao LOC X Y TERRENO.png OBJETOS.png MARCAS.txt [AGUA.png]
//     plano LOC X Y ARTE.png MARCAS.txt         the flat map instead, 4 art pixels a map pixel, alpha 0 = the game's own;
//                                                 what stands before whom, the clouds and the window stay the game's
//     mini X.png                                  (before the regions it belongs to) the same world at a quarter of its size: the minimap's
//     nuvens X.png HASH                           the clouds over it, 4 points a pixel, colour and how solid; HASH: owNuvens, field.c
//     cor I R G B                                 the palette's colour I when the art was drawn
// LOC: the world's location (hex); X Y: the region's corner in map pixels (multiples of 16). In TERRENO the alpha is the
// height in 1/8 map pixels (what one walks on: land, bridge, pier); in OBJETOS it is 1 + the height, 0 = nothing there.
// MARCAS.txt: `marcas W H` in 16 x 16 blocks and one hash a block of the map's own tile words: a block the game changed is
// left to another region over the same place, if one has that hash (a place before and after an event), else to the game's own
// pixels, lying flat, as is everything outside the regions.
// AGUA: the red of each TERRENO pixel names the palette colour it follows (0 = none): the game moves the sea by changing
// those, and the art takes the same change. 128 + n and 160 + n (n 0-31): between the four colours 36-39 and 40-43 in turn,
// eight steps each, so that a wave has no edge.
// A point of the flat picture at (x,y) and height h is seen from 45 degrees: seen from afar the two pictures agree.
#ifndef CT_MAPA_25D_H
#define CT_MAPA_25D_H
#include <stdint.h>
typedef struct { const uint8_t* rgba; int w, h, stride; double x, y, foot, midx; int scale, over; double low; } CtMapaBody;   // x, y, foot, midx: screen
                                                   // place in game pixels; scale: its pixels a game pixel; over: 1 above it all, 2 also held to the screen; low: its lowest drawn row, where it
                                                   // stands (the Epoch's place is its middle: by that alone the ground hid its lower half)
typedef uint16_t (*CtMapaChip)(const void* ctx, int bg, int col, int row);     // the map's tile word at an 8 x 8 cell
typedef struct { int x, y, w, h; const uint8_t* rgba; const uint8_t* some; } CtMapaChao;   // the game's own ground (map pixels), alpha 0 = not
                                                   // needed; some (or NULL): which of its 16 x 16 blocks are needed
int CtMapa25On(void);
#define CT_MAPA_PLANO 4                             // art pixels a map pixel in a flat region
int CtMapaPlanoHas(int loc);
// The flat art of a 16 x 16 block (its corner's pixel, RGBA; *stride in pixels), NULL = the game's own.
const uint8_t* CtMapaPlanoBlock(int loc, int bx, int by, CtMapaChip chip, const void* ctx, int* stride);
// How far the game moved palette colour i since the art was drawn (0 when it has no `cor`).
void CtMapaCorDelta(const uint8_t (*pal)[3], int16_t d[256][3]);
int CtMapa25Has(int loc);
// Before a picture's first CtMapa25Block: the art round the camera is asked for (read on other threads), the far one let go.
// A region still on its way shows the game's own ground. CT_MAPA_ESPERA=1 waits for it (tests).
void CtMapa25Near(int loc, double camX, double camY, int w);
// The minimap's 4 x 4 points of a block (RGBA, rows CT_MAPA_MINI_W apart), or NULL: the game changed it, or there is no such art.
#define CT_MAPA_MINI_W 384
const uint8_t* CtMapa25Mini(int loc, int bx, int by, CtMapaChip chip, const void* ctx);
const uint8_t* CtMapa25Nuvens(uint32_t hash, int* w, int* h);
int CtMapa25Block(int loc, int bx, int by, CtMapaChip chip, const void* ctx);  // 1 = the art holds this 16 x 16 block
// out: RGB, w*k x 224*k. camX/camY: the map place of the picture's corner.
int CtMapa25Draw(int loc, const CtMapaChao* g, double camX, double camY, const CtMapaBody* b, int nb, const uint8_t (*pal)[3], int w, int k, uint8_t* out);
#endif
