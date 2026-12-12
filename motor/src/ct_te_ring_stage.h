#ifndef CT_TE_RING_STAGE_H
#define CT_TE_RING_STAGE_H
#include "ct_te_input_stage.h"
#include "ct_te_ring_cache.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Eleven-component detached candidate; no live install. */
#define CT_TE_RING_STAGE_HEADER 84u
#define CT_TE_RING_STAGE_MIN (CT_TE_RING_STAGE_HEADER+CT_TE_INPUT_STAGE_HEADER+CT_TE_VIDEO_STAGE_MIN+CT_TE_INPUT_SIZE+CT_TE_RING_SIZE)
typedef struct {CtTeInputStage* components;CtTeRingCache ring;} CtTeRingStage;
static inline void CtTeRingStageFree(CtTeRingStage* s){if(s){CtTeInputStageFree(s->components);free(s);}}
static inline int CtTeRingStageCapture(const CtTeStage* state,const CtAudio* audio,const CtTeFieldClock* clock,const CtTeFieldVideo* video,const CtTeFieldInput* input,const CtTeRingCache* ring,unsigned location,unsigned era,const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;if(!out||!len||!clock||!video)return 0;
  uint8_t id[32],rec[CT_TE_RING_SIZE],*inner=NULL;size_t n=0;
  if(!CtTeIdentityBuild(items,count,covered,id)||!CtTeRingEncode(ring,video->vram,location,clock->frame,id,rec)||
     !CtTeInputStageCapture(state,audio,clock,video,input,location,era,items,count,covered,&inner,&n))return 0;
  if(n>CT_TE_STATE_MAX-CT_TE_RING_STAGE_HEADER-CT_TE_RING_SIZE){free(inner);return 0;}
  size_t total=CT_TE_RING_STAGE_HEADER+n+sizeof rec;uint8_t* b=calloc(1,total);if(!b){free(inner);return 0;}
  memcpy(b,"TRSSTG06",8);CtTeStatePut32(b+8,6);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,(uint32_t)n);memcpy(b+20,id,32);
  memcpy(b+CT_TE_RING_STAGE_HEADER,inner,n);free(inner);memcpy(b+CT_TE_RING_STAGE_HEADER+n,rec,sizeof rec);CtTeSha256(b,total,b+52);*out=b;*len=total;return 1;
}
static inline CtTeRingStage* CtTeRingStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,const uint8_t* b,size_t n,unsigned era,const uint8_t* ext[2],const CtTeIdentityItem* items,size_t count,unsigned covered,const CtAudio* audio){
  uint8_t id[32],h[32];if(!b||n<CT_TE_RING_STAGE_MIN||n>CT_TE_STATE_MAX||memcmp(b,"TRSSTG06",8)||CtTeStateU32(b+8)!=6||CtTeStateU32(b+12)!=n||!CtTeIdentityBuild(items,count,covered,id)||memcmp(b+20,id,32))return NULL;
  size_t sn=CtTeStateU32(b+16);if(sn!=n-CT_TE_RING_STAGE_HEADER-CT_TE_RING_SIZE)return NULL;
  uint8_t* c=malloc(n);if(!c)return NULL;memcpy(c,b,n);memset(c+52,0,32);CtTeSha256(c,n,h);free(c);if(memcmp(h,b+52,32))return NULL;
  CtTeRingStage* s=calloc(1,sizeof *s);if(!s)return NULL;
  s->components=CtTeInputStageRestoreFromScript(raw,rawLen,location,b+CT_TE_RING_STAGE_HEADER,sn,era,ext,items,count,covered,audio);
  if(!s->components){free(s);return NULL;}
  const CtTeVideoStage* v=s->components->components;
  if(!CtTeRingDecode(b+CT_TE_RING_STAGE_HEADER+sn,CT_TE_RING_SIZE,v->video.vram,location,v->components->clock.frame,id,&s->ring)){CtTeRingStageFree(s);return NULL;}
  return s;
}
#endif
#endif
