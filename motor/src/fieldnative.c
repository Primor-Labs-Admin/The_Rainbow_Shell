// fieldnative.c -- the field's frames between, drawn natively (a mod: settings.h interpolate; see CLAUDE.md "Mods are
// outside the mandate"). Where the reprojection (motion.c CtMotRaster) shifts the composed frame's pixels, this redraws
// the frame at the moment t between two logic frames from its parts:
//   - the map's layers (scene.c CtFieldSceneLayers: BG1/BG2/BG3 x priority 0/1, one period each), sampled at the
//     camera's and each layer's scroll at t (CtMotFit's continuous offsets), with the bake's layer order, sub screen
//     and colour math, per output pixel;
//   - every pixel each sprite put down this frame (CtMotFrame.spx, in paint order; an occluder's hole clears what is
//     under it), at its object's place at t, hidden by the priority-1 foreground unless the pixel is in front of it;
//   - screen-fixed pixels (the box, the curtain, blank lines: CtMotSettle's FIXED) from the composed frame;
//   - the iris, the colour window and the caption plane when cur->nativeFx carries them (fieldnative.h).
#include "fieldnative.h"
#include "motion.h"
#include "scene.h"
#include "sprite_hd.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define BL1 1
#define BL2 2
#define BL3 4

static long fdiv(long a, long b) { long q = a / b; if ((a % b) && ((a < 0) != (b < 0))) q--; return q; }
static int wrapi(long v, int n) { long r = v % n; if (r < 0) r += n; return (int)r; }
static uint8_t dimc(uint8_t c, int bright) { return bright >= 15 ? c : bright <= 0 ? 0 : (uint8_t)(c * bright / 15); }

// An object's HD frame into the sprite plane (sprite_hd.h): over the sprites already there, in its lines' depth.
static void hdPaint(const CtSprHdObj* q, int W, int H, int dx, int dy, uint8_t* sp, uint8_t* spf, uint8_t* spp, uint8_t* spa, uint8_t* spr, uint8_t pal) {
  const int k = CT_SPRHD_SCALE; const CtSprHdFrame* fr = q->fr;
  const int X0 = (q->x - fr->ox) * k + dx, Y0 = (q->y - fr->oy + 1) * k + dy;
  for (int j = 0; j < fr->h * k; j++) {
    const int Y = Y0 + j, line = q->y - fr->oy + 1 + j / k;
    if ((unsigned)Y >= (unsigned)H) continue;
    const int f = q->row[line < 0 ? 0 : line >= CT_MOT_H ? CT_MOT_H - 1 : line];
    const uint8_t* s = fr->rgba + (size_t)j * fr->stride * 4;
    for (int i = 0; i < fr->w * k; i++, s += 4) {
      const int X = X0 + i, a = s[3];
      if (!a || (unsigned)X >= (unsigned)W) continue;
      const size_t p = (size_t)Y * W + X;
      if (!f) { if (a >= 128) spf[p] = 0; continue; }     // (behind the map here: it covers what is under it, as the game's)
      const int under = spf[p] ? spa[p] * (255 - a) / 255 : 0, all = a + under;
      for (int c = 0; c < 3; c++) {
        int v = s[c] * q->gain[c] >> 8; if (v > 255) v = 255;
        sp[p * 3 + c] = (uint8_t)(under ? (v * a + sp[p * 3 + c] * under + all / 2) / all : v);
      }
      if (a >= 128 || !spf[p]) { spf[p] = (uint8_t)f; spp[p] = pal; }
      spa[p] = (uint8_t)(all > 255 ? 255 : all); spr[p] = 1;
    }
  }
}

