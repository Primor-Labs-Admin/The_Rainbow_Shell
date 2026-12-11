/* Generic bounded placement of a local RGBA image beside a 256-pixel viewport. */
#ifndef CT_SEQ_IMAGE_H
#define CT_SEQ_IMAGE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
typedef struct {
  int layer,width,right,sy,height,dy,alpha;
  char name[64];
} CtSeqImage;
static inline int CtSeqImageValid(const CtSeqImage* r) {
  if (!r || r->layer<0 || r->layer>3 || r->width<1 || r->width>256 ||
      r->right<0 || r->right>4096-r->width || r->height<1 || r->height>1024 ||
      r->sy<0 || r->sy>4096-r->height || r->dy<0 || r->dy>1024-r->height ||
      r->alpha<1 || r->alpha>255) return 0;
  size_t n=0;
  for (;n<sizeof r->name && r->name[n];++n) {
    unsigned char c=(unsigned char)r->name[n];
    if (!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='.'||c=='-')) return 0;
  }
  return n>0 && n<sizeof r->name && strcmp(r->name,".") && strcmp(r->name,"..");
}
/* -1: original layer; 0x10000: opaque black; 0x10000|BGR555: sample.
 * Caller supplies a validated rule and CTWD image with exactly w*h RGBA pixels. */
static inline int CtSeqImageSample(const CtSeqImage* r,const uint8_t* image,int w,int h,int layer,int x,int y,int* used) {
  if(used) *used=0;
  if (!r || layer!=r->layer || (x>=0 && x<256)) return -1;
  if (!image || w<1 || w>4096 || h<1 || h>4096 ||
      r->width>w || r->right>w-r->width || r->sy>h-r->height ||
      x < -r->width || x >= 256+r->width || y<r->dy || y>=r->dy+r->height) return 0x10000;
  int ix=x<0?x+r->width:r->right+x-256, iy=r->sy+y-r->dy;
  const uint8_t* q=image+4*((size_t)iy*(size_t)w+(size_t)ix);
  if(q[3]<r->alpha) return 0x10000;
  if(used) *used=1;
  return 0x10000 | (q[0]>>3) | (q[1]>>3)<<5 | (q[2]>>3)<<10;
}
#endif
