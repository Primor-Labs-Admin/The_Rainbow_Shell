#include "ct_te_stage.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
/* Hash covers format, caller's compatibility ID, era, lengths and payload.
 * This is accidental-corruption detection, not authentication. */
static int digest(const uint8_t* data,size_t n,uint8_t out[32]){
  uint8_t* copy=malloc(n);if(!copy)return 0;memcpy(copy,data,n);memset(copy+52,0,32);CtTeSha256(copy,n,out);free(copy);return 1;
}
void CtTeStageFree(CtTeStage* c){if(c){CtSceneFree(c->scene);free(c);}}
int CtTeStageCapture(const CtTeStage* c,unsigned era,const uint8_t id[32],uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;
  if(!c||!c->scene||!id||era>7)return 0;
  uint8_t* ram=CtSceneMem7E(c->scene);if(!ram||c->battle.mem!=ram||c->battle.glb!=ram+0x10000)return 0;
  uint8_t* p[CT_TE_STAGE_COUNT]={0};size_t z[CT_TE_STAGE_COUNT]={0};size_t total=CT_TE_STAGE_HEADER;int ok=0;
  if(!CtSceneCaptureComponent(c->scene,c->player,&p[0],&z[0])||
     !CtTeWorldCapture(&c->world.cam,&c->world.mover,&c->world.stream,ram,era,&p[1],&z[1])||
     !CtTeWorldPassPack(&c->pass,ram,&p[2],&z[2])||!CtTeBattleCapture(&c->battle,&p[3],&z[3])||
     !CtTeBattleDmaPack(&c->dma,ram,ram+0x10000,&p[4],&z[4])||
     !CtTeBattleQueuesPack(&c->queues,ram,ram+0x10000,&p[5],&z[5]))goto done;
  for(unsigned i=0;i<CT_TE_STAGE_COUNT;i++){if(!z[i]||z[i]>CT_TE_STATE_MAX-total)goto done;total+=z[i];}
  uint8_t* b=calloc(1,total);if(!b)goto done;memcpy(b,"TRSSTG01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,era);memcpy(b+20,id,32);
  size_t off=CT_TE_STAGE_HEADER;
  for(unsigned i=0;i<CT_TE_STAGE_COUNT;i++){CtTeStatePut32(b+84+4*i,(uint32_t)z[i]);memcpy(b+off,p[i],z[i]);off+=z[i];}
  uint8_t h[32];if(!digest(b,total,h)){free(b);goto done;}memcpy(b+52,h,32);*out=b;*len=total;ok=1;
done:for(unsigned i=0;i<CT_TE_STAGE_COUNT;i++)free(p[i]);return ok;
}
CtTeStage* CtTeStageRestore(CtScene* scene,const uint8_t* b,size_t n,unsigned era,const uint8_t* ext[2],const uint8_t id[32]){
  if(!scene)return NULL;
  CtTeStage* c=NULL;uint8_t h[32];const uint8_t* p[CT_TE_STAGE_COUNT];size_t z[CT_TE_STAGE_COUNT];
  if(!b||!id||!ext||era>7||n<CT_TE_STAGE_HEADER||n>CT_TE_STATE_MAX||memcmp(b,"TRSSTG01",8)||
     CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=era||memcmp(b+20,id,32))goto fail;
  size_t off=CT_TE_STAGE_HEADER;
  for(unsigned i=0;i<CT_TE_STAGE_COUNT;i++){z[i]=CtTeStateU32(b+84+4*i);if(!z[i]||z[i]>n-off)goto fail;p[i]=b+off;off+=z[i];}
  if(off!=n||!digest(b,n,h)||memcmp(h,b+52,32))goto fail;
  c=calloc(1,sizeof *c);if(!c)goto fail;c->scene=scene;
  /* Scene first: every subsequent codec verifies the exact restored WRAM. */
  if(!CtSceneRestoreComponent(scene,p[0],z[0],c->player))goto fail;
  uint8_t* ram=CtSceneMem7E(scene);
  if(!ram||!CtTeWorldStage(&c->world,p[1],z[1],ram,era,ext)||!CtTeWorldPassStage(&c->pass,p[2],z[2],ram)||
     !CtTeBattleStage(&c->battle,p[3],z[3],ram,ram+0x10000)||!CtTeBattleDmaStage(&c->dma,p[4],z[4],ram,ram+0x10000)||
     !CtTeBattleQueuesStage(&c->queues,p[5],z[5],ram,ram+0x10000))goto fail;
  return c;
fail:if(c)CtTeStageFree(c);else CtSceneFree(scene);return NULL;
}
CtTeStage* CtTeStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,
    const uint8_t* data,size_t len,unsigned era,const uint8_t* ext[2],const uint8_t id[32]){
  CtScene* detached=CtSceneCreateDetached(raw,rawLen,location);
  return detached?CtTeStageRestore(detached,data,len,era,ext,id):NULL;
}
void CtTeStageAudioFree(CtTeStageAudio* c){
  if(c){CtAudioStageFree(c->audio);CtTeStageFree(c->state);free(c);}
}
int CtTeStageCaptureWithAudio(const CtTeStage* c,const CtAudio* audio,unsigned era,
    const uint8_t id[32],uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;if(!out||!len||!c||!c->scene||!audio||!id||era>7)return 0;
  uint8_t *state=NULL,*snd=NULL,*b=NULL;size_t sn=0,an=0;int ok=0;
  const uint8_t* ram=CtSceneMem7E(c->scene);if(!ram)return 0;
  if(!CtTeStageCapture(c,era,id,&state,&sn)||!CtAudioCaptureComponent(audio,ram,id,&snd,&an))goto done;
  if(!sn||!an||sn>CT_TE_STATE_MAX-CT_TE_STAGE_AUDIO_HEADER||an>CT_TE_STATE_MAX-CT_TE_STAGE_AUDIO_HEADER-sn)goto done;
  size_t total=CT_TE_STAGE_AUDIO_HEADER+sn+an;
  b=calloc(1,total);if(!b)goto done;
  memcpy(b,"TRSSTG02",8);CtTeStatePut32(b+8,2);CtTeStatePut32(b+12,(uint32_t)total);
  CtTeStatePut32(b+16,era);memcpy(b+20,id,32);
  CtTeStatePut32(b+84,(uint32_t)sn);CtTeStatePut32(b+88,(uint32_t)an);
  memcpy(b+CT_TE_STAGE_AUDIO_HEADER,state,sn);memcpy(b+CT_TE_STAGE_AUDIO_HEADER+sn,snd,an);
  uint8_t h[32];if(!digest(b,total,h))goto done;memcpy(b+52,h,32);
  *out=b;*len=total;b=NULL;ok=1;
done:free(state);free(snd);free(b);return ok;
}
CtTeStageAudio* CtTeStageRestoreWithAudioFromScript(const uint8_t* raw,int rawLen,
    unsigned location,const uint8_t* b,size_t n,unsigned era,
    const uint8_t* ext[2],const uint8_t id[32],const CtAudio* liveAudio){
  if(!raw||!b||!id||!ext||!liveAudio||era>7||n<CT_TE_STAGE_AUDIO_HEADER||n>CT_TE_STATE_MAX||
     memcmp(b,"TRSSTG02",8)||CtTeStateU32(b+8)!=2||CtTeStateU32(b+12)!=n||
     CtTeStateU32(b+16)!=era||memcmp(b+20,id,32))return NULL;
  size_t sn=CtTeStateU32(b+84),an=CtTeStateU32(b+88),payload=n-CT_TE_STAGE_AUDIO_HEADER;
  uint8_t h[32];if(!sn||sn>=payload||an!=payload-sn||!digest(b,n,h)||memcmp(h,b+52,32))return NULL;
  CtTeStageAudio* c=calloc(1,sizeof *c);if(!c)return NULL;
  c->state=CtTeStageRestoreFromScript(raw,rawLen,location,b+CT_TE_STAGE_AUDIO_HEADER,sn,era,ext,id);
  if(!c->state)goto fail;
  c->audio=CtAudioStageComponent(liveAudio,CtSceneMem7E(c->state->scene),id,b+CT_TE_STAGE_AUDIO_HEADER+sn,an);
  if(!c->audio)goto fail;
  return c;
fail:CtTeStageAudioFree(c);return NULL;
}
int CtTeProbeSceneAudio(CtScene* live,const double player[4],const CtAudio* audio,
    const uint8_t* raw,int rawLen,unsigned location,const uint8_t id[32]){
  if(!live||!audio||!player||!raw||!id)return 0;
  const uint8_t* ram=CtSceneMem7E(live);if(!ram)return 0;
  uint8_t *scene=NULL,*snd=NULL,*again=NULL;size_t sn=0,an=0,rn=0;int ok=0;
  CtScene* candidate=NULL;CtTeAudioStage* audioCandidate=NULL;double pos[4];
  if(!CtSceneCaptureComponent(live,player,&scene,&sn)||!CtAudioCaptureComponent(audio,ram,id,&snd,&an))goto done;
  candidate=CtSceneCreateDetached(raw,rawLen,location);
  if(!candidate||!CtSceneRestoreComponent(candidate,scene,sn,pos))goto done;
  audioCandidate=CtAudioStageComponent(audio,CtSceneMem7E(candidate),id,snd,an);
  if(!audioCandidate||!CtSceneCaptureComponent(candidate,pos,&again,&rn))goto done;
  ok=rn==sn&&!memcmp(scene,again,sn);
done:CtAudioStageFree(audioCandidate);CtSceneFree(candidate);free(scene);free(snd);free(again);return ok;
}
#endif
