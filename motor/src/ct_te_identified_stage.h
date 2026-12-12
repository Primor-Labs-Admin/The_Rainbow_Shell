#ifndef CT_TE_IDENTIFIED_STAGE_H
#define CT_TE_IDENTIFIED_STAGE_H
/* DEV05.12: typed manifest entry points for the DEV05.11 detached staging
 * transaction. Callers must build this manifest from verified live resources,
 * NOT from metadata stored in a snapshot. Existing diagnostic APIs remain
 * available; these wrappers do not grant permission to install or resume. */
#include "ct_te_stage.h"
#include "ct_te_identity.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
static inline int CtTeStageCaptureIdentified(const CtTeStage* state,const CtAudio* audio,unsigned era,
    const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;if(!out||!len)return 0;
  uint8_t id[32];if(!CtTeIdentityBuild(items,count,covered,id))return 0;
  return CtTeStageCaptureWithAudio(state,audio,era,id,out,len);
}
static inline CtTeStageAudio* CtTeStageRestoreIdentifiedFromScript(const uint8_t* raw,int rawLen,
    unsigned location,const uint8_t* data,size_t len,unsigned era,const uint8_t* ext[2],
    const CtTeIdentityItem* items,size_t count,unsigned covered,const CtAudio* liveAudio){
  uint8_t id[32];if(!CtTeIdentityBuild(items,count,covered,id))return NULL;
  return CtTeStageRestoreWithAudioFromScript(raw,rawLen,location,data,len,era,ext,id,liveAudio);
}
#endif
#endif
