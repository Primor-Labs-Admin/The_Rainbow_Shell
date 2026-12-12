#ifndef CT_TE_INPUT_STAGE_H
#define CT_TE_INPUT_STAGE_H
#include "ct_te_video_stage.h"
#include "ct_te_field_input.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Ten-component diagnostic envelope. No live install; session counters
 * remain evidence, not commands to inject into a fresh process. */
#define CT_TE_INPUT_STAGE_HEADER 84u
typedef struct {CtTeVideoStage* components;CtTeFieldInput input;} CtTeInputStage;
static inline void CtTeInputStageFree(CtTeInputStage* s){if(s){CtTeVideoStageFree(s->components);free(s);}}
static inline int CtTeInputStageCapture(const CtTeStage* state,const CtAudio* audio,const CtTeFieldClock* clock,const CtTeFieldVideo* video,const CtTeFieldInput* input,unsigned location,unsigned era,const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;if(!out||!len||!state||!state->scene||!clock)return 0;
  uint8_t id[32],rec[CT_TE_INPUT_SIZE],*inner=NULL;size_t n=0;
  if(!CtTeIdentityBuild(items,count,covered,id)||!CtTeInputEncode(input,CtSceneMem7E(state->scene),location,clock->frame,id,rec)||
    !CtTeVideoStageCapture(state,audio,clock,video,location,era,items,count,covered,&inner,&n))return 0;
  if(n>CT_TE_STATE_MAX-CT_TE_INPUT_STAGE_HEADER-CT_TE_INPUT_SIZE){free(inner);return 0;}
  size_t total=CT_TE_INPUT_STAGE_HEADER+n+sizeof rec;uint8_t* b=calloc(1,total);if(!b){free(inner);return 0;}
  memcpy(b,"TRSSTG05",8);CtTeStatePut32(b+8,5);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,(uint32_t)n);memcpy(b+20,id,32);
  memcpy(b+CT_TE_INPUT_STAGE_HEADER,inner,n);free(inner);memcpy(b+CT_TE_INPUT_STAGE_HEADER+n,rec,sizeof rec);
  CtTeSha256(b,total,b+52);*out=b;*len=total;return 1;
}
static inline CtTeInputStage* CtTeInputStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,const uint8_t* b,size_t n,unsigned era,const uint8_t* ext[2],const CtTeIdentityItem* items,size_t count,unsigned covered,const CtAudio* audio){
  uint8_t id[32],h[32];if(!b||n<CT_TE_INPUT_STAGE_HEADER+CT_TE_VIDEO_STAGE_MIN+CT_TE_INPUT_SIZE||n>CT_TE_STATE_MAX||
    memcmp(b,"TRSSTG05",8)||CtTeStateU32(b+8)!=5||CtTeStateU32(b+12)!=n||!CtTeIdentityBuild(items,count,covered,id)||memcmp(b+20,id,32))return NULL;
  size_t sn=CtTeStateU32(b+16);if(sn!=n-CT_TE_INPUT_STAGE_HEADER-CT_TE_INPUT_SIZE)return NULL;
  uint8_t* copy=malloc(n);if(!copy)return NULL;memcpy(copy,b,n);memset(copy+52,0,32);CtTeSha256(copy,n,h);free(copy);if(memcmp(h,b+52,32))return NULL;
  CtTeInputStage* s=calloc(1,sizeof *s);if(!s)return NULL;
  s->components=CtTeVideoStageRestoreFromScript(raw,rawLen,location,b+CT_TE_INPUT_STAGE_HEADER,sn,era,ext,items,count,covered,audio);
  if(!s->components){free(s);return NULL;}
  const CtTeClockStage* c=s->components->components;
  if(!CtTeInputDecode(b+CT_TE_INPUT_STAGE_HEADER+sn,CT_TE_INPUT_SIZE,CtSceneMem7E(c->components->state->scene),location,c->clock.frame,id,&s->input)){CtTeInputStageFree(s);return NULL;}
  return s;
}
#endif
#endif
