#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/ct_tech_pacing.h"
#include "../src/sound/mixer.h"
static unsigned checks;
#define CK(x) do { assert(x); ++checks; } while (0)
int main(void) {
  CtBattleHost* h = calloc(1,sizeof *h);
  uint8_t* mem = calloc(65536,1);
  assert(h && mem); h->mem=mem; h->frames=12; h->actStart=10; h->actAttacker=0;
  h->actActive=h->actIsTech=h->ascOn=h->ascLoaded=h->actScriptEnd=1; mem[0xA013]=1;
  CtTechPacer p={0}; CtTechWindow w=CtTechObserve(h);
  CK(CtTechProfileRate(NULL,"150")==100);
  CK(CtTechProfileRate("","200")==100);
  CK(CtTechProfileRate("tech=fast",NULL)==100);
  CK(CtTechProfileRate("tech=fast","150")==150);
  CK(CtTechProfileRate("tech=faster","200")==200);
  CK(CtTechProfileRate("tech=fast","0150")==100);
  CK(CtTechProfileRate("tech=fast","201")==100);
  CK(CtTechProfileRate("../tech=fast","150")==100);
  CK(CtTechProfileRate("tech=fast,other=on","150")==100);
  CK(CtTechProfileRate("tech=","150")==100);
  CK(w.eligible); CK(!CtTechObserve(NULL).eligible);
  CK(CtTechBudget(&p,w,100)==1); CK(CtTechBudget(&p,w,201)==1);
  CK(CtTechBudget(&p,w,-1)==1);
  for(int rate=150;rate<=200;rate+=50) {
    CtTechReset(&p); int logic=0,audio=0;
    for(int i=0;i<60;i++) {
      int n=CtTechBudget(&p,w,rate); ++audio; ++logic;
      if(CtTechCanExtra(&p,w,w,n)) { ++logic; CtTechCommitExtra(&p); }
    }
    CK(audio==60); CK(logic==rate*60/100); CK(p.saved==(unsigned)(logic-audio));
    unsigned credit=p.saved;
    CK(!CtTechHold(&p,w.start,w.attacker,0,1));
    CK(!CtTechHold(&p,w.start,w.attacker,1,0));
    CK(!CtTechHold(&p,w.start+1,w.attacker,1,1));
    CK(p.saved==credit);
    for(unsigned i=0;i<credit;i++) CK(CtTechHold(&p,w.start,w.attacker,1,1));
    CK(!CtTechHold(&p,w.start,w.attacker,1,1));
  }
  CtTechReset(&p); CK(CtTechBudget(&p,w,200)==2);
  h->actStart++; CtTechWindow next=CtTechObserve(h);
  CK(!CtTechCanExtra(&p,w,next,2)); CK(!CtTechHold(&p,next.start,next.attacker,1,1));
  h->actStart--; h->actIsTech=0; CK(!CtTechObserve(h).eligible);
  h->actIsTech=1; h->actItemId=1; CK(!CtTechObserve(h).eligible); h->actItemId=0;
  h->sndStall=1; CK(!CtTechObserve(h).eligible); h->sndStall=0;
  h->actEndRel=15; CK(!CtTechObserve(h).eligible); h->actEndRel=0;
  h->victoryHold=1; CK(!CtTechObserve(h).eligible); h->victoryHold=0;
  h->fleeStage=1; CK(!CtTechObserve(h).eligible); h->fleeStage=0;
  h->ascStall=1; CK(!CtTechObserve(h).eligible); h->ascStall=0;
  mem[0xA013]=0; CK(!CtTechObserve(h).eligible); mem[0xA013]=1;
  h->actActive=0; CK(!CtTechObserve(h).eligible);
  CK(CtTechBudget(&p,CtTechObserve(h),200)==1); CK(!p.active && !p.saved);
  h->actActive=1; CK(CtTechBudget(&p,w,150)==1);
  CK(CtTechBudget(&p,w,200)==2); CK(p.saved==0);
  p.saved=CT_TECH_MAX_HOLD; CtTechCommitExtra(&p); CK(p.saved==CT_TECH_MAX_HOLD);
  CtTechReset(&p); CK(CtTechBudget(&p,w,200)==2);
  CtTechEndGate g={&p,0,0};
  CK(!CtTechEndGateHold(&g,w,1)); /* no earned hold */
  CK(!CtTechEndGateHold(&g,w,-1)); /* unknown backend */
  g.extra=1; CK(CtTechEndGateHold(&g,w,1)); CK(!p.saved);
  CtTechCommitExtra(&p); CK(p.saved==1);
  g.extra=0; g.held=0;
  CK(CtTechEndGateHold(&g,w,1)); CK(!p.saved);
  CK(CtTechEndGateHold(&g,w,1)); CK(!p.saved); /* another track, same tick */
  g.held=0; CK(!CtTechEndGateHold(&g,w,1));
  h->mem[0xCD02]=1; CK(!CtTechObserve(h).eligible); h->mem[0xCD02]=0;
  h->ascLoaded=0; CK(!CtTechObserve(h).eligible); h->ascLoaded=1;
  h->actStatusFx=1; CK(!CtTechObserve(h).eligible); h->actStatusFx=0;
  h->mem[0x2A1F]=0x40; CK(!CtTechObserve(h).eligible); h->mem[0x2A1F]=0;
  CtMixer mx={0};
  mx.v[0].env=1024; CK(!CtMixerEffectsBusy(&mx,0xc0));
  mx.v[6].keyOn=1; CK(CtMixerEffectsBusy(&mx,0xc0));
  CK(!CtMixerEffectsBusy(&mx,0x30));
  mx.v[6].keyOn=0; mx.v[7].startDelay=5; CK(CtMixerEffectsBusy(&mx,0xc0));
  mx.v[7].startDelay=0; mx.v[7].env=500; CK(CtMixerEffectsBusy(&mx,0xc0));
  mx.v[7].env=0; CK(!CtMixerEffectsBusy(&mx,0xc0));
  CK(!CtMixerEffectsBusy(NULL,0xff));
  free(mem); free(h); printf("CONTROLES TECH PACING: %u\n",checks); return 0;
}
