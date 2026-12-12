#ifndef CT_TE_RING_CACHE_H
#define CT_TE_RING_CACHE_H
#include "ct_te_field_video.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Validity bits select which tilemap words are authoritative. Bind the
 * cache to the complete VRAM image, not merely the same map or frame. */
#define CT_TE_RING_WORDS 0x1800u
#define CT_TE_RING_MASK (CT_TE_RING_WORDS/8u)
#define CT_TE_RING_SIZE (100u+CT_TE_RING_MASK+32u)
typedef struct {uint32_t foreign,bg3_plane,real;uint8_t known[CT_TE_RING_WORDS];} CtTeRingCache;
static inline int CtTeRingVramDigest(const uint16_t* vr,uint8_t h[32]){
  if(!vr||!h)return 0;
  uint8_t* b=malloc(2u*CT_TE_VIDEO_WORDS);if(!b)return 0;
  for(unsigned i=0;i<CT_TE_VIDEO_WORDS;i++){b[2*i]=(uint8_t)vr[i];b[2*i+1]=(uint8_t)(vr[i]>>8);}
  CtTeSha256(b,2u*CT_TE_VIDEO_WORDS,h);free(b);return 1;
}
static inline int CtTeRingEncode(const CtTeRingCache* s,const uint16_t* vr,unsigned loc,unsigned frame,const uint8_t id[32],uint8_t out[CT_TE_RING_SIZE]){
  if(!s||!vr||!id||!out||loc>511||frame>INT32_MAX||s->foreign>1||s->bg3_plane>1||s->real!=1)return 0;
  uint8_t b[CT_TE_RING_SIZE]={0};memcpy(b,"TRSRNG01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,CT_TE_RING_SIZE);CtTeStatePut32(b+16,loc);CtTeStatePut32(b+20,frame);memcpy(b+24,id,32);
  if(!CtTeRingVramDigest(vr,b+56))return 0;
  CtTeStatePut32(b+88,s->foreign);CtTeStatePut32(b+92,s->bg3_plane);CtTeStatePut32(b+96,s->real);
  for(unsigned i=0;i<CT_TE_RING_WORDS;i++){if(s->known[i]>1)return 0;b[100+i/8]|=(uint8_t)(s->known[i]<<(i%8));}
  CtTeSha256(b,CT_TE_RING_SIZE-32,b+CT_TE_RING_SIZE-32);memcpy(out,b,sizeof b);return 1;
}
static inline int CtTeRingDecode(const uint8_t* b,size_t n,const uint16_t* vr,unsigned loc,unsigned frame,const uint8_t id[32],CtTeRingCache* out){
  if(!b||!vr||!id||!out||n!=CT_TE_RING_SIZE||loc>511||frame>INT32_MAX||memcmp(b,"TRSRNG01",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=loc||CtTeStateU32(b+20)!=frame||memcmp(b+24,id,32))return 0;
  uint8_t h[32];CtTeSha256(b,n-32,h);if(memcmp(h,b+n-32,32)||!CtTeRingVramDigest(vr,h)||memcmp(h,b+56,32))return 0;
  CtTeRingCache s={.foreign=CtTeStateU32(b+88),.bg3_plane=CtTeStateU32(b+92),.real=CtTeStateU32(b+96)};
  if(s.foreign>1||s.bg3_plane>1||s.real!=1)return 0;
  for(unsigned i=0;i<CT_TE_RING_WORDS;i++)s.known[i]=(b[100+i/8]>>(i%8))&1;
  *out=s;return 1;
}
static inline int CtTeRingProbe(const CtTeRingCache* s,const uint16_t* vr,unsigned loc,unsigned frame,const uint8_t id[32]){
  uint8_t b[CT_TE_RING_SIZE],r[CT_TE_RING_SIZE];CtTeRingCache t;
  return CtTeRingEncode(s,vr,loc,frame,id,b)&&CtTeRingDecode(b,sizeof b,vr,loc,frame,id,&t)&&CtTeRingEncode(&t,vr,loc,frame,id,r)&&!memcmp(b,r,sizeof b);
}
#endif
#endif
