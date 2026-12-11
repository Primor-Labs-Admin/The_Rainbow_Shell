/* Isolated process, real VM/SPC codecs, no player data. */
#define main prior_fixture_main
#include "ct_te_fresh_field_test.c"
#undef main
#include "ct_te_phase_probe.h"
#include <time.h>
static void sealLead(uint8_t* b,size_t n){memset(b+84,0,32);CtTeSha256(b,n,b+84);}
static int sameLead(CtScene* sc,const uint8_t* b,size_t n){uint8_t* p=NULL;size_t z=0;int ok=CtSceneLeadCapture(sc,42,16,id,&p,&z)&&z==n&&!memcmp(b,p,n);free(p);return ok;}
/* Commit in a private process only: prepare VM+audio, validate the movement
 * record against the candidate, then install globals as final fallible step.
 * Inject failure before each stage; no live host pointers are reachable. */
static int adoptWithLead(Private* active,const SndTiming* t,const uint8_t* b,size_t n,const uint8_t* l,size_t ln,int fail){
  Private p={0};if(fail==1||!prepare(&p,t,b,n))return 0;
  if(fail==2||!CtSceneLeadValidate(p.f->scene,42,16,id,l,ln)||fail==3){drop(&p);return 0;}
  if(!CtSceneLeadInstallLab(p.f->scene,42,16,id,l,ln)){drop(&p);return 0;}
  Private old=*active;*active=p;drop(&old);return 1;
}
int main(void){raw[0]=1;for(int i=0;i<16;i++)raw[1+i*2]=32;CtTeSha256((const uint8_t*)"DEV05.25-30 lab",15,id);
  SndTiming* t=calloc(1,sizeof *t);uint8_t* ipl=calloc(1,0x10000);CK(t&&ipl);memcpy(ipl+0xffc0,apu_bootRom(),64);CK(SndTimingBuild(t,ipl,0xffc0,0));free(ipl);
  Private p=initial(t);int16_t pcm[1600];for(unsigned i=0;i<16;i++)advance(&p,pcm);
  CtSceneLeadStepFromLocked(p.f->scene,7.25,8.5);CtSceneLeadDeferStep(p.f->scene,9.75,10.125);CtSceneLeadAnimPend(p.f->scene);CtSceneLeadAnimRan(p.f->scene);CtSceneLeadHostLive(p.f->scene,1);
  uint8_t *l=NULL,*b=NULL,*orig=NULL,*tmp=NULL;size_t ln=0,n=0,on=0,tn=0;
  CK(CtSceneLeadCapture(p.f->scene,42,16,id,&l,&ln));CK(ln==553);CK(capture(&p,&b,&n));CK(sameLead(p.f->scene,l,ln));CK(!CtSceneLeadInstallLab(p.f->scene,42,16,id,l,ln));
  CtScene* d=CtSceneCreateDetached(raw,sizeof raw,42);CK(d);CK(!CtSceneLeadValidate(d,42,16,id,l,ln));CtSceneFree(d);
  CtSceneLeadStepFrom(p.f->scene,1.5,2.75);CtSceneLeadHostLive(p.f->scene,0);CK(CtSceneLeadCapture(p.f->scene,42,16,id,&orig,&on));CK(on==ln&&memcmp(orig,l,ln));
  for(int fail=1;fail<=3;fail++){CtScene* ptr=p.f->scene;CtAudio* ap=p.a;CK(!adoptWithLead(&p,t,b,n,l,ln,fail));CK(p.f->scene==ptr&&p.a==ap);CK(sameLead(p.f->scene,orig,on));CK(capture(&p,&tmp,&tn)&&tn==n&&!memcmp(tmp,b,n));free(tmp);tmp=NULL;}
  for(size_t i=0;i<ln;i++){l[i]^=1;CK(!CtSceneLeadValidate(p.f->scene,42,16,id,l,ln));l[i]^=1;}
  for(size_t i=0;i<ln;i++)CK(!CtSceneLeadValidate(p.f->scene,42,16,id,l,i));
  CK(!CtSceneLeadValidate(p.f->scene,42,17,id,l,ln));uint8_t other[32]={0};CK(!CtSceneLeadValidate(p.f->scene,42,16,other,l,ln));
  uint8_t saved=l[116];l[116]=2;sealLead(l,ln);CK(!CtSceneLeadValidate(p.f->scene,42,16,id,l,ln));l[116]=saved;sealLead(l,ln);
  CK(!adoptWithLead(&p,t,b,n,l,ln-1,0));CK(sameLead(p.f->scene,orig,on));CK(adoptWithLead(&p,t,b,n,l,ln,0));CK(sameLead(p.f->scene,l,ln));CK(!CtTeFieldJointGameplayAllowed());
  CK(capture(&p,&tmp,&tn)&&tn==n&&!memcmp(tmp,b,n));free(tmp);free(l);free(b);free(orig);
  /* Existing real component codecs reached through the new host diagnostic helpers. */
  uint8_t* ram=calloc(1,0x20000);CtTeWorldCandidate* w=calloc(1,sizeof *w);CtBattleHost* battle=calloc(1,sizeof *battle);CK(ram&&w&&battle);
  CtWorldEnter(&w->cam,&w->mover,170,100);CtWorldTilemapBuild(&w->stream,ram,&w->cam);CtWorldAmbientFrame(ram,&w->cam,&w->stream);
  uint8_t h[32],h2[32];CtTeSha256(ram,0x20000,h);CK(CtTeWorldDiagnostic(&w->cam,&w->mover,&w->stream,ram,0));CtTeSha256(ram,0x20000,h2);CK(!memcmp(h,h2,32));
  w->stream.nPend=9;CK(!CtTeWorldDiagnostic(&w->cam,&w->mover,&w->stream,ram,0));w->stream.nPend=0;CK(!CtTeWorldDiagnostic(&w->cam,&w->mover,&w->stream,ram,8));
  battle->mem=ram;battle->glb=ram+0x10000;battle->frames=130;CK(CtTeBattleDiagnostic(battle));CtTeSha256(ram,0x20000,h2);CK(!memcmp(h,h2,32));battle->schedN=99;CK(!CtTeBattleDiagnostic(battle));CK(!CtTeBattleDiagnostic(NULL));
  /* Local timing is diagnostic only, not a target-hardware FPS benchmark. */
  struct timespec a,z;clock_gettime(CLOCK_MONOTONIC,&a);for(unsigned i=0;i<16;i++){uint8_t* x=NULL;size_t xn=0;CK(capture(&p,&x,&xn));CK(xn==n);free(x);}clock_gettime(CLOCK_MONOTONIC,&z);
  printf("DEV05.28 synthetic capture: %zu bytes, %.3f ms mean (16 captures)\n",n,((z.tv_sec-a.tv_sec)*1000.0+(z.tv_nsec-a.tv_nsec)/1e6)/16);
  free(ram);free(w);free(battle);drop(&p);free(t);printf("DEV05.25-28 movement/phase/private transaction: %u checks passed\n",checks);return 0;
}
