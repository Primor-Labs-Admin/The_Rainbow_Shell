#ifndef CT_TE_MMPX_H
#define CT_TE_MMPX_H
/* TE-19 (R14): MMPX 2x, presentation-only pixel-art magnifier.
 *
 * Algorithm: Morgan McGuire and Mara Gagiu, "MMPX Style-Preserving Pixel Art
 * Magnification", Journal of Computer Graphics Techniques 10(2), 2021.
 * This file is an original C implementation written in this project from the
 * rules described in the paper (nearest default; 1:1 edges with luma
 * tie-break; intersections; triangle tips; 2:1 edges). No reference source
 * code was copied. See motor/CREDITS.md.
 *
 * Contract (same discipline as CtTeEdge2xChecked in ct_te_r11.h):
 *  - pure function over caller buffers, no allocation, no globals;
 *  - every output pixel is a copy of an input pixel (palette preserved,
 *    no blending); a uniform image stays uniform;
 *  - refuses (returns 0, output untouched) on NULL, zero/oversized
 *    dimensions, insufficient capacity, or any overlap between src and dst;
 *  - edges are clamped (pixels outside the image repeat the border).
 * Formats: RGB24 (3 bytes/pixel) and 32-bit packed pixels (ARGB or XRGB,
 * compared as whole words; the top byte is treated as alpha in the luma). */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define CT_TE_MMPX_MAX_SIDE 1024u

typedef struct { const uint8_t* p; unsigned w,h,bpp; } CtTeMmpxSrc;

static inline uint32_t CtTeMmpxAt(const CtTeMmpxSrc* s,int x,int y){
  if(x<0)x=0; else if(x>=(int)s->w)x=(int)s->w-1;
  if(y<0)y=0; else if(y>=(int)s->h)y=(int)s->h-1;
  const uint8_t* q=s->p+((size_t)y*s->w+(size_t)x)*s->bpp;
  if(s->bpp==4){uint32_t v;memcpy(&v,q,4);return v;}
  return (uint32_t)q[0]<<16|(uint32_t)q[1]<<8|q[2];
}
static inline void CtTeMmpxPut(uint8_t* dst,unsigned dw,unsigned bpp,unsigned x,unsigned y,uint32_t v){
  uint8_t* q=dst+((size_t)y*dw+x)*bpp;
  if(bpp==4){memcpy(q,&v,4);return;}
  q[0]=(uint8_t)(v>>16);q[1]=(uint8_t)(v>>8);q[2]=(uint8_t)v;
}
/* Rough darkness/opacity measure from the paper: smaller = darker or more
 * opaque. For RGB24 the alpha term is constant, so only R+G+B orders. */
static inline uint32_t CtTeMmpxLuma(uint32_t c){
  uint32_t a=c>>24,r=(c>>16)&255,g=(c>>8)&255,b=c&255;
  return (r+g+b+1)*(256-a);
}
#define CT_MMPX_ALL2(x,a,b) ((x)==(a)&&(x)==(b))
#define CT_MMPX_ALL3(x,a,b,c) (CT_MMPX_ALL2(x,a,b)&&(x)==(c))
#define CT_MMPX_ALL4(x,a,b,c,d) (CT_MMPX_ALL3(x,a,b,c)&&(x)==(d))
#define CT_MMPX_ANY3(x,a,b,c) ((x)==(a)||(x)==(b)||(x)==(c))
#define CT_MMPX_NONE2(x,a,b) ((x)!=(a)&&(x)!=(b))
#define CT_MMPX_NONE4(x,a,b,c,d) (CT_MMPX_NONE2(x,a,b)&&(x)!=(c)&&(x)!=(d))

