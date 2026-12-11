#include "external_pcm.h"
#include <stdlib.h>
#include <string.h>
#define OUT_HZ 32040u
#define MAX_BYTES (32u*1024u*1024u)
#define MAX_FRAMES (OUT_HZ*300u)
static unsigned u16(const uint8_t* p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static uint32_t u32(const uint8_t* p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int s16(const uint8_t* p){unsigned x=u16(p);return x>=32768?(int)x-65536:(int)x;}
void CtExternalPcmFree(CtExternalPcm* out){if(out){free(out->samples);out->samples=NULL;out->frames=0;}}
int CtExternalPcmWav(const uint8_t* src,size_t bytes,CtExternalPcm* out){
  if(!out || out->samples || out->frames || !src || bytes<44 || bytes>MAX_BYTES ||
     memcmp(src,"RIFF",4)||memcmp(src+8,"WAVE",4)||u32(src+4)!=bytes-8)return 0;
  unsigned ch=0,hz=0,align=0;const uint8_t* data=NULL;size_t len=0;
  int fmt=0;
  for(size_t p=12;p<bytes;){
    if(bytes-p<8)return 0;
    size_t n=u32(src+p+4);
    if(n>bytes-p-8 || (n&1)>bytes-p-8-n)return 0;
    const uint8_t* d=src+p+8;
    if(!memcmp(src+p,"fmt ",4)){
      if(fmt || n!=16 || u16(d)!=1 || u16(d+14)!=16)return 0;
      ch=u16(d+2);hz=u32(d+4);align=u16(d+12);
      if(ch<1||ch>2||hz<8000||hz>192000||align!=2*ch||u32(d+8)!=hz*align)return 0;
      fmt=1;
    }else if(!memcmp(src+p,"data",4)){
      if(data || !fmt || !n || n%align)return 0;
      data=d;len=n;
    }
    p+=8+n+(n&1);
  }
  if(!data)return 0;
  size_t fr=len/align;
  uint64_t count=(uint64_t)fr*OUT_HZ/hz;
  if(!count||count>MAX_FRAMES)return 0;
  int16_t* pcm=malloc((size_t)count*2*sizeof *pcm);if(!pcm)return 0;
  for(size_t i=0;i<(size_t)count;i++){
    uint64_t t=(uint64_t)i*hz;size_t x=(size_t)(t/OUT_HZ),y=x+1<fr?x+1:x;
    unsigned r=(unsigned)(t%OUT_HZ);
    for(unsigned c=0;c<2;c++){
      unsigned cc=ch==1?0:c;
      int a=s16(data+x*align+2*cc),b=s16(data+y*align+2*cc);
      pcm[2*i+c]=(int16_t)(((int64_t)a*(OUT_HZ-r)+(int64_t)b*r)/OUT_HZ);
    }
  }
  out->samples=pcm;out->frames=(size_t)count;return 1;
}
