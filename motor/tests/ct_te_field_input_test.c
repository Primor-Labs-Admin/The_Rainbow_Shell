#include <stdio.h>
#include "ct_te_field_input.h"
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"input FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
  static uint8_t ram[CT_TE_INPUT_RAM];uint8_t id[32],other[32],b[CT_TE_INPUT_SIZE],r[CT_TE_INPUT_SIZE];
  CtTeSha256((const uint8_t*)"fixture",7,id);memcpy(other,id,32);other[0]^=1;
  CtTeFieldInput a={.embedded=1,.level=0xaaa,.edges=0x555,.pad_now=0xabc0,.pad_previous=0x1230,.previous_buttons=0xa5},dest={0};
  for(unsigned i=0;i<12;i++)a.counters[i]=UINT32_MAX-i;
  CK(CtTeInputEncode(&a,ram,42,1234,id,b));CK(CtTeInputDecode(b,sizeof b,ram,42,1234,id,&dest));CK(CtTeInputEncode(&dest,ram,42,1234,id,r));CK(!memcmp(b,r,sizeof b));
  for(size_t i=0;i<sizeof b;i++){memcpy(r,b,sizeof r);r[i]^=1;dest=a;CK(!CtTeInputDecode(r,sizeof r,ram,42,1234,id,&dest));CK(!memcmp(&dest,&a,sizeof a));}
  for(size_t i=0;i<sizeof b;i++)CK(!CtTeInputDecode(b,i,ram,42,1234,id,&dest));
  CK(!CtTeInputDecode(b,sizeof b,ram,43,1234,id,&dest));CK(!CtTeInputDecode(b,sizeof b,ram,42,1235,id,&dest));CK(!CtTeInputDecode(b,sizeof b,ram,42,1234,other,&dest));
  ram[0x1ffff]=1;CK(!CtTeInputDecode(b,sizeof b,ram,42,1234,id,&dest));ram[0x1ffff]=0;
  const unsigned offsets[]={88,92,96,148,152,156};const uint32_t invalid[]={2,4096,4096,1,65536,256};
  for(unsigned i=0;i<6;i++){memcpy(r,b,sizeof r);CtTeStatePut32(r+offsets[i],invalid[i]);CtTeSha256(r,160,r+160);CK(!CtTeInputDecode(r,sizeof r,ram,42,1234,id,&dest));}
  a.embedded=0;CK(!CtTeInputEncode(&a,ram,42,1234,id,b));a.level=a.edges=0;CK(!CtTeInputEncode(&a,ram,42,1234,id,b));memset(a.counters,0,sizeof a.counters);CK(CtTeInputProbe(&a,ram,42,1234,id));
  CK(!CtTeInputEncode(&a,ram,512,1234,id,b));CK(!CtTeInputEncode(&a,ram,42,UINT32_MAX,id,b));
  CtTeFieldPhase p={.return_wait=-1,.naming=-1,.explore=1};CK(CtTeFieldPhaseEligible(&p));CK(!CtTeFieldPhaseEligible(NULL));
  int* blocks[]={&p.pending,&p.return_hold,&p.battle_tail,&p.irq_commit,&p.irq_pre_flip,&p.irq_load_prev,&p.field_held,&p.game_over,&p.menu_enter_pending,&p.menu_enter_first,&p.off_main,&p.parked};
  for(unsigned i=0;i<sizeof blocks/sizeof blocks[0];i++){*blocks[i]=1;CK(!CtTeFieldPhaseEligible(&p));*blocks[i]=0;}
  p.return_wait=0;CK(!CtTeFieldPhaseEligible(&p));p.return_wait=-1;p.naming=0;CK(!CtTeFieldPhaseEligible(&p));p.naming=-1;p.explore=0;CK(!CtTeFieldPhaseEligible(&p));
  printf("DEV05.16 input codec and phase gate: %u checks passed\n",checks);return 0;
}
