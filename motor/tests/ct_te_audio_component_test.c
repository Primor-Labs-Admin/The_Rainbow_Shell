/* Test-only access to private audio host fields. No ROM or game assets. The
 * same audio.c is compiled with the same target flags, replacing audio.c.o. */
#include "../src/audio.c"
#include "ct_te_stage.h"
#include "ct_te_identified_stage.h"
#include "ct_te_clock_stage.h"
#include "ct_te_video_stage.h"
#include "ct_te_input_stage.h"
#include "ct_te_ring_stage.h"
#include "ct_te_field_joint.h"
#include "ct_te_effective_settings.h"
#include "ct_transfer_origin.h"
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static CtAudio* fake(const SndTiming* t){CtAudio* a=calloc(1,sizeof *a);CHECK(a);a->mach=SndMachineNew(t);CHECK(a->mach);a->spc=SPC_MACHINE;a->ready=1;a->ruleIrqLine=-1;SndMachineSetSink(a->mach,machineSink,a);return a;}
static void seal(uint8_t* p,size_t n){uint8_t h[32];memset(p+80,0,32);CtTeSha256(p,n,h);memcpy(p+80,h,32);}
int main(void){
  SndTiming* tim=calloc(1,sizeof *tim);uint8_t* ram=calloc(1,0x20000);CHECK(tim&&ram);uint8_t id[32],wrong[32];
  CtTeIdentityItem identity[5]={{.role=1,.key="motor"},{.role=2,.key="runtime"},{.role=3,.key="assets"},{.role=4,.key="config"},{.role=5,.key="0001.synthetic"}};
  for(unsigned i=0;i<5;i++)CtTeSha256((const uint8_t*)identity[i].key,strlen(identity[i].key),identity[i].digest);
  CHECK(CtTeIdentityBuild(identity,5,CT_TE_ID_ALL,id));
  identity[4].digest[0]^=1;CHECK(CtTeIdentityBuild(identity,5,CT_TE_ID_ALL,wrong)&&memcmp(id,wrong,32));identity[4].digest[0]^=1;
  uint8_t* ipl=calloc(1,0x10000);CHECK(ipl);memcpy(ipl+0xffc0,apu_bootRom(),64);CHECK(SndTimingBuild(tim,ipl,0xffc0,0));free(ipl);
  CtAudio* a=fake(tim);CtAudio* dest=fake(tim);ram[0x100]=42;
  a->fifoHead=CT_AUD_FIFO-2;int16_t lr[10]={1,-2,3,-4,5,-6,7,-8,9,-10};fifoPut(a,lr,5);
  a->cycleCarry=-173.25;a->evenFrame=1;a->engineMode=1;a->mutedFrame=1;a->fifoDropped=29;a->ruleIrqLine=211;
  a->hdma.wram=ram;a->hdma.prog=1;a->hdma.cutLine=211;a->hdma.on=1;a->hdma.ch[3].enabled=1;a->hdma.ch[3].len=2;a->hdma.ch[3].tableAdr=0x4321;
  SndMachinePortWrite(a->mach,2,81);SndMachinePortWrite(dest->mach,2,19);dest->cycleCarry=34;SndMachine* old=dest->mach;
  uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;CHECK(CtAudioCaptureComponent(a,ram,id,&p,&n));CHECK(n>CT_AUD_COMP_HEADER+sizeof(CtTeAudioClock));
  CHECK(!CtAudioStageComponent(dest,ram,wrong,p,n));ram[0x100]++;CHECK(!CtAudioStageComponent(dest,ram,id,p,n));ram[0x100]--;
  for(size_t i=1;i<40;i++)CHECK(!CtAudioStageComponent(dest,ram,id,p,n-i));
  for(size_t i=0;i<n;i+=2049){p[i]^=1;CHECK(!CtAudioStageComponent(dest,ram,id,p,n));p[i]^=1;}
  uint8_t* bad=malloc(n);CHECK(bad);memcpy(bad,p,n);CtTeAudioClock c;memcpy(&c,p+CT_AUD_COMP_HEADER,sizeof c);c.fifoLen=CT_AUD_FIFO+1;memcpy(bad+CT_AUD_COMP_HEADER,&c,sizeof c);seal(bad,n);CHECK(!CtAudioStageComponent(dest,ram,id,bad,n));
  memcpy(bad,p,n);memcpy(&c,p+CT_AUD_COMP_HEADER,sizeof c);c.cycleCarry=NAN;memcpy(bad+CT_AUD_COMP_HEADER,&c,sizeof c);seal(bad,n);CHECK(!CtAudioStageComponent(dest,ram,id,bad,n));
  memcpy(bad,p,n);memcpy(&c,p+CT_AUD_COMP_HEADER,sizeof c);c.hdma.wram=(void*)1;memcpy(bad+CT_AUD_COMP_HEADER,&c,sizeof c);seal(bad,n);CHECK(!CtAudioStageComponent(dest,ram,id,bad,n));
  memcpy(bad,p,n);size_t off=CT_AUD_COMP_HEADER+sizeof c+20;bad[off]^=1;seal(bad,n);CHECK(!CtAudioStageComponent(dest,ram,id,bad,n));free(bad);
  CHECK(dest->mach==old&&dest->mach->in[2]==19&&dest->cycleCarry==34);
  CtTeAudioStage* staged=CtAudioStageComponent(dest,ram,id,p,n);CHECK(staged);CHECK(dest->mach==old&&dest->mach->in[2]==19);
  unsigned beforeRecap=checks;
  CHECK(CtAudioRecaptureStagedComponent(staged,ram,id,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);q=NULL;m=0;
  ram[4]++;CHECK(!CtAudioRecaptureStagedComponent(staged,ram,id,&q,&m)&&!q&&!m);ram[4]--;
  CHECK(!CtAudioRecaptureStagedComponent(NULL,ram,id,&q,&m)&&!q&&!m);
  CHECK(!CtAudioRecaptureStagedComponent(staged,ram,wrong,&q,&m)&&!q&&!m);
  CHECK(dest->mach==old&&dest->mach->in[2]==19&&dest->cycleCarry==34);
  printf("DEV05.20 staged audio recapture: %u checks passed (included in audio suite total)\n",checks-beforeRecap);
  ram[4]++;CHECK(!CtAudioInstallComponent(dest,staged,ram));CHECK(dest->mach==old);ram[4]--;
  CHECK(CtAudioInstallComponent(dest,staged,ram));CHECK(!CtAudioInstallComponent(dest,staged,ram));CtAudioStageFree(staged);
  CHECK(dest->mach->in[2]==81&&dest->cycleCarry==-173.25&&dest->evenFrame==1&&dest->mutedFrame==1&&dest->engineMode==1);
  CHECK(dest->hdma.wram==ram&&dest->hdma.ch[3].tableAdr==0x4321);CHECK(dest->fifoHead==0&&dest->fifoLen==5&&dest->fifoDropped==29);CHECK(!memcmp(dest->fifo,lr,sizeof lr));
  CHECK(CtAudioCaptureComponent(dest,ram,id,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);q=NULL;
  dest->machPending=1;CHECK(!CtAudioCaptureComponent(dest,ram,id,&q,&m));dest->machPending=0;
  dest->spc=SPC_REF;CHECK(!CtAudioCaptureComponent(dest,ram,id,&q,&m));dest->spc=SPC_MACHINE;
  dest->fifoShadow=dest->fifo;CHECK(!CtAudioCaptureComponent(dest,ram,id,&q,&m));CHECK(!CtAudioStageComponent(dest,ram,id,p,n));dest->fifoShadow=NULL;
  /* Exercise the same entry used by field.c, with a synthetic live scene. */
  uint8_t raw[34]={1};for(int i=0;i<16;i++)raw[1+i*2]=32;
  CtScene* live=CtSceneCreate(raw,sizeof raw,NULL,0);CHECK(live);uint8_t* liveRam=CtSceneMem7E(live);liveRam[0x100]=42;
  a->hdma.wram=liveRam;double pos[4]={3,4,0,2};uint8_t h1[32],h2[32];CtTeSha256(liveRam,0x20000,h1);old=a->mach;
  CHECK(CtTeProbeSceneAudio(live,pos,a,raw,sizeof raw,42,id));CHECK(!CtTeProbeSceneAudio(live,pos,a,raw,sizeof raw,43,id));
  CHECK(a->mach==old&&a->fifoLen==5&&a->fifoHead==CT_AUD_FIFO-2);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  /* DEV05.11: coordinated seven-component envelope. Old six-component API
     stays unchanged; mixed-WRAM audio must fail even with a valid outer seal. */
  CtTeStage* cs=calloc(1,sizeof *cs);CHECK(cs);cs->scene=live;memcpy(cs->player,pos,sizeof pos);
  CtWorldEnter(&cs->world.cam,&cs->world.mover,170,100);CtWorldTilemapBuild(&cs->world.stream,liveRam,&cs->world.cam);
  cs->pass.resumeBlock=-1;cs->battle.mem=liveRam;cs->battle.glb=liveRam+0x10000;
  cs->battle.frames=77;cs->queues.scriptN=1;cs->queues.script[0][1]=5;
  CtTeSha256(liveRam,0x20000,h1);
  uint8_t *joint=NULL,*mixed=NULL,*again=NULL;size_t jn=0,mn=0,agn=0;const uint8_t* ext[2]={NULL,NULL};
  CHECK(CtTeStageCaptureIdentified(cs,a,0,identity,5,CT_TE_ID_ALL,&joint,&jn));CHECK(!memcmp(joint,"TRSSTG02",8));
  CHECK(!CtTeStageCaptureIdentified(cs,a,0,identity,5,CT_TE_ID_ALL^CT_TE_ID_ROLE_BIT(CT_TE_ID_EXTERNAL),&again,&agn)&&!again&&!agn);
  CHECK(!CtTeStageRestoreIdentifiedFromScript(raw,sizeof raw,42,joint,jn,0,ext,identity,5,CT_TE_ID_ALL^CT_TE_ID_ROLE_BIT(CT_TE_ID_CONFIG),a));
  identity[4].digest[0]^=1;
  CHECK(!CtTeStageRestoreIdentifiedFromScript(raw,sizeof raw,42,joint,jn,0,ext,identity,5,CT_TE_ID_ALL,a));identity[4].digest[0]^=1;
  CHECK(CtTeStageCaptureWithAudio(cs,a,0,id,&again,&agn));CHECK(agn==jn&&!memcmp(joint,again,jn));free(again);again=NULL;agn=0;
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,43,joint,jn,0,ext,id,a));
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,jn,1,ext,id,a));
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,jn,0,ext,wrong,a));
  for(size_t i=0;i<CT_TE_STAGE_AUDIO_HEADER;i+=5)CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,i,0,ext,id,a));
  for(size_t i=1;i<=16;i++)CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,jn-i,0,ext,id,a));
  for(size_t i=0;i<jn;i+=65537){joint[i]^=1;CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,jn,0,ext,id,a));joint[i]^=1;}
  /* Reject a forged outer length or damaged nested packet even after resealing. */
  uint8_t* forged=malloc(jn);CHECK(forged);
  memcpy(forged,joint,jn);CtTeStatePut32(forged+84,UINT32_MAX);
  memset(forged+52,0,32);CtTeSha256(forged,jn,h2);memcpy(forged+52,h2,32);
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,forged,jn,0,ext,id,a));
  memcpy(forged,joint,jn);forged[CT_TE_STAGE_AUDIO_HEADER+52]^=1;
  memset(forged+52,0,32);CtTeSha256(forged,jn,h2);memcpy(forged+52,h2,32);
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,forged,jn,0,ext,id,a));free(forged);
  a->machPending=1;CHECK(!CtTeStageCaptureWithAudio(cs,a,0,id,&again,&agn)&&!again&&!agn);
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,joint,jn,0,ext,id,a));a->machPending=0;
  CtTeStageAudio* both=CtTeStageRestoreIdentifiedFromScript(raw,sizeof raw,42,joint,jn,0,ext,identity,5,CT_TE_ID_ALL,a);CHECK(both&&both->state&&both->audio);
  CHECK(both->state->battle.frames==77&&both->state->queues.script[0][1]==5);
  CHECK(CtSceneMem7E(both->state->scene)!=liveRam);CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);
  CtAudio* temp=fake(tim);CHECK(CtAudioInstallComponent(temp,both->audio,CtSceneMem7E(both->state->scene)));
  CHECK(CtTeStageCaptureWithAudio(both->state,temp,0,id,&again,&agn));CHECK(agn==jn&&!memcmp(again,joint,jn));free(again);
  SndMachineFree(temp->mach);free(temp);CtTeStageAudioFree(both);
  liveRam[0x100]++;CHECK(CtTeStageCaptureWithAudio(cs,a,0,id,&mixed,&mn));liveRam[0x100]--;
  size_t stateSize=CtTeStateU32(joint+84),audioSize=CtTeStateU32(joint+88);
  CHECK(mn==jn&&CtTeStateU32(mixed+84)==stateSize&&CtTeStateU32(mixed+88)==audioSize);
  memcpy(mixed+CT_TE_STAGE_AUDIO_HEADER,joint+CT_TE_STAGE_AUDIO_HEADER,stateSize);
  memset(mixed+52,0,32);CtTeSha256(mixed,mn,h2);memcpy(mixed+52,h2,32);
  CHECK(!CtTeStageRestoreWithAudioFromScript(raw,sizeof raw,42,mixed,mn,0,ext,id,a));
  free(mixed);free(joint);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  /* DEV05.14: the clock joins the seven components in a detached transaction.
     Compatibility input comes from the caller, not from the packet itself. */
  unsigned beforeClock=checks;
  CtSettings cfg;CtSettingsDefaults(&cfg);CHECK(CtTeSettingsDigest(&cfg,identity[3].digest));
  CtTeFieldClock clock={1234,17,0xdeadbeef,1,3,1,11,0,1};
  uint8_t *packet=NULL,*round=NULL;size_t pn=0,rn=0;
  CHECK(CtTeClockStageCapture(cs,a,&clock,0,identity,5,CT_TE_ID_ALL,&packet,&pn));
  CHECK(!memcmp(packet,"TRSSTG03",8));
  CHECK(CtTeIdentityBuild(identity,5,CT_TE_ID_ALL,id));
  CHECK(!CtTeClockStageCapture(cs,a,&clock,0,identity,5,CT_TE_ID_ALL^CT_TE_ID_ROLE_BIT(CT_TE_ID_CONFIG),&round,&rn)&&!round&&!rn);
  cfg.sync^=1;CHECK(CtTeSettingsDigest(&cfg,identity[3].digest));
  CHECK(!CtTeClockStageRestoreFromScript(raw,sizeof raw,42,packet,pn,0,ext,identity,5,CT_TE_ID_ALL,a));
  cfg.sync^=1;CHECK(CtTeSettingsDigest(&cfg,identity[3].digest));
  const uint8_t* inner=NULL;size_t ilen=0;CtTeFieldClock decoded={0};
  CHECK(CtTeClockStageOpen(packet,pn,id,&inner,&ilen,&decoded));CHECK(!memcmp(&decoded,&clock,sizeof clock));
  for(size_t i=0;i<CT_TE_CLOCK_STAGE_HEADER;i++){packet[i]^=1;CHECK(!CtTeClockStageOpen(packet,pn,id,&inner,&ilen,&decoded)&&!inner&&!ilen);packet[i]^=1;}
  for(size_t i=0;i<CT_TE_FIELD_CLOCK_SIZE;i++){packet[pn-CT_TE_FIELD_CLOCK_SIZE+i]^=1;CHECK(!CtTeClockStageOpen(packet,pn,id,&inner,&ilen,&decoded));packet[pn-CT_TE_FIELD_CLOCK_SIZE+i]^=1;}
  for(size_t i=1;i<=CT_TE_FIELD_CLOCK_SIZE;i++)CHECK(!CtTeClockStageOpen(packet,pn-i,id,&inner,&ilen,&decoded));
  uint8_t* tampered=malloc(pn);CHECK(tampered);memcpy(tampered,packet,pn);
  CtTeStatePut32(tampered+pn-CT_TE_FIELD_CLOCK_SIZE+24,2); /* invalid blink, even with valid hashes */
  CtTeSha256(tampered+pn-CT_TE_FIELD_CLOCK_SIZE,48,tampered+pn-32);
  memset(tampered+52,0,32);CtTeSha256(tampered,pn,tampered+52);
  CHECK(!CtTeClockStageRestoreFromScript(raw,sizeof raw,42,tampered,pn,0,ext,identity,5,CT_TE_ID_ALL,a));
  memcpy(tampered,packet,pn);tampered[CT_TE_CLOCK_STAGE_HEADER+52]^=1;
  memset(tampered+52,0,32);CtTeSha256(tampered,pn,tampered+52);
  CHECK(!CtTeClockStageRestoreFromScript(raw,sizeof raw,42,tampered,pn,0,ext,identity,5,CT_TE_ID_ALL,a));free(tampered);
  CtTeClockStage* full=CtTeClockStageRestoreFromScript(raw,sizeof raw,42,packet,pn,0,ext,identity,5,CT_TE_ID_ALL,a);
  CHECK(full&&full->components&&full->components->state&&full->components->audio);
  CHECK(!memcmp(&full->clock,&clock,sizeof clock));CHECK(CtSceneMem7E(full->components->state->scene)!=liveRam);
  temp=fake(tim);CHECK(CtAudioInstallComponent(temp,full->components->audio,CtSceneMem7E(full->components->state->scene)));
  CHECK(CtTeClockStageCapture(full->components->state,temp,&full->clock,0,identity,5,CT_TE_ID_ALL,&round,&rn));
  CHECK(rn==pn&&!memcmp(round,packet,pn));free(round);free(packet);
  SndMachineFree(temp->mach);free(temp);CtTeClockStageFree(full);
  CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  printf("DEV05.14 clock coordination: %u checks passed (included in audio suite total)\n",checks-beforeClock);
  unsigned beforeVideo=checks;
  static CtTeFieldVideo video;memcpy(video.oam,liveRam+0x700,sizeof video.oam);video.vram[0]=0x1234;video.vram[32767]=0xabcd;video.cgram[511]=0x55;
  uint8_t *vp=NULL,*vr=NULL;size_t vn=0,vnr=0;
  CHECK(CtTeVideoStageCapture(cs,a,&clock,&video,42,0,identity,5,CT_TE_ID_ALL,&vp,&vn));CHECK(!memcmp(vp,"TRSSTG04",8));
  video.oam[0]^=1;CHECK(!CtTeVideoStageCapture(cs,a,&clock,&video,42,0,identity,5,CT_TE_ID_ALL,&vr,&vnr)&&!vr&&!vnr);video.oam[0]^=1;
  CHECK(!CtTeVideoStageRestoreFromScript(raw,sizeof raw,43,vp,vn,0,ext,identity,5,CT_TE_ID_ALL,a));
  CHECK(!CtTeVideoStageRestoreFromScript(raw,sizeof raw,42,vp,vn-1,0,ext,identity,5,CT_TE_ID_ALL,a));
  CtTeVideoStage* vs=CtTeVideoStageRestoreFromScript(raw,sizeof raw,42,vp,vn,0,ext,identity,5,CT_TE_ID_ALL,a);CHECK(vs);CHECK(!memcmp(&vs->video,&video,sizeof video));
  CHECK(CtSceneMem7E(vs->components->components->state->scene)!=liveRam);
  temp=fake(tim);CHECK(CtAudioInstallComponent(temp,vs->components->components->audio,CtSceneMem7E(vs->components->components->state->scene)));
  CHECK(CtTeVideoStageCapture(vs->components->components->state,temp,&vs->components->clock,&vs->video,42,0,identity,5,CT_TE_ID_ALL,&vr,&vnr));CHECK(vnr==vn&&!memcmp(vr,vp,vn));free(vr);
  SndMachineFree(temp->mach);free(temp);CtTeVideoStageFree(vs);
  uint8_t* vb=vp+vn-CT_TE_VIDEO_SIZE;vb[CT_TE_VIDEO_SIZE-1]^=1;memset(vb+56,0,32);CtTeSha256(vb,CT_TE_VIDEO_SIZE,vb+56);memset(vp+52,0,32);CtTeSha256(vp,vn,vp+52);
  CHECK(!CtTeVideoStageRestoreFromScript(raw,sizeof raw,42,vp,vn,0,ext,identity,5,CT_TE_ID_ALL,a));free(vp);
  CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);
  printf("DEV05.15 video coordination: %u checks passed (included in audio suite total)\n",checks-beforeVideo);
  unsigned beforeInput=checks;
  CtTeFieldInput input={.embedded=1,.level=0x100,.edges=0x200,.pad_now=0x8000,.pad_previous=0x4000,.previous_buttons=5};input.counters[0]=UINT32_MAX;
  uint8_t *ip=NULL,*ir=NULL;size_t in=0,inr=0;
  CHECK(CtTeInputStageCapture(cs,a,&clock,&video,&input,42,0,identity,5,CT_TE_ID_ALL,&ip,&in));
  CHECK(!memcmp(ip,"TRSSTG05",8));
  CHECK(!CtTeInputStageRestoreFromScript(raw,sizeof raw,42,ip,in-1,0,ext,identity,5,CT_TE_ID_ALL,a));
  CHECK(!CtTeInputStageRestoreFromScript(raw,sizeof raw,43,ip,in,0,ext,identity,5,CT_TE_ID_ALL,a));
  CtTeInputStage* ins=CtTeInputStageRestoreFromScript(raw,sizeof raw,42,ip,in,0,ext,identity,5,CT_TE_ID_ALL,a);CHECK(ins);CHECK(!memcmp(&ins->input,&input,sizeof input));
  CtTeVideoStage* iv=ins->components;CtTeClockStage* ic=iv->components;
  temp=fake(tim);CHECK(CtAudioInstallComponent(temp,ic->components->audio,CtSceneMem7E(ic->components->state->scene)));
  CHECK(CtTeInputStageCapture(ic->components->state,temp,&ic->clock,&iv->video,&ins->input,42,0,identity,5,CT_TE_ID_ALL,&ir,&inr));
  CHECK(in==inr&&!memcmp(ip,ir,in));free(ir);SndMachineFree(temp->mach);free(temp);CtTeInputStageFree(ins);
  /* A forged input WRAM digest with valid inner/outer checksums still fails. */
  uint8_t* ib=ip+in-CT_TE_INPUT_SIZE;ib[56]^=1;CtTeSha256(ib,160,ib+160);memset(ip+52,0,32);CtTeSha256(ip,in,ip+52);
  CHECK(!CtTeInputStageRestoreFromScript(raw,sizeof raw,42,ip,in,0,ext,identity,5,CT_TE_ID_ALL,a));free(ip);
  CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  printf("DEV05.16 input coordination: %u checks passed (included in audio suite total)\n",checks-beforeInput);
  unsigned beforeRing=checks;
  CtTeRingCache ring={.foreign=0,.bg3_plane=1,.real=1};ring.known[0]=ring.known[CT_TE_RING_WORDS-1]=1;
  uint8_t *rp=NULL,*rr=NULL;size_t ringN=0,rrn=0;
  CHECK(CtTeRingStageCapture(cs,a,&clock,&video,&input,&ring,42,0,identity,5,CT_TE_ID_ALL,&rp,&ringN));CHECK(!memcmp(rp,"TRSSTG06",8));
  CHECK(!CtTeRingStageRestoreFromScript(raw,sizeof raw,42,rp,ringN-1,0,ext,identity,5,CT_TE_ID_ALL,a));
  CHECK(!CtTeRingStageRestoreFromScript(raw,sizeof raw,43,rp,ringN,0,ext,identity,5,CT_TE_ID_ALL,a));
  CtTeRingStage* rs=CtTeRingStageRestoreFromScript(raw,sizeof raw,42,rp,ringN,0,ext,identity,5,CT_TE_ID_ALL,a);CHECK(rs);CHECK(!memcmp(&rs->ring,&ring,sizeof ring));
  CtTeInputStage* ri=rs->components;CtTeVideoStage* rv=ri->components;CtTeClockStage* rc=rv->components;
  temp=fake(tim);CHECK(CtAudioInstallComponent(temp,rc->components->audio,CtSceneMem7E(rc->components->state->scene)));
  CHECK(CtTeRingStageCapture(rc->components->state,temp,&rc->clock,&rv->video,&ri->input,&rs->ring,42,0,identity,5,CT_TE_ID_ALL,&rr,&rrn));
  CHECK(rrn==ringN&&!memcmp(rp,rr,ringN));free(rr);SndMachineFree(temp->mach);free(temp);CtTeRingStageFree(rs);
  uint8_t* rb=rp+ringN-CT_TE_RING_SIZE;rb[56]^=1;CtTeSha256(rb,CT_TE_RING_SIZE-32,rb+CT_TE_RING_SIZE-32);memset(rp+52,0,32);CtTeSha256(rp,ringN,rp+52);
  CHECK(!CtTeRingStageRestoreFromScript(raw,sizeof raw,42,rp,ringN,0,ext,identity,5,CT_TE_ID_ALL,a));free(rp);
  CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  printf("DEV05.18 ring coordination: %u checks passed (included in audio suite total)\n",checks-beforeRing);
  unsigned beforeJoint=checks;
  CtTeFieldPhase stable={.return_wait=-1,.naming=-1,.explore=1};
  uint8_t source[320]={0},jid[32],jwrong[32];memcpy(source,id,32);CtTeFieldJointIdentity(source,0,jid);CtTeFieldJointIdentity(source,1,jwrong);
  CHECK(memcmp(jid,jwrong,32));source[319]=1;CtTeFieldJointIdentity(source,0,jwrong);CHECK(memcmp(jid,jwrong,32));
  uint8_t *fp=NULL,*fr=NULL;size_t fn=0,frn=0;
  CHECK(CtTeFieldJointCapture(live,a,pos,&clock,video.vram,video.cgram,&input,&ring,&stable,42,jid,&fp,&fn));
  CHECK(!memcmp(fp,"TRSFLD01",8)&&CtTeStateU32(fp+24)==CT_TE_JOINT_PRESENT&&CtTeStateU32(fp+28)==CT_TE_JOINT_MISSING);
  CHECK(CtTeFieldJointProbe(live,a,pos,&clock,video.vram,video.cgram,&input,&ring,&stable,raw,sizeof raw,42,jid));
  CHECK(!CtTeFieldJointProbe(live,a,pos,&clock,video.vram,video.cgram,&input,&ring,&stable,raw,sizeof raw,43,jid));
  CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,42,clock.frame+1,jid));
  CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,42,clock.frame,jwrong));
  CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,43,clock.frame,jid));
  for(size_t cut=0;cut<CT_TE_JOINT_HEADER;cut++)CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,cut,42,clock.frame,jid));
  CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn-1,42,clock.frame,jid));
  for(size_t bit=0;bit<CT_TE_JOINT_HEADER;bit++){fp[bit]^=1;CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,42,clock.frame,jid));fp[bit]^=1;}
  for(size_t bit=CT_TE_JOINT_HEADER;bit<fn;bit+=32771){fp[bit]^=1;CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,42,clock.frame,jid));fp[bit]^=1;}
  CtTeFieldJoint* fj=CtTeFieldJointStage(raw,sizeof raw,a,fp,fn,42,clock.frame,jid);CHECK(fj);CHECK(CtSceneMem7E(fj->scene)!=liveRam);CHECK(!memcmp(&fj->video,&video,sizeof video));CHECK(!memcmp(&fj->ring,&ring,sizeof ring));
  temp=fake(tim);CHECK(CtAudioInstallComponent(temp,fj->audio,CtSceneMem7E(fj->scene)));
  CHECK(CtTeFieldJointCapture(fj->scene,temp,fj->player,&fj->clock,fj->video.vram,fj->video.cgram,&fj->input,&fj->ring,&stable,42,jid,&fr,&frn));
  CHECK(frn==fn&&!memcmp(fr,fp,fn));free(fr);fr=NULL;SndMachineFree(temp->mach);free(temp);CtTeFieldJointFree(fj);
  /* Even after resealing, reject falsely claimed completeness and bad sizes. */
  uint8_t* fb=malloc(fn);CHECK(fb);
  unsigned badOff[]={24,28,96,100,104,108,112,116};
  for(unsigned k=0;k<sizeof badOff/sizeof badOff[0];k++){memcpy(fb,fp,fn);CtTeStatePut32(fb+badOff[k],0);memset(fb+64,0,32);CtTeSha256(fb,fn,fb+64);CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fb,fn,42,clock.frame,jid));}
  /* Cross-component validation against the restored WRAM and VRAM. */
  memcpy(fb,fp,fn);uint8_t* jr=fb+fn-CT_TE_RING_SIZE;jr[56]^=1;CtTeSha256(jr,CT_TE_RING_SIZE-32,jr+CT_TE_RING_SIZE-32);memset(fb+64,0,32);CtTeSha256(fb,fn,fb+64);CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fb,fn,42,clock.frame,jid));
  memcpy(fb,fp,fn);uint8_t* ji=fb+fn-CT_TE_RING_SIZE-CT_TE_INPUT_SIZE;ji[56]^=1;CtTeSha256(ji,160,ji+160);memset(fb+64,0,32);CtTeSha256(fb,fn,fb+64);CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fb,fn,42,clock.frame,jid));
  memcpy(fb,fp,fn);uint8_t* jc=fb+CT_TE_JOINT_HEADER+CtTeStateU32(fb+96)+CtTeStateU32(fb+100);CtTeStatePut32(jc+12,clock.frame+1);CtTeSha256(jc,48,jc+48);memset(fb+64,0,32);CtTeSha256(fb,fn,fb+64);CHECK(!CtTeFieldJointStage(raw,sizeof raw,a,fb,fn,42,clock.frame,jid));
  free(fb);free(fp);stable.pending=1;CHECK(!CtTeFieldJointCapture(live,a,pos,&clock,video.vram,video.cgram,&input,&ring,&stable,42,jid,&fr,&frn)&&!fr&&!frn);stable.pending=0;
  a->machPending=1;CHECK(!CtTeFieldJointCapture(live,a,pos,&clock,video.vram,video.cgram,&input,&ring,&stable,42,jid,&fr,&frn)&&!fr&&!frn);a->machPending=0;
  CHECK(a->mach==old&&a->fifoHead==CT_AUD_FIFO-2);CtTeSha256(liveRam,0x20000,h2);CHECK(!memcmp(h1,h2,32));
  printf("DEV05.19 joint live-field diagnostic: %u checks passed (included in audio suite total)\n",checks-beforeJoint);
  /* The remaining old test uses its original identity. */
  CtTeSha256((const uint8_t*)identity[3].key,strlen(identity[3].key),identity[3].digest);
  CHECK(CtTeIdentityBuild(identity,5,CT_TE_ID_ALL,id));
  CtTeStageFree(cs);a->hdma.wram=ram;
  /* Both machines now step the same real native boot-ROM routine. Compare
     queued sample order, ports, clock and WRAM-independent sound memory. */
  CHECK(SndMachineRun(a->mach,1024)==SndMachineRun(dest->mach,1024));
  CHECK(SndMachineCycles(a->mach)==SndMachineCycles(dest->mach));CHECK(a->fifoLen==dest->fifoLen);
  CHECK(!memcmp(a->mach->d.m,dest->mach->d.m,0x10000));CHECK(!memcmp(a->mach->out,dest->mach->out,4));
  for(unsigned i=0;i<a->fifoLen;i++)CHECK(!memcmp(a->fifo+((a->fifoHead+i)%CT_AUD_FIFO)*2,dest->fifo+((dest->fifoHead+i)%CT_AUD_FIFO)*2,4));
  free(p);p=NULL;CHECK(CtAudioCaptureComponent(a,ram,id,&p,&n));staged=CtAudioStageComponent(dest,ram,id,p,n);CHECK(staged);CHECK(CtAudioInstallComponent(dest,staged,ram));CtAudioStageFree(staged);
  CHECK(CtAudioCaptureComponent(dest,ram,id,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);free(p);SndMachineFree(a->mach);SndMachineFree(dest->mach);free(a);free(dest);free(ram);free(tim);printf("DEV05.20 audio component and coordinated staging: %u checks passed\n",checks);return 0;
}
