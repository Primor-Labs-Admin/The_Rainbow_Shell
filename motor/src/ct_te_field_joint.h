#ifndef CT_TE_FIELD_JOINT_H
#define CT_TE_FIELD_JOINT_H
/* DEV05.19: actual field boundary, partial by construction. Never a save
 * format; no synthetic world/battle state, no complete identity attestation. */
#include "ct_te_stage.h"
#include "ct_te_field_clock.h"
#include "ct_te_field_input.h"
#include "ct_te_ring_cache.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_JOINT_COUNT 6u
#define CT_TE_JOINT_HEADER 120u
#define CT_TE_JOINT_PRESENT 0x3fu /* VM, SPC, clock, video, input, ring */
#define CT_TE_JOINT_MISSING 0x3fu /* world, battle, menu/transition, other caches, external runtime, full identity */
typedef struct {
  CtScene* scene; CtTeAudioStage* audio; double player[4];
  CtTeFieldClock clock; CtTeFieldVideo video; CtTeFieldInput input; CtTeRingCache ring;
} CtTeFieldJoint;
static inline void CtTeFieldJointFree(CtTeFieldJoint* s){if(s){CtAudioStageFree(s->audio);CtSceneFree(s->scene);free(s);}}
/* Partial resource fingerprint, deliberately separate from TRSCID01. */
static inline void CtTeFieldJointIdentity(const uint8_t source[320],unsigned unresolved,uint8_t out[32]){
  uint8_t b[332];memcpy(b,"TRSPID01",8);CtTeStatePut32(b+8,unresolved);memcpy(b+12,source,320);CtTeSha256(b,sizeof b,out);
}
static inline int CtTeFieldJointCapture(const CtScene* scene,const CtAudio* audio,const double player[4],const CtTeFieldClock* clock,
  const uint16_t* vr,const uint8_t* cg,const CtTeFieldInput* input,const CtTeRingCache* ring,const CtTeFieldPhase* phase,
  unsigned loc,const uint8_t id[32],uint8_t** out,size_t* len){
  if(out)*out=NULL;if(len)*len=0;
  if(!out||!len||!scene||!audio||!clock||!id||!CtTeFieldPhaseEligible(phase)||loc>511)return 0;
  /* Existing scene API accepts nonconst for accessing WRAM; no writes. */
  const uint8_t* ram=CtSceneMem7E((CtScene*)scene);if(!ram||((ram[0x100]|ram[0x101]<<8)&511)!=loc)return 0;
  uint8_t *p[CT_TE_JOINT_COUNT]={0},c[CT_TE_FIELD_CLOCK_SIZE],i[CT_TE_INPUT_SIZE],r[CT_TE_RING_SIZE];
  size_t z[CT_TE_JOINT_COUNT]={0,0,sizeof c,0,sizeof i,sizeof r};int ok=0;uint8_t* b=NULL;
  if(!CtSceneCaptureComponent(scene,player,&p[0],&z[0])||!CtAudioCaptureComponent(audio,ram,id,&p[1],&z[1])||
     !CtTeFieldClockEncode(clock,c)||!CtTeVideoEncode(vr,cg,ram+0x700,loc,clock->frame,id,&p[3],&z[3])||
     !CtTeInputEncode(input,ram,loc,clock->frame,id,i)||!CtTeRingEncode(ring,vr,loc,clock->frame,id,r))goto done;
  p[2]=c;p[4]=i;p[5]=r;size_t total=CT_TE_JOINT_HEADER;
  for(unsigned k=0;k<CT_TE_JOINT_COUNT;k++){if(!z[k]||z[k]>CT_TE_STATE_MAX-total)goto done;total+=z[k];}
  b=calloc(1,total);if(!b)goto done;
  memcpy(b,"TRSFLD01",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,(uint32_t)total);CtTeStatePut32(b+16,loc);CtTeStatePut32(b+20,clock->frame);
  CtTeStatePut32(b+24,CT_TE_JOINT_PRESENT);CtTeStatePut32(b+28,CT_TE_JOINT_MISSING);memcpy(b+32,id,32);
  size_t off=CT_TE_JOINT_HEADER;for(unsigned k=0;k<CT_TE_JOINT_COUNT;k++){CtTeStatePut32(b+96+4*k,(uint32_t)z[k]);memcpy(b+off,p[k],z[k]);off+=z[k];}
  CtTeSha256(b,total,b+64);*out=b;*len=total;ok=1;
done:free(p[0]);free(p[1]);free(p[3]);return ok;
}
static inline CtTeFieldJoint* CtTeFieldJointStage(const uint8_t* raw,int rawLen,const CtAudio* audio,const uint8_t* b,size_t n,
    unsigned loc,unsigned frame,const uint8_t id[32]){
  if(!raw||!audio||!b||!id||loc>511||frame>INT32_MAX||n<CT_TE_JOINT_HEADER||n>CT_TE_STATE_MAX||
     memcmp(b,"TRSFLD01",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n||CtTeStateU32(b+16)!=loc||CtTeStateU32(b+20)!=frame||
     CtTeStateU32(b+24)!=CT_TE_JOINT_PRESENT||CtTeStateU32(b+28)!=CT_TE_JOINT_MISSING||memcmp(b+32,id,32))return NULL;
  const uint8_t* p[CT_TE_JOINT_COUNT];size_t z[CT_TE_JOINT_COUNT],off=CT_TE_JOINT_HEADER;
  for(unsigned k=0;k<CT_TE_JOINT_COUNT;k++){z[k]=CtTeStateU32(b+96+4*k);if(!z[k]||z[k]>n-off)return NULL;p[k]=b+off;off+=z[k];}
  if(off!=n||z[2]!=CT_TE_FIELD_CLOCK_SIZE||z[3]!=CT_TE_VIDEO_SIZE||z[4]!=CT_TE_INPUT_SIZE||z[5]!=CT_TE_RING_SIZE)return NULL;
  uint8_t h[32],*copy=malloc(n);if(!copy)return NULL;memcpy(copy,b,n);memset(copy+64,0,32);CtTeSha256(copy,n,h);free(copy);if(memcmp(h,b+64,32))return NULL;
  CtTeFieldJoint* s=calloc(1,sizeof *s);if(!s)return NULL;
  s->scene=CtSceneCreateDetached(raw,rawLen,loc);
  if(!s->scene||!CtSceneRestoreComponent(s->scene,p[0],z[0],s->player)||!CtTeFieldClockDecode(p[2],z[2],&s->clock)||s->clock.frame!=frame)goto fail;
  const uint8_t* ram=CtSceneMem7E(s->scene);
  if(!ram||!CtTeVideoDecode(p[3],z[3],loc,frame,id,ram+0x700,&s->video)||!CtTeInputDecode(p[4],z[4],ram,loc,frame,id,&s->input)||
     !CtTeRingDecode(p[5],z[5],s->video.vram,loc,frame,id,&s->ring))goto fail;
  s->audio=CtAudioStageComponent(audio,ram,id,p[1],z[1]);if(!s->audio)goto fail;
  return s;
fail:CtTeFieldJointFree(s);return NULL;
}
/* DEV05.21: prepare and verify a detached candidate before its owner may
 * consider a swap. No live installation, no promotion to full coverage. */
static inline CtTeFieldJoint* CtTeFieldJointVerifiedStage(const uint8_t* raw,int rawLen,const CtAudio* audio,const uint8_t* p,size_t n,unsigned loc,unsigned frame,const uint8_t id[32]){
  CtTeFieldJoint* s=CtTeFieldJointStage(raw,rawLen,audio,p,n,loc,frame,id);if(!s)return NULL;
  uint8_t *srec=NULL,*vrec=NULL,*arec=NULL;size_t sn=0,vn=0,an=0;
  size_t sz=CtTeStateU32(p+96),az=CtTeStateU32(p+100);const uint8_t* cp=p+CT_TE_JOINT_HEADER+sz+az;
  uint8_t cr[CT_TE_FIELD_CLOCK_SIZE],ir[CT_TE_INPUT_SIZE],rr[CT_TE_RING_SIZE];
  int ok=CtSceneCaptureComponent(s->scene,s->player,&srec,&sn)&&sn==sz&&!memcmp(srec,p+CT_TE_JOINT_HEADER,sn)&&
     CtAudioRecaptureStagedComponent(s->audio,CtSceneMem7E(s->scene),id,&arec,&an)&&an==az&&!memcmp(arec,p+CT_TE_JOINT_HEADER+sz,an)&&
     CtTeFieldClockEncode(&s->clock,cr)&&!memcmp(cr,cp,sizeof cr)&&
     CtTeVideoEncode(s->video.vram,s->video.cgram,s->video.oam,loc,frame,id,&vrec,&vn)&&vn==CT_TE_VIDEO_SIZE&&!memcmp(vrec,cp+sizeof cr,vn)&&
     CtTeInputEncode(&s->input,CtSceneMem7E(s->scene),loc,frame,id,ir)&&!memcmp(ir,cp+sizeof cr+vn,sizeof ir)&&
     CtTeRingEncode(&s->ring,s->video.vram,loc,frame,id,rr)&&!memcmp(rr,cp+sizeof cr+vn+sizeof ir,sizeof rr);
  free(srec);free(vrec);free(arec);if(!ok){CtTeFieldJointFree(s);return NULL;}return s;
}
/* A partial candidate must never be installed into gameplay. This gate is
 * deliberately unconditional until full coverage and host homologation. */
static inline int CtTeFieldJointGameplayAllowed(void){return 0;}
static inline int CtTeFieldJointProbe(CtScene* scene,const CtAudio* audio,const double player[4],const CtTeFieldClock* clock,
    const uint16_t* vr,const uint8_t* cg,const CtTeFieldInput* input,const CtTeRingCache* ring,const CtTeFieldPhase* phase,
    const uint8_t* raw,int rawLen,unsigned loc,const uint8_t id[32]){
  uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;CtTeFieldJoint* s=NULL;int ok=0;
  if(!CtTeFieldJointCapture(scene,audio,player,clock,vr,cg,input,ring,phase,loc,id,&p,&n))goto done;
  s=CtTeFieldJointVerifiedStage(raw,rawLen,audio,p,n,loc,clock->frame,id);if(!s)goto done;
  ok=CtTeFieldJointCapture(scene,audio,player,clock,vr,cg,input,ring,phase,loc,id,&q,&m)&&n==m&&!memcmp(p,q,n);
done:CtTeFieldJointFree(s);free(p);free(q);return ok;
}
#endif
#endif
