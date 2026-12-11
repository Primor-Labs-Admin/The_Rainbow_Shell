#ifndef CT_TE_BATTLE_HUD_H
#define CT_TE_BATTLE_HUD_H
#include <stdint.h>
#include <string.h>
/* Presentation only: original menus remain for target, tech/item and multi-command selection. */
#define CT_TE_BHUD_SIZE 104
static inline unsigned CtTeHud16(const uint8_t *s,unsigned a){return s[a]|(unsigned)s[a+1]<<8;}
static inline void CtTeHudPut16(uint8_t*p,unsigned v){p[0]=v;p[1]=v>>8;}
static inline int CtTeHudPacket(uint8_t p[CT_TE_BHUD_SIZE],const uint8_t*s,int full,const char*(*name)(int),int(*enemy)(int,char*,int)){
 if(!s||!full||s[0x95DB]||s[0x9609]||s[0xA86B]||s[0x9F20]>2||s[0xA6DE]>1)return 0;
 unsigned active=s[0x95D5]; if(active!=255&&(active>=3||!s[0x96F5+active]||s[0x95DC+active]>2))return 0;
 memset(p,0,CT_TE_BHUD_SIZE); memcpy(p,"TBH1",4); p[4]=(uint8_t)active; p[5]=active<3?s[0x95DC+active]:255;
 unsigned n=0;
 for(unsigned i=0;i<3;i++){
  uint8_t*q=p+8+i*18; unsigned id=s[0x2980+i]; if(!s[0x96F5+i])continue; if(id>=7)return 0;
  unsigned b=0x5E2D+i*0x80; q[0]=1; q[1]=(uint8_t)id; ++n;
  for(unsigned j=0;j<4;j++)CtTeHudPut16(q+2+j*2,CtTeHud16(s,b+3+j*2));
  q[10]=s[0x99DD+i];q[11]=s[0x9F22+i]; const char*nm=name?name(id):0;
  if(nm)for(int k=0;k<5&&nm[k];k++)q[12+k]=(uint8_t)nm[k];
 }
 if(!n)return 0;
 for(unsigned i=0;i<3;i++)if(s[0x98CC+i]&&s[0x9900+i*2]==0){
  uint8_t*q=p+64+i*13;q[0]=s[0x98CC+i];p[6]++;
  if(!enemy||enemy(s[0x98FF+i*2],(char*)(q+1),12)<=0)return 0;
 }
 return 1;
}
#endif
