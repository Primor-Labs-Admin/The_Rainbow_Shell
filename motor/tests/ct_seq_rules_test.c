#include "../src/ct_seq_rules.h"
#include <assert.h>
int main(void) {
  CtSeqRules r={0};
  const char* valid="1,3,16,0;2,1,0,1,107,2,0,96,106,48,80,32,1,42,79,2;4,17,0,0;5,0,0,2,0,96,160,96,80,145,128,40_kokscr_ext.png";
  unsigned checks=0;
#define CK(x) do { assert(x); ++checks; } while(0)
  CK(CtSeqRulesLoad(&r,NULL,NULL,0) && !r.count);
  CK(!CtSeqRulesLoad(&r,NULL,valid,1) && !r.count);
  CK(!CtSeqRulesLoad(&r,"x=on",valid,0) && !r.count);
  CK(!CtSeqRulesLoad(&r,"x=on,y=on",valid,1) && !r.count);
  CK(!CtSeqRulesLoad(&r,"../x=on",valid,1) && !r.count);
  CK(CtSeqRulesLoad(&r,"x=on",valid,1) && r.count==4);
  CK(CtSeqRulesGet(&r,1).skip==3 && CtSeqRulesGet(&r,1).modes==16);
  CK(CtSeqRulesGet(&r,2).skip==1 && CtSeqRulesGet(&r,2).art==1);
  CtSeqHorizon hz=CtSeqRulesGet(&r,2).horizon;
  CK(CtSeqHorizonValid(&hz) && hz.loc==107 && hz.lo==48 && hz.hi==80 && hz.src==42 && hz.dst==79);
  hz.loc=512; CK(!CtSeqHorizonValid(&hz)); hz.loc=107;
  hz.skySC=97; CK(!CtSeqHorizonValid(&hz)); hz.skySC=96;
  hz.hi=129; CK(!CtSeqHorizonValid(&hz)); hz.hi=80;
  hz.lo=80; CK(!CtSeqHorizonValid(&hz)); hz.lo=48;
  hz.tileShift=32; CK(!CtSeqHorizonValid(&hz)); hz.tileShift=1;
  hz.delta=8; CK(!CtSeqHorizonValid(&hz));
  CK(CtSeqRulesGet(&r,4).skip==17 && !CtSeqRulesGet(&r,4).art);
  CK(CtSeqRulesGet(&r,5).art==2);
  CtSeqImage historic=CtSeqRulesGet(&r,5).image;
  CK(CtSeqImageValid(&historic) && historic.width==96 && historic.dy==145 && !strcmp(historic.name,"40_kokscr_ext.png"));
  static uint8_t rgba[256*176*4];
  for(int y=0;y<176;++y) for(int x=0;x<256;++x) {
    size_t i=4*((size_t)y*256+x);
    rgba[i]=(uint8_t)x; rgba[i+1]=(uint8_t)y; rgba[i+2]=88; rgba[i+3]=(uint8_t)(x==2?127:128);
  }
  unsigned pixels=0;
  for(int x=-100;x<356;++x) for(int y=140;y<230;++y) {
    int ix=x<0?x+96:x-96, iy=y-49, expected=0x10000, expected_used=0,used=-1;
    if(x>=0 && x<256) expected=-1;
    else if(ix>=0 && ix<256 && iy>=96 && iy<176) {
      const uint8_t* q=rgba+4*((size_t)iy*256+ix);
      if(q[3]>=128) { expected=0x10000|(q[0]>>3)|(q[1]>>3)<<5|(q[2]>>3)<<10; expected_used=1; }
    }
    assert(CtSeqImageSample(&historic,rgba,256,176,0,x,y,&used)==expected && used==expected_used);
    ++pixels;
  }
  CK(CtSeqImageSample(&historic,NULL,0,0,0,-1,145,NULL)==0x10000);
  CK(CtSeqImageSample(&historic,rgba,255,176,0,-1,145,NULL)==0x10000);
  CK(CtSeqImageSample(&historic,rgba,256,175,0,-1,145,NULL)==0x10000);
  CK(CtSeqImageSample(&historic,rgba,256,176,1,-1,145,NULL)==-1);
  printf("Sequence image: %u synthetic pixel comparisons OK\n",pixels);
  CK(!CtSeqRulesGet(&r,3).skip && !CtSeqRulesGet(&r,3).art);
  const char* bad[]={"0,1,0,0","256,1,0,0","1,32,0,0","1,1,256,0","1,1,0,3","1,0,1,0","1,0,0,0","1,1,0,0;1,2,0,0","01,1,0,0","1,+1,0,0","1,1,0,0;","1,1,0,0x","1,1,0"," 1,1,0,0","2,1,0,1","2,1,0,1,107,2,0,96,106,48,80,32,1,42,79,2x","5,0,0,2","5,0,0,2,4,96,160,96,80,145,128,a.png","5,0,0,2,0,0,160,96,80,145,128,a.png","5,0,0,2,0,96,4096,96,80,145,128,a.png","5,0,0,2,0,96,160,4096,80,145,128,a.png","5,0,0,2,0,96,160,96,0,145,128,a.png","5,0,0,2,0,96,160,96,80,1024,128,a.png","5,0,0,2,0,96,160,96,80,145,256,a.png","5,0,0,2,0,96,160,96,80,145,128,../x","5,0,0,2,0,96,160,96,80,145,128,.","5,0,0,2,0,96,160,96,80,145,128,a,b"};
  for(unsigned i=0;i<sizeof bad/sizeof *bad;++i) {
    CK(CtSeqRulesLoad(&r,"x=on",valid,1));
    CK(!CtSeqRulesLoad(&r,"x=on",bad[i],1) && !r.count && !CtSeqRulesGet(&r,2).art);
  }
  CK(CtSeqRulesLoad(&r,"x=on",valid,1));
  CK(CtSeqRulesLoad(&r,"","",1) && !r.count);
  printf("Sequence rules: %u controls OK\n",checks);
  return 0;
}
