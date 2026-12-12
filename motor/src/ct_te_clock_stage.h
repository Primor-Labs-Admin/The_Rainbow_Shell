#ifndef CT_TE_CLOCK_STAGE_H
#define CT_TE_CLOCK_STAGE_H
/* Diagnostic eight-component stage. No disk writes or live installation. */
#include "ct_te_stage.h"
#include "ct_te_field_clock.h"
#include "ct_te_identity.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* TRSSTG03: version, total, inner length, identity, inner+clock binding,
 * followed by TRSSTG02 and TRSCLK01. The binding is not authentication. */
#define CT_TE_CLOCK_STAGE_HEADER 84u
static inline int CtTeClockStageSeal(const uint8_t* inner,size_t n,const CtTeFieldClock* clock,
    const uint8_t id[32],uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;
  if(!out||!len||!inner||!id||n<CT_TE_STAGE_AUDIO_HEADER||n>CT_TE_STATE_MAX-CT_TE_CLOCK_STAGE_HEADER-CT_TE_FIELD_CLOCK_SIZE||
     memcmp(inner,"TRSSTG02",8)||memcmp(inner+20,id,32)||CtTeStateU32(inner+12)!=n)return 0;
  uint8_t enc[CT_TE_FIELD_CLOCK_SIZE];if(!CtTeFieldClockEncode(clock,enc))return 0;
  size_t total=CT_TE_CLOCK_STAGE_HEADER+n+sizeof enc;
  uint8_t* b=calloc(1,total);if(!b)return 0;
  memcpy(b,"TRSSTG03",8);CtTeStatePut32(b+8,3);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,(uint32_t)n);memcpy(b+20,id,32);
  memcpy(b+CT_TE_CLOCK_STAGE_HEADER,inner,n);memcpy(b+CT_TE_CLOCK_STAGE_HEADER+n,enc,sizeof enc);
  /* Hash all bytes with digest field zero. */
  CtTeSha256(b,total,b+52);*out=b;*len=total;return 1;
}
static inline int CtTeClockStageOpen(const uint8_t* b,size_t n,const uint8_t id[32],
    const uint8_t** inner,size_t* len,CtTeFieldClock* clock){
  if(inner)*inner=NULL;if(len)*len=0;
  if(!b||!id||!inner||!len||!clock||n<CT_TE_CLOCK_STAGE_HEADER+CT_TE_STAGE_AUDIO_HEADER+CT_TE_FIELD_CLOCK_SIZE||n>CT_TE_STATE_MAX||
     memcmp(b,"TRSSTG03",8)||CtTeStateU32(b+8)!=3||CtTeStateU32(b+12)!=n||memcmp(b+20,id,32))return 0;
  size_t sn=CtTeStateU32(b+16);if(sn!=n-CT_TE_CLOCK_STAGE_HEADER-CT_TE_FIELD_CLOCK_SIZE)return 0;
  const uint8_t* p=b+CT_TE_CLOCK_STAGE_HEADER;
  if(memcmp(p,"TRSSTG02",8)||CtTeStateU32(p+12)!=sn||memcmp(p+20,id,32))return 0;
  uint8_t* copy=malloc(n);if(!copy)return 0;memcpy(copy,b,n);memset(copy+52,0,32);uint8_t h[32];CtTeSha256(copy,n,h);free(copy);
  if(memcmp(h,b+52,32))return 0;
  CtTeFieldClock candidate;if(!CtTeFieldClockDecode(p+sn,CT_TE_FIELD_CLOCK_SIZE,&candidate))return 0;
  *clock=candidate;*inner=p;*len=sn;return 1;
}
typedef struct {CtTeStageAudio* components;CtTeFieldClock clock;} CtTeClockStage;
static inline void CtTeClockStageFree(CtTeClockStage* c){if(c){CtTeStageAudioFree(c->components);free(c);}}
static inline int CtTeClockStageCapture(const CtTeStage* state,const CtAudio* audio,const CtTeFieldClock* clock,
    unsigned era,const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;if(!out||!len||!CtTeFieldClockValid(clock))return 0;
  uint8_t id[32],*p=NULL;size_t n=0;
  if(!CtTeIdentityBuild(items,count,covered,id)||!CtTeStageCaptureWithAudio(state,audio,era,id,&p,&n))return 0;
  int ok=CtTeClockStageSeal(p,n,clock,id,out,len);free(p);return ok;
}
static inline CtTeClockStage* CtTeClockStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,
    const uint8_t* b,size_t n,unsigned era,const uint8_t* ext[2],const CtTeIdentityItem* items,size_t count,unsigned covered,const CtAudio* audio){
  uint8_t id[32];const uint8_t* p=NULL;size_t sn=0;CtTeFieldClock clock;
  if(!CtTeIdentityBuild(items,count,covered,id)||!CtTeClockStageOpen(b,n,id,&p,&sn,&clock))return NULL;
  CtTeClockStage* c=calloc(1,sizeof *c);if(!c)return NULL;
  c->components=CtTeStageRestoreWithAudioFromScript(raw,rawLen,location,p,sn,era,ext,id,audio);
  if(!c->components){free(c);return NULL;}c->clock=clock;return c;
}
#endif
#endif
