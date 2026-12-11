#ifndef CT_SCANLINES_H
#define CT_SCANLINES_H
#include <stdint.h>
#include <stddef.h>
/* Spatial effect on an independent RGB24 presentation buffer. */
static inline void CtScanlines(uint8_t *dst, const uint8_t *src, size_t w, size_t h, int enabled) {
  for (size_t y=0;y<h;y++)
    for (size_t x=0;x<w*3;x++) {
      size_t i=y*w*3+x;
      dst[i]=(enabled && (y&1)) ? (uint8_t)((unsigned)src[i]*3/4) : src[i];
    }
}
/* Optional CRT/LCD-like masks, not simulations of analog signal or monitor optics.
 * RGB gain only; input may equal output. Existing scanline mode is unchanged. */
static inline void CtDisplayMask(uint8_t* dst,const uint8_t* src,size_t w,size_t h,int mode){
  if(mode==1){CtScanlines(dst,src,w,h,1);return;}
  for(size_t y=0;y<h;y++)for(size_t x=0;x<w;x++)for(unsigned c=0;c<3;c++){
    unsigned gain=256;
    if(mode==2)gain=((x%3)==c?256:220)*((y&1)?192:256)/256;
    if(mode==3)gain=((x%3)==c?256:232)*((y&1)?240:256)/256;
    size_t i=(y*w+x)*3+c;
    dst[i]=(uint8_t)((unsigned)src[i]*gain/256);
  }
}
#endif
