#include "ct_te_host_phase.h"
#include "ct_te_ring_cache.h"
#include <stdio.h>
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"host/cache FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
  static uint8_t stash[CT_TE_HOST_STASH_MAX],flags[CT_TE_HOST_FLAGS];
  for(size_t i=0;i<sizeof stash;i++)stash[i]=(uint8_t)(i*31);for(size_t i=0;i<sizeof flags;i++)flags[i]=(uint8_t)(i*13);
  CtTeHostPhase s={.menu_bri=15,.menu_bri_pic=15,.fade_bri=15,.shell_s0=16,.shell_f_plus1=0};
  CK(CtTeHostPhaseProbe(&s,0,NULL,NULL));
  for(unsigned ph=0;ph<=5;ph++)for(unsigned k=0;k<3;k++){
    s.menu_phase=ph;s.stash_kind=k;s.in_world=k==2;s.menu_screen=ph?7:0;
    CK(CtTeHostPhaseProbe(&s,123,stash,flags));
  }
  s.pending=1;s.has_flags=1;s.fade=1;s.fade_bri=5;s.stash_kind=2;s.dest=42;s.facing=3;s.tile_x_plus1=256;s.tile_y_plus1=0;
  CK(CtTeHostArrivalCoord(-1,&s.x16_plus1)&&s.x16_plus1==0);CK(CtTeHostArrivalCoord(15.9375,&s.y16_plus1)&&s.y16_plus1==256);
  CK(!CtTeHostArrivalCoord(0.1,&s.x16_plus1)&&s.x16_plus1==0);CK(!CtTeHostArrivalCoord(-2,&s.x16_plus1));CK(!CtTeHostArrivalCoord(4096,&s.x16_plus1));
  CK(!CtTeHostArrivalCoord(__builtin_nan(""),&s.x16_plus1));CK(!CtTeHostArrivalCoord(__builtin_inf(),&s.x16_plus1));
  CK(CtTeHostArrivalCoord(4095.9375,&s.x16_plus1)&&s.x16_plus1==65536);
  CtTeHostPhase world=s;world.pending=2;world.dest=world.facing=world.tile_x_plus1=world.tile_y_plus1=world.x16_plus1=world.y16_plus1=0;
  world.world_plus1=2;world.world_x=568;world.world_y=564;CK(CtTeHostPhaseProbe(&world,123,stash,flags));world.dest=1;CK(!CtTeHostPhaseProbe(&world,123,stash,flags));
  uint8_t *b=NULL;size_t n=0;CK(CtTeHostPhaseEncode(&s,123,stash,flags,&b,&n));CK(n==CT_TE_HOST_MAX);
  CtTeHostPhase t;const uint8_t *st=NULL,*fl=NULL;
  CK(CtTeHostPhaseDecode(b,n,123,&t,&st,&fl));CK(!memcmp(st,stash,sizeof stash));CK(!memcmp(fl,flags,sizeof flags));CK(!memcmp(&s,&t,sizeof s));
  CK(!CtTeHostPhaseDecode(b,n,124,&t,&st,&fl));
  for(size_t i=0;i<CT_TE_HOST_HEADER;i++){b[i]^=1;t=s;st=stash;fl=flags;CK(!CtTeHostPhaseDecode(b,n,123,&t,&st,&fl));CK(!memcmp(&s,&t,sizeof t)&&st==stash&&fl==flags);b[i]^=1;}
  for(size_t i=0;i<CT_TE_HOST_HEADER;i++)CK(!CtTeHostPhaseDecode(b,i,123,&t,&st,&fl));
  CK(!CtTeHostPhaseDecode(b,n-1,123,&t,&st,&fl));
  b[n-1]^=1;CK(!CtTeHostPhaseDecode(b,n,123,&t,&st,&fl));b[n-1]^=1;
  b[CT_TE_HOST_HEADER+123]^=1;CK(!CtTeHostPhaseDecode(b,n,123,&t,&st,&fl));b[CT_TE_HOST_HEADER+123]^=1;
  CtTeStatePut32(b+24+4*7,16);memset(b+CT_TE_HOST_HEADER-32,0,32);CtTeSha256(b,n,b+CT_TE_HOST_HEADER-32);CK(!CtTeHostPhaseDecode(b,n,123,&t,&st,&fl));free(b);
  CK(!CtTeHostPhaseEncode(&s,123,NULL,flags,&b,&n)&&!b&&!n);CK(!CtTeHostPhaseEncode(&s,123,stash,NULL,&b,&n)&&!b&&!n);
  s.pending=0;CK(!CtTeHostPhaseProbe(&s,123,stash,flags));s.has_flags=0;s.dest=s.facing=s.tile_x_plus1=s.tile_y_plus1=s.x16_plus1=s.y16_plus1=0;s.menu_screen=8;CK(!CtTeHostPhaseProbe(&s,123,stash,flags));
  static uint16_t vr[CT_TE_VIDEO_WORDS];vr[0]=0x1234;vr[32767]=0xabcd;
  CtTeRingCache r={.foreign=1,.bg3_plane=1,.real=1},q={0};
  for(unsigned i=0;i<CT_TE_RING_WORDS;i++)r.known[i]=(i%3)==0;
  uint8_t id[32]={1},other[32]={2},rec[CT_TE_RING_SIZE],copy[CT_TE_RING_SIZE];
  CK(CtTeRingProbe(&r,vr,42,123,id));CK(CtTeRingEncode(&r,vr,42,123,id,rec));CK(CtTeRingDecode(rec,sizeof rec,vr,42,123,id,&q));CK(!memcmp(&r,&q,sizeof r));
  for(size_t i=0;i<sizeof rec;i++){memcpy(copy,rec,sizeof rec);copy[i]^=1;q=r;CK(!CtTeRingDecode(copy,sizeof copy,vr,42,123,id,&q));CK(!memcmp(&r,&q,sizeof r));}
  for(size_t i=0;i<sizeof rec;i++)CK(!CtTeRingDecode(rec,i,vr,42,123,id,&q));
  CK(!CtTeRingDecode(rec,sizeof rec,vr,42,124,id,&q));CK(!CtTeRingDecode(rec,sizeof rec,vr,43,123,id,&q));CK(!CtTeRingDecode(rec,sizeof rec,vr,42,123,other,&q));
  vr[32767]^=1;CK(!CtTeRingDecode(rec,sizeof rec,vr,42,123,id,&q));vr[32767]^=1;
  for(unsigned i=0;i<3;i++){memcpy(copy,rec,sizeof rec);CtTeStatePut32(copy+88+i*4,2);CtTeSha256(copy,sizeof copy-32,copy+sizeof copy-32);CK(!CtTeRingDecode(copy,sizeof copy,vr,42,123,id,&q));}
  r.known[0]=2;CK(!CtTeRingEncode(&r,vr,42,123,id,copy));r.known[0]=1;r.real=0;CK(!CtTeRingEncode(&r,vr,42,123,id,copy));
  printf("DEV05.18 host phase and ring cache: %u checks passed\n",checks);return 0;
}
