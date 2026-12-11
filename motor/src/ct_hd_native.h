/* Presentation bridge: external, independently authorized per-record bindings.
 * A diagnostic match is never an authority. No runtime caller yet. */
#ifndef CT_HD_NATIVE_H
#define CT_HD_NATIVE_H
#include "fieldnative.h"
#include "ct_hd_present.h"
#include "ct_origin_ledger.h"
typedef struct {
  CtMotOriginPixel expected; /* exact frame candidate, including palette/index */
  uint32_t atlas, x, y; /* atlas index; logical top-left of 8x8 tile */
  uint8_t rgb[3]; /* original recorded color required by the binding */
  uint8_t authorized; /* set ONLY by independently validated source resolver */
} CtHdNativeBinding;
static inline int CtHdSameOrigin(const CtMotOriginPixel* a,const CtMotOriginPixel* b) {
  return a->source==b->source && a->offset==b->offset && a->tile==b->tile &&
    a->kind==b->kind && a->u==b->u && a->v==b->v && a->flags==b->flags &&
    a->palette==b->palette && a->index==b->index;
}
/* All buffers are disjoint, capture and bindings belong to this exact frame.
 * Caller must discard capture if native capture returned 0. On invalid or
 * absent bindings, copy baseline exactly. No identity search by bytes/RGB.
 * Returns 1 for a complete output, 0 for invalid essential buffer dimensions. */
static inline int CtHdApplyNative(const CtMotFrame* frame,unsigned factor,
    const CtFieldNativeCapture* cap,const uint8_t* baseline,size_t baseline_bytes,
    const CtHdNativeBinding* binding,size_t binding_count,
    const CtHdAtlas* atlases,size_t atlas_count,uint8_t* out,size_t out_bytes) {
  size_t bytes;
  if (!frame || !baseline || !out || (factor!=2 && factor!=4) ||
      frame->w<1 || frame->w>CT_MOT_W ||
      !CtHdSize((unsigned)frame->w*factor,CT_MOT_H*factor,3,&bytes) ||
      baseline_bytes<bytes || out_bytes<bytes) return 0;
  memcpy(out,baseline,bytes);
  size_t n=bytes/3;
  if (!cap || !cap->sprite || cap->pixel_count<n || !binding ||
      frame->nspx<0 || frame->nspx>CT_MOT_MAXSPX ||
      binding_count<(size_t)frame->nspx || !atlases || !atlas_count || atlas_count>1024) return 1;
  int lower=cap->lower_valid && cap->lower_rgb && cap->lower_bytes>=bytes;
  unsigned W=(unsigned)frame->w*factor;
  for (size_t q=0;q<n;++q) {
    uint32_t id=cap->sprite[q];
    if (!id || id>(unsigned)frame->nspx) continue;
    const CtHdNativeBinding* b=&binding[id-1];
    const CtMotOriginPixel* p=&frame->origin[id-1];
    if (b->authorized!=1 || (p->kind!=CT_ORIGIN_BUS && p->kind!=CT_ORIGIN_PACKET) ||
        p->u>7 || p->v>7 || p->flags>7 || p->palette>7 || !p->index || p->index>15 ||
        frame->spx[id-1].hole || !CtHdSameOrigin(p,&b->expected) ||
        b->rgb[0]!=frame->spx[id-1].r || b->rgb[1]!=frame->spx[id-1].g ||
        b->rgb[2]!=frame->spx[id-1].b || memcmp(baseline+q*3,b->rgb,3) ||
        b->atlas>=atlas_count) continue;
    unsigned X=(unsigned)(q%W), Y=(unsigned)(q/W);
    if (frame->spx[id-1].x!=(int)(X/factor) || frame->spx[id-1].y!=(int)(Y/factor)) continue;
    const CtHdAtlas* a=&atlases[b->atlas];
    size_t an;
    if (!a->rgba || a->w%factor || a->h%factor ||
        !CtHdSize(a->w,a->h,4,&an) || a->bytes<an) continue;
    unsigned cols=a->w/factor, rows=a->h/factor;
    if (cols<8 || rows<8 || b->x>cols-8 || b->y>rows-8) continue;
    unsigned i=X%factor,j=Y%factor;
    unsigned staging=(p->flags>>2)&1u, hflip=(p->flags&1u)^staging;
    unsigned u=(b->x+(staging?7-p->u:p->u))*factor+(hflip?factor-1-i:i);
    unsigned v=(b->y+p->v)*factor+((p->flags&2)?factor-1-j:j);
    const uint8_t* rgba=a->rgba+((size_t)v*a->w+u)*4;
    unsigned alpha=rgba[3];
    if (alpha==255) memcpy(out+q*3,rgba,3);
    else if (lower && cap->lower_valid[q]==1)
      for (unsigned c=0;c<3;++c) out[q*3+c]=(uint8_t)CtHdBlend(rgba[c],cap->lower_rgb[q*3+c],alpha);
  }
  return 1;
}
#endif
