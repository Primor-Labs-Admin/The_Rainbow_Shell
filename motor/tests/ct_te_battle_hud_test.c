#include "ct_te_battle_hud.h"
#include "ct_te_control_policy.h"
#include <assert.h>
#include <stdio.h>
static const char *nm(int id){return id==2?"Lucca":"Crono";}
static int en(int id,char *dst,int cap){return snprintf(dst,cap,"Foe%d",id);}
int main(void){
 // the exchange with the reserve: L alone in the app, the game's Y elsewhere; the menu's Y never opens it
 assert(CtTeExchangeHeld(CT_TE_RAW_L,1)&&CtTeExchangeHeld(CT_TE_RAW_L|0x40,1)&&!CtTeExchangeHeld(CT_TE_RAW_L|CT_TE_RAW_R,1));
 assert(!CtTeExchangeHeld(CT_TE_RAW_Y,1)&&CtTeExchangeHeld(CT_TE_RAW_Y,0)&&!CtTeExchangeHeld(CT_TE_RAW_L,0));
 uint8_t s[65536]={0},before[65536],p[CT_TE_BHUD_SIZE];
 s[0x95D5]=0;s[0x95DC]=1;s[0x96F5]=1;s[0x2980]=0;s[0x96F6]=1;s[0x2981]=2;
 s[0xA6DE]=1;s[0x99DD]=7;s[0x9F22]=20;s[0x98CC]=2;s[0x98FF]=4;
 CtTeHudPut16(s+0x5E30,70);CtTeHudPut16(s+0x5E32,100);CtTeHudPut16(s+0x5E34,8);CtTeHudPut16(s+0x5E36,12);
 CtTeHudPut16(s+0x5EB0,81);memcpy(before,s,sizeof s);
 assert(CtTeHudPacket(p,s,1,nm,en));assert(!memcmp(s,before,sizeof s));assert(!memcmp(p,"TBH1",4));
 assert(p[4]==0&&p[5]==1&&p[8]==1&&CtTeHud16(p,10)==70&&CtTeHud16(p,12)==100&&CtTeHud16(p,14)==8&&CtTeHud16(p,16)==12);
 assert(p[18]==7&&p[19]==20&&!memcmp(p+20,"Crono",5)&&CtTeHud16(p,28)==81&&!memcmp(p+38,"Lucca",5));
 assert(p[64]==2&&!memcmp(p+65,"Foe4",4));
 assert(!CtTeHudPacket(p,s,0,nm,en));
 s[0x95DB]=1;assert(!CtTeHudPacket(p,s,1,nm,en));s[0x95DB]=0;
 s[0x9609]=1;assert(!CtTeHudPacket(p,s,1,nm,en));s[0x9609]=0;
 s[0xA6DE]=2;assert(!CtTeHudPacket(p,s,1,nm,en));s[0xA6DE]=1;
 s[0x95D5]=255;assert(CtTeHudPacket(p,s,1,nm,en)&&p[5]==255);
 assert(!CtTeHudPacket(p,s,1,nm,NULL));
 for(unsigned held=0;held<4096;held++)for(unsigned ordinary=0;ordinary<2;ordinary++){
  assert(CtTePauseRequest(held,CT_TE_RAW_START,ordinary)==(ordinary&&(held&CT_TE_RAW_FACE_SHOULDERS)==CT_TE_RAW_START));
  assert(!CtTePauseRequest(held,0,ordinary));
 }
 puts("PASS: native HUD reads two actual roster records, enemy count/name, no WRAM mutation, 6 fallback gates; 16384 Start checks");
}
