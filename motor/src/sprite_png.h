// sprite_png.h -- The Rainbow Shell, D2: the field sprites as editable indexed PNGs, overlaid on ct_assets.dat by name.
//
// tools/ctsprites.py extrair writes, beside the user's ct_assets.dat, sprites/folhas/<name>.png (one 8-bit indexed PNG
// per graphics sheet: 8x8 tiles, 16 per row, the sheet's palette) and sprites/indice.txt (which container entries each
// sheet feeds). When the container is opened, the layers below are read in order and every entry they touch is
// rebuilt in memory (the file on disk never changes):
//   1. <dat dir>/sprites/folhas/<name>.png             the extracted sheets (unaltered: the container comes out equal)
//   2. <dat dir>/sprites_editados/folhas/<name>.png    the user's edits, whole sheets (palette too, if the sheet owns it)
//   3. each dir of CT_SPRITES_MODS (';' separated): folhas/<name>.png as a DIFFERENCE (index 16 = keep the pixel; the
//      palette is not touched) and novos.txt + novos/<name>.png: new sprites (up to 32x32), ids from 0x10000 in order.
// A sheet's pixels go to every place the engine reads them from: the graphics source (the LZ stream, type 36, for an
// NPC; the ROM table, type 37, for a party member -- the OAM renderer's VRAM is fed from these) and the decoded tiles of
// each type-15 sprite drawn from it (the sheet drawer, menus). CT_SPRITES=0 turns it all off; CT_SPRITES_DIR moves 1.
#ifndef CT_SPRITE_PNG_H
#define CT_SPRITE_PNG_H
#include <stdint.h>
#include "assets.h"

// Called by CtAssetsOpen after a container is loaded. Returns applied resources (0 = off, -1 = selected profile refused).
int CtSpritesOverlay(CtAssets* a, const char* datPath);
// The id a mod's new sprite got (CT_ASSET_SPRITE / CT_ASSET_SPRITEANIM), or -1.
int CtSpriteNewId(const char* name);
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
int CtSpritesRegistryDigest(const CtAssets* a,uint8_t out[32]);
#endif
// Decode an indexed PNG (bit depth 1/2/4/8): *idx = w*h indices (malloc'd), pal = up to 256 RGB, *npal its count.
// Returns 1 on success.
int CtPngReadRgba(const char* path, int* w, int* h, uint8_t** rgba);   // 8-bit RGBA, not interlaced: w*h*4 bytes (malloc'd); or WebP (X.webp where X.png is not there)
int CtArteTem(const char* path);   // that file, or its .webp, is there
int CtPngReadIndexed(const char* path, int* w, int* h, uint8_t** idx, uint8_t pal[768], int* npal);

#endif
