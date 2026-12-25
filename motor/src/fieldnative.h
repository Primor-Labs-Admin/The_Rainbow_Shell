// fieldnative.h -- the field's frames between, drawn natively from the map's layers and the sprites' own pixels
// (see fieldnative.c). A mod: only the frames between use it; the vanilla frame is the field compositor's.
#ifndef CT_FIELDNATIVE_H
#define CT_FIELDNATIVE_H
#include <stdint.h>
#include <stddef.h>
#include "motion.h"

// Draw the field at t (0..256) between `prev` and `cur` into `out` (RGB, w*k x 224*k). `fb` is the composed frame (w wide):
// its screen-fixed pixels are taken from it. cur->native must hold the map's layers (scene.h CtSceneLayers).
// Returns 0 when it cannot (no layers, another location, a jump): the caller draws the frame another way.
// What the field composes over the map's layers that the native drawer redraws too (cur->nativeFx, may be NULL):
//   - the iris window (window 1 taking BG1/BG2 off the screen, field.c fieldBgWindowRows): its rows, in view columns;
//   - the colour window (fieldColWindowRows): its rows and the math it applies inside them;
//   - the caption plane (BG3 as text, fieldBg3PlaneRow): its picture per priority, one period of its map, at the
//     frame's bg3X / bg3Y; the back cells show where the map shows its backdrop, the front ones over everything.
typedef struct CtFieldNativeFx {
  int viewX;                                   // the view's column 0 in the picture (the widescreen's left side)
  int irisOn; int16_t irisL[224], irisR[224];
  int colOn, colMath, colHalf; uint8_t colFix[3]; int16_t colL[224], colR[224];
  int capOn, capW, capH; uint8_t* capRgb[2]; uint8_t* capOpq[2];
  // (only with sprite_hd.h's art) the pixels where a sprite of priority p, top <= p < lvl, is the main pixel's operand
  // (field.c g_objSubMask / Top / Rgb), row by row as wide as the frame
  int rowOn; int16_t rowDx[224];               // BG3's own shift a picture row (the window wave, field.c g_bg3RowDx)
  int mixOn, mixSub, mixHalf; uint8_t mixLvl[CT_MOT_W * 224], mixTop[CT_MOT_W * 224], mixRgb[CT_MOT_W * 224 * 3];
} CtFieldNativeFx;

/* Optional per-output-subpixel metadata for the exact native draw. Buffers
 * are caller-owned, disjoint and sized for w*224*k*k pixels. sprite is a
 * 1-based index into cur->spx, zero for unavailable. This is visible
 * ownership evidence, NOT asset identity or replacement authorization.
 * lower_valid is 1 only for a resolved single-sprite lower RGB plane.
 * Callers must ignore all metadata on return 0. Static 2x/4x only. */
typedef struct CtFieldNativeCapture {
  uint32_t* sprite;
  uint8_t* lower_valid;
  uint8_t* lower_rgb;
  size_t pixel_count, lower_bytes;
} CtFieldNativeCapture;
int CtFieldRasterNativeCapture(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out, CtFieldNativeCapture* capture);

int CtFieldRasterNative(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out);
// (sprite_hd.h, a mod) A fight's frame at CT_SPRHD_SCALE with the party's art: the frame `fb` as composed, and where it
// shows the arena or a sprite, the arena (cur->canvas) with the sprites put down again in their order, the art in place of
// the pixels it stands for. 0 = no fight recorded, or nobody with art: the caller draws the frame another way.
int CtBattleRasterHd(const CtMotFrame* cur, const uint8_t* fb, int w, uint8_t* out);

#endif
