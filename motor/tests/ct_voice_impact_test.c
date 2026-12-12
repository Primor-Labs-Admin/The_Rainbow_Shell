#include "../src/battle.h"
#include "../src/voz.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void CtBattleTestVoiceImpact(CtBattleHost* h,int target);
void CtBattleTestVoicePhase(CtBattleHost* h,int phase);
void CtBattleTestVoiceTarget(CtBattleHost* h,int target);
void CtBattleTestVoiceSwing(CtBattleHost* h);
static CtBattleHost h;
static uint8_t mem[65536];
static int checks;
#define CK(x) do {assert(x);checks++;}while(0)

static int mix(void) {
    int16_t samples[1600]={0};
    CtVozMix(samples,800);
    int sum=0;
    for(int i=0;i<1600;i++) sum+=samples[i];
    return sum;
}
static void drain(void) { for(int i=0;i<120;i++) (void)mix(); }
static void arm(int charId,int seat,int crit) {
    memset(&h,0,sizeof h);
    h.mem=mem;mem[0xaeff+seat]=(uint8_t)charId;
    h.actAttacker=seat;h.actTarget=5;h.actActive=1;h.actVoicePending=1;h.actCrit=crit;
}
int main(void) {
    CtVozInit(48000);CtVozOpcao(1);
    CK(CtVozLigado());
    for(int c=0;c<7;c++) for(int critical=0;critical<2;critical++) {
        arm(c,c%3,critical);
        // Variable approach length, including ranged attacks. No event, no sound.
        for(int f=0;f<3+c*5;f++){h.frames=f;CK(mix()==0);}
        CtBattleTestVoiceImpact(&h,4);CK(h.actVoicePending && mix()==0);
        CtBattleTestVoiceImpact(&h,1);CK(h.actVoicePending && mix()==0);
        h.frames+=1;CtBattleTestVoiceImpact(&h,5);
        CK(!h.actVoicePending);
        CtBattleTestVoiceImpact(&h,5); // repeated flash in same frame
        CK(mix()==1600*(100+c+critical*20));
        CtBattleTestVoiceImpact(&h,5); // subsequent popup
        // The test clips last one frame. Only Crono normal has a second cue.
        for(int f=1;f<=12;f++) CK(mix()==((c==0&&!critical&&f==12)?1600*200:0));
        drain();
    }
    // The weapon's own sound (op 7C: swing/shot) now carries the voice; the later flash/popup cannot repeat it.
    for(int c=0;c<7;c++) for(int critical=0;critical<2;critical++) {
        arm(c,c%3,critical);
        for(int f=0;f<3+c*5;f++){h.frames=f;CK(mix()==0);}   // approach: silent
        h.frames+=1;CtBattleTestVoiceSwing(&h);
        CK(!h.actVoicePending);
        CK(mix()==1600*(100+c+critical*20));                  // on the swing frame itself, no wait for the hit
        CtBattleTestVoiceSwing(&h);                            // a second 7C (no repeat)
        CtBattleTestVoiceImpact(&h,5);                         // the hit flash afterwards (no repeat)
        for(int f=1;f<=12;f++) CK(mix()==((c==0&&!critical&&f==12)?1600*200:0));
        drain();
    }
    arm(0,0,0);h.actMiss=1;CtBattleTestVoiceSwing(&h);CK(h.actVoicePending && mix()==0);
    arm(0,0,0);h.actActive=0;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);h.actIsTech=1;h.actTechId=1;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);h.actItemId=1;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);h.actAttacker=3;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);h.actVoicePending=0;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);mem[0xaeff]=255;CtBattleTestVoiceSwing(&h);CK(mix()==0);
    arm(0,0,0);h.actMiss=1;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);h.actActive=0;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);h.actIsTech=1;h.actTechId=1;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);h.actItemId=1;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);h.actAttacker=3;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);h.actVoicePending=0;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    arm(0,0,0);mem[0xaeff]=255;CtBattleTestVoiceImpact(&h,5);CK(mix()==0);
    // Preserve the previous technique delay, rather than shifting combination dialogue.
    CtVozAcao(0,0,1,0);CK(mix()==0);CK(mix()==0);CK(mix()==1600*300);drain();
    // Declarative technique phases, same real battle helper and actual mixer.
    arm(0,0,0);h.actIsTech=1;h.actTechId=2;h.actVoicePending=0x80;
    CtVozAcao(0,0,2,0);CK(mix()==0);
    for(int f=0;f<47;f++) CK(mix()==0);
    CtBattleTestVoiceTarget(&h,4);CK(mix()==0);
    CtBattleTestVoicePhase(&h,1);CK(mix()==1600*300);
    CtBattleTestVoicePhase(&h,1);CK(mix()==0);
    CtBattleTestVoiceTarget(&h,5);CK(mix()==1600*200);
    CtBattleTestVoiceTarget(&h,5);CK(mix()==0);
    CtBattleTestVoicePhase(&h,3);CK(mix()==1600*300);
    CtBattleTestVoicePhase(&h,3);CK(mix()==0);
    CtBattleTestVoicePhase(&h,4);CK(mix()==1600*200);
    h.actActive=0;CtBattleTestVoicePhase(&h,5);CK(mix()==0);
    arm(0,0,0);h.actIsTech=1;h.actTechId=2;h.actVoicePending=0x80;h.actMiss=1;
    CtBattleTestVoiceTarget(&h,5);CK(mix()==0);
    h.actMiss=0;h.actItemId=1;CtBattleTestVoicePhase(&h,1);CK(mix()==0);
    h.actItemId=0;h.actAttacker=3;CtBattleTestVoicePhase(&h,1);CK(mix()==0);
    puts("VOZ: golpe (7C) e impacto confirmados, sete personagens, críticos, distâncias, efeitos relativos, miss, duplicação e técnicas: OK");
    printf("CONTROLES IMPACTO VOZ: %d\n",checks);
    return 0;
}
