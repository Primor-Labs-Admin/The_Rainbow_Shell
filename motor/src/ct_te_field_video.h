#ifndef CT_TE_FIELD_VIDEO_H
#define CT_TE_FIELD_VIDEO_H
/* Partial field cache; OAM is the WRAM mirror, not the last hardware upload. */
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_VIDEO_WORDS 0x8000u
#define CT_TE_VIDEO_CGRAM 0x200u
#define CT_TE_VIDEO_OAM 0x220u
#define CT_TE_VIDEO_HEADER 88u
#define CT_TE_VIDEO_SIZE (CT_TE_VIDEO_HEADER+2u*CT_TE_VIDEO_WORDS+CT_TE_VIDEO_CGRAM+CT_TE_VIDEO_OAM)
typedef struct {uint16_t vram[CT_TE_VIDEO_WORDS];uint8_t cgram[CT_TE_VIDEO_CGRAM],oam[CT_TE_VIDEO_OAM];} CtTeFieldVideo;
static inline int CtTeVideoEncode(const uint16_t* vr,const uint8_t* cg,const uint8_t* oa,unsigned loc,unsigned frame,const uint8_t id[32],uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;
  if(!out||!len||!vr||!cg||!oa||!id||loc>0x1ff||frame>INT32_MAX)return 0;
  uint8_t* b=calloc(1,CT_TE_VIDEO_SIZE);if(!b)return 0;
  memcpy(b,"TRSVID01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,CT_TE_VIDEO_SIZE);
  CtTeStatePut32(b+16,loc);CtTeStatePut32(b+20,frame);memcpy(b+24,id,32);
  uint8_t* p=b+CT_TE_VIDEO_HEADER;for(unsigned i=0;i<CT_TE_VIDEO_WORDS;i++){p[2*i]=(uint8_t)vr[i];p[2*i+1]=(uint8_t)(vr[i]>>8);}
  memcpy(p+2u*CT_TE_VIDEO_WORDS,cg,CT_TE_VIDEO_CGRAM);memcpy(p+2u*CT_TE_VIDEO_WORDS+CT_TE_VIDEO_CGRAM,oa,CT_TE_VIDEO_OAM);
  uint8_t h[32];CtTeSha256(b,CT_TE_VIDEO_SIZE,h);memcpy(b+56,h,32);*out=b;*len=CT_TE_VIDEO_SIZE;return 1;
}
/* Expected values come from trusted staged/live context, not the record. */
static inline int CtTeVideoDecode(const uint8_t* b,size_t n,unsigned loc,unsigned frame,const uint8_t id[32],const uint8_t* expected_oam,CtTeFieldVideo* out){
  if(!b||!id||!expected_oam||!out||n!=CT_TE_VIDEO_SIZE||loc>0x1ff||frame>INT32_MAX||memcmp(b,"TRSVID01",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=loc||CtTeStateU32(b+20)!=frame||memcmp(b+24,id,32))return 0;
  const uint8_t* p=b+CT_TE_VIDEO_HEADER;const uint8_t* oa=p+2u*CT_TE_VIDEO_WORDS+CT_TE_VIDEO_CGRAM;
  if(memcmp(oa,expected_oam,CT_TE_VIDEO_OAM))return 0;
  uint8_t* copy=malloc(n);if(!copy)return 0;memcpy(copy,b,n);memset(copy+56,0,32);uint8_t h[32];CtTeSha256(copy,n,h);free(copy);
  if(memcmp(h,b+56,32))return 0;
  for(unsigned i=0;i<CT_TE_VIDEO_WORDS;i++)out->vram[i]=(uint16_t)(p[2*i]|(uint16_t)p[2*i+1]<<8);
  memcpy(out->cgram,p+2u*CT_TE_VIDEO_WORDS,CT_TE_VIDEO_CGRAM);memcpy(out->oam,oa,CT_TE_VIDEO_OAM);return 1;
}
static inline int CtTeVideoProbe(const uint16_t* vr,const uint8_t* cg,const uint8_t* oa,unsigned loc,unsigned frame,const uint8_t id[32]){
  uint8_t *b=NULL,*r=NULL;size_t n=0,rn=0;CtTeFieldVideo* s=malloc(sizeof *s);
  int ok=s&&CtTeVideoEncode(vr,cg,oa,loc,frame,id,&b,&n)&&CtTeVideoDecode(b,n,loc,frame,id,oa,s)&&CtTeVideoEncode(s->vram,s->cgram,s->oam,loc,frame,id,&r,&rn)&&n==rn&&!memcmp(b,r,n);
  free(b);free(r);free(s);return ok;
}
#endif
#endif