static inline void CtTeMmpxCore(const CtTeMmpxSrc* s,uint8_t* dst){
  const unsigned dw=s->w*2,bpp=s->bpp;
  for(int y=0;y<(int)s->h;y++)for(int x=0;x<(int)s->w;x++){
#define S_(dx,dy) CtTeMmpxAt(s,x+(dx),y+(dy))
    const uint32_t A=S_(-1,-1),B=S_(0,-1),C=S_(1,-1);
    const uint32_t D=S_(-1,0), E=S_(0,0), F=S_(1,0);
    const uint32_t G=S_(-1,1), H=S_(0,1), I=S_(1,1);
    uint32_t J=E,K=E,L=E,M=E;
    if(((A^E)|(B^E)|(C^E)|(D^E)|(F^E)|(G^E)|(H^E)|(I^E))!=0){
      const uint32_t P=S_(0,-2),Q=S_(-2,0),R=S_(2,0),Sx=S_(0,2);
      const uint32_t Bl=CtTeMmpxLuma(B),Dl=CtTeMmpxLuma(D),El=CtTeMmpxLuma(E);
      const uint32_t Fl=CtTeMmpxLuma(F),Hl=CtTeMmpxLuma(H);
      /* 1:1 edges; the luma tie-break refines the darker side. */
      if(D==B&&D!=H&&D!=F&&(El>=Dl||E==A)&&CT_MMPX_ANY3(E,A,C,G)&&(El<Dl||A!=D||E!=P||E!=Q))J=D;
      if(B==F&&B!=D&&B!=H&&(El>=Bl||E==C)&&CT_MMPX_ANY3(E,A,C,I)&&(El<Bl||C!=B||E!=P||E!=R))K=B;
      if(H==D&&H!=F&&H!=B&&(El>=Hl||E==G)&&CT_MMPX_ANY3(E,A,G,I)&&(El<Hl||G!=H||E!=Sx||E!=Q))L=H;
      if(F==H&&F!=B&&F!=D&&(El>=Fl||E==I)&&CT_MMPX_ANY3(E,C,G,I)&&(El<Fl||I!=H||E!=R||E!=Sx))M=F;
      /* Intersections. */
      if(E!=F&&CT_MMPX_ALL4(E,C,I,D,Q)&&CT_MMPX_ALL2(F,B,H)&&F!=S_(3,0)){K=F;M=F;}
      if(E!=D&&CT_MMPX_ALL4(E,A,G,F,R)&&CT_MMPX_ALL2(D,B,H)&&D!=S_(-3,0)){J=D;L=D;}
      if(E!=H&&CT_MMPX_ALL4(E,G,I,B,P)&&CT_MMPX_ALL2(H,D,F)&&H!=S_(0,3)){L=H;M=H;}
      if(E!=B&&CT_MMPX_ALL4(E,A,C,H,Sx)&&CT_MMPX_ALL2(B,D,F)&&B!=S_(0,-3)){J=B;K=B;}
      /* Triangle tips. */
      if(Bl<El&&CT_MMPX_ALL4(E,G,H,I,Sx)&&CT_MMPX_NONE4(E,A,D,C,F)){J=B;K=B;}
      if(Hl<El&&CT_MMPX_ALL4(E,A,B,C,P)&&CT_MMPX_NONE4(E,D,G,I,F)){L=H;M=H;}
      if(Fl<El&&CT_MMPX_ALL4(E,A,D,G,Q)&&CT_MMPX_NONE4(E,B,C,I,H)){K=F;M=F;}
      if(Dl<El&&CT_MMPX_ALL4(E,C,F,I,R)&&CT_MMPX_NONE4(E,B,A,G,H)){J=D;L=D;}
      /* 2:1 edges: extend a value already chosen above. */
      if(H!=B){
        if(H!=A&&H!=E&&H!=C){
          if(CT_MMPX_ALL3(H,G,F,R)&&CT_MMPX_NONE2(H,D,S_(2,-1)))L=M;
          if(CT_MMPX_ALL3(H,I,D,Q)&&CT_MMPX_NONE2(H,F,S_(-2,-1)))M=L;
        }
        if(B!=I&&B!=G&&B!=E){
          if(CT_MMPX_ALL3(B,A,F,R)&&CT_MMPX_NONE2(B,D,S_(2,1)))J=K;
          if(CT_MMPX_ALL3(B,C,D,Q)&&CT_MMPX_NONE2(B,F,S_(-2,1)))K=J;
        }
      }
      if(F!=D){
        if(D!=I&&D!=E&&D!=C){
          if(CT_MMPX_ALL3(D,A,H,Sx)&&CT_MMPX_NONE2(D,B,S_(1,2)))J=L;
          if(CT_MMPX_ALL3(D,G,B,P)&&CT_MMPX_NONE2(D,H,S_(1,-2)))L=J;
        }
        if(F!=E&&F!=A&&F!=G){
          if(CT_MMPX_ALL3(F,C,H,Sx)&&CT_MMPX_NONE2(F,B,S_(-1,2)))K=M;
          if(CT_MMPX_ALL3(F,I,B,P)&&CT_MMPX_NONE2(F,H,S_(-1,-2)))M=K;
        }
      }
    }
#undef S_
    CtTeMmpxPut(dst,dw,bpp,(unsigned)x*2,(unsigned)y*2,J);
    CtTeMmpxPut(dst,dw,bpp,(unsigned)x*2+1,(unsigned)y*2,K);
    CtTeMmpxPut(dst,dw,bpp,(unsigned)x*2,(unsigned)y*2+1,L);
    CtTeMmpxPut(dst,dw,bpp,(unsigned)x*2+1,(unsigned)y*2+1,M);
  }
}
#undef CT_MMPX_ALL2
#undef CT_MMPX_ALL3
#undef CT_MMPX_ALL4
#undef CT_MMPX_ANY3
#undef CT_MMPX_NONE2
#undef CT_MMPX_NONE4