static int fieldRasterNative(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out, CtFieldNativeCapture* capture) {
  // Capture is a conservative presentation sidecar, never authorization.
  // Only whole-position, full-brightness, main-screen static frames qualify.
  if (capture) {
    if (!cur || !prev || !fb || !out || w<1 || w>CT_MOT_W || (k!=2 && k!=4) || t!=256 ||
        cur->nspx<0 || cur->nspx>CT_MOT_MAXSPX || cur->nspr<0 || cur->nspr>CT_MOT_MAXSPR ||
        prev->nspr<0 || prev->nspr>CT_MOT_MAXSPR) return 0;
    size_t n=(size_t)w*CT_MOT_H*k*k;
    if (!capture->sprite || !capture->lower_valid || !capture->lower_rgb ||
        capture->pixel_count<n || capture->lower_bytes<n*3) return 0;
    memset(capture->sprite,0,n*sizeof *capture->sprite);
    memset(capture->lower_valid,0,n);
    memset(capture->lower_rgb,0,n*3);
  }
  const CtSceneLayers* L = (const CtSceneLayers*)cur->native;
  if (!L || !cur->valid || !prev || !prev->valid || cur->scene != prev->scene || cur->w != w || prev->w != w || k < 1) return 0;
  int dcx = cur->camX - prev->camX, dcy = cur->camY - prev->camY;
  if (abs(dcx) > 32 || abs(dcy) > 32) return 0;
  const double tt = t / 256.0, back = 1.0 - tt;
  const int W = w * k, H = 224 * k;
  // the camera and the layers' own offsets at t, in 1/k pixels
  double cdx, cdy; CtMotCamShift(cur, prev, tt, dcx, dcy, &cdx, &cdy);   // (its continuous place: CtMotFit)
  double camXt = cur->camX + cdx, camYt = cur->camY + cdy;
  double o2x = cur->o2x - back * (cur->o2x - prev->o2x), o2y = cur->o2y - back * (cur->o2y - prev->o2y);
  double o3x = cur->o3x - back * (cur->o3x - prev->o3x), o3y = cur->o3y - back * (cur->o3y - prev->o3y);
  if (cur->qFrac && prev->qFrac && !g_ctMotNoFrac) {
    o2x = prev->q2x + (cur->q2x - prev->q2x) * tt; o2y = prev->q2y + (cur->q2y - prev->q2y) * tt;
    o3x = prev->q3x + (cur->q3x - prev->q3x) * tt; o3y = prev->q3y + (cur->q3y - prev->q3y) * tt;
  }
  if (fabs(o2x - cur->o2x) > 32 || fabs(o2y - cur->o2y) > 32) { o2x = cur->o2x; o2y = cur->o2y; }
  if (fabs(o3x - cur->o3x) > 32 || fabs(o3y - cur->o3y) > 32) { o3x = cur->o3x; o3y = cur->o3y; }
  // Every place at t follows one rule: the whole 1/k pixel under it on the map, floor(p * k). The screen shows map pixel
  // camXk / k + X / k, a layer its pixel at the camera plus its offset, an object its map place less the camera -- each
  // the floor of its own sum, so whatever moves together at t lands together (a layer held to the camera or to the
  // screen, an object standing on the map or walking with the camera). Rounding the parts apart would leave a layer
  // held to the screen a fraction off. At t = 256 and 1x this is the frame as composed.
  #define FLK(p) ((long)floor((p) * k + 1e-9))
  long camXk = FLK(camXt), camYk = FLK(camYt);
  long offXk[6], offYk[6];
  { const double ox[6] = { o3x, o2x, 0, o2x, 0, o3x }, oy[6] = { o3y, o2y, 0, o2y, 0, o3y };
    for (int i = 0; i < 6; i++) { offXk[i] = FLK(camXt + ox[i]); offYk[i] = FLK(camYt + oy[i]); } }
  // each object's shift at t (its place at t against where this frame drew it), in 1/k pixels
  int sx[128], sy[128];
  memset(sx, 0, sizeof sx); memset(sy, 0, sizeof sy);
  for (int i = 0; i < cur->nspr && i < 120; i++) {
    int j = 0; while (j < prev->nspr && prev->sprKey[j] != cur->sprKey[i]) j++;
    // (new, or a jump: at its map place, where the map is at t)
    sx[CT_MOT_SPR + i] = (int)-FLK(cdx); sy[CT_MOT_SPR + i] = (int)-FLK(cdy);
    if (j < prev->nspr) {
      int wx = cur->sprX[i] - prev->sprX[j], wy = cur->sprY[i] - prev->sprY[j];
      if (abs(wx) <= 32 && abs(wy) <= 32) {
        // (its map place at t, floor(sprX - back * wx), less the screen's at t, camXk, against where this frame drew it:
        // the whole pixels cancel)
        double sdx, sdy; CtMotSprShift(cur, i, prev, j, tt, wx, wy, &sdx, &sdy);
        sx[CT_MOT_SPR + i] = (int)(FLK(sdx) - FLK(cdx)); sy[CT_MOT_SPR + i] = (int)(FLK(sdy) - FLK(cdy));
      }
    }
  }
  #undef FLK
  // the sprites, in paint order, into their own plane: 0 none, 1 a sprite pixel, 2 one in front of the foreground
  static uint8_t* sp; static uint8_t* spf; static uint8_t* spp; static size_t spN;
  static uint8_t* spa; static uint8_t* spr; static size_t spaN;   /* spr: 1 = a colour before the sub pixel's math */            // (sprite_hd.h) the plane's cover, 255 where the game's pixels are
  CtSprHdObj hdo[16]; uint8_t hdOf[CT_MOT_MAXSPR]; int nhd = 0;
  if (spN < (size_t)W * H) {
    free(sp); free(spf); free(spp);
    sp = (uint8_t*)malloc((size_t)W * H * 3); spf = (uint8_t*)malloc((size_t)W * H); spp = (uint8_t*)malloc((size_t)W * H);
    spN = (sp && spf && spp) ? (size_t)W * H : 0;
  }
  if (!spN) return 0;
  memset(spf, 0, (size_t)W * H);
  if (!capture && k == CT_SPRHD_SCALE && CtSprHdOn()) {
    if (spaN < (size_t)W * H) { free(spa); free(spr); spa = (uint8_t*)malloc((size_t)W * H); spr = (uint8_t*)malloc((size_t)W * H); spaN = spa && spr ? (size_t)W * H : 0; }
    if (spaN) nhd = CtSprHdObjects(cur, hdo, 16, hdOf);
    if (nhd) memset(spa, 255, (size_t)W * H);
  }
  for (int n = 0; n < cur->nspx; n++) {
    int own = cur->spx[n].own, o = own & 0x7F;
    if (nhd && o >= CT_MOT_SPR && o < CT_MOT_SPR + CT_MOT_MAXSPR && hdOf[o - CT_MOT_SPR]) {   // the object's art, at its last pixel's turn
      const CtSprHdObj* q = &hdo[hdOf[o - CT_MOT_SPR] - 1];
      if (n == q->last) hdPaint(q, W, H, sx[CT_MOT_SPR + q->tag], sy[CT_MOT_SPR + q->tag], sp, spf, spp, spa, spr, cur->spx[n].pal);
      continue;
    }
    int X0 = cur->spx[n].x * k + sx[o], Y0 = cur->spx[n].y * k + sy[o];
    uint8_t f = cur->spx[n].hole ? 0 : (own & CT_MOT_FRONT) ? 2 : 1;
    for (int j = 0; j < k; j++) {
      int Y = Y0 + j; if ((unsigned)Y >= (unsigned)H) continue;
      for (int i = 0; i < k; i++) {
        int X = X0 + i; if ((unsigned)X >= (unsigned)W) continue;
        size_t q = (size_t)Y * W + X;
        // (in front of the foreground is per pixel, as the compositor's front mask: the sprite that wins it carries its
        // own priority, so a later priority-2 unit over a priority-3 one goes behind the foreground again; drawSprite)
        spf[q] = f; if (nhd) { spa[q] = 255; spr[q] = !cur->spx[n].mix; }
        if (capture) {
          capture->sprite[q] = f ? (uint32_t)n+1u : 0;
          capture->lower_valid[q] = f && !capture->lower_valid[q] ? 1 : 2;
        }
        if (f) { sp[q * 3] = cur->spx[n].r; sp[q * 3 + 1] = cur->spx[n].g; sp[q * 3 + 2] = cur->spx[n].b; spp[q] = cur->spx[n].pal; }
      }
    }
  }
  const int mainT = L->mainT, subT = L->subT, blend = L->blendEn, fgT = mainT | subT;
  static const uint8_t bitOf[6] = { BL3, BL2, BL1, BL2, BL1, BL3 };
  const int bright = cur->bright, wide = w > 256;
  int act[6];
  for (int i = 0; i < 6; i++) act[i] = ((mainT | subT) & bitOf[i]) != 0;
  // a still backdrop (field.c fieldWideStill): held to the picture -- its layer column at the view's column 0 (stillK) shown
  // at the picture's middle 256 (from stillA), in 1/k pixels -- and mirrored past them
  long stillK[6], stillA[6]; int still[6];
  for (int i = 0; i < 6; i++) {
    still[i] = bitOf[i] != BL1 && (L->still & bitOf[i]);
    long o = still[i] ? cur->camX + (bitOf[i] == BL2 ? cur->o2x : cur->o3x) : 0;
    stillK[i] = (o + L->viewX) * k; stillA[i] = (o + (w - 256) / 2) * k;
  }
  // the columns, once for every row: each layer's x, the 1x column, the scroll mask (the widescreen's sides)
  static int* tab; static size_t tabN;
  if (tabN < (size_t)W * 12) { free(tab); tab = (int*)malloc((size_t)W * 12 * sizeof(int)); tabN = tab ? (size_t)W * 12 : 0; }
  if (!tab) {
    if (capture) {
      size_t n=(size_t)W*H;
      memset(capture->sprite,0,n*sizeof *capture->sprite);
      memset(capture->lower_valid,0,n);
    }
    return 0;
  }
  int* x1T = tab + 6 * W; int* inT = tab + 7 * W; int* fxT = tab + 8 * W; int* fcT = tab + 9 * W;
  int* fx2T = tab + 10 * W; int* fc2T = tab + 11 * W;
  for (int X = 0; X < W; X++) {
    x1T[X] = X / k;
    long cx = fdiv(camXk + X, k);
    inT[X] = !wide || (cx >= cur->mx0 && cx < cur->mx1);
    // (the frame's own column showing map column cx: a world pixel the frame drew screen-fixed -- the widescreen
    //  margins, CtMotFrame.world -- is taken from there, so it moves with the camera at t)
    long xs = cx - cur->camX;
    fxT[X] = xs >= 0 && xs < w ? (int)xs : -1;
    fcT[X] = xs < 0 ? 0 : xs >= w ? w - 1 : (int)xs;   // (a side column the frame never drew -- the picture's edge at
                                                        //  t -- takes the frame's nearest)
    // (the margins' BG2 plane -- world 2 -- at BG2's place at t, not the camera's: the frame's column showing BG2's
    //  column there)
    long xs2 = fdiv(offXk[1] + X, k) - (cur->camX + cur->o2x);
    fx2T[X] = xs2 >= 0 && xs2 < w ? (int)xs2 : -1;
    fc2T[X] = xs2 < 0 ? 0 : xs2 >= w ? w - 1 : (int)xs2;
    for (int i = 0; i < 6; i++) {
      long u = offXk[i] + X;
      if (still[i]) { long p = 512L * k, s = ((u - stillA[i]) % p + p) % p; u = stillK[i] + (s < 256L * k ? s : p - 1 - s); }
      tab[i * W + X] = act[i] ? wrapi(fdiv(u, k), L->w[i]) : 0;
    }
  }
  // the iris, the colour window, the caption plane (the frame's own; the caption plane at its scroll at t)
  const CtFieldNativeFx* fx = (const CtFieldNativeFx*)cur->nativeFx;
  long capXk = 0, capYk = 0;
  if (fx && fx->capOn) {
    double bx = cur->bg3X - back * (cur->bg3X - prev->bg3X), by = cur->bg3Y - back * (cur->bg3Y - prev->bg3Y);
    if (cur->qFrac && prev->qFrac && !g_ctMotNoFrac) { bx = prev->qbx + (cur->qbx - prev->qbx) * tt; by = prev->qby + (cur->qby - prev->qby) * tt; }
    if (fabs(bx - cur->bg3X) > 32 || fabs(by - cur->bg3Y) > 32) { bx = cur->bg3X; by = cur->bg3Y; }
    capXk = (long)floor(bx * k + 1e-9); capYk = (long)floor(by * k + 1e-9);
  }
  int Y;
  #pragma omp parallel for schedule(dynamic, 16)
  for (Y = 0; Y < H; Y++) {
    int y1 = Y / k;
    const int rdx = fx && fx->rowOn && y1 < 224 ? fx->rowDx[y1] : 0;
    #define COL(i) (rdx && bitOf[i] == BL3 ? wrapi((long)tab[(i) * W + X] + rdx, L->w[i]) : tab[(i) * W + X])
    uint8_t* o = out + (size_t)Y * W * 3;
    const uint8_t* ownRow = cur->own + (size_t)y1 * w; const uint8_t* fbRow = fb + (size_t)y1 * w * 3;
    const uint8_t* lrow[6]; const uint8_t* crow[6];
    for (int i = 0; i < 6; i++) {
      int ly = wrapi(fdiv(offYk[i] + Y, k), L->h[i]);
      lrow[i] = L->rgb[i] + (size_t)ly * L->w[i] * 3; crow[i] = L->cov[i] + (size_t)ly * L->w[i];
    }
    const uint8_t* spRow = sp + (size_t)Y * W * 3; const uint8_t* spfRow = spf + (size_t)Y * W; const uint8_t* sppRow = spp + (size_t)Y * W;
    const int capY = fx && fx->capOn ? wrapi(fdiv(capYk + Y, k), fx->capH) : 0;
    const long ys = fdiv(camYk + Y, k) - cur->camY;    // (the frame's row showing this one's map row at t: the world pixels)
    const uint8_t* worldRow = ys >= 0 && ys < CT_MOT_H ? cur->world + (size_t)ys * w : NULL;
    const uint8_t* fbWorld = worldRow ? fb + (size_t)ys * w * 3 : NULL;
    const uint8_t* worldHere = cur->world + (size_t)y1 * w;
    const long ys2 = fdiv(offYk[1] + Y, k) - (cur->camY + cur->o2y);   // (...and BG2's row there: the margins' BG2 plane)
    const uint8_t* world2Row = ys2 >= 0 && ys2 < CT_MOT_H ? cur->world + (size_t)ys2 * w : NULL;
    const uint8_t* fbWorld2 = world2Row ? fb + (size_t)ys2 * w * 3 : NULL;
    for (int X = 0; X < W; X++, o += 3) {
      int x1 = x1T[X];
      size_t cq=(size_t)Y*W+X;
      uint32_t candidate=0;
      unsigned single=0;
      if (capture) {
        candidate=capture->sprite[cq]; single=capture->lower_valid[cq]==1;
        capture->sprite[cq]=0; capture->lower_valid[cq]=0;
      }
      if (worldRow && fxT[X] >= 0 && worldRow[fxT[X]] == 1) { memcpy(o, fbWorld + fxT[X] * 3, 3); continue; }
      if (world2Row && fx2T[X] >= 0 && world2Row[fx2T[X]] == 2) { memcpy(o, fbWorld2 + fx2T[X] * 3, 3); continue; }
      if (ownRow[x1] == CT_MOT_FIXED && !worldHere[x1]) { memcpy(o, fbRow + x1 * 3, 3); continue; }
      if (!inT[X] && worldRow && fxT[X] < 0 && worldRow[fcT[X]] == 1) { memcpy(o, fbWorld + fcT[X] * 3, 3); continue; }
      if (!inT[X] && world2Row && (fx2T[X] < 0 || world2Row[fx2T[X]] != 2) && world2Row[fc2T[X]] == 2) { memcpy(o, fbWorld2 + fc2T[X] * 3, 3); continue; }
      if (!inT[X] && worldHere[x1]) { memcpy(o, fbRow + x1 * 3, 3); continue; }   // (where the two planes meet: the frame's own)
      if (!inT[X]) {                                     // the widescreen's sides end at the scroll mask -- but for the layers
        const long mx = fdiv(camXk + X, k);           //   scrolling on their own (field.c fieldBeyondPixel)
        const uint8_t* ec = cur->edge[mx >= cur->mx0];
        uint8_t c[3] = { ec[0], ec[1], ec[2] };       // (left side's, right's -- none past the margins it ends at: L->cut)
        const int bey = mx < cur->mx0 ? ((L->cut & 1) && mx < L->cutL ? 0 : L->beyond & 0xFF)
                                      : ((L->cut & 2) && mx >= L->cutR ? 0 : (L->beyond >> 8) & 0xFF);
        if (bey) {
          int i = 5;
          for (; i >= 0; i--) if ((bey & bitOf[i]) && (mainT & bitOf[i]) && act[i] && crow[i][COL(i)]) break;
          if (i >= 0) memcpy(c, lrow[i] + COL(i) * 3, 3); else memcpy(c, L->backdrop, 3);
        }
        o[0] = dimc(c[0], bright); o[1] = dimc(c[1], bright); o[2] = dimc(c[2], bright);
        continue;
      }
      int cv[6];
      for (int i = 0; i < 6; i++) cv[i] = act[i] ? crow[i][COL(i)] : 0;
      const int xv = fx ? x1 - fx->viewX : 0, inView = xv >= 0 && xv < 256;
      // the iris: window 1 takes BG1 and BG2 off the screen inside its row
      const int iris = fx && fx->irisOn && y1 < 224 && xv >= fx->irisL[y1] && xv <= fx->irisR[y1];
      const int mT = iris ? mainT & ~(BL1 | BL2) : mainT, sT = iris ? subT & ~(BL1 | BL2) : subT;
      int mt = -1, st = -1, mtFull = -1;
      for (int i = 5; i >= 0; i--) if ((mainT & bitOf[i]) && cv[i]) { mtFull = i; break; }
      for (int i = 5; i >= 0; i--) if ((mT & bitOf[i]) && cv[i]) { mt = i; break; }
      if (sT) for (int i = 5; i >= 0; i--) if ((sT & bitOf[i]) && cv[i]) { st = i; break; }
      int mc = mt >= 0 ? bitOf[mt] : 0, sc = st >= 0 ? bitOf[st] : 0;
      uint8_t c[3];
      if (mt >= 0) memcpy(c, lrow[mt] + COL(mt) * 3, 3);
      if (sT) {
        if ((mc & blend) && sc) {
          const uint8_t* s = lrow[st] + COL(st) * 3;
          for (int ch = 0; ch < 3; ch++) {
            int d = c[ch] >> 3, v = s[ch] >> 3, r = L->subOp ? d - v : d + v;
            if (L->half) r >>= 1;
            if (r < 0) r = 0; if (r > 31) r = 31;
            c[ch] = (uint8_t)((r << 3) | (r >> 2));
          }
        } else if (!mc && sc && L->backEn) {             // the backdrop in the math takes the sub pixel (scene.c)
          const uint8_t* s = lrow[st] + COL(st) * 3;
          for (int ch = 0; ch < 3; ch++) {
            int d = L->backdrop[ch] >> 3, v = s[ch] >> 3, r = L->subOp ? d - v : d + v;
            if (L->half) r >>= 1;
            if (r < 0) r = 0; if (r > 31) r = 31;
            c[ch] = (uint8_t)((r << 3) | (r >> 2));
          }
        }
      }
      if (!mc && !(sT && sc && L->backEn)) memcpy(c, L->backdrop, 3);
      // the caption plane's back cells, where the map shows its backdrop (not inside the iris: the window's picture is
      // the map without BG1 / BG2)
      int capX = 0;
      if (fx && fx->capOn && inView) {
        capX = wrapi(fdiv(capXk + X, k), fx->capW);
        size_t ci = (size_t)capY * fx->capW + capX;
        if (!iris && mtFull < 0 && fx->capOpq[0][ci]) memcpy(c, fx->capRgb[0] + ci * 3, 3);
      }
      // a sprite, unless the priority-1 foreground (BG1 / BG2) is here and the pixel is not in front of it -- and, with
      // OBJ on the main screen, never over BG3's priority-1 pixel there, which is above every OBJ (BGMODE 09; field.c's
      // foreground pass). With OBJ on the sub screen alone the recorded pixel is already the mix the frame drew.
      int sprPal = 0xFF;
      int captureWinner=0;
      uint8_t lower[3];
      // (with the art: a sprite under a BG pixel that has the math is that pixel's operand, field.c spritePixels)
      long mi = -1;
      if (fx && fx->mixOn && spfRow[X]) {
        const int p = spfRow[X] == 2 ? 3 : 2;
        mi = ys >= 0 && ys < 224 && fxT[X] >= 0 ? ys * w + fxT[X] : (long)y1 * w + x1;
        if (!(p < fx->mixLvl[mi] && p >= fx->mixTop[mi])) mi = -1;
      }
      if (mi >= 0) {
        const size_t q = (size_t)Y * W + X; const int cover = nhd ? spa[q] : 255;
        for (int ch = 0; ch < 3; ch++) {
          int v = spRow[X * 3 + ch];
          if (nhd && spr[q]) {
            int d = fx->mixRgb[mi * 3 + ch] >> 3, r = fx->mixSub ? d - (v >> 3) : d + (v >> 3);
            if (fx->mixHalf) r >>= 1;
            if (r < 0) r = 0; if (r > 31) r = 31;
            v = (r << 3) | (r >> 2);
          }
          c[ch] = (uint8_t)((v * cover + c[ch] * (255 - cover) + 127) / 255);
        }
        if (cover >= 128) sprPal = sppRow[X];
      } else if (spfRow[X] && !(L->objMain && (mT & BL3) && cv[5])) {
        int fg = !iris && (((fgT & BL1) && cv[4]) || ((fgT & BL2) && cv[3]));
        if (spfRow[X] == 2 || !fg) {
          if (capture && candidate && bright==15 && L->objMain && !subT && !blend &&
              !cur->qFrac && !prev->qFrac && (!fx || (!fx->irisOn && !fx->colOn)) &&
              cur->spx[candidate-1].x==x1 && cur->spx[candidate-1].y==y1 &&
              ownRow[x1]==cur->spx[candidate-1].own) {
            captureWinner=1; memcpy(lower,c,3);
          }
          const int cover = nhd ? spa[(size_t)Y * W + X] : 255;
          if (cover == 255) memcpy(c, spRow + X * 3, 3);
          else for (int ch = 0; ch < 3; ch++) c[ch] = (uint8_t)((spRow[X * 3 + ch] * cover + c[ch] * (255 - cover) + 127) / 255);
          if (cover >= 128) sprPal = sppRow[X];
        }
      }
      if (fx && fx->capOn && inView) {                   // ...its front cells over everything
        size_t ci = (size_t)capY * fx->capW + capX;
        if (fx->capOpq[1][ci]) { memcpy(c, fx->capRgb[1] + ci * 3, 3); captureWinner=0; }
      }
      // the colour window: inside its row, the fixed colour added / subtracted where the pixel's layer has its math bit
      if (fx && fx->colOn && y1 < 224 && xv >= (fx->colL[y1] < 0 ? 0 : fx->colL[y1]) && xv <= (fx->colR[y1] > 255 ? 255 : fx->colR[y1])) {
        int on;
        if (sprPal != 0xFF) on = (fx->colMath & 0x10) && sprPal >= 4;
        else { int lay = mtFull >= 0 ? bitOf[mtFull] : 0; on = lay ? (fx->colMath & lay) != 0 : (fx->colMath & 0x20) != 0; }
        if (on)
          for (int ch = 0; ch < 3; ch++) {
            int c5 = c[ch] >> 3, r = (fx->colMath & 0x80) ? c5 - fx->colFix[ch] : c5 + fx->colFix[ch];
            if (fx->colHalf) r >>= 1;
            if (r > 31) r = 31;
            if (r < 0) r = 0;
            c[ch] = (uint8_t)((r << 3) | (r >> 2));
          }
      }
      o[0] = dimc(c[0], bright); o[1] = dimc(c[1], bright); o[2] = dimc(c[2], bright);
      if (captureWinner && !memcmp(o,fbRow+x1*3,3)) {
        capture->sprite[cq]=candidate;
        // Multiple sprite writes or holes require a separately resolved
        // underlying sprite plane. Never pretend the map is that plane.
        if (single) {
          capture->lower_valid[cq]=1;
          memcpy(capture->lower_rgb+cq*3,lower,3);
        }
      }
    }
  }
  return 1;
}

