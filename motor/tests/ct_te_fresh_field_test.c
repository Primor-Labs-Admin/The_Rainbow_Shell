/* Synthetic, same-build two-process VM/SPC continuation. No production save I/O.
 * Only this fixture owns the private audio host and may advance detached VM. */
#include "../src/audio.c"
#include "ct_te_field_joint.h"
#include <stdio.h>
static unsigned checks,nonzeroFrames;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"fresh field FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define START 16u
#define END 48u
static const CtTeFieldPhase stable={.return_wait=-1,.naming=-1,.explore=1};
static uint8_t raw[34],id[32];
typedef struct {CtTeFieldJoint* f;CtAudio* a;} Private;
static CtAudio* newAudio(const SndTiming* t){CtAudio* a=calloc(1,sizeof *a);CK(a);a->mach=SndMachineNew(t);CK(a->mach);a->spc=SPC_MACHINE;a->ready=1;a->ruleIrqLine=-1;SndMachineSetSink(a->mach,machineSink,a);return a;}
static void drop(Private* p){if(p->a){SndMachineFree(p->a->mach);free(p->a);}CtTeFieldJointFree(p->f);*p=(Private){0};}
static Private initial(const SndTiming* t){Private p={calloc(1,sizeof(CtTeFieldJoint)),newAudio(t)};CK(p.f);p.f->scene=CtSceneCreate(raw,sizeof raw,NULL,0);CK(p.f->scene);uint8_t* ram=CtSceneMem7E(p.f->scene);ram[0x100]=42;p.f->ring.real=1;p.f->clock.rng=0x12345678; p.f->player[0]=3;p.f->player[1]=4;p.f->video.vram[0]=0xabcd;memcpy(p.f->video.oam,ram+0x700,CT_TE_VIDEO_OAM);return p;}
static int capture(Private* p,uint8_t** b,size_t* n){CtTeFieldJoint* f=p->f;return CtTeFieldJointCapture(f->scene,p->a,f->player,&f->clock,f->video.vram,f->video.cgram,&f->input,&f->ring,&stable,42,id,b,n);}
/* Commit only a wholly private pair, after full recapture. No global pointer
 * swap, no SDL, no replay of TAI counters, no production installation. */
static int prepare(Private* out,const SndTiming* t,const uint8_t* b,size_t n){Private p={0};p.a=newAudio(t);p.f=CtTeFieldJointStage(raw,sizeof raw,p.a,b,n,42,START,id);uint8_t* r=NULL;size_t rn=0;
  int ok=p.f&&CtAudioInstallComponent(p.a,p.f->audio,CtSceneMem7E(p.f->scene))&&capture(&p,&r,&rn)&&rn==n&&!memcmp(r,b,n);free(r);
  if(!ok){drop(&p);return 0;}*out=p;return 1;
}
static void advance(Private* p,int16_t pcm[1600]){CtTeFieldJoint* f=p->f;unsigned k=f->clock.frame;unsigned held=(k%7<3)?0x80u:0u;
  CtSceneSetButtons(f->scene,(uint16_t)held);CtSceneSetTouchHit(f->scene,-1);CtSceneTick(f->scene);
  CtAudioFrame(p->a);CtAudioSamples(p->a,pcm,800);
  f->clock.frame++;f->input.pad_previous=f->input.pad_now;f->input.pad_now=held?0x0080:0;
  memcpy(f->video.oam,CtSceneMem7E(f->scene)+0x700,CT_TE_VIDEO_OAM);
}
static void hashFrame(Private* p,const int16_t pcm[1600]){for(unsigned i=0;i<1600;i++)if(pcm[i]){nonzeroFrames++;break;}uint8_t *b=NULL,h[32],a[32];size_t n=0;CK(capture(p,&b,&n));CtTeSha256(b,n,h);CtTeSha256((const uint8_t*)pcm,3200,a);free(b);printf("FRAME %u ",p->f->clock.frame);for(unsigned i=0;i<32;i++)printf("%02x",h[i]);putchar(' ');for(unsigned i=0;i<32;i++)printf("%02x",a[i]);putchar('\n');}
int main(int argc,char** argv){CK(argc==3);raw[0]=1;for(int i=0;i<16;i++)raw[1+i*2]=32;CtTeSha256((const uint8_t*)"DEV05.20 synthetic field",strlen("DEV05.20 synthetic field"),id);
  SndTiming* t=calloc(1,sizeof *t);uint8_t* ipl=calloc(1,0x10000);CK(t&&ipl);memcpy(ipl+0xffc0,apu_bootRom(),64);CK(SndTimingBuild(t,ipl,0xffc0,0));free(ipl);
  Private p={0};int16_t pcm[1600];uint8_t* b=NULL;size_t n=0;
  if(!strcmp(argv[1],"produce")){p=initial(t);for(unsigned i=0;i<START;i++)advance(&p,pcm);/* Seed a deterministic nonzero FIFO, not a commercial sample or music.
    * Native boot DSP remains silent; the FIFO/resampler must reproduce data. */
    int16_t seed[3204];for(unsigned i=0;i<1602;i++){seed[2*i]=(int16_t)((int)(i%200)*91-9000);seed[2*i+1]=(int16_t)-seed[2*i];}fifoPut(p.a,seed,1602);
    CK(capture(&p,&b,&n));FILE* f=fopen(argv[2],"wb");CK(f);CK(fwrite(b,1,n,f)==n);CK(fclose(f)==0);free(b);}
  else if(!strcmp(argv[1],"resume")){FILE* f=fopen(argv[2],"rb");CK(f);CK(!fseek(f,0,SEEK_END));long z=ftell(f);CK(z>0&&(unsigned long)z<=CT_TE_STATE_MAX);CK(!fseek(f,0,SEEK_SET));n=(size_t)z;b=malloc(n);CK(b);CK(fread(b,1,n,f)==n);CK(fclose(f)==0);
    Private guard=initial(t);uint8_t *before=NULL,*after=NULL;size_t bn=0,an=0;CK(capture(&guard,&before,&bn));Private candidate={0};
    CK(!prepare(&candidate,t,b,n-1)&&!candidate.a&&!candidate.f);b[64]^=1;CK(!prepare(&candidate,t,b,n)&&!candidate.a&&!candidate.f);b[64]^=1;
    CK(capture(&guard,&after,&an)&&an==bn&&!memcmp(before,after,bn));free(before);free(after);
    CK(prepare(&candidate,t,b,n));free(b);p=candidate;drop(&guard);}
  else CK(0);
  CK(p.f->clock.frame==START);while(p.f->clock.frame<END){advance(&p,pcm);hashFrame(&p,pcm);}CK(nonzeroFrames>=2);printf("NONZERO %u\n",nonzeroFrames);drop(&p);free(t);printf("DEV05.20 process checks: %u\n",checks);return 0;
}