/* Shared guard: dimensions, capacities in bytes, and no overlap at all
 * (including partial aliases). Output is untouched when this fails. */
static inline int CtTeMmpxGuard(const void* src,size_t srcCap,const void* dst,size_t dstCap,
    unsigned w,unsigned h,unsigned bpp){
  if(!src||!dst||!w||!h||w>CT_TE_MMPX_MAX_SIDE||h>CT_TE_MMPX_MAX_SIDE)return 0;
  size_t n=(size_t)w*h*bpp;
  if(srcCap<n||dstCap<n*4)return 0;
  uintptr_t a=(uintptr_t)src,b=(uintptr_t)dst;
  if((a<=b&&b-a<n)||(b<a&&a-b<n*4))return 0;
  return 1;
}
static inline int CtTeMmpx2xRgb24Checked(const uint8_t* src,size_t srcCap,uint8_t* dst,size_t dstCap,unsigned w,unsigned h){
  if(!CtTeMmpxGuard(src,srcCap,dst,dstCap,w,h,3))return 0;
  CtTeMmpxSrc s={src,w,h,3};CtTeMmpxCore(&s,dst);return 1;
}
/* 32-bit pixels; capacities are in bytes, buffers may be unaligned. */
static inline int CtTeMmpx2xArgb32Checked(const uint32_t* src,size_t srcCap,uint32_t* dst,size_t dstCap,unsigned w,unsigned h){
  if(!CtTeMmpxGuard(src,srcCap,dst,dstCap,w,h,4))return 0;
  CtTeMmpxSrc s={(const uint8_t*)src,w,h,4};CtTeMmpxCore(&s,(uint8_t*)dst);return 1;
}
/* Nearest-neighbour 2x with the same guard: the reference and fallback. */
static inline int CtTeNearest2xRgb24Checked(const uint8_t* src,size_t srcCap,uint8_t* dst,size_t dstCap,unsigned w,unsigned h){
  if(!CtTeMmpxGuard(src,srcCap,dst,dstCap,w,h,3))return 0;
  for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)for(unsigned k=0;k<4;k++)
    memcpy(dst+(((size_t)y*2+k/2)*w*2+x*2+k%2)*3,src+((size_t)y*w+x)*3,3);
  return 1;
}
/* Selector for a future opt-in profile. Returns the filter actually used:
 * 2 = MMPX, 1 = nearest fallback (unknown mode or MMPX refused), 0 = refused.
 * mode 4 requests MMPX; every other mode means nearest. */
#define CT_TE_FILTER_MMPX 4
static inline int CtTeFilter2xRgb24(int mode,const uint8_t* src,size_t srcCap,uint8_t* dst,size_t dstCap,unsigned w,unsigned h){
  if(mode==CT_TE_FILTER_MMPX&&CtTeMmpx2xRgb24Checked(src,srcCap,dst,dstCap,w,h))return 2;
  return CtTeNearest2xRgb24Checked(src,srcCap,dst,dstCap,w,h)?1:0;
}
#endif
