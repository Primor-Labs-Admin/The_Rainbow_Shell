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
#include "cenario_25d.h"
#include "cenario_hd.h"
#include "vis25d.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ct_recursos.h"
static int recFim(int v) { CtRecFim(); return v; }   // (painel de recursos: fecha a parte e devolve o resultado)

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
        const int v = q->flat ? q->flatC[c] : CtSprHdTint(s, c, q->gain, q->sat);
        sp[p * 3 + c] = (uint8_t)(under ? (v * a + sp[p * 3 + c] * under + all / 2) / all : v);
      }
      if (a >= 128 || !spf[p]) { spf[p] = (uint8_t)f; spp[p] = pal; }
      spa[p] = (uint8_t)(all > 255 ? 255 : all); spr[p] = 1;
    }
  }
}

static int g_flatToo;   // 1 = the room in pieces could not be drawn: the flat picture under it is needed whole
// What the gate's window leaves on the screen: the map without BG1 / BG2 -- BG3 over the backdrop, with the sub screen's math --
// one pixel a game pixel, the picture's width.
static const uint8_t* gatePic(const CtSceneLayers* L, const CtMotFrame* m, const CtFieldNativeFx* fx, int w, const uint8_t* bitOf, const int* act, const long* offXk, const long* offYk, long camXk, long camYk, int k, int y0, int y1) {
  static uint8_t pic[CT_MOT_W * CT_MOT_H * 3]; (void)m; (void)camXk; (void)camYk;
  for (int y = y0 > 2 ? y0 - 2 : 0; y <= y1 + 2 && y < CT_MOT_H; y++) for (int x = 0; x < w; x++) { uint8_t* o = pic + ((size_t)y * w + x) * 3; int mt = -1, st = -1; size_t at[6] = { 0 };
    const int dx = fx->rowOn ? fx->rowDx[y] : 0;
    for (int i = 5; i >= 0; i--) { if (bitOf[i] != BL3 || !act[i]) continue; at[i] = (size_t)wrapi(fdiv(offYk[i], k) + y, L->h[i]) * L->w[i] + wrapi(fdiv(offXk[i], k) + x + dx, L->w[i]);
      if (!L->cov[i][at[i]]) continue; if (mt < 0 && (L->mainT & BL3)) mt = i; if (st < 0 && (L->subT & BL3)) st = i; }
    memcpy(o, mt >= 0 ? L->rgb[mt] + at[mt] * 3 : L->backdrop, 3);
    if (st >= 0 && (mt >= 0 ? (L->blendEn & BL3) != 0 : L->backEn)) { const uint8_t* s = L->rgb[st] + at[st] * 3;
      for (int c = 0; c < 3; c++) { const int d = o[c] >> 3, v = s[c] >> 3; int r = L->subOp ? d - v : d + v; if (L->half) r >>= 1; r = r < 0 ? 0 : r > 31 ? 31 : r; o[c] = (uint8_t)((r << 3) | (r >> 2)); } } }
  return pic;
}
// As linhas da imagem, repartidas pelas linhas de execucao do cenario (vis25d.h Ct25dRun): a 4x sao 1592 x 896 pontos por quadro, e o
// `omp parallel` que estava aqui so existia no MSVC e no Android -- nos pacotes (GCC e MinGW) tudo corria num nucleo so. Cada
// linha le o que esta pronto antes da primeira e escreve so o que e dela: a imagem e a mesma, byte a byte.
typedef struct {
  const CtMotFrame* cur;
  const CtMotFrame* prev;
  const uint8_t* fb;
  uint8_t* out;
  CtFieldNativeCapture* capture;
  const CtSceneLayers* L;
  const CtFieldNativeFx* fx;
  const uint8_t* flatRow;
  const uint8_t* bitOf;
  const int* act;
  const int* still;
  const long* offXk;
  const long* offYk;
  const uint8_t* sp;
  const uint8_t* spf;
  const uint8_t* spp;
  const uint8_t* spa;
  const uint8_t* spr;
  const int* tab;
  const int* x1T;
  const int* inT;
  const int* fxT;
  const int* fcT;
  const int* fx2T;
  const int* fc2T;
  long camXk, camYk, capXk, capYk;
  int w, k, W, cen, part, nhd, mainT, subT, blend, fgT, bright;
} SalaLinhas;
static void salaLinhas(void* ctx, int Y0, int Y1) {
  const SalaLinhas* const J = (const SalaLinhas*)ctx;
  const CtMotFrame* const cur = J->cur; const CtMotFrame* const prev = J->prev; const uint8_t* const fb = J->fb;
  uint8_t* const out = J->out; CtFieldNativeCapture* const capture = J->capture; const CtSceneLayers* const L = J->L;
  const CtFieldNativeFx* const fx = J->fx; const uint8_t* const flatRow = J->flatRow; const uint8_t* const bitOf = J->bitOf;
  const int* const act = J->act; const int* const still = J->still; const long* const offXk = J->offXk;
  const long* const offYk = J->offYk; const uint8_t* const sp = J->sp; const uint8_t* const spf = J->spf;
  const uint8_t* const spp = J->spp; const uint8_t* const spa = J->spa; const uint8_t* const spr = J->spr;
  const int* const tab = J->tab; const int* const x1T = J->x1T; const int* const inT = J->inT; const int* const fxT = J->fxT;
  const int* const fcT = J->fcT; const int* const fx2T = J->fx2T; const int* const fc2T = J->fc2T;
  const long camXk = J->camXk; const long camYk = J->camYk; const long capXk = J->capXk; const long capYk = J->capYk;
  const int w = J->w; const int k = J->k; const int W = J->W; const int cen = J->cen; const int part = J->part;
  const int nhd = J->nhd; const int mainT = J->mainT; const int subT = J->subT; const int blend = J->blend;
  const int fgT = J->fgT; const int bright = J->bright;
  // (sem fracao de ponto -- todo quadro fora da interpolacao --, as k colunas e as k linhas de um ponto do jogo so diferem onde ha
  // figura ou arte: sem uma nem outra, a coluna se repete, e a linha inteira e copia da de cima)
  int reto = !capture && camXk % k == 0 && capXk % k == 0, retoY = !capture && !part && camYk % k == 0 && capYk % k == 0;
  for (int i = 0; i < 6; i++) { reto &= offXk[i] % k == 0; retoY &= offYk[i] % k == 0; }
  const int simples = !fx || (!fx->capOn && !fx->colOn);   // (depois da camada, so o brilho)
  int lisa = 0;                                            // a linha de cima nao tem figura nem arte
  for (int Y = Y0; Y < Y1; Y++) {
    int y1 = Y / k;
    if (!flatRow[y1]) continue;
    const uint8_t* const figs = spf + (size_t)Y * W; const int vazia = retoY && !figs[0] && !memcmp(figs, figs + 1, (size_t)W - 1);
    if (vazia && lisa && Y % k && Y > Y0) { memcpy(out + (size_t)Y * W * 3, out + (size_t)(Y - 1) * W * 3, (size_t)W * 3); continue; }
    lisa = vazia;
    const int rdx = fx && fx->rowOn && y1 < 224 ? fx->rowDx[y1] : 0;
    #define COL(i) (rdx && bitOf[i] == BL3 ? wrapi((long)tab[(i) * W + X] + rdx, L->w[i]) : tab[(i) * W + X])
    uint8_t* o = out + (size_t)Y * W * 3;
    const uint8_t* ownRow = cur->own + (size_t)y1 * w; const uint8_t* fbRow = fb + (size_t)y1 * w * 3;
    const uint8_t* lrow[6]; const uint8_t* crow[6];
    for (int i = 0; i < 6; i++) {
      int ly = wrapi(fdiv(offYk[i] + Y, k), L->h[i]);
      lrow[i] = L->rgb[i] + (size_t)ly * L->w[i] * 3; crow[i] = L->cov[i] + (size_t)ly * L->w[i];
    }
    CtCenHdRow cr[6]; int crOn[6] = { 0 }, crX[6] = { 0 };   // (cenario_hd.h: the room's own art in this row, a layer each)
    if (cen) for (int i = 0; i < 6; i++) if (bitOf[i] != BL3 && !still[i]) {
      crOn[i] = CtCenHdRowAt(&cr[i], L->w[i], wrapi(fdiv(offYk[i] + Y, k), L->h[i]), wrapi(offYk[i] + Y, k), k); crX[i] = wrapi(offXk[i], k); }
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
      if (part && !(ownRow[x1] == CT_MOT_FIXED && !worldHere[x1]) && ownRow[x1] != CT_MOT_CAPB && ownRow[x1] != CT_MOT_CAPF) { X += k - 1; o += (k - 1) * 3; continue; }   // (the pieces')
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
      uint8_t c[3]; const uint8_t* art = NULL;
      if (mt >= 0) {
        art = crOn[mt] ? CtCenHdRowPixel(&cr[mt], COL(mt), (int)((unsigned)(crX[mt] + X) % (unsigned)k)) : NULL;   // (before the light and the sprites)
        memcpy(c, art ? art : lrow[mt] + COL(mt) * 3, 3);
        if (crOn[mt]) lisa = 0;
      }
      const int junto = reto && X % k == 0 && !memcmp(spfRow + X, "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", (size_t)k);   // (as k colunas sem figura)
      if (junto && mt >= 0 && crOn[mt] && simples && !(sT && (mc & blend) && sc)) {       // (a arte da camada, ponto a ponto, e so o brilho)
        const uint8_t* base = lrow[mt] + COL(mt) * 3;
        for (int i = 0; i < k; i++, o += 3) {
          const uint8_t* a = i ? CtCenHdRowPixel(&cr[mt], COL(mt), (int)((unsigned)(crX[mt] + X + i) % (unsigned)k)) : art; if (!a) a = base;
          o[0] = dimc(a[0], bright); o[1] = dimc(a[1], bright); o[2] = dimc(a[2], bright); }
        X += k - 1; o -= 3; continue;
      }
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
      if (junto && !(mt >= 0 && crOn[mt])) { for (int i = 1; i < k; i++, o += 3) memcpy(o + 3, o, 3); X += k - 1; continue; }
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
}
// (a luz da conta do jogo em cada ponto do mapa, as linhas repartidas do mesmo jeito; tem: a linha tem alguma)
typedef struct { const CtSceneLayers* L; const int* act; const uint8_t* bitOf; int16_t* lit; uint8_t* tem; double o2x, o2y, o3x, o3y; int ax, ay, lw, mainT, subT, blend; } LuzLinhas;
static void luzLinhas(void* ctx, int y0, int y1) {
  const LuzLinhas* const J = (const LuzLinhas*)ctx; const CtSceneLayers* const L = J->L; const int* const act = J->act; const uint8_t* const bitOf = J->bitOf; int16_t* const lit = J->lit; uint8_t* const tem = J->tem;
  const double o2x = J->o2x, o2y = J->o2y, o3x = J->o3x, o3y = J->o3y; const int ax = J->ax, ay = J->ay, lw = J->lw, mainT = J->mainT, subT = J->subT, blend = J->blend;
  for (int y = y0; y < y1; y++) for (int x = 0; x < lw; x++) { int16_t* q = lit + ((size_t)y * lw + x) * 3; q[0] = q[1] = q[2] = 0; int mt = -1, st = -1;
    size_t at[6]; for (int i = 0; i < 6; i++) { const double ox = i == 0 || i == 5 ? o3x : i == 1 || i == 3 ? o2x : 0, oy = i == 0 || i == 5 ? o3y : i == 1 || i == 3 ? o2y : 0;
      at[i] = act[i] ? (size_t)wrapi((long)floor(ay + y + oy), L->h[i]) * L->w[i] + wrapi((long)floor(ax + x + ox), L->w[i]) : 0; }
    for (int i = 5; i >= 0; i--) if (act[i] && L->cov[i][at[i]]) { if (mt < 0 && (mainT & bitOf[i])) mt = i; if (st < 0 && (subT & bitOf[i])) st = i; }
    if (mt < 0 || st < 0 || !(bitOf[mt] & blend)) continue;
    const uint8_t* c = L->rgb[mt] + at[mt] * 3; const uint8_t* s = L->rgb[st] + at[st] * 3;
    for (int ch = 0; ch < 3; ch++) { const int d = c[ch] >> 3, v = s[ch] >> 3; int r = L->subOp ? d - v : d + v; if (L->half) r >>= 1; r = r < 0 ? 0 : r > 31 ? 31 : r;
      q[ch] = (int16_t)(((r << 3) | (r >> 2)) - ((d << 3) | (d >> 2))); tem[y] |= q[ch] != 0; } }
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
  // (cenario_25d.h) the room in pieces covers the picture but for what is not the room: only that is composed flat. A frame
  // that is a wipe or carries a colour window stays flat
  const int cen = !capture && k > 1 && CtCenHdOn() && k <= 16 && CtCenHdFrame(cur->scene, L);
  int ax = 0, ay = 0, aw = 0, set = 0, bare = 0;
  if (cen && CtCen25On()) { const CtFieldNativeFx* e = (const CtFieldNativeFx*)cur->nativeFx;
    if (!(e && e->colOn)) set = CtCenHdPieces(cur->scene, (int)camXt + w / 2, (int)camYt + CT_MOT_H / 2, &ax, &ay, &aw); }
  const int part = set && !g_flatToo;
  if (part) { bare = 1; for (size_t i = 0; bare && i < (size_t)w * CT_MOT_H; i++) bare = cur->own[i] != CT_MOT_CAPB && cur->own[i] != CT_MOT_CAPF; }   // (no sprite can show there)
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
  if (!bare) memset(spf, 0, (size_t)W * H);
  if (!capture && k == CT_SPRHD_SCALE && CtSprHdOn()) {
    if (spaN < (size_t)W * H) { free(spa); free(spr); spa = (uint8_t*)malloc((size_t)W * H); spr = (uint8_t*)malloc((size_t)W * H); spaN = spa && spr ? (size_t)W * H : 0; }
    if (spaN) nhd = CtSprHdObjects(cur, hdo, 16, hdOf);
    if (nhd && !bare) memset(spa, 255, (size_t)W * H);
  }
  if (!bare) for (int n = 0; n < cur->nspx; n++) {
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
  // (with the pieces: the rows, and whether any, that show something of the flat picture)
  uint8_t flatRow[CT_MOT_H]; int flat = !part; memset(flatRow, 1, sizeof flatRow);
  if (part) for (int y = 0; y < CT_MOT_H; y++) { const uint8_t *ow = cur->own + (size_t)y * w, *wo = cur->world + (size_t)y * w; int e = 0;
    for (int x = 0; x < w; x++) e |= (ow[x] == CT_MOT_FIXED && !wo[x]) | (ow[x] == CT_MOT_CAPB) | (ow[x] == CT_MOT_CAPF);
    flatRow[y] = (uint8_t)e; flat |= e; }
  for (int X = 0; flat && X < W; X++) {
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
  { const SalaLinhas J = { cur, prev, fb, out, capture, L, fx, flatRow, bitOf, act, still, offXk, offYk, sp, spf, spp, spa, spr, tab, x1T, inT, fxT, fcT, fx2T, fc2T, camXk, camYk, capXk, capYk, w, k, W, cen, part, nhd, mainT, subT, blend, fgT, bright };
    Ct25dRun(salaLinhas, (void*)&J, H); }
  // (cenario_25d.h) the room in pieces
  {
    if (set) {
      // the light the game's math lays over the map (the sun through the window), at each map pixel
      static int16_t lit[512 * 512 * 3]; static int any; int lh = 0; const int lw = aw <= 512 ? aw : 512;
      if (!L->subT || CtCen25Dark(set)) any = 0;
      else { lh = ay + 512 <= L->h[2] ? 512 : L->h[2] - ay;
        // (the same layers at the same whole pixels: the light stands)
        static struct { long o[4]; int v[12]; } was; struct { long o[4]; int v[12]; } now; memset(&now, 0, sizeof now);
        now.o[0] = (long)floor(o2x); now.o[1] = (long)floor(o2y); now.o[2] = (long)floor(o3x); now.o[3] = (long)floor(o3y);
        { const int v[12] = { (int)L->stamp, set, ax, ay, lw, lh, mainT, subT, blend, L->subOp, L->half, 1 }; memcpy(now.v, v, sizeof v); }
        if (!L->stamp || memcmp(&was, &now, sizeof now)) { memcpy(&was, &now, sizeof now); any = 0;
        uint8_t tem[512] = { 0 }; const LuzLinhas J = { L, act, bitOf, &lit[0], tem, o2x, o2y, o3x, o3y, ax, ay, lw, mainT, subT, blend };
        Ct25dRun(luzLinhas, (void*)&J, lh); for (int y = 0; y < lh; y++) any |= tem[y]; } }
      { const CtFieldNativeFx* e = (const CtFieldNativeFx*)cur->nativeFx;      // (the gate's disc, from its window's rows)
        if (e && e->irisOn) { int y0 = -1, y1 = -1, l = 1 << 20, r = -1; for (int y = 0; y < 212; y++) if (e->irisL[y] <= e->irisR[y]) { if (y0 < 0) y0 = y; y1 = y; if (e->irisL[y] < l) l = e->irisL[y]; if (e->irisR[y] > r) r = e->irisR[y]; }
          if (y0 >= 0) CtCen25Gate((l + r + 1) / 2.0 + e->viewX, (y0 + y1 + 1) / 2.0, fmax(r - l + 1, y1 - y0 + 1) / 2.0, gatePic(L, cur, e, w, bitOf, act, offXk, offYk, camXk, camYk, k, y0, y1), w); } }
      CtRecIni(CT_REC_SALAS);
      if (!recFim(CtCen25Draw(set, ax, ay, aw, cur, camXk / (double)k, camYk / (double)k, sx, sy, hdo, nhd, hdOf, any ? lit : NULL, lw, lh, w, k, out)) && part) {
        g_flatToo = 1; return fieldRasterNative(cur, prev, fb, w, t, k, out, capture); } } }
  return 1;
}

int CtFieldRasterNative(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out) {
  return fieldRasterNative(cur,prev,fb,w,t,k,out,NULL);
}
int CtFieldRasterNativeCapture(const CtMotFrame* cur, const CtMotFrame* prev, const uint8_t* fb, int w, int t, int k, uint8_t* out, CtFieldNativeCapture* capture) {
  if (!capture) return 0;
  return fieldRasterNative(cur,prev,fb,w,t,k,out,capture);
}

// The room as it was before a flash: a critical hit washes the whole palette, so the room's own pictures stop matching. The
// last whole picture is kept, and a wash is read as one straight line per channel (v * mul / 256 + add) over it.
static uint8_t* g_arena; static size_t g_arenaN; static int g_arenaScene = -1, g_arenaW, g_arenaH; static CtCen25Tone g_tone;
static int arenaTone(const CtMotFrame* m) {             // 1 = this frame's room is the kept one, washed: g_tone
  for (int c = 0; c < 3; c++) { g_tone.mul[c] = 256; g_tone.add[c] = 0; } g_tone.dif = NULL;
  if (g_arenaScene != m->cenScene || g_arenaW != m->cenW || g_arenaH != m->cenH || !g_arena) return 0;
  const size_t n = (size_t)m->cenW * m->cenH; double N = 0, sx[3] = {0}, sy[3] = {0}, sxx[3] = {0}, sxy[3] = {0}; long same = 0;
  for (size_t i = 0; i < n; i += 13) { const uint8_t *a = g_arena + i * 3, *b = m->cenBase + i * 3; N++; same += !memcmp(a, b, 3);
    for (int c = 0; c < 3; c++) { sx[c] += a[c]; sy[c] += b[c]; sxx[c] += a[c] * a[c]; sxy[c] += a[c] * b[c]; } }
  if (same > N * .6) return 0;
  double mu[3], ad[3], err = 0;
  for (int c = 0; c < 3; c++) { const double v = N * sxx[c] - sx[c] * sx[c]; mu[c] = v > 0 ? (N * sxy[c] - sx[c] * sy[c]) / v : 0; ad[c] = (sy[c] - mu[c] * sx[c]) / N; if (mu[c] < -.02 || mu[c] > 1.3) return 0; }
  for (size_t i = 0; i < n; i += 13) for (int c = 0; c < 3; c++) err += fabs(g_arena[i * 3 + c] * mu[c] + ad[c] - m->cenBase[i * 3 + c]);
  if (err / (N * 3) > 9) return 0;
  for (int c = 0; c < 3; c++) { g_tone.mul[c] = (int)(mu[c] * 256 + .5); g_tone.add[c] = (int)floor(ad[c] + .5); }
  return 1;
}
static void arenaKeep(const CtMotFrame* m) {
  const size_t n = (size_t)m->cenW * m->cenH * 3; if (g_arenaN < n) { free(g_arena); g_arena = (uint8_t*)malloc(n); g_arenaN = g_arena ? n : 0; }
  if (!g_arena) { g_arenaScene = -1; return; }
  memcpy(g_arena, m->cenBase, n); g_arenaScene = m->cenScene; g_arenaW = m->cenW; g_arenaH = m->cenH;
}
static inline int toned(int v, int c) { v = (v * g_tone.mul[c] >> 8) + g_tone.add[c]; return v < 0 ? 0 : v > 255 ? 255 : v; }
// The arena's pixel (x,y) of a fight's picture as the room's art (cenario_hd.h): 1 = the canvas shows the map there as baked, or
// the map plus one same colour as beside it (an effect's light, a dimmed room: d, to add to the art); 0 = something else's.
static int arenaIs(const CtMotFrame* m, int x, int y, int d[3]) {
  const int mx = wrapi(m->cenX[y] + x, m->cenW), my = wrapi(m->cenY[y], m->cenH);
  const uint8_t* c = m->canvas + ((size_t)y * m->cW + x) * 3; const uint8_t* b = m->cenBase + ((size_t)my * m->cenW + mx) * 3;
  int any = 0; for (int i = 0; i < 3; i++) { d[i] = c[i] - b[i]; any |= d[i]; }
  if (!any) return 1;
  int same = 0;
  for (int s = 0; s < 4; s++) {
    const int X = x + (s == 0) - (s == 1), Y = y + (s == 2) - (s == 3); if (X < 0 || Y < 0 || X >= m->w || Y >= CT_MOT_H) continue;
    const uint8_t* e = m->canvas + ((size_t)Y * m->cW + X) * 3;
    const uint8_t* g = m->cenBase + ((size_t)wrapi(m->cenY[Y], m->cenH) * m->cenW + wrapi(m->cenX[Y] + X, m->cenW)) * 3;
    int ok = 1; for (int i = 0; i < 3; i++) { const int v = e[i] - g[i] - d[i]; if ((v > 9 || v < -9) && c[i] < 255 && e[i] < 255 && c[i] && e[i]) ok = 0; }
    same += ok;
  }
  return same >= 2;
}
// (as linhas da luta, como salaLinhas)
typedef struct {
  const CtMotFrame* cur;
  const uint8_t* fb;
  uint8_t* out;
  const uint8_t* seen;
  const uint8_t* rows;
  const uint8_t* sp;
  const uint8_t* spf;
  const uint8_t* spa;
  int w, k, W, cen, set, wash, bright;
} LutaLinhas;
static void lutaLinhas(void* ctx, int Y0, int Y1) {
  const LutaLinhas* const J = (const LutaLinhas*)ctx;
  const CtMotFrame* const cur = J->cur; const uint8_t* const fb = J->fb; uint8_t* const out = J->out;
  const uint8_t* const seen = J->seen; const uint8_t* const rows = J->rows; const uint8_t* const sp = J->sp;
  const uint8_t* const spf = J->spf; const uint8_t* const spa = J->spa; const int w = J->w; const int k = J->k;
  const int W = J->W; const int cen = J->cen; const int set = J->set; const int wash = J->wash; const int bright = J->bright;
  for (int Y = Y0; Y < Y1; Y++) {
    const int y = Y / k; if (set && !rows[y]) continue; uint8_t* o = out + (size_t)Y * W * 3;
    const uint8_t* own = cur->own + (size_t)y * w; const uint8_t* f = fb + (size_t)y * w * 3; const uint8_t* cv = cur->canvas + (size_t)y * cur->cW * 3;
    CtCenHdRow cr; const int my = cen ? wrapi(cur->cenY[y], cur->cenH) : 0; const int row = cen && CtCenHdRowAt(&cr, cur->cenW, my, Y % k, k);
    int is = 0, d[3] = { 0, 0, 0 };
    for (int X = 0; X < W; X++, o += 3) {
      const int x = X / k; if (set && !seen[(size_t)y * w + x]) { X += k - 1; o += (k - 1) * 3; continue; } const size_t p = (size_t)Y * W + X;
      if (row) {                                          // (the room's art, where the picture shows the room)
        const int mx = wrapi(cur->cenX[y] + x, cur->cenW);
        if (X % k == 0) { is = arenaIs(cur, x, y, d);
          if (is && own[x] == CT_MOT_FIXED) {             // (drawn over the fight: the room's own foreground, or a box)
            is = cur->cenPrio && cur->cenPrio[(size_t)my * cur->cenW + mx];
            for (int c = 0; is && c < 3; c++) is = f[x * 3 + c] == dimc(cv[x * 3 + c], bright); } }
        const uint8_t* art = is ? CtCenHdRowPixel(&cr, mx, X % k) : NULL;
        if (art) {
          const int a = spf[p] && own[x] != CT_MOT_FIXED ? spa[p] : 0;
          for (int c = 0; c < 3; c++) { int v = (wash ? toned(art[c], c) : art[c]) + d[c]; v = v < 0 ? 0 : v > 255 ? 255 : v; o[c] = dimc((uint8_t)((sp[p * 3 + c] * a + v * (255 - a) + 127) / 255), bright); }
          continue;
        }
      }
      if (own[x] == CT_MOT_FIXED || (!spf[p] && own[x] < CT_MOT_SPR)) { memcpy(o, f + x * 3, 3); continue; }
      const int a = spf[p] ? spa[p] : 0;
      for (int c = 0; c < 3; c++) o[c] = dimc((uint8_t)((sp[p * 3 + c] * a + cv[x * 3 + c] * (255 - a) + 127) / 255), bright);
    }
  }
}
// (whole: the flat picture entire, for a room whose pieces could not be drawn)
static int battleRasterHd(const CtMotFrame* cur, const uint8_t* fb, int w, uint8_t* out, int whole) {
  const int k = CT_SPRHD_SCALE, W = w * k, H = CT_MOT_H * k;
  if (!cur || !cur->valid || cur->native || cur->owNative || cur->scene != 0x20000 || cur->w != w || !cur->canvas || cur->cW < w || cur->cH < CT_MOT_H) return 0;
  CtSprHdObj hdo[16]; uint8_t hdOf[CT_MOT_MAXSPR];
  const int nhd = CtSprHdObjects(cur, hdo, 16, hdOf);
  int cen = cur->cenL && CtCenHdOn(); const int wash = cen && arenaTone(cur);
  if (cen && !wash) { cen = CtCenHdFrame(cur->cenScene, (const CtSceneLayers*)cur->cenL); if (cen) arenaKeep(cur); else g_arenaScene = -1; }
  if (!nhd && !cen) return 0;
  static uint8_t *sp, *spf, *spp, *spa, *spr; static size_t N;
  if (N < (size_t)W * H) {
    free(sp); free(spf); free(spp); free(spa); free(spr); N = (size_t)W * H;
    sp = (uint8_t*)malloc(N * 3); spf = (uint8_t*)malloc(N); spp = (uint8_t*)malloc(N); spa = (uint8_t*)malloc(N); spr = (uint8_t*)malloc(N);
    if (!sp || !spf || !spp || !spa || !spr) { N = 0; return 0; }
  }
  const int bright = cur->bright;
  // (cenario_25d.h) the fight in the room's pieces: the same pictures standing at their feet; menus, the hand and the boxes stay
  // flat, and only they are composed below (seen: the pixels the pieces leave to the flat picture; rows: the rows with any)
  static uint8_t seen[CT_MOT_W * CT_MOT_H]; uint8_t rows[CT_MOT_H]; static int16_t dif[CT_MOT_W * CT_MOT_H * 3];   // dif: what the effects add to the room's picture
  int any = 0, set = 0, ax = 0, ay = 0, aw = 0; const int mid = CT_MOT_H / 2, cx = cen ? cur->cenX[mid] : 0, cy = cen ? cur->cenY[mid] - mid : 0;
  if (cen && !whole && CtCen25On()) set = CtCenHdPieces(cur->cenScene, cx + w / 2, cy + mid, &ax, &ay, &aw);
  if (set) for (int y = 0; y < CT_MOT_H; y++) { int r = 0; const size_t row = (size_t)wrapi(cur->cenY[y], cur->cenH) * cur->cenW;
    for (int x = 0; x < w; x++) { const size_t i = (size_t)y * w + x; const int o = cur->own[i]; int16_t* q = dif + i * 3;
      r |= seen[i] = (uint8_t)((o == CT_MOT_FIXED && !cur->world[i]) | (o == CT_MOT_CAPB) | (o == CT_MOT_CAPF));
      if (o == CT_MOT_FIXED) { q[0] = q[1] = q[2] = 0; continue; }
      const uint8_t* b = cur->cenBase + (row + wrapi(cur->cenX[y] + x, cur->cenW)) * 3; const uint8_t* cv = cur->canvas + ((size_t)y * cur->cW + x) * 3;
      for (int c = 0; c < 3; c++) any |= q[c] = (int16_t)(cv[c] - b[c]); }
    rows[y] = (uint8_t)r; }
  // The fight's own picture is 256 wide, and black beside it: there the room goes on, with the change its nearest columns have.
  if (set && w > 256) for (int e = 0; e < 2; e++) {
    const int m0 = (w - 256) / 2, a0 = e ? m0 + 256 : 0, a1 = e ? w : m0, b0 = e ? m0 + 240 : m0; long lit = 0, cnt = 0, sum[3] = { 0, 0, 0 };
    for (int y = 0; y < CT_MOT_H; y++) for (int x = a0; x < a1; x++) { const uint8_t* cv = cur->canvas + ((size_t)y * cur->cW + x) * 3; lit += (cv[0] | cv[1] | cv[2]) != 0 && cur->own[(size_t)y * w + x] < CT_MOT_SPR; }
    if (lit * 50 > (long)(a1 - a0) * CT_MOT_H) continue;   // (the room is there already)
    uint8_t blank[CT_MOT_H];
    for (int y = 0; y < CT_MOT_H; y++) { int any1 = 0; for (int x = m0; x < m0 + 256 && !any1; x++) { const uint8_t* cv = cur->canvas + ((size_t)y * cur->cW + x) * 3; any1 = (cv[0] | cv[1] | cv[2]) && cur->own[(size_t)y * w + x] != CT_MOT_FIXED; }
      blank[y] = !any1; if (blank[y]) { for (int x = a0; x < a1; x++) for (int c = 0; c < 3; c++) dif[((size_t)y * w + x) * 3 + c] = -255; any = 1; continue; }
      for (int x = b0; x < b0 + 16; x++) { const size_t i = (size_t)y * w + x; if (cur->own[i] == CT_MOT_FIXED || cur->own[i] >= CT_MOT_SPR) continue; cnt++; for (int c = 0; c < 3; c++) sum[c] += dif[i * 3 + c]; } }
    for (int y = 0; y < CT_MOT_H; y++) if (!blank[y]) for (int x = a0; x < a1; x++) for (int c = 0; c < 3; c++) dif[((size_t)y * w + x) * 3 + c] = (int16_t)(cnt ? sum[c] / cnt : 0);
  }
  memset(spf, 0, (size_t)W * H);
  for (int n = 0; n < cur->nspx; n++) {
    const int o = (cur->spx[n].own & 0x7F) - CT_MOT_SPR;
    if (o >= 0 && o < CT_MOT_MAXSPR && hdOf[o]) {          // the object's art, at its last pixel's turn
      const CtSprHdObj* q = &hdo[hdOf[o] - 1];
      if (set && n == q->last) {                          // (none of it in the flat picture's pixels: not painted there)
        const CtSprHdFrame* fr = q->fr; int in = 0; const int x0 = q->x - fr->ox - 1, y0 = q->y - fr->oy - 1;
        for (int y = y0 < 0 ? 0 : y0; !in && y < CT_MOT_H && y <= y0 + fr->h + 3; y++) if (rows[y]) for (int x = x0 < 0 ? 0 : x0; x < w && x <= x0 + fr->w + 3; x++) in |= seen[(size_t)y * w + x];
        if (!in) continue; }
      if (n == q->last) hdPaint(q, W, H, 0, 0, sp, spf, spp, spa, spr, cur->spx[n].pal);
      continue;
    }
    if ((unsigned)cur->spx[n].x >= (unsigned)w || (unsigned)cur->spx[n].y >= CT_MOT_H) continue;
    if (set && !seen[(size_t)cur->spx[n].y * w + cur->spx[n].x]) continue;
    for (int j = 0; j < k; j++) {
      size_t p = (size_t)(cur->spx[n].y * k + j) * W + (size_t)cur->spx[n].x * k;
      for (int i = 0; i < k; i++, p++) {
        spf[p] = cur->spx[n].hole ? 0 : 1; spa[p] = 255; spp[p] = cur->spx[n].pal; spr[p] = 0;
        sp[p * 3] = cur->spx[n].r; sp[p * 3 + 1] = cur->spx[n].g; sp[p * 3 + 2] = cur->spx[n].b;
      }
    }
  }
  { const LutaLinhas J = { cur, fb, out, seen, rows, sp, spf, spa, w, k, W, cen, set, wash, bright };
    Ct25dRun(lutaLinhas, (void*)&J, H); }
  if (set) {
    static const int zero[CT_MOT_SPR + CT_MOT_MAXSPR];
    g_tone.dif = any ? dif : NULL; if (any || wash) CtCen25Over(&g_tone);
    CtRecIni(CT_REC_SALAS);
    if (!recFim(CtCen25Draw(set, ax, ay, aw, cur, cx, cy, zero, zero, hdo, nhd, hdOf, NULL, 0, 0, w, k, out))) { CtCen25Over(NULL); return battleRasterHd(cur, fb, w, out, 1); }
  }
  return 1;
}
int CtBattleRasterHd(const CtMotFrame* cur, const uint8_t* fb, int w, uint8_t* out) { return battleRasterHd(cur, fb, w, out, 0); }
