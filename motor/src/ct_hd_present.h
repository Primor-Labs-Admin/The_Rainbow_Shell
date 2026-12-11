/* Generic presentation-only RGB compositor. No art, game identifiers, or
 * source-identity inference. Caller must establish final visible ownership
 * and independently authorize each replacement. Buffers must not overlap.
 * An alpha hole may reveal an explicitly supplied, already composed lower
 * plane; without it partial/transparent art keeps the original pixel. */
#ifndef CT_HD_PRESENT_H
#define CT_HD_PRESENT_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
enum { CT_HD_HFLIP=1, CT_HD_VFLIP=2, CT_HD_AUTHORIZED=4 };
typedef struct {
  uint32_t cell; /* logical texel index in the external RGBA atlas */
  uint8_t flags;
} CtHdCell;
typedef struct {
  const uint8_t *rgba;
  size_t bytes;
  unsigned w,h; /* physical atlas dimensions, multiples of factor */
} CtHdAtlas;
static inline int CtHdSize(unsigned w,unsigned h,unsigned channels,size_t *n) {
  if (!n || !w || !h || w>8192 || h>8192 || !channels || channels>4) return 0;
  if ((size_t)w>SIZE_MAX/h || (size_t)w*h>SIZE_MAX/channels) return 0;
  *n=(size_t)w*h*channels; return 1;
}
static inline unsigned CtHdBlend(unsigned top,unsigned bottom,unsigned alpha) {
  return (top*alpha+bottom*(255u-alpha)+127u)/255u;
}
/* RGB base is the original final 1x picture. Optional under is RGB at output
 * resolution, valid ONLY for cells whose lower plane the caller has resolved
 * (including priority, color math, masks and final overlays). under_ok is one
 * byte per logical pixel, exactly 1 means resolved. Atlas/authorization missing
 * or invalid -> nearest-neighbor original. Invalid output/base sizes -> no write.
 * A return of 1 means a complete output, not necessarily a replacement. */
static inline int CtHdPresent(const uint8_t *base,size_t base_bytes,
                              unsigned w,unsigned h,unsigned factor,
                              const CtHdCell *map,size_t map_count,
                              const CtHdAtlas *atlas,
                              const uint8_t *under,size_t under_bytes,
                              const uint8_t *under_ok,size_t under_count,
                              uint8_t *out,size_t out_bytes) {
  size_t bn,on,an=0;
  if (!base || !out || (factor!=2 && factor!=4) ||
      w>8192/factor || h>8192/factor ||
      !CtHdSize(w,h,3,&bn) || !CtHdSize(w*factor,h*factor,3,&on) ||
      base_bytes<bn || out_bytes<on) return 0;
  size_t cells=bn/3;
  int use=map && map_count>=cells && atlas && atlas->rgba &&
      atlas->w%factor==0 && atlas->h%factor==0 &&
      CtHdSize(atlas->w,atlas->h,4,&an) && atlas->bytes>=an;
  unsigned cols=use?atlas->w/factor:0, rows=use?atlas->h/factor:0;
  int lower=under && under_bytes>=on && under_ok && under_count>=cells;
  unsigned W=w*factor;
  for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
    size_t p=(size_t)y*w+x;
    const uint8_t *original=base+3*p;
    unsigned flags=use?map[p].flags:0;
    uint32_t cell=use?map[p].cell:0;
    int replace=(flags&CT_HD_AUTHORIZED) && !(flags&~7u) && cell<(uint32_t)cols*rows;
    for (unsigned j=0;j<factor;++j) for (unsigned i=0;i<factor;++i) {
      size_t q=((size_t)(y*factor+j)*W+x*factor+i)*3;
      uint8_t *dst=out+q;
      if (!replace) { memcpy(dst,original,3); continue; }
      unsigned u=(cell%cols)*factor+((flags&CT_HD_HFLIP)?factor-1-i:i);
      unsigned v=(cell/cols)*factor+((flags&CT_HD_VFLIP)?factor-1-j:j);
      const uint8_t *src=atlas->rgba+((size_t)v*atlas->w+u)*4;
      unsigned a=src[3];
      if (a==255) memcpy(dst,src,3);
      else if (lower && under_ok[p]==1) {
        for (unsigned c=0;c<3;++c) dst[c]=(uint8_t)CtHdBlend(src[c],under[q+c],a);
      } else memcpy(dst,original,3);
    }
  }
  return 1;
}
#endif
