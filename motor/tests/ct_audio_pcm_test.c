#include "../src/sound/output_pair.h"
#include "../src/sound/external_pcm.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void put16(uint8_t* p,unsigned x){p[0]=x;p[1]=x>>8;}
static void put32(uint8_t* p,unsigned x){put16(p,x);put16(p+2,x>>16);}
int main(void){
  int checks=0;
#define CK(x) do { assert(x); checks++; } while(0)
  int16_t ring[8]={0},src[12]={1,-1,2,-2,3,-3,4,-4,5,-5,6,-6};
  CtOutputPairWrite(ring,4,2,3,src,6);
  CK(ring[0]==4 && ring[2]==5 && ring[4]==6 && ring[6]==3);
  CK(ring[1]==-4 && ring[3]==-5 && ring[5]==-6 && ring[7]==-3);
  uint8_t w[52]={0};memcpy(w,"RIFF",4);put32(w+4,sizeof w-8);memcpy(w+8,"WAVEfmt ",8);
  put32(w+16,16);put16(w+20,1);put16(w+22,1);put32(w+24,32040);put32(w+28,64080);
  put16(w+32,2);put16(w+34,16);memcpy(w+36,"data",4);put32(w+40,8);
  put16(w+44,1000);put16(w+46,64536);put16(w+48,2000);put16(w+50,63536);
  CtExternalPcm p={0};
  CK(CtExternalPcmWav(w,sizeof w,&p));CK(p.frames==4);
  CK(p.samples[0]==1000&&p.samples[1]==1000&&p.samples[2]==-1000&&p.samples[7]==-2000);
  CK(!CtExternalPcmWav(w,sizeof w,&p));CtExternalPcmFree(&p);CK(!p.samples&&!p.frames);
  CK(!CtExternalPcmWav(w,sizeof w-1,&p));put32(w+40,0xffffffffu);CK(!CtExternalPcmWav(w,sizeof w,&p));
  put32(w+40,8);put16(w+22,3);CK(!CtExternalPcmWav(w,sizeof w,&p));
  put16(w+22,1);put32(w+24,0);CK(!CtExternalPcmWav(w,sizeof w,&p));
  put32(w+24,16020);put32(w+28,32040);CK(CtExternalPcmWav(w,sizeof w,&p));CK(p.frames==8);
  CK(p.samples[0]==1000&&p.samples[2]==0&&p.samples[4]==-1000&&p.samples[14]==-2000);
  CtExternalPcmFree(&p);CK(!p.samples&&!p.frames);
  printf("CONTROLES PCM/FIFO: %d\n",checks);return 0;
}
