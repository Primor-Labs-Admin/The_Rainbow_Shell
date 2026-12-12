#ifndef CT_TE_VIDEO_STAGE_H
#define CT_TE_VIDEO_STAGE_H
#include "ct_te_clock_stage.h"
#include "ct_te_field_video.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Nine-component diagnostic transaction. A trusted location, identity and
 * the clock/WRAM in the detached candidate constrain the video record. */
#define CT_TE_VIDEO_STAGE_HEADER 84u
#define CT_TE_VIDEO_STAGE_MIN (CT_TE_VIDEO_STAGE_HEADER+CT_TE_CLOCK_STAGE_HEADER+CT_TE_STAGE_AUDIO_HEADER+CT_TE_FIELD_CLOCK_SIZE+CT_TE_VIDEO_SIZE)
typedef struct {CtTeClockStage* components;CtTeFieldVideo video;} CtTeVideoStage;
static inline void CtTeVideoStageFree(CtTeVideoStage* s){if(s){CtTeClockStageFree(s->components);free(s);}}
static inline int CtTeVideoStageCapture(const CtTeStage* state,const CtAudio* audio,const CtTeFieldClock* clock,const CtTeFieldVideo* video,unsigned location,unsigned era,const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;
  if(!out||!len||!state||!state->scene||!clock||!video||location>0x1ff)return 0;
  const uint8_t* ram=CtSceneMem7E(state->scene);if(!ram||memcmp(video->oam,ram+0x700,CT_TE_VIDEO_OAM))return 0;
  uint8_t id[32],*inner=NULL,*v=NULL;size_t n=0,vn=0;int ok=0;
  if(!CtTeIdentityBuild(items,count,covered,id)||!CtTeClockStageCapture(state,audio,clock,era,items,count,covered,&inner,&n)||n>CT_TE_STATE_MAX-CT_TE_VIDEO_STAGE_HEADER-CT_TE_VIDEO_SIZE||!CtTeVideoEncode(video->vram,video->cgram,video->oam,location,clock->frame,id,&v,&vn))goto done;
  size_t total=CT_TE_VIDEO_STAGE_HEADER+n+vn;uint8_t* b=calloc(1,total);if(!b)goto done;
  memcpy(b,"TRSSTG04",8);CtTeStatePut32(b+8,4);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,(uint32_t)n);memcpy(b+20,id,32);
  memcpy(b+CT_TE_VIDEO_STAGE_HEADER,inner,n);memcpy(b+CT_TE_VIDEO_STAGE_HEADER+n,v,vn);CtTeSha256(b,total,b+52);*out=b;*len=total;ok=1;
done:free(inner);free(v);return ok;
}
static inline CtTeVideoStage* CtTeVideoStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,const uint8_t* b,size_t n,unsigned era,const uint8_t* ext[2],const CtTeIdentityItem* items,size_t count,unsigned covered,const CtAudio* audio){
  uint8_t id[32],h[32];if(!b||location>0x1ff||n<CT_TE_VIDEO_STAGE_MIN||n>CT_TE_STATE_MAX||memcmp(b,"TRSSTG04",8)||CtTeStateU32(b+8)!=4||CtTeStateU32(b+12)!=n||!CtTeIdentityBuild(items,count,covered,id)||memcmp(b+20,id,32))return NULL;
  size_t inner=CtTeStateU32(b+16);if(inner!=n-CT_TE_VIDEO_STAGE_HEADER-CT_TE_VIDEO_SIZE)return NULL;
  uint8_t* copy=malloc(n);if(!copy)return NULL;memcpy(copy,b,n);memset(copy+52,0,32);CtTeSha256(copy,n,h);free(copy);if(memcmp(h,b+52,32))return NULL;
  CtTeVideoStage* s=calloc(1,sizeof *s);if(!s)return NULL;
  s->components=CtTeClockStageRestoreFromScript(raw,rawLen,location,b+CT_TE_VIDEO_STAGE_HEADER,inner,era,ext,items,count,covered,audio);
  if(!s->components){free(s);return NULL;}
  const uint8_t* ram=CtSceneMem7E(s->components->components->state->scene);
  if(!ram||!CtTeVideoDecode(b+CT_TE_VIDEO_STAGE_HEADER+inner,CT_TE_VIDEO_SIZE,location,s->components->clock.frame,id,ram+0x700,&s->video)){CtTeVideoStageFree(s);return NULL;}
  return s;
}
#endif
#endif