int CtFieldRasterNative(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out) {
  return fieldRasterNative(cur,prev,fb,w,t,k,out,NULL);
}
int CtFieldRasterNativeCapture(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out, CtFieldNativeCapture* capture) {
  if (!capture) return 0;
  return fieldRasterNative(cur,prev,fb,w,t,k,out,capture);
}

int CtBattleRasterHd(const CtMotFrame* cur, const uint8_t* fb, int w, uint8_t* out) {
  const int k = CT_SPRHD_SCALE, W = w * k, H = CT_MOT_H * k;
  if (!cur || !cur->valid || cur->native || cur->owNative || cur->scene != 0x20000 || cur->w != w || !cur->canvas || cur->cW < w || cur->cH < CT_MOT_H || !CtSprHdOn()) return 0;
  CtSprHdObj hdo[16]; uint8_t hdOf[CT_MOT_MAXSPR];
  const int nhd = CtSprHdObjects(cur, hdo, 16, hdOf);
  if (!nhd) return 0;
  static uint8_t *sp, *spf, *spp, *spa, *spr; static size_t N;
  if (N < (size_t)W * H) {
    free(sp); free(spf); free(spp); free(spa); free(spr); N = (size_t)W * H;
    sp = (uint8_t*)malloc(N * 3); spf = (uint8_t*)malloc(N); spp = (uint8_t*)malloc(N); spa = (uint8_t*)malloc(N); spr = (uint8_t*)malloc(N);
    if (!sp || !spf || !spp || !spa || !spr) { N = 0; return 0; }
  }
  memset(spf, 0, (size_t)W * H);
  for (int n = 0; n < cur->nspx; n++) {
    const int o = (cur->spx[n].own & 0x7F) - CT_MOT_SPR;
    if (o >= 0 && o < CT_MOT_MAXSPR && hdOf[o]) {          // the object's art, at its last pixel's turn
      const CtSprHdObj* q = &hdo[hdOf[o] - 1];
      if (n == q->last) hdPaint(q, W, H, 0, 0, sp, spf, spp, spa, spr, cur->spx[n].pal);
      continue;
    }
    if ((unsigned)cur->spx[n].x >= (unsigned)w || (unsigned)cur->spx[n].y >= CT_MOT_H) continue;
    for (int j = 0; j < k; j++) {
      size_t p = (size_t)(cur->spx[n].y * k + j) * W + (size_t)cur->spx[n].x * k;
      for (int i = 0; i < k; i++, p++) {
        spf[p] = cur->spx[n].hole ? 0 : 1; spa[p] = 255; spp[p] = cur->spx[n].pal; spr[p] = 0;
        sp[p * 3] = cur->spx[n].r; sp[p * 3 + 1] = cur->spx[n].g; sp[p * 3 + 2] = cur->spx[n].b;
      }
    }
  }
  const int bright = cur->bright;
  int Y;
  #pragma omp parallel for schedule(static)
  for (Y = 0; Y < H; Y++) {
    const int y = Y / k; uint8_t* o = out + (size_t)Y * W * 3;
    const uint8_t* own = cur->own + (size_t)y * w; const uint8_t* f = fb + (size_t)y * w * 3; const uint8_t* cv = cur->canvas + (size_t)y * cur->cW * 3;
    for (int X = 0; X < W; X++, o += 3) {
      const int x = X / k; const size_t p = (size_t)Y * W + X;
      if (own[x] == CT_MOT_FIXED || (!spf[p] && own[x] < CT_MOT_SPR)) { memcpy(o, f + x * 3, 3); continue; }
      const int a = spf[p] ? spa[p] : 0;
      for (int c = 0; c < 3; c++) o[c] = dimc((uint8_t)((sp[p * 3 + c] * a + cv[x * 3 + c] * (255 - a) + 127) / 255), bright);
    }
  }
  return 1;
}
